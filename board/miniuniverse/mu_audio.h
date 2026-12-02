/* SPDX-License-Identifier: MIT */
#ifndef MUNI_MU_AUDIO_H
#define MUNI_MU_AUDIO_H
#include <stdint.h>
int mu_audio_init(void);
void mu_audio_poll(uint32_t now_ms);
void mu_audio_irq(void);
void mu_audio_set_frequency(uint32_t hz);
void mu_audio_set_track_mode(int track);
void mu_audio_set_gain_percent(uint32_t percent);
void mu_audio_set_mute(int mute);
uint32_t mu_audio_output_blocks(void);
uint32_t mu_audio_input_blocks(void);
uint32_t mu_audio_input_peak(void);
int mu_audio_ready(void);
int mu_audio_amp_enabled(void);
int mu_audio_track_mode(void);
int mu_audio_pitch_valid(void);
uint32_t mu_audio_pitch_millihz(void);
uint32_t mu_audio_pitch_confidence(void);
#endif
