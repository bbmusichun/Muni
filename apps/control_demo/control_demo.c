/* SPDX-License-Identifier: MIT
 * control_demo — Mini Universe control-measurement firmware.
 * No DSP and no audio: the pedal becomes a USB-MIDI + CDC-ACM device whose
 * serial console can print or stream live control values.
 *
 * Console commands (line-based, \r or \n ends the line):
 *   help                 this text
 *   status               uptime, USB, scan rates, guard/crash state
 *   ctl                  one snapshot of all control values
 *   stream N             CSV at N lines/s (1..100), 0 stops
 *   adccfg div delay     SARADC timing (default 4 4)
 *   disc N               discarded conversions per slot (default 1)
 *   cal                  rotary decoder table
 *   crash                last crash record, if any
 *   leddim N             brightness cap 0..20 (20 = 100%)
 *   uboot yes            drop to ROM UBOOT for tools/uboot_flash.py
 *   reboot               chip reset
 * Footswitch held 5 s also enters UBOOT. Two boots that never reach 6 s drop
 * to UBOOT through the boot guard. */
#include <stdint.h>
#define FELUCCA_CDC 1
#define FELUCCA_OTA 0
#define FELUCCA_USB_MANUFACTURER "miniuniverse-open"
#ifdef MU_AUDIO_TEST
#define FELUCCA_USB_PRODUCT "MU-AUDIO-TEST"
#else
#define FELUCCA_USB_PRODUCT "MU-CONTROL-01"
#endif
#define RING_PUBLISH() __asm__ volatile("" ::: "memory")
#include "fm1_time.h"
#include "fm1_sys.h"
#include "fm1_irq.h"
#include "fm1_guard.h"
#include "fm1_timer.h"
#include "fm1_adc.h"
#include "libc.c"
#include "usb.c"
#include "mu_pins.h"
#include "mu_controls.h"

extern uint32_t _data_start[], _data_end[], _data_load[], _bss_start[], _bss_end[];
extern uint32_t _rt_start[], _rt_end[], _rt_load[];

static struct { uint32_t magic, pending, failed; } guard __attribute__((section(".noinit")));
#ifndef MU_AUDIO_TEST
void fm1_alnk0_irq(void) {}
#endif

/* mkapparea.py patches this exact 32-byte field with the packaged identity. */
static const volatile char OP_PRODUCT[32] __attribute__((used, aligned(4))) = "OP-PRODUCT:MU-CONTROL-01";

void fm1_timer5_irq(void)                       /* 10 kHz: ADC scan, ms, USB at 2 kHz */
{
    static uint32_t sub, last, acc;
    uint32_t t = fm1_ticks();
    fm1_timer5_ack();
    acc += t - last;
    last = t;
    while (acc >= 1000u * FM1_TICKS_PER_US) {
        acc -= 1000u * FM1_TICKS_PER_US;
        fm1_ms++;
    }
    mu_adc_tick(fm1_ms);
    mu_led_pwm_isr();
    if (++sub == 5u) {
        sub = 0;
        usb_poll();
    }
}
extern void isr_timer5(void);

static void fm1_fault(const fm1_crash_t *c)
{
    (void)c;
    for (int i = 0; i < 6; i++) {
        fm1_wdt_feed();
        fm1_delay_ms(1000);
    }
    fm1_reboot();
}

static void put(char c)
{
    if (!cdc.dtr || co_w - co_r >= CO_N)
        return;
    cdc_out[co_w % CO_N] = (uint8_t)c;
    RING_PUBLISH();
    co_w++;
}
static void puts_(const char *s) { while (*s) put(*s++); }
static void putu(uint32_t v)
{
    char b[10];
    uint32_t n = 0;
    do { b[n++] = (char)('0' + v % 10u); v /= 10u; } while (v);
    while (n) put(b[--n]);
}
static void putn(const char *k, uint32_t v) { puts_(k); putu(v); }

static uint32_t stream_hz;
static uint8_t led_max_duty = 5u;   /* 25%: visible without being painfully bright */

