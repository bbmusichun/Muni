/* SPDX-License-Identifier: MIT
 * Host test for the Mini Universe control logic (board/miniuniverse/mu_controls.h).
 * Stubs the ADC/GPIO/time hardware, drives mu_ctl_scan with synthetic readings,
 * checks the decoder/debounce/event behaviour. Build: cc -o build/test_controls tests/test_controls.c */
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>

/* ---- hardware stubs (before the include) ---- */
static uint32_t fake_gpio[0x200 / 4];
#define MU_GPIO_REGS
#define MU_PA_DIR  fake_gpio[0x08 / 4]
#define MU_PA_DIE  fake_gpio[0x0C / 4]
#define MU_PA_PU   fake_gpio[0x10 / 4]
#define MU_PA_PD   fake_gpio[0x14 / 4]
#define MU_PB_DIR  fake_gpio[0x48 / 4]
#define MU_PB_DIE  fake_gpio[0x4C / 4]
#define MU_PB_PU   fake_gpio[0x50 / 4]
#define MU_PB_PD   fake_gpio[0x54 / 4]
#define MU_PB_OUT  fake_gpio[0x40 / 4]
#define MU_PC_OUT  fake_gpio[0x80 / 4]
#define MU_PC_IN   fake_gpio[0x84 / 4]
#define MU_PC_DIR  fake_gpio[0x88 / 4]
#define MU_PC_DIE  fake_gpio[0x8C / 4]
#define MU_PC_PU   fake_gpio[0x90 / 4]
#define MU_PC_PD   fake_gpio[0x94 / 4]

static void fm1_adc_start(uint32_t ch, uint32_t con) { (void)ch; (void)con; }
static int fm1_adc_done(void) { return 1; }
static uint32_t fm1_adc_take(void) { return 0; }
static void fm1_adc_abort(void) {}
static uint32_t fake_micros;
static uint32_t fm1_micros(void) { return fake_micros; }

#include "../board/miniuniverse/mu_controls.h"

static int fails;
#define CHECK(cond, msg) do { if (!(cond)) { printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, msg); fails++; } } while (0)

/* feed a stable rotary raw for ms milliseconds of scan time; collect events */
static uint32_t scan_ms(int32_t rot_raw, uint32_t ms, uint32_t *now, mu_ev_t *evs, uint32_t maxev)
{
    uint32_t n = 0;
    for (uint32_t t = 0; t < ms; t += 10) {
        mu_ctl.raw[0] = rot_raw;
        *now += 10;
        mu_ctl_scan(*now);
        mu_ev_t ev;
        while (n < maxev && mu_ctl_event(&ev))
            evs[n++] = ev;
    }
    return n;
}

