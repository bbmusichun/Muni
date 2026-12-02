/* SPDX-License-Identifier: MIT
 * Mini Universe controls: timer5-ISR-driven ADC scheduler, rotary ladder decoder,
 * pot filtering, footswitch debounce, LED PWM. Header-only, static, in the BSP's style:
 * include once from the app, call mu_adc_tick() from the 10 kHz timer ISR and
 * mu_ctl_scan() / mu_ctl_event() from the main loop.
 *
 * Design notes:
 * - The ADC runs in the timer ISR, never the main loop: control values stay fresh
 *   while the main loop is busy (DSP type swaps starved the main-loop scan before).
 * - Slot order interleaves the rotary between every pot, so its worst-case latency
 *   is two conversions; every slot is 1 discarded conversion (anti-ghosting: the SAR
 *   sample cap holds the previous channel) + MU_ADC_KEEPS averaged.
 * - The rotary decoder is table-driven (mu_rotary_cal.h). The shipped centres are
 *   capture-derived initial estimates for PB1 with its pulls OFF, not a finished
 *   per-unit calibration; positions 5..7 in particular still need hardware validation.
 *   Thresholds are the midpoints between centres, the acceptance window is a quarter
 *   of the smaller neighbour gap. A uniform "8 + 125*k" ladder does not match the
 *   measured hardware. */
#pragma once
#include <stdint.h>
#include "mu_pins.h"
#include "mu_rotary_cal.h"

/* ---------- GPIO (port bases 0x50000 + port*0x40; as the BSP's fm1_gpio.h) ---------- */
#ifndef MU_GPIO_REGS
#define MU_GPIO_REGS
#define MU_PA_DIR  (*(volatile uint32_t *)0x50008u)
#define MU_PA_DIE  (*(volatile uint32_t *)0x5000Cu)
#define MU_PA_PU   (*(volatile uint32_t *)0x50010u)
#define MU_PA_PD   (*(volatile uint32_t *)0x50014u)
#define MU_PB_DIR  (*(volatile uint32_t *)0x50048u)
#define MU_PB_DIE  (*(volatile uint32_t *)0x5004Cu)
#define MU_PB_PU   (*(volatile uint32_t *)0x50050u)
#define MU_PB_PD   (*(volatile uint32_t *)0x50054u)
#define MU_PB_OUT  (*(volatile uint32_t *)0x50040u)
#define MU_PC_OUT  (*(volatile uint32_t *)0x50080u)
#define MU_PC_IN   (*(volatile uint32_t *)0x50084u)
#define MU_PC_DIR  (*(volatile uint32_t *)0x50088u)
#define MU_PC_DIE  (*(volatile uint32_t *)0x5008Cu)
#define MU_PC_PU   (*(volatile uint32_t *)0x50090u)
#define MU_PC_PD   (*(volatile uint32_t *)0x50094u)
#endif

/* ---------- events ---------- */
enum { MU_EV_NONE, MU_EV_ROTARY, MU_EV_POT, MU_EV_FS_DOWN, MU_EV_FS_UP, MU_EV_FS_LONG };
typedef struct { uint8_t type, idx; uint16_t val; } mu_ev_t;   /* POT: idx 0..4, val 0..1023; ROTARY: val = pos 0..8; FS_LONG: val = hold ms/100 */

/* ---------- configuration (console-adjustable in control_demo) ---------- */
#ifndef MU_ADC_KEEPS
#define MU_ADC_KEEPS 4u       /* kept conversions per slot, averaged */
#endif
#define MU_ADC_TIMEOUT_MS 2u  /* a conversion stuck longer is aborted */

typedef struct {
    /* raw ADC means per channel, indexed 0=rotary, 1..5 = pots 1..5 */
    volatile int32_t raw[6];
    volatile uint8_t rot_pos;       /* 0..8 decoded, 0xFF until the first stable read */
    volatile uint8_t fs;            /* debounced footswitch level: 0 = pressed (active low) */
    volatile uint16_t pot[5];       /* reported pot values 0..1023 (deadbanded) */
    volatile uint32_t conv_ticks;   /* total ISR ticks spent in conversions (rate measurement) */
    volatile uint32_t convs;        /* conversions completed */
    volatile uint32_t aborts;       /* conversions aborted on timeout */
} mu_ctl_state_t;
static mu_ctl_state_t mu_ctl;

