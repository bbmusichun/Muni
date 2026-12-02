/* SPDX-License-Identifier: MIT
 * Mini Universe ALNK0 I2S test using the official JieLi SDK driver.
 * The only board-specific output control outside the SDK driver is PA9,
 * whose active-high amplifier-enable function is documented in docs/HARDWARE.md.
 */
#include "mu_audio.h"
#include "../../dsp/oscillator.h"
#include "../../dsp/pitch_yin.h"
#include "../../dsp/synth_bass.h"
#include "fm1_irq.h"
#include "fm1_time.h"
#include "fm1_sys.h"
#include <stdint.h>
#include <stddef.h>

struct iis_platform_data {
    uint8_t channel_in, channel_out, port_sel, data_width, mclk_output, slave_mode,
            update_edge, f32e, keep_alive, sel, width_16_to_24;
    uint16_t dump_points_num, sr_points;
};
extern int iis_open(struct iis_platform_data *pd, uint8_t index);
extern int iis_set_sample_rate(int sample_rate, uint8_t index);
extern void iis_channel_on(uint8_t channel, uint8_t index);
extern void iis_set_enc_data_handler(void *priv, void (*cb)(void *, uint8_t *, int, uint8_t), uint8_t index);
extern void iis_set_dec_data_handler(void *priv, void (*cb)(void *, uint8_t *, int, uint8_t), uint8_t index);
extern void iis_irq_handler(uint8_t index);
extern void isr_alnk0(void);
#define IIS_PORTA 0u

/* Runtime shims required by JieLi's Apache-2.0 iis.bc driver. */
static uint8_t g_iis_heap[8192] __attribute__((aligned(8)));
static uint32_t g_iis_heap_used;
void *malloc(unsigned n)
{
    n = (n + 7u) & ~7u;
    if (g_iis_heap_used + n > sizeof g_iis_heap) return 0;
    void *p = &g_iis_heap[g_iis_heap_used];
    g_iis_heap_used += n;
    return p;
}
void free(void *p) { (void)p; }
void *zalloc(unsigned n)
{
    uint8_t *p = (uint8_t *)malloc(n);
    if (p) for (unsigned i = 0; i < n; ++i) p[i] = 0;
    return p;
}
void *os_current_task_rom(void) { return 0; }
void cpu_assert_debug(void) {}
void P33_SYSTEM_RESET(void) { fm1_reboot(); for (;;) {} }
void log_print(int lvl, const char *tag, const char *fmt, ...)
{ (void)lvl; (void)tag; (void)fmt; }
int printf(const char *fmt, ...) { (void)fmt; return 0; }
const uint8_t log_tag_const_d_AUDIO_IIS = 0;
const uint8_t log_tag_const_e_AUDIO_IIS = 0;
const uint8_t log_tag_const_i_AUDIO_IIS = 0;
const uint32_t config_asser = 0;

/* JieLi GPIO number = port*16 + pin. Constrain the SDK shim to port A. */
static int gpio_a_bit(uint32_t gpio, uint32_t *mask)
{
    if ((gpio >> 4) != 0u || (gpio & 15u) > 10u) return -1;
    *mask = 1u << (gpio & 15u);
    return 0;
}
int gpio_direction_input(uint32_t gpio)
{
    uint32_t m; if (gpio_a_bit(gpio, &m)) return -1;
    *(volatile uint32_t *)0x00050008u |= m;
    return 0;
}
int gpio_direction_output(uint32_t gpio, int value)
{
    uint32_t m; if (gpio_a_bit(gpio, &m)) return -1;
    volatile uint32_t *out = (volatile uint32_t *)0x00050000u;
    volatile uint32_t *dir = (volatile uint32_t *)0x00050008u;
    if (value) *out |= m; else *out &= ~m;
    *dir &= ~m;
    return 0;
}
int gpio_set_die(uint32_t gpio, int on)
{
    uint32_t m; if (gpio_a_bit(gpio, &m)) return -1;
    volatile uint32_t *r = (volatile uint32_t *)0x0005000Cu;
    if (on) *r |= m; else *r &= ~m;
    return 0;
}
int gpio_set_pull_up(uint32_t gpio, int on)
{
    uint32_t m; if (gpio_a_bit(gpio, &m)) return -1;
    volatile uint32_t *r = (volatile uint32_t *)0x00050010u;
    if (on) *r |= m; else *r &= ~m;
    return 0;
}
int gpio_set_pull_down(uint32_t gpio, int on)
{
    uint32_t m; if (gpio_a_bit(gpio, &m)) return -1;
    volatile uint32_t *r = (volatile uint32_t *)0x00050014u;
    if (on) *r |= m; else *r &= ~m;
    return 0;
}

