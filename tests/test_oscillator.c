/* SPDX-License-Identifier: MIT
 * Host tests for the portable oscillator. */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include "oscillator.h"

#define CHECK(x) do { if (!(x)) { fprintf(stderr,"FAIL line %d: %s\n",__LINE__,#x); return 1; } } while (0)

int main(void)
{
    muni_osc_t o;
    int16_t samples[44100];
    uint32_t i, crossings = 0;
    int16_t prev;
    int32_t peak = 0;

    muni_osc_init(&o, 44100u);
    muni_osc_set_frequency_millihz(&o, 440000u);
    muni_osc_set_gain(&o, 16384u, 0u); /* -6 dB */
    muni_osc_process_mono(&o, samples, 44100u);

    prev = samples[0];
    for (i = 0; i < 44100u; ++i) {
        int32_t v = samples[i];
        if (v > peak) peak = v;
        if (v < 0) v = -v;
        if (samples[i] >= 0 && prev < 0) crossings++;
        prev = samples[i];
    }
    CHECK(crossings >= 439u && crossings <= 441u);
    CHECK(peak >= 16000 && peak <= 16500);

    muni_osc_init(&o, 44100u);
    muni_osc_set_frequency_millihz(&o, 110000u);
    muni_osc_set_gain(&o, 12000u, 100u);
    muni_osc_process_mono(&o, samples, 100u);
    CHECK(o.ramp_left == 0u);
    CHECK(o.gain_q15 == 12000);
    CHECK(samples[0] == 0);

    {
        int16_t stereo[128];
        muni_osc_init(&o, 48000u);
        muni_osc_set_frequency_millihz(&o, 1000000u);
        muni_osc_set_gain(&o, 32767u, 0u);
        muni_osc_process_stereo(&o, stereo, 64u);
        for (i = 0; i < 64u; ++i) CHECK(stereo[2u*i] == stereo[2u*i+1u]);
    }

    puts("oscillator tests: PASS");
    return 0;
}