/* ---------- ADC scheduler ---------- */
/* slot order: rotary interleaved between the pots */
#define MU_NCH 6u
static const uint8_t MU_CH_OF[MU_NCH] = { MU_CH_ROTARY, MU_CH_POT1, MU_CH_POT2, MU_CH_POT3, MU_CH_POT4, MU_CH_POT5 };
#define MU_SLOTS 10u
static const uint8_t MU_SLOT_CH[MU_SLOTS] = { 0, 1, 0, 2, 0, 3, 0, 4, 0, 5 };

static uint32_t mu_adc_con = 0;     /* FM1_ADC_CON(div, delay); 0 = default set in mu_ctl_init */
static uint8_t mu_adc_discards = 1u;
static struct {
    uint8_t slot, phase;            /* phase: 0 idle/start, 1 converting */
    uint8_t ch;                     /* logical channel index of the current slot */
    uint8_t discard_left, keep_left;
    uint32_t acc, t0;
} mu_as;

/* one state-machine step; call from the 10 kHz timer ISR. ms_now must be the ISR's ms. */
static void mu_adc_tick(uint32_t now_ms)
{
    if (!mu_as.phase) {
        mu_as.ch = MU_SLOT_CH[mu_as.slot];
        fm1_adc_start(MU_CH_OF[mu_as.ch], mu_adc_con);
        mu_as.phase = 1;
        mu_as.t0 = now_ms;
        return;
    }
    mu_ctl.conv_ticks++;
    if (fm1_adc_done()) {
        uint32_t v = fm1_adc_take();
        mu_ctl.convs++;
        if (mu_as.discard_left) {
            mu_as.discard_left--;
        } else {
            mu_as.acc += v;
            if (!--mu_as.keep_left) {
                mu_ctl.raw[mu_as.ch] = (int32_t)(mu_as.acc / MU_ADC_KEEPS);
                mu_as.slot = (uint8_t)((mu_as.slot + 1u) % MU_SLOTS);
                mu_as.discard_left = mu_adc_discards;
                mu_as.keep_left = MU_ADC_KEEPS;
                mu_as.acc = 0;
            }
        }
        mu_as.phase = 0;
    } else if (now_ms - mu_as.t0 > MU_ADC_TIMEOUT_MS) {
        fm1_adc_abort();
        mu_ctl.aborts++;
        mu_as.phase = 0;    /* retry the same conversion */
    }
}

/* ---------- pin setup ---------- */
static void mu_ctl_pins(void)
{
    /* PA10 analog input, no pulls */
    MU_PA_DIE &= ~(1u << 10); MU_PA_PU &= ~(1u << 10); MU_PA_PD &= ~(1u << 10); MU_PA_DIR |= (1u << 10);
    /* PB1 analog input, pulls OFF. The usable capture-derived ladder centres in
       mu_rotary_cal.h were measured this way (notably rotary_pulloff_sweep.csv).
       Enabling the internal pull-down compresses the ladder into low ADC counts
       and makes those centres invalid; whether the stock design expects a pull
       remains an open hardware question, not a fact to bake in here. */
    MU_PB_DIE &= ~(1u << 1); MU_PB_PU &= ~(1u << 1); MU_PB_PD &= ~(1u << 1); MU_PB_DIR |= (1u << 1);
    /* PC9 PC10 PC1 PC0 analog inputs, no pulls */
    {
        uint32_t m = (1u << 9) | (1u << 10) | (1u << 1) | (1u << 0);
        MU_PC_DIE &= ~m; MU_PC_PU &= ~m; MU_PC_PD &= ~m; MU_PC_DIR |= m;
    }
    /* footswitch PC7: input, digital in enabled, pull-up on */
    MU_PC_DIR |= (1u << MU_FS_PORTBIT); MU_PC_DIE |= (1u << MU_FS_PORTBIT);
    MU_PC_PU |= (1u << MU_FS_PORTBIT); MU_PC_PD &= ~(1u << MU_FS_PORTBIT);
}

