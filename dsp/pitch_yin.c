/* SPDX-License-Identifier: MIT
 * Fixed-point YIN difference / cumulative-mean-normalized-difference estimator.
 */
#include "pitch_yin.h"
#include <stddef.h>
#define MIN_LAG 24u
#define MAX_LAG 367u
#define CMND_THRESHOLD 150u
#define CMND_MAX 1000000u

void muni_pitch_yin_init(muni_pitch_yin_t *tracker)
{
    if (!tracker) return;
    tracker->write_index = 0;
    tracker->filled = 0;
}
void muni_pitch_yin_push(muni_pitch_yin_t *tracker, int16_t sample)
{
    if (!tracker) return;
    tracker->samples[tracker->write_index] = sample;
    tracker->write_index++;
    if (tracker->write_index == MUNI_PITCH_WINDOW) tracker->write_index = 0;
    if (tracker->filled < MUNI_PITCH_WINDOW) tracker->filled++;
}
int muni_pitch_yin_snapshot(const muni_pitch_yin_t *tracker, int16_t window[MUNI_PITCH_WINDOW])
{
    uint32_t i, at;
    if (!tracker || !window || tracker->filled < MUNI_PITCH_WINDOW) return 0;
    at = tracker->write_index;
    for (i = 0; i < MUNI_PITCH_WINDOW; ++i) {
        window[i] = tracker->samples[at];
        if (++at == MUNI_PITCH_WINDOW) at = 0;
    }
    return 1;
}
int muni_pitch_yin_detect(const int16_t window[MUNI_PITCH_WINDOW],
                          uint32_t *frequency_millihz, uint16_t *confidence_permille)
{
    uint32_t cmnd[MAX_LAG + 2u];
    uint64_t cumulative = 0;
    uint32_t tau, i, picked = 0, y0, y1, y2, lag_q8;
    int32_t denominator, delta_q8;
    uint64_t numerator;
    if (!window || !frequency_millihz || !confidence_permille) return 0;
    *frequency_millihz = 0;
    *confidence_permille = 0;

    for (tau = 1u; tau <= MAX_LAG + 1u; ++tau) {
        uint64_t sum = 0;
        uint32_t limit = MUNI_PITCH_WINDOW - tau;
        for (i = 0; i < limit; ++i) {
            int32_t a = (int32_t)window[i] >> 4;
            int32_t b = (int32_t)window[i + tau] >> 4;
            int32_t d = a - b;
            sum += (uint64_t)(d * d);
        }
        cumulative += sum;
        if (tau <= MAX_LAG) {
            cmnd[tau] = cumulative ? (uint32_t)((sum * (uint64_t)tau * 1000u) / cumulative) : CMND_MAX;
            if (cmnd[tau] > CMND_MAX) cmnd[tau] = CMND_MAX;
        }
    }

    for (tau = MIN_LAG + 1u; tau < MAX_LAG; ++tau) {
        if (cmnd[tau] < CMND_THRESHOLD &&
            cmnd[tau] <= cmnd[tau - 1u] &&
            cmnd[tau] <= cmnd[tau + 1u]) {
            picked = tau;
            break;
        }
    }
    if (!picked) return 0;

    y0 = cmnd[picked - 1u]; y1 = cmnd[picked]; y2 = cmnd[picked + 1u];
    denominator = (int32_t)y0 - 2 * (int32_t)y1 + (int32_t)y2;
    delta_q8 = 0;
    if (denominator > 0) {
        delta_q8 = ((int32_t)y0 - (int32_t)y2) * 128 / denominator;
        if (delta_q8 < -128) delta_q8 = -128;
        if (delta_q8 > 128) delta_q8 = 128;
    }
    lag_q8 = picked * 256u;
    if (delta_q8 < 0) lag_q8 -= (uint32_t)(-delta_q8);
    else lag_q8 += (uint32_t)delta_q8;
    if (!lag_q8) return 0;

    numerator = (uint64_t)MUNI_PITCH_RATE * 1000u * 256u;
    *frequency_millihz = (uint32_t)(numerator / lag_q8);
    *confidence_permille = (uint16_t)(y1 >= 1000u ? 0u : 1000u - y1);
    return 1;
}
