/* SPDX-License-Identifier: MIT */
#include "pitch_yin.h"
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#define PI 3.14159265358979323846
#define CHECK(x) do { if (!(x)) { fprintf(stderr, "FAIL line %d: %s\n", __LINE__, #x); return 1; } } while (0)

static void make_sine(int16_t *out, double hz, double second_harmonic)
{
    uint32_t i;
    for (i = 0; i < MUNI_PITCH_WINDOW; ++i) {
        double t = (double)i / (double)MUNI_PITCH_RATE;
        double v = sin(2.0 * PI * hz * t) + second_harmonic * sin(4.0 * PI * hz * t);
        long q = (long)(v * 11000.0);
        if (q > 32767) q = 32767;
        if (q < -32768) q = -32768;
        out[i] = (int16_t)q;
    }
}
static int check_frequency(double expected_hz, double harmonic)
{
    int16_t window[MUNI_PITCH_WINDOW];
    uint32_t got;
    uint16_t confidence;
    double actual;
    make_sine(window, expected_hz, harmonic);
    CHECK(muni_pitch_yin_detect(window, &got, &confidence));
    actual = (double)got / 1000.0;
    CHECK(fabs(actual - expected_hz) / expected_hz < 0.015);
    CHECK(confidence > 700u);
    return 0;
}
int main(void)
{
    muni_pitch_yin_t tracker;
    int16_t window[MUNI_PITCH_WINDOW];
    uint32_t hz, i;
    uint16_t confidence;
    CHECK(check_frequency(30.868, 0.0) == 0); /* low B0 */\n    CHECK(check_frequency(41.203, 0.0) == 0);
    CHECK(check_frequency(55.0, 0.0) == 0);
    CHECK(check_frequency(82.407, 0.0) == 0);
    CHECK(check_frequency(110.0, 0.0) == 0);
    CHECK(check_frequency(220.0, 0.0) == 0);
    CHECK(check_frequency(329.628, 0.0) == 0);
    CHECK(check_frequency(392.0, 0.0) == 0);
    CHECK(check_frequency(41.203, 0.8) == 0);
    for (i = 0; i < MUNI_PITCH_WINDOW; ++i) window[i] = 0;
    CHECK(!muni_pitch_yin_detect(window, &hz, &confidence));
    muni_pitch_yin_init(&tracker);
    for (i = 0; i < MUNI_PITCH_WINDOW; ++i) muni_pitch_yin_push(&tracker, (int16_t)i);
    CHECK(muni_pitch_yin_snapshot(&tracker, window));
    for (i = 0; i < MUNI_PITCH_WINDOW; ++i) CHECK(window[i] == (int16_t)i);
    muni_pitch_yin_push(&tracker, 1234);
    CHECK(muni_pitch_yin_snapshot(&tracker, window));
    CHECK(window[MUNI_PITCH_WINDOW - 1u] == 1234);
    puts("pitch_yin tests: PASS");
    return 0;
}