/* ---------- LED (PC2 + PC5 low = on; software PWM, main loop) ---------- */
#define MU_LED_MASK ((1u << MU_LED_A_BIT) | (1u << MU_LED_B_BIT))
static void mu_led_init(void)
{
    MU_PC_PU &= ~MU_LED_MASK; MU_PC_PD &= ~MU_LED_MASK;
    MU_PC_OUT |= MU_LED_MASK;    /* high = off */
    MU_PC_DIR &= ~MU_LED_MASK;   /* outputs */
}
static uint8_t mu_led_duty;     /* 0..20 slots of a 2 ms frame */
static void mu_led_pwm(void)
{
    static uint32_t last = 9u;
    uint32_t slot = (fm1_micros() % 2000u) / 250u;
    if (slot == last)
        return;
    last = slot;
    if (slot < mu_led_duty) {
        MU_PC_OUT &= ~MU_LED_MASK;   /* low = on */
    } else {
        MU_PC_OUT |= MU_LED_MASK;    /* high = off */
    }
}
static void mu_led_set(uint8_t duty) { mu_led_duty = duty > 20u ? 20u : duty; }

/* ISR-driven PWM: call from the 10 kHz timer interrupt. 20 slots of 100 us =
 * 2 ms frame (500 Hz, flicker-free); duty 0..20 in exact 5% steps. Unlike the
 * main-loop mu_led_pwm this cannot skip slots: the timing is deterministic.
 * The caller must gate it off when pins are manually driven (probe/scan). */
static void mu_led_pwm_isr(void)
{
    static uint8_t slot;
    if (++slot >= 20u)
        slot = 0;
    if (slot < mu_led_duty)
        MU_PC_OUT &= ~MU_LED_MASK;   /* low = on */
    else
        MU_PC_OUT |= MU_LED_MASK;    /* high = off */
}

/* ---------- rotary decoder ---------- */
static const uint16_t MU_CENTRES[9] = MU_ROT_CENTRES;

/* nearest centre index for raw; distance written to *dist when given */
static uint8_t mu_rot_nearest(int32_t raw, int32_t *dist)
{
    uint8_t best = 0;
    int32_t bd = 0x7FFFFFFF;
    for (uint8_t i = 0; i < 9u; i++) {
        int32_t d = raw - (int32_t)MU_CENTRES[i];
        if (d < 0) d = -d;
        if (d < bd) { bd = d; best = i; }
    }
    if (dist) *dist = bd;
    return best;
}

/* acceptance window for position i: a quarter of the smaller neighbour gap, clamped [8, 45] */
static int32_t mu_rot_window(uint8_t i)
{
    int32_t gap = 1000;
    if (i) gap = (int32_t)MU_CENTRES[i] - (int32_t)MU_CENTRES[i - 1];
    if (i < 8u) {
        int32_t g = (int32_t)MU_CENTRES[i + 1] - (int32_t)MU_CENTRES[i];
        if (g < gap) gap = g;
    }
    int32_t w = gap / 4;
    if (w < 8) w = 8;
    if (w > 45) w = 45;
    return w;
}

/* ---------- scanner (main loop, every ~10 ms) ---------- */
#define MU_EVQ 16u
static volatile uint8_t mu_evq_w, mu_evq_r;
static mu_ev_t mu_evq_buf[MU_EVQ];