static void ctl_snapshot(void)
{
    putn("ms=", fm1_ms);
    putn(" rot_raw=", (uint32_t)mu_ctl.raw[0]);
    puts_(" rot_pos=");
    if (mu_ctl.rot_pos == 0xFFu) puts_("?");
    else putu((uint32_t)mu_ctl.rot_pos + 1u);
    puts_("\r\n");
    for (uint32_t i = 0; i < 5u; i++) {
        putn(" p", i + 1u);
        putn("_raw=", (uint32_t)mu_ctl.raw[1 + i]);
        putn("_val=", mu_ctl.pot[i]);
    }
    putn("\r\nfs=", mu_ctl.fs);
    putn(" convs=", mu_ctl.convs);
    putn(" aborts=", mu_ctl.aborts);
    putn(" conv_ticks=", mu_ctl.conv_ticks);
    puts_("\r\n");
}

static void stream_line(void)
{
    putu(fm1_ms);
    for (uint32_t i = 0; i < 6u; i++) {
        put(',');
        putu((uint32_t)mu_ctl.raw[i]);
    }
    put(',');
    if (mu_ctl.rot_pos == 0xFFu) putu(0u);
    else putu((uint32_t)mu_ctl.rot_pos + 1u);
    for (uint32_t i = 0; i < 5u; i++) {
        put(',');
        putu(mu_ctl.pot[i]);
    }
    put(',');
    putu(mu_ctl.fs);
    puts_("\r\n");
}

/* Event codes: rotary position 100+pos+1, pot 40+idx+1, fs down 20, up 21. */
static uint16_t ev_val;
static uint32_t ev_code(void)
{
    mu_ev_t ev;
    if (!mu_ctl_event(&ev))
        return 0;
    ev_val = ev.val;
    switch (ev.type) {
    case MU_EV_ROTARY:  return 100u + ev.val + 1u;
    case MU_EV_POT:     return 40u + ev.idx + 1u;
    case MU_EV_FS_DOWN: return 20u;
    case MU_EV_FS_UP:   return 21u;
    case MU_EV_FS_LONG: return 22u;
    }
    return 0;
}
static void event_lines(void)
{
    uint32_t e;
    while ((e = ev_code()) != 0u) {
        puts_("ev,");
        putu(fm1_ms);
        put(',');
        putu(e);
        put(',');
        putu(ev_val);
        puts_("\r\n");
    }
}

static void cmd_status(void)
{
    putn("ms=", fm1_ms);
    putn(" usb_cfg=", usb.config);
    putn(" stream_hz=", stream_hz);
    putn(" convs=", mu_ctl.convs);
    putn(" conv_ticks=", mu_ctl.conv_ticks);
    putn(" aborts=", mu_ctl.aborts);
    putn(" guard_failed=", guard.failed);
    putn("\r\ncrash_count=", fm1_crash.magic == FM1_CRASH_MAGIC ? fm1_crash.count : 0u);
    puts_("\r\n");
}

static void cmd_cal(void)
{
    puts_("pos centre window\r\n");
    for (uint8_t i = 0; i < 9u; i++) {
        putu(i + 1u);
        put(' ');
        putu(MU_CENTRES[i]);
        put(' ');
        putu((uint32_t)mu_rot_window(i));
        puts_("\r\n");
    }
    puts_("generated: " MU_ROT_CAL_GENERATED "\r\n");
}

static uint32_t num(const char **p, int *ok)
{
    const char *s = *p;
    uint32_t v = 0, n = 0;
    while (*s == ' ') s++;
    while (*s >= '0' && *s <= '9') {
        v = v * 10u + (uint32_t)(*s - '0');
        s++;
        n++;
    }
    *ok = n > 0;
    *p = s;
    return v;
}
static int word(const char **p, const char *w)
{
    const char *s = *p;
    while (*s == ' ') s++;
    while (*w && *s == *w) s++, w++;
    if (*w || (*s && *s != ' ')) return 0;
    *p = s;
    return 1;
}

