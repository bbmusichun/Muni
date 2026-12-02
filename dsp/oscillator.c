/* SPDX-License-Identifier: MIT
 * 256-point signed Q15 sine table with linear interpolation.
 * Phase is unsigned Q0.32; frequency is specified in millihertz.
 */
#include "oscillator.h"
#include <stddef.h>

static const int16_t sine_q15[256] = {
    0, 804, 1608, 2410, 3212, 4011, 4808, 5602, 6393, 7179, 7962, 8739, 9512, 10278, 11039, 11793,
    12539, 13279, 14010, 14732, 15446, 16151, 16846, 17530, 18204, 18868, 19519, 20159, 20787, 21403, 22005, 22594,
    23170, 23731, 24279, 24811, 25329, 25832, 26319, 26790, 27245, 27683, 28105, 28510, 28898, 29268, 29621, 29956,
    30273, 30571, 30852, 31113, 31356, 31580, 31785, 31971, 32137, 32285, 32412, 32521, 32609, 32678, 32728, 32757,
    32767, 32757, 32728, 32678, 32609, 32521, 32412, 32285, 32137, 31971, 31785, 31580, 31356, 31113, 30852, 30571,
    30273, 29956, 29621, 29268, 28898, 28510, 28105, 27683, 27245, 26790, 26319, 25832, 25329, 24811, 24279, 23731,
    23170, 22594, 22005, 21403, 20787, 20159, 19519, 18868, 18204, 17530, 16846, 16151, 15446, 14732, 14010, 13279,
    12539, 11793, 11039, 10278, 9512, 8739, 7962, 7179, 6393, 5602, 4808, 4011, 3212, 2410, 1608, 804,
    0, -804, -1608, -2410, -3212, -4011, -4808, -5602, -6393, -7179, -7962, -8739, -9512, -10278, -11039, -11793,
    -12539, -13279, -14010, -14732, -15446, -16151, -16846, -17530, -18204, -18868, -19519, -20159, -20787, -21403, -22005, -22594,
    -23170, -23731, -24279, -24811, -25329, -25832, -26319, -26790, -27245, -27683, -28105, -28510, -28898, -29268, -29621, -29956,
    -30273, -30571, -30852, -31113, -31356, -31580, -31785, -31971, -32137, -32285, -32412, -32521, -32609, -32678, -32728, -32757,
    -32767, -32757, -32728, -32678, -32609, -32521, -32412, -32285, -32137, -31971, -31785, -31580, -31356, -31113, -30852, -30571,
    -30273, -29956, -29621, -29268, -28898, -28510, -28105, -27683, -27245, -26790, -26319, -25832, -25329, -24811, -24279, -23731,
    -23170, -22594, -22005, -21403, -20787, -20159, -19519, -18868, -18204, -17530, -16846, -16151, -15446, -14732, -14010, -13279,
    -12539, -11793, -11039, -10278, -9512, -8739, -7962, -7179, -6393, -5602, -4808, -4011, -3212, -2410, -1608, -804
};

static int16_t sat16(int32_t x)
{
    if (x > 32767) return 32767;
    if (x < -32768) return -32768;
    return (int16_t)x;
}

void muni_osc_init(muni_osc_t *osc, uint32_t sample_rate)
{
    if (!osc) return;
    osc->phase = 0;
    osc->phase_inc = 0;
    osc->sample_rate = sample_rate;
    osc->gain_q15 = 0;
    osc->target_gain_q15 = 0;
    osc->ramp_left = 0;
}

void muni_osc_set_frequency_millihz(muni_osc_t *osc, uint32_t frequency_millihz)
{
    uint64_t denominator;
    if (!osc || !osc->sample_rate) return;
    denominator = (uint64_t)osc->sample_rate * 1000u;
    osc->phase_inc = (uint32_t)(((uint64_t)frequency_millihz << 32) / denominator);
}

void muni_osc_set_gain(muni_osc_t *osc, uint16_t gain_q15, uint32_t ramp_frames)
{
    if (!osc) return;
    if (gain_q15 > 32767u) gain_q15 = 32767u;
    osc->target_gain_q15 = (int32_t)gain_q15;
    osc->ramp_left = ramp_frames;
    if (!ramp_frames) osc->gain_q15 = osc->target_gain_q15;
}

static int16_t next_sample(muni_osc_t *osc)
{
    uint32_t index = osc->phase >> 24;
    uint32_t frac = (osc->phase >> 8) & 0xFFFFu;
    int32_t a = sine_q15[index];
    int32_t b = sine_q15[(index + 1u) & 255u];
    int32_t wave = a + (int32_t)(((int64_t)(b - a) * frac) >> 16);
    int32_t gain = osc->gain_q15;

    if (osc->ramp_left) {
        osc->gain_q15 += (osc->target_gain_q15 - osc->gain_q15) /
                         (int32_t)osc->ramp_left;
        if (--osc->ramp_left == 0u)
            osc->gain_q15 = osc->target_gain_q15;
        gain = osc->gain_q15;
    }

    osc->phase += osc->phase_inc;
    return sat16((int32_t)(((int64_t)wave * gain) >> 15));
}

void muni_osc_process_mono(muni_osc_t *osc, int16_t *out, uint32_t frames)
{
    uint32_t i;
    if (!osc || !out) return;
    for (i = 0; i < frames; ++i)
        out[i] = next_sample(osc);
}

void muni_osc_process_stereo(muni_osc_t *osc, int16_t *out_lr, uint32_t frames)
{
    uint32_t i;
    if (!osc || !out_lr) return;
    for (i = 0; i < frames; ++i) {
        int16_t s = next_sample(osc);
        out_lr[2u * i] = s;
        out_lr[2u * i + 1u] = s;
    }
}
