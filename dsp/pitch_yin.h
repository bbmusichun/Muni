/* SPDX-License-Identifier: MIT
 * Fixed-point YIN pitch estimator for monophonic bass signals.
 * Input window: 512 decimated samples at 11,025 Hz.
 */
#ifndef MUNI_PITCH_YIN_H
#define MUNI_PITCH_YIN_H
#include <stdint.h>
#define MUNI_PITCH_WINDOW 512u
#define MUNI_PITCH_RATE 11025u
typedef struct {
    int16_t samples[MUNI_PITCH_WINDOW];
    uint16_t write_index;
    uint16_t filled;
} muni_pitch_yin_t;
void muni_pitch_yin_init(muni_pitch_yin_t *tracker);
void muni_pitch_yin_push(muni_pitch_yin_t *tracker, int16_t sample);
int muni_pitch_yin_snapshot(const muni_pitch_yin_t *tracker, int16_t window[MUNI_PITCH_WINDOW]);
int muni_pitch_yin_detect(const int16_t window[MUNI_PITCH_WINDOW], uint32_t *frequency_millihz, uint16_t *confidence_permille);
#endif
