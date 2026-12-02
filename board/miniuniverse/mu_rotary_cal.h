/* SPDX-License-Identifier: MIT
 * Rotary ladder centres, ADC counts per detent 1..9.
 * INITIAL ESTIMATES for PB1 with pulls off, inferred from the captured sweeps in
 * captures/. Positions 1,2,3,4,8,9 have strong plateaus; 5,6,7 are interpolations
 * still needing a clean hardware calibration. Regenerate with tools/rotary_cal.py
 * only after checking which pull configuration the capture used — enabling PB1's
 * pull-down changes the voltage scale and invalidates these numbers. */
#pragma once
#define MU_ROT_CENTRES { 8, 150, 270, 396, 515, 640, 760, 880, 1007 }
#define MU_ROT_CAL_GENERATED "initial-estimate-pulls-off-unverified-positions-5-7"