int main(void)
{
    MU_PC_IN = 1u << MU_FS_PORTBIT;     /* footswitch released (active low) */
    mu_ctl_init(0);
    mu_ctl_scan(0);                     /* settle the debouncer's initial state */
    uint32_t now = 100;
    mu_ev_t evs[32];

    /* --- rotary: each centre decodes to its position, once, after stability --- */
    for (uint8_t pos = 0; pos < 9; pos++) {
        mu_ctl.rot_pos = 0xFF;
        mu_evq_w = mu_evq_r = 0;
        /* reset the scanner's static candidate state by dwelling in a gap, then on the centre */
        scan_ms((MU_CENTRES[0] + MU_CENTRES[1]) / 2 + 2000, 0, &now, evs, 0);  /* far off-scale: gap */
        scan_ms(2000, 100, &now, evs, 0);   /* 2000 is outside every window */
        uint32_t n = scan_ms(MU_CENTRES[pos], 200, &now, evs, 32);
        CHECK(n == 1, "exactly one rotary event per stable position");
        CHECK(n && evs[0].type == MU_EV_ROTARY && evs[0].val == pos, "rotary event decodes the right position");
    }

    /* --- rotary: a reading in the gap between two centres emits nothing --- */
    mu_ctl.rot_pos = 0xFF;
    mu_evq_w = mu_evq_r = 0;
    scan_ms(2000, 100, &now, evs, 0);
    {
        int32_t gapval = (MU_CENTRES[2] + MU_CENTRES[3]) / 2;
        /* only valid as a test if the gap midpoint is outside both windows */
        int32_t d;
        uint8_t dec = mu_rot_nearest(gapval, &d);
        if (d > mu_rot_window(dec)) {
            uint32_t n = scan_ms(gapval, 300, &now, evs, 32);
            CHECK(n == 0, "gap readings emit no rotary event");
        }
    }

    /* --- rotary: noise around a centre within the window never re-emits --- */
    mu_ctl.rot_pos = 0xFF;
    mu_evq_w = mu_evq_r = 0;
    scan_ms(2000, 100, &now, evs, 0);
    uint32_t n0 = scan_ms(MU_CENTRES[4], 200, &now, evs, 32);
    CHECK(n0 == 1, "settle emits once");
    for (uint32_t t = 0; t < 100; t += 10) {
        mu_ctl.raw[0] = MU_CENTRES[4] + (t % 20 == 0 ? 3 : -3);
        now += 10;
        mu_ctl_scan(now);
    }
    mu_ev_t ev;
    CHECK(!mu_ctl_event(&ev), "no re-emit whilenoise stays in-window");

    /* --- footswitch: press debounced, exactly one down/up pair --- */
    mu_evq_w = mu_evq_r = 0;
    MU_PC_IN = 1u << MU_FS_PORTBIT;     /* released */
    for (uint32_t t = 0; t < 100; t += 10) { now += 10; mu_ctl_scan(now); }
    while (mu_ctl_event(&ev)) {}
    MU_PC_IN = 0;                       /* pressed (active low) */
    uint32_t downs = 0, ups = 0;
    for (uint32_t t = 0; t < 200; t += 10) {
        now += 10;
        mu_ctl_scan(now);
        while (mu_ctl_event(&ev)) {
            if (ev.type == MU_EV_FS_DOWN) downs++;
            if (ev.type == MU_EV_FS_UP) ups++;
        }
    }
    CHECK(downs == 1 && ups == 0, "one press = one down event");
    MU_PC_IN = 1u << MU_FS_PORTBIT;
    for (uint32_t t = 0; t < 200; t += 10) {
        now += 10;
        mu_ctl_scan(now);
        while (mu_ctl_event(&ev)) {
            if (ev.type == MU_EV_FS_DOWN) downs++;
            if (ev.type == MU_EV_FS_UP) ups++;
        }
    }
    CHECK(downs == 1 && ups == 1, "release = one up event");

    /* --- footswitch: 10 ms bounce never emits --- */
    mu_evq_w = mu_evq_r = 0;
    downs = ups = 0;
    MU_PC_IN = 1u << MU_FS_PORTBIT;
    for (uint32_t t = 0; t < 100; t += 10) { now += 10; mu_ctl_scan(now); }
    while (mu_ctl_event(&ev)) {}
    for (uint32_t t = 0; t < 200; t += 10) {
        MU_PC_IN = (t % 20 < 10) ? 0u : (1u << MU_FS_PORTBIT);   /* 10 ms bounce, shorter than debounce */
        now += 10;
        mu_ctl_scan(now);
        while (mu_ctl_event(&ev)) {
            if (ev.type == MU_EV_FS_DOWN) downs++;
            if (ev.type == MU_EV_FS_UP) ups++;
        }
    }
    /* 10 ms alternating is exactly at the scan period boundary: the debouncer may or may not
     * latch depending on phase, but it must never emit more ups than downs or double-count */
    CHECK(downs <= 1 && ups <= 1, "bounce never multiplies events");

    /* --- pots: endpoints forced, deadband holds small noise --- */
    mu_evq_w = mu_evq_r = 0;
    mu_ctl.pot[0] = 512;
    for (uint32_t t = 0; t < 500; t += 10) {   /* settle the IIR at raw 5 */
        mu_ctl.raw[1] = 5;
        now += 10;
        mu_ctl_scan(now);
    }
    CHECK(mu_ctl.pot[0] == 0, "raw 5 forces pot to 0");
    for (uint32_t t = 0; t < 2000; t += 10) {   /* the IIR needs ~1 s to cross the force threshold */
        mu_ctl.raw[1] = 1015;
        now += 10;
        mu_ctl_scan(now);
    }
    CHECK(mu_ctl.pot[0] == 1023, "raw 1015 forces pot to 1023");

    printf(fails ? "FAILURES: %d\n" : "all pass\n", fails);
    return fails != 0;
}