void delay_us(uint32_t us)
{
    while (us > 50000u) { fm1_delay_ms(50u); fm1_wdt_feed(); us -= 50000u; }
    if (us) fm1_delay_us(us);
}
void os_time_dly(int ticks) { if (ticks > 0) delay_us((uint32_t)ticks * 10000u); }
int os_sem_create(void *s, int n) { (void)s; (void)n; return 0; }
int os_sem_pend(void *s, int t) { (void)s; (void)t; return 0; }
int os_sem_post(void *s) { (void)s; return 0; }
int os_sem_set(void *s, int n) { (void)s; (void)n; return 0; }
uint16_t usr_timer_add(void *p, void (*f)(void *), uint32_t ms, uint8_t pri)
{ (void)p; (void)f; (void)ms; (void)pri; return 0; }
void usr_timer_del(uint16_t id) { (void)id; }
int syscfg_read(uint16_t id, void *buf, uint16_t len)
{ (void)id; (void)buf; (void)len; return -1; }
int syscfg_write(uint16_t id, void *buf, uint16_t len)
{ (void)id; (void)buf; return len; }

#define MU_PA9_BIT (1u << 9)
#define MU_IIS_RATE 44100u
#define MU_IIS_SR_POINTS 256u /* 128 stereo frames per callback */

static struct iis_platform_data g_iis;
static muni_osc_t g_osc;
static muni_bass_t g_bass;
static muni_pitch_yin_t g_pitch;
static int16_t g_pitch_window[MUNI_PITCH_WINDOW];
static volatile uint32_t g_pitch_frequency_millihz, g_pitch_confidence;
static volatile uint8_t g_track_mode, g_pitch_valid;
static uint8_t g_pitch_invalid, g_decim_count;
static int32_t g_decim_sum;
static uint32_t g_pitch_next_block;
static volatile uint32_t g_out_blocks, g_in_blocks, g_in_peak;
static volatile uint8_t g_ready, g_muted, g_amp_enabled;
static volatile uint16_t g_bass_gain_q15 = 1024u;
static volatile uint32_t g_amp_enable_at;

static void mu_iis_output(void *priv, uint8_t *data, int len, uint8_t channel)
{
    (void)priv; (void)channel;
    if (!data || len <= 0) return;
    int32_t *dst = (int32_t *)data;
    uint32_t frames = (uint32_t)len / 8u;
    for (uint32_t i = 0; i < frames; ++i) {
        int16_t q15 = 0;
        if (!g_muted) {
            if (g_track_mode) {
                muni_bass_process(&g_bass, &q15, 1u);
                q15 = (int16_t)(((int32_t)q15 * g_bass_gain_q15) >> 15);
            } else muni_osc_process_mono(&g_osc, &q15, 1u);
        }
        int32_t q23 = (int32_t)q15 * 256;
        dst[2u * i] = q23;
        dst[2u * i + 1u] = q23;
    }
    g_out_blocks++;
}
static void mu_iis_input(void *priv, uint8_t *data, int len, uint8_t channel)
{
    (void)priv;
    if (!data || len <= 0 || channel != 1u) return;
    const int32_t *src = (const int32_t *)data;
    uint32_t words = (uint32_t)len / 4u;
    uint32_t peak = 0;
    for (uint32_t i = 0; i + 1u < words; i += 2u) {
        int32_t v = src[i];
        uint32_t a = (uint32_t)(v < 0 ? -(int64_t)v : v);
        if (a > peak) peak = a;
        g_decim_sum += (int32_t)(v >> 8);
        if (++g_decim_count == 4u) {
            muni_pitch_yin_push(&g_pitch, (int16_t)(g_decim_sum / 4));
            g_decim_sum = 0;
            g_decim_count = 0;
        }
    }
    g_in_peak = peak;
    g_in_blocks++;
}

int mu_audio_init(void)
{
    volatile uint32_t *pa_out = (volatile uint32_t *)0x00050000u;
    volatile uint32_t *pa_dir = (volatile uint32_t *)0x00050008u;
    volatile uint32_t *pa_die = (volatile uint32_t *)0x0005000Cu;
    *pa_out &= ~MU_PA9_BIT;
    *pa_dir &= ~MU_PA9_BIT;
    *pa_die |= MU_PA9_BIT;

    muni_osc_init(&g_osc, MU_IIS_RATE);
    muni_bass_init(&g_bass, MU_IIS_RATE);
    muni_pitch_yin_init(&g_pitch);
    g_pitch_next_block = 16u;
    muni_osc_set_frequency_millihz(&g_osc, 440000u);
    muni_osc_set_gain(&g_osc, 1024u, 0u);

    g_iis.channel_in = (1u << 1);
    g_iis.channel_out = (1u << 0);
    g_iis.port_sel = IIS_PORTA;
    g_iis.data_width = 0x03u;
    g_iis.mclk_output = 1u;
    g_iis.slave_mode = 0u;
    g_iis.update_edge = 0u;
    g_iis.f32e = 0u;
    g_iis.keep_alive = 0u;
    g_iis.sel = 0u;
    g_iis.width_16_to_24 = 0u;
    g_iis.dump_points_num = 0u;
    g_iis.sr_points = MU_IIS_SR_POINTS;

    iis_set_enc_data_handler(0, mu_iis_input, 0);
    iis_set_dec_data_handler(0, mu_iis_output, 0);
    if (iis_open(&g_iis, 0u) != 0) return -1;
    if (iis_set_sample_rate((int)MU_IIS_RATE, 0u) != 0) return -2;
    fm1_irq_attach(FM1_IRQ_ALNK0, isr_alnk0, 3u);
    iis_channel_on((uint8_t)(g_iis.channel_in | g_iis.channel_out), 0u);
    g_amp_enable_at = fm1_ms + 200u;
    g_ready = 1u;
    return 0;
}

