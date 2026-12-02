/* SPDX-License-Identifier: MIT */
#include "synth_bass.h"
#include <stdint.h>
#include <stdio.h>
#define CHECK(x) do { if (!(x)) { fprintf(stderr, "FAIL line %d: %s\n", __LINE__, #x); return 1; } } while (0)
int main(void)
{
    muni_bass_t v;
    int16_t b[256];
    uint32_t i, peak = 0, tail = 0;
    muni_bass_init(&v, 44100u);
    muni_bass_note_on(&v, 41203u);
    CHECK(v.phase_inc > 0u);
    CHECK(v.stage == 1u);
    for (i = 0; i < 44100u / 4u; i += 256u) {
        muni_bass_process(&v, b, 256u);
        for (uint32_t j = 0; j < 256u; ++j) {
            uint32_t a = b[j] < 0 ? (uint32_t)-(int32_t)b[j] : (uint32_t)b[j];
            if (a > peak) peak = a;
        }
    }
    CHECK(peak > 1000u);
    CHECK(v.envelope_q15 >= v.sustain_q15);
    muni_bass_note_off(&v);
    CHECK(v.stage == 4u);
    for (i = 0; i < 44100u / 4u; i += 256u) {
        muni_bass_process(&v, b, 256u);
        for (uint32_t j = 0; j < 256u; ++j) {
            uint32_t a = b[j] < 0 ? (uint32_t)-(int32_t)b[j] : (uint32_t)b[j];
            if (a > tail) tail = a;
        }
    }
    CHECK(v.stage == 0u);
    CHECK(v.envelope_q15 == 0u);
    CHECK(tail < peak);
    puts("synth_bass tests: PASS");
    return 0;
}