static void command(char *line)
{
    const char *p = line;
    int ok, ok2;
    if (word(&p, "help")) {
        #ifdef MU_AUDIO_TEST
        puts_("help status ctl stream N adccfg div delay disc N cal crash leddim N tone HZ mode tone|synth|track gain PCT mute on|off audio uboot yes reboot\r\n");
#else
        puts_("help status ctl stream N adccfg div delay disc N cal crash leddim N uboot yes reboot\\r\\n");
#endif
    } else if (word(&p, "status")) {
        cmd_status();
    } else if (word(&p, "ctl")) {
        ctl_snapshot();
    } else if (word(&p, "stream")) {
        uint32_t n = num(&p, &ok);
        if (!ok || n > 100u) { puts_("usage: stream 0..100\r\n"); return; }
        stream_hz = n;
        putn("stream_hz=", stream_hz);
        puts_("\r\n");
        if (n) puts_("ms,rot_raw,p1r,p2r,p3r,p4r,p5r,rot_pos,p1,p2,p3,p4,p5,fs\r\n");
    } else if (word(&p, "adccfg")) {
        uint32_t div = num(&p, &ok), delay = num(&p, &ok2);
        if (!ok || !ok2 || div > 7u || delay > 15u) { puts_("usage: adccfg 0..7 0..15\r\n"); return; }
        mu_adc_con = FM1_ADC_CON(div, delay);
        puts_("ok\r\n");
    } else if (word(&p, "disc")) {
        uint32_t n = num(&p, &ok);
        if (!ok || n > 4u) { puts_("usage: disc 0..4\r\n"); return; }
        mu_adc_discards = (uint8_t)n;
        mu_as.discard_left = (uint8_t)n;
        puts_("ok\r\n");
    } else if (word(&p, "cal")) {
        cmd_cal();
    } else if (word(&p, "crash")) {
        if (fm1_crash.magic != FM1_CRASH_MAGIC) { puts_("no crash on record\r\n"); return; }
        putn("count=", fm1_crash.count);
        putn(" vec=", fm1_crash.vec);
        putn(" up_ms=", fm1_crash.uptime_ms);
        puts_("\r\n");
    } else if (word(&p, "leddim")) {
        uint32_t n = num(&p, &ok);
        if (!ok) { puts_("usage: leddim 0..20  (20=100%, 1=5%)\r\n"); return; }
        led_max_duty = (uint8_t)(n > 20u ? 20u : n);
        puts_("ok\r\n");
#ifdef MU_AUDIO_TEST
    } else if (word(&p, "tone")) {
        uint32_t hz = num(&p, &ok);
        if (!ok || hz < 20u || hz > 2000u) { puts_("usage: tone 20..2000 (Hz)\r\n"); return; }
        mu_audio_set_frequency(hz);
        puts_("tone updated\r\n");
    } else if (word(&p, "mode")) {
        if (word(&p, "tone")) mu_audio_set_track_mode(0);
        else if (word(&p, "synth") || word(&p, "track")) mu_audio_set_track_mode(1);
        else { puts_("usage: mode tone|synth\r\n"); return; }
        puts_("ok\r\n");
    } else if (word(&p, "gain")) {
        uint32_t pct = num(&p, &ok);
        if (!ok || pct > 25u) { puts_("usage: gain 0..25 (percent)\r\n"); return; }
        mu_audio_set_gain_percent(pct);
        puts_("gain updated\r\n");
    } else if (word(&p, "mute")) {
        if (word(&p, "on")) mu_audio_set_mute(1);
        else if (word(&p, "off")) mu_audio_set_mute(0);
        else { puts_("usage: mute on|off\r\n"); return; }
        puts_("ok\r\n");
    } else if (word(&p, "audio")) {
        putn("audio_ready=", (uint32_t)mu_audio_ready());
        putn(" amp_on=", (uint32_t)mu_audio_amp_enabled());
        putn(" out_blocks=", mu_audio_output_blocks());
        putn(" in_blocks=", mu_audio_input_blocks());
        putn(" in_peak=", mu_audio_input_peak());
        putn(" track=", (uint32_t)mu_audio_track_mode());
        putn(" pitch_valid=", (uint32_t)mu_audio_pitch_valid());
        putn(" pitch_mHz=", mu_audio_pitch_millihz());
        putn(" pitch_conf=", mu_audio_pitch_confidence());
        puts_("\r\n");
#endif
    } else if (word(&p, "uboot")) {
        if (!word(&p, "yes")) { puts_("usage: uboot yes\r\n"); return; }
        puts_("UBOOT\r\n");
        fm1_delay_ms(30);
        usb_detach();
        fm1_enter_uboot();
    } else if (word(&p, "reboot")) {
        puts_("reboot\r\n");
        fm1_delay_ms(30);
        usb_detach();
        fm1_reboot();
    } else if (*line) {
        puts_("unknown command; help\r\n");
    }
}

/* footswitch long-hold -> UBOOT, armed only after the switch was seen released
 * past the first boot second */