void mu_audio_irq(void) { iis_irq_handler(0u); }
void fm1_alnk0_irq(void) { mu_audio_irq(); }
void mu_audio_poll(uint32_t now_ms)
{
    if (g_ready && g_out_blocks >= 3u && !g_amp_enabled && (int32_t)(now_ms - g_amp_enable_at) >= 0) {
        *(volatile uint32_t *)0x00050000u |= MU_PA9_BIT;
        g_amp_enabled = 1u;
    }

    /* Run YIN in the main loop, not in the audio IRQ. */
    if (g_track_mode && g_in_blocks >= g_pitch_next_block) {
        uint32_t irq_state = fm1_icfg();
        uint32_t detected = 0;
        uint16_t confidence = 0;
        int have_window;
        fm1_irq_off();
        have_window = muni_pitch_yin_snapshot(&g_pitch, g_pitch_window);
        fm1_icfg_set(irq_state);
        g_pitch_next_block = g_in_blocks + 16u;

        if (have_window &&
            muni_pitch_yin_detect(g_pitch_window, &detected, &confidence) &&
            confidence >= 700u) {
            if (!g_pitch_valid || !g_pitch_frequency_millihz)
                g_pitch_frequency_millihz = detected;
            else
                g_pitch_frequency_millihz +=
                    ((int32_t)detected - (int32_t)g_pitch_frequency_millihz) / 2;
            g_pitch_confidence = confidence;
            if (!g_pitch_valid)
                muni_bass_note_on(&g_bass, g_pitch_frequency_millihz);
            else
                muni_bass_set_frequency_millihz(&g_bass, g_pitch_frequency_millihz);
            g_pitch_valid = 1u;
            g_pitch_invalid = 0u;
            g_muted = 0u;
        } else {
            if (g_pitch_invalid < 255u) g_pitch_invalid++;
            if (g_pitch_invalid >= 3u) {
                if (g_pitch_valid) muni_bass_note_off(&g_bass);
                g_pitch_valid = 0u;
                g_pitch_confidence = 0u;
            }
        }
    }
}
void mu_audio_set_frequency(uint32_t hz)
{
    if (hz < 20u) hz = 20u;
    if (hz > 2000u) hz = 2000u;
    g_track_mode = 0u;
    g_pitch_valid = 0u;
    g_pitch_frequency_millihz = 0u;
    g_pitch_confidence = 0u;
    g_muted = 0u;
    muni_bass_note_off(&g_bass);
    muni_osc_set_frequency_millihz(&g_osc, hz * 1000u);
}
void mu_audio_set_track_mode(int track)
{
    g_track_mode = track ? 1u : 0u;
    g_pitch_valid = 0u;
    g_pitch_invalid = 0u;
    g_pitch_frequency_millihz = 0u;
    g_pitch_confidence = 0u;
    g_pitch_next_block = g_in_blocks + 16u;
    if (g_track_mode) {
        g_muted = 0u;
        muni_bass_note_off(&g_bass);
    } else {
        muni_bass_note_off(&g_bass);
        g_muted = 0u;
        muni_osc_set_frequency_millihz(&g_osc, 440000u);
    }
}
void mu_audio_set_gain_percent(uint32_t percent)
{
    if (percent > 25u) percent = 25u;
    muni_osc_set_gain(&g_osc, (uint16_t)(percent * 32767u / 100u), 64u);
    /* Bass voice is scaled with the same conservative output cap in the callback. */
    g_bass_gain_q15 = (uint16_t)(percent * 32767u / 100u);
}
void mu_audio_set_mute(int mute) { g_muted = mute ? 1u : 0u; }
uint32_t mu_audio_output_blocks(void) { return g_out_blocks; }
uint32_t mu_audio_input_blocks(void) { return g_in_blocks; }
uint32_t mu_audio_input_peak(void) { return g_in_peak; }
int mu_audio_ready(void) { return g_ready ? 1 : 0; }
int mu_audio_amp_enabled(void) { return g_amp_enabled ? 1 : 0; }
int mu_audio_track_mode(void) { return g_track_mode ? 1 : 0; }
int mu_audio_pitch_valid(void) { return g_pitch_valid ? 1 : 0; }
uint32_t mu_audio_pitch_millihz(void) { return g_pitch_frequency_millihz; }
uint32_t mu_audio_pitch_confidence(void) { return g_pitch_confidence; }
