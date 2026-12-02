/* SPDX-License-Identifier: MIT
 * Portable fixed-point wavetable oscillator for Muni.
 * No MCU registers, SDK headers, heap allocation or floating-point math.
 */
#ifndef MUNI_OSCILLATOR_H
#define MUNI_OSCILLATOR_H
#include <stdint.h>

typedef struct {
    uint32_t phase;
    uint32_t phase_inc;
    uint32_t sample_rate;
    int32_t gain_q15;
    int32_t target_gain_q15;
    uint32_t ramp_left;
} muni_osc_t;

void muni_osc_init(muni_osc_t *osc, uint32_t sample_rate);
void muni_osc_set_frequency_millihz(muni_osc_t *osc, uint32_t frequency_millihz);
void muni_osc_set_gain(muni_osc_t *osc, uint16_t gain_q15, uint32_t ramp_frames);
void muni_osc_process_mono(muni_osc_t *osc, int16_t *out, uint32_t frames);
void muni_osc_process_stereo(muni_osc_t *osc, int16_t *out_lr, uint32_t frames);

#endif