static void mu_ev_push(uint8_t type, uint8_t idx, uint16_t val)
{
    uint8_t n = (uint8_t)((mu_evq_w + 1u) % MU_EVQ);
    if (n == mu_evq_r) return;      /* full: drop (control events repeat anyway) */
    mu_evq_buf[mu_evq_w].type = type;
    mu_evq_buf[mu_evq_w].idx = idx;
    mu_evq_buf[mu_evq_w].val = val;
    mu_evq_w = n;
}
static int mu_ctl_event(mu_ev_t *ev)
{
    if (mu_evq_r == mu_evq_w) return 0;
    *ev = mu_evq_buf[mu_evq_r];
    mu_evq_r = (uint8_t)((mu_evq_r + 1u) % MU_EVQ);
    return 1;
}

/* rotary stability: candidate must hold MU_ROT_SCANS consecutive rotary samples
 * spanning at least MU_ROT_MS milliseconds within the acceptance window */
#define MU_ROT_SCANS 5u
#define MU_ROT_MS 40u
/* pots: 16x IIR in the scan; reported when it moves >= 8 counts, forced 0/1023 at the ends */
#define MU_POT_DEADBAND 8
/* footswitch: level must hold 30 ms */
#define MU_FS_DEBOUNCE_MS 30u

static void mu_ctl_scan(uint32_t now_ms)
{
    /* --- rotary --- */
    {
        static uint8_t cand = 0xFFu, streak;
        static uint32_t t_cand;
        int32_t dist;
        int32_t raw = mu_ctl.raw[0];
        uint8_t dec = mu_rot_nearest(raw, &dist);
        if ((int32_t)dist <= mu_rot_window(dec)) {
            if (dec != cand) { cand = dec; streak = 1; t_cand = now_ms; }
            else if (streak < 250u) streak++;
        } else {
            cand = 0xFFu; streak = 0;   /* in a gap: no candidate */
        }
        if (cand != 0xFFu && cand != mu_ctl.rot_pos && streak >= MU_ROT_SCANS && now_ms - t_cand >= MU_ROT_MS) {
            mu_ctl.rot_pos = cand;
            mu_ev_push(MU_EV_ROTARY, 0, cand);
        }
    }
    /* --- pots --- */
    for (uint8_t i = 0; i < 5u; i++) {
        static int32_t acc[5] = { -1, -1, -1, -1, -1 };
        int32_t raw = mu_ctl.raw[1 + i];
        acc[i] = acc[i] < 0 ? raw * 16 : acc[i] + raw - acc[i] / 16;
        int32_t v = acc[i] / 16;
        if (v <= 12) v = 0;
        else if (v >= 1010) v = 1023;
        int32_t d = v - (int32_t)mu_ctl.pot[i];
        if (d < 0) d = -d;
        if (d >= MU_POT_DEADBAND || (v == 0 && mu_ctl.pot[i] != 0) || (v == 1023 && mu_ctl.pot[i] != 1023)) {
            if (v != (int32_t)mu_ctl.pot[i]) {
                mu_ctl.pot[i] = (uint16_t)v;
                mu_ev_push(MU_EV_POT, i, (uint16_t)v);
            }
        }
    }
    /* --- footswitch --- */
    {
        static uint8_t stable = 1, cand = 1;
        static uint32_t t_fs;
        uint8_t fs = (uint8_t)((MU_PC_IN >> MU_FS_PORTBIT) & 1u);
        if (fs != cand) { cand = fs; t_fs = now_ms; }
        else if (fs != stable && now_ms - t_fs >= MU_FS_DEBOUNCE_MS) {
            stable = fs;
            mu_ctl.fs = fs;
            mu_ev_push(fs ? MU_EV_FS_UP : MU_EV_FS_DOWN, 0, 0);
        }
    }
}

/* ---------- init ---------- */
static void mu_ctl_init(uint32_t adc_con)
{
    mu_ctl_pins();
    mu_led_init();
    mu_adc_con = adc_con;
    mu_ctl.rot_pos = 0xFFu;
    mu_ctl.fs = 1;
    mu_as.slot = 0; mu_as.phase = 0;
    mu_as.discard_left = mu_adc_discards;
    mu_as.keep_left = MU_ADC_KEEPS;
    mu_as.acc = 0;
}
