/* SPDX-License-Identifier: MIT
 * Fixed-point, band-limited monophonic synth bass voice.
 */
#include "synth_bass.h"
#include <stddef.h>

enum { ENV_OFF = 0, ENV_ATTACK, ENV_DECAY, ENV_SUSTAIN, ENV_RELEASE };
#define Q15_ONE 32767u

static int32_t poly_blep_q15(uint32_t phase_q16, uint32_t dt_q16)
{
    int32_t x;
    if (dt_q16 < 1u) dt_q16 = 1u;
    if (phase_q16 < dt_q16) {
        x = (int32_t)(((uint64_t)phase_q16 << 15) / dt_q16);
        return 2 * x - (int32_t)(((int64_t)x * x) >> 15) - 32768;
    }
    if (phase_q16 > 65536u - dt_q16) {
        x = (int32_t)(((int64_t)((int32_t)phase_q16 - 65536) * 32768) /
                      (int32_t)dt_q16);
        return (int32_t)(((int64_t)x * x) >> 15) + 2 * x + 32768;
    }
    return 0;
}

static int16_t clamp16(int32_t x)
{
    if (x > 32767) x = 32767;
    if (x < -32768) x = -32768;
    return (int16_t)x;
}

void muni_bass_init(muni_bass_t *v, uint32_t sample_rate)
{
    if (!v) return;
    v->phase = 0;
    v->phase_inc = 0;
    v->sample_rate = sample_rate ? sample_rate : 44100u;
    v->filter_q15 = 0;
    v->envelope_q15 = 0;
    v->sustain_q15 = 19660u; /* 60% */
    v->attack_step = Q15_ONE / (v->sample_rate / 125u + 1u); /* ~8 ms */
    v->decay_step = (Q15_ONE - v->sustain_q15) /
                    (v->sample_rate / 14u + 1u); /* ~70 ms */
    v->release_step = Q15_ONE / (v->sample_rate / 10u + 1u); /* ~100 ms */
    v->cutoff_alpha_q15 = 1050u; /* one-pole ~230 Hz at 44.1 kHz */
    v->stage = ENV_OFF;
}

void muni_bass_set_frequency_millihz(muni_bass_t *v, uint32_t hz_milli)
{
    uint64_t denominator;
    if (!v || !v->sample_rate) return;
    if (hz_milli < 25000u) hz_milli = 25000u;
    if (hz_milli > 500000u) hz_milli = 500000u;
    denominator = (uint64_t)v->sample_rate * 1000u;
    v->phase_inc = (uint32_t)(((uint64_t)hz_milli << 32) / denominator);
}

void muni_bass_note_on(muni_bass_t *v, uint32_t hz_milli)
{
    if (!v) return;
    muni_bass_set_frequency_millihz(v, hz_milli);
    if (v->stage == ENV_OFF || v->stage == ENV_RELEASE)
        v->stage = ENV_ATTACK;
}

void muni_bass_note_off(muni_bass_t *v)
{
    if (v && v->stage != ENV_OFF)
        v->stage = ENV_RELEASE;
}

void muni_bass_set_cutoff(muni_bass_t *v, uint16_t alpha)
{
    if (!v) return;
    if (alpha < 80u) alpha = 80u;
    if (alpha > 12000u) alpha = 12000u;
    v->cutoff_alpha_q15 = alpha;
}

static int16_t bass_next(muni_bass_t *v)
{
    uint32_t t = v->phase >> 16;
    uint32_t dt = v->phase_inc >> 16;
    int32_t saw, blep, filtered;
    uint32_t env = v->envelope_q15;

    if (dt < 1u) dt = 1u;
    if (dt > 32768u) dt = 32768u;
    blep = poly_blep_q15(t, dt);
    saw = (int32_t)t - 32768 - blep;
    v->filter_q15 += (int32_t)(((int64_t)(saw - v->filter_q15) *
                                v->cutoff_alpha_q15) >> 15);
    filtered = v->filter_q15;

    switch (v->stage) {
    case ENV_ATTACK:
        if (env + v->attack_step >= Q15_ONE) {
            env = Q15_ONE;
            v->stage = ENV_DECAY;
        } else env += v->attack_step;
        break;
    case ENV_DECAY:
        if (env <= v->sustain_q15 + v->decay_step) {
            env = v->sustain_q15;
            v->stage = ENV_SUSTAIN;
        } else env -= v->decay_step;
        break;
    case ENV_SUSTAIN:
        env = v->sustain_q15;
        break;
    case ENV_RELEASE:
        if (env <= v->release_step) {
            env = 0;
            v->stage = ENV_OFF;
        } else env -= v->release_step;
        break;
    default:
        env = 0;
        v->stage = ENV_OFF;
        break;
    }
    v->envelope_q15 = env;
    v->phase += v->phase_inc;
    return clamp16((int32_t)(((int64_t)filtered * env) >> 15));
}

void muni_bass_process(muni_bass_t *v, int16_t *out, uint32_t frames)
{
    uint32_t i;
    if (!v || !out) return;
    for (i = 0; i < frames; ++i)
        out[i] = bass_next(v);
}