static void fs_uboot_watch(uint32_t now)
{
    static uint32_t t_low;
    static int armed, was_high = 1;
    if (mu_ctl.fs && now > 1000u)
        armed = 1;
    if (!mu_ctl.fs && armed) {
        if (was_high) t_low = now;
        if (now - t_low >= 5000u) {
            usb_detach();
            fm1_enter_uboot();
        }
    }
    was_high = mu_ctl.fs;
}

/* LED: switch held = solid; rotary change = blink the position number; otherwise heartbeat */
static void led_tick(uint32_t now)
{
    static uint32_t hb, fl_left, fl_next;
    static int fl_on;
    static uint8_t shown_pos = 0xFFu;
    if (!mu_ctl.fs) {
        mu_led_set(led_max_duty);
        return;
    }
    if (fl_left) {
        if ((int32_t)(now - fl_next) >= 0) {
            fl_on = !fl_on;
            if (!fl_on) fl_left--;
            fl_next = now + 150u;
        }
        mu_led_set(fl_on ? led_max_duty : 0);
        return;
    }
    if (mu_ctl.rot_pos != 0xFFu && mu_ctl.rot_pos != shown_pos) {
        shown_pos = mu_ctl.rot_pos;
        fl_left = (uint32_t)shown_pos + 1u;
        fl_next = now;
        fl_on = 0;
        return;
    }
    if (now - hb >= 2000u) hb = now;
    mu_led_set(now - hb < 60u ? led_max_duty : 0);
}

static void app_main(void)
{
    char line[64];
    uint32_t linelen = 0, t_scan = 0, t_line = 0;
    uint32_t boots_ok = 0;
    mu_ctl_init(FM1_ADC_CON(4, 4));
    usb_start();
#ifdef MU_AUDIO_TEST
    {
        int ar = mu_audio_init();
        puts_(ar == 0 ? "audio init ok\r\n" : "audio init failed\r\n");
    }
#endif
    fm1_timer5_start(isr_timer5, 4);
    fm1_irq_enable_all();
    for (;;) {
        uint32_t now = fm1_ms;
        fm1_wdt_feed();
        usb_retry(now);
#ifdef MU_AUDIO_TEST
        mu_audio_poll(now);
#endif
        if (usb.uboot_req) {
            usb.uboot_req = 0;
            usb_detach();
            fm1_enter_uboot();
        }
        if (!boots_ok && now > 6000u) {
            boots_ok = 1;
            guard.pending = 0;
            guard.failed = 0;
        }
        if (now - t_scan >= 10u) {
            t_scan = now;
            mu_ctl_scan(now);
        }
        event_lines();
        fs_uboot_watch(now);
        led_tick(now);
        while (ci_r != ci_w) {
            char c = (char)cdc_in[ci_r % CI_N];
            ci_r++;
            if (c == '\r' || c == '\n') {
                line[linelen] = 0;
                command(line);
                linelen = 0;
            } else if (linelen < sizeof line - 1u) {
                line[linelen++] = c;
            }
        }
        if (stream_hz && now - t_line >= 1000u / stream_hz) {
            t_line = now;
            stream_line();
        }
    }
}

void fm1_cstart(void)
{
    uint32_t *s, *d;
    fm1_time_init();
    fm1_p33_write(0x94u, 0);        /* long-press reset off first: rotary pos1 holds PB1 low */
    fm1_wdt_arm(0x0D);
    if (guard.magic != 0x48575431u || guard.pending > 1u || guard.failed > 1u) {
        guard.magic = 0x48575431u;
        guard.failed = 0;
        guard.pending = 0;
    }
    if (guard.pending)
        guard.failed++;
    guard.pending = 1;
    if (guard.failed >= 2u) {
        guard.failed = 0;
        guard.pending = 0;
        fm1_enter_uboot();
    }
    fm1_irq_init();
    for (d = _bss_start; d < _bss_end; d++)
        *d = 0;
    for (s = _data_load, d = _data_start; d < _data_end; s++, d++)
        *d = *s;
    for (s = _rt_load, d = _rt_start; d < _rt_end; s++, d++)
        *d = *s;
    fm1_guard_enable(FM1_GUARD_STACK | FM1_GUARD_WRITE | FM1_GUARD_BUS | FM1_GUARD_PC);
    app_main();
    for (;;)
        ;
}
