/* SPDX-License-Identifier: MIT
 * Mini Universe (M-VAVE DIG-REVERB) pin map — the single source of truth.
 * Hardware-proven on the pedal; evidence is summarized in docs/HARDWARE.md and
 * docs/CONTROL-EVIDENCE.md. JieLi AC7911B8 (AC791N/WL82 family). */
#pragma once
#include <stdint.h>

/* ADC channels (JL io_table: ch0=PA7 ch1=PA8 ch2=PA10 ch3=PB1 ch4=PB6 ch5=PB7
 * ch6=PC0 ch7=PC1 ch8=PC9 ch9=PC10 ch10=PH0 ch11=PH3; ch12+ internal) */
enum {
    MU_CH_ROTARY = 3,   /* PB1: 9-detent rotary RW2, resistor ladder. pos1 ~ 0 V.
                           CAUTION: PB1 held low 8 s is isd_config's reset — PINR_CON
                           must be 0 (all apps here do it in fm1_cstart). */
    MU_CH_POT1   = 2,   /* PA10 - top-left knob,     PCB RW6 */
    MU_CH_POT2   = 8,   /* PC9  - top-right knob,    PCB RW3 */
    MU_CH_POT3   = 9,   /* PC10 - bottom-left knob,  PCB RW5 */
    MU_CH_POT4   = 7,   /* PC1  - bottom-middle,     PCB RW1 */
    MU_CH_POT5   = 6,   /* PC0  - bottom-right knob, PCB RW4 */
};
/* physical layout (user-stated 2026-11-25; PCB order on the board is weird,
 * this is the conceptual front-panel layout):
 *        [p1/RW6]     [p2/RW3]
 *   [p3/RW5]   [p4/RW1]   [p5/RW4]                                        */

/* footswitch: PC7, active low, input with pull-up. Never drive it: on the
 * BlackBox/Pocket X PC7 is the button-lights enable output — on this pedal it
 * is the switch. */
#define MU_FS_PORTBIT 7u    /* port C bit 7 */

/* LED: lights with PC2 or PC5 driven low — hardware-proven 2026-11-25 by a
 * pin-at-a-time probe: the PC2 and PC5 steps lit it; PB7/PC4 provably did NOT.
 * Either a shared net or two paths — driving both low is correct either way;
 * never drive one high while the other is low.
 * HISTORY: earlier docs said PB7/PC4 — a mis-decode of the original press
 * count (press N advances TO step N+1, so "lit on press 13/16" meant steps
 * 14/17 = PC2/PC5). The hardware was never broken; the pins were misread. */
#define MU_LED_A_BIT 2u   /* both LED pins are on port C */
#define MU_LED_B_BIT 5u

/* audio (phase 2+): ALNK0 I2S port A — MCLK PA4 SCLK PA5 LRCK PA6 out PA7 in PA8,
 * amp enable PA9 high. NOTE PA7/PA8 are ADC ch0/ch1: never scan them as controls. */
