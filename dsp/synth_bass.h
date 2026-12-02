/* SPDX-License-Identifier: MIT
 * Small fixed-point monophonic bass voice for the Mini Universe.
 * PolyBLEP saw oscillator -> one-pole low-pass -> ADSR-like envelope.
 * No allocation, floating point, tables or MCU-specific dependencies.
 */
#ifndef MUNI_SYNTH_BASS_H
#define MUNI_SYNTH_BASS_H
#include <stdint.h>

typedef struct {
    uint32_t phase;
    uint32_t phase_inc;
    uint32_t sample_rate;
    int32_t filter_q15;
    uint32_t envelope_q15;
    uint32_t sustain_q15;
    uint32_t attack_step;
    uint32_t decay_step;
    uint32_t release_step;
    uint16_t cutoff_alpha_q15;
    uint8_t stage;
} muni_bass_t;

void muni_bass_init(muni_bass_t *voice, uint32_t sample_rate);
void muni_bass_set_frequency_millihz(muni_bass_t *voice, uint32_t frequency_millihz);
void muni_bass_note_on(muni_bass_t *voice, uint32_t frequency_millihz);
void muni_bass_note_off(muni_bass_t *voice);
void muni_bass_set_cutoff(muni_bass_t *voice, uint16_t cutoff_alpha_q15);
void muni_bass_process(muni_bass_t *voice, int16_t *out, uint32_t frames);
#endif
