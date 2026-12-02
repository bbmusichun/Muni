# Mini Universe hardware map

Target: **M-VAVE Mini Universe / DIG-REVERB**, MCU **JieLi AC7911B8**
(`C152583-11B8`), QFN-48, 1 MiB in-package flash, dual-core pi32v2, AC791N/WL82
family. This file is the current hardware summary; measurement evidence and
open questions are in `docs/CONTROL-EVIDENCE.md`.

Evidence labels matter:

- **hardware-proven** means observed on the pedal;
- **vendor-source** means read from JieLi's public SDK/schematic/datasheet;
- **unverified** means plausible but not yet proven.

## Power and boot facts

- The pedal has no battery. It boots from USB-C power, or from the 9 V adapter
  **with the input jack inserted** (the jack is the power switch). Hardware-proven.
- Rotary position 1 holds PB1 near ground. PB1 held low for about 8 s is the
  chip's configured long-press reset. Firmware must write P33 `PINR_CON = 0`
  at the start of `fm1_cstart` before scanning controls. Hardware/vendor-source.
- The mask-ROM USB boot mode enumerates as USB `4c4a:8057`, usually named
  `WL80UBOOT1.00` or `WL82 UBOOT1.00`. Hardware-proven.
- Do not read MMIO `0x11900` in a UBOOT session; doing so killed the session in
  testing. Hardware-proven negative result.

## Proven pedal controls and audio pins

| pin | function | evidence |
| --- | --- | --- |
| PA4 | I2S MCLK to external codec | hardware-proven through the BlackBox/OpenPocket audio transplant |
| PA5 | I2S SCLK | hardware-proven |
| PA6 | I2S LRCK | hardware-proven |
| PA7 | I2S data out to codec; also ADC ch0 — never scan as a control | hardware-proven |
| PA8 | I2S data in from codec; also ADC ch1 — never scan as a control | hardware-proven |
| PA9 | amplifier enable, high = on | hardware-proven |
| PA10 | pot1, ADC ch2, front-panel top-left, PCB RW6 | hardware-proven |
| PC9 | pot2, ADC ch8, front-panel top-right, PCB RW3 | hardware-proven |
| PC10 | pot3, ADC ch9, front-panel bottom-left, PCB RW5 | hardware-proven |
| PC1 | pot4, ADC ch7, front-panel bottom-middle, PCB RW1 | hardware-proven |
| PC0 | pot5, ADC ch6, front-panel bottom-right, PCB RW4 | hardware-proven |
| PB1 | 9-position rotary RW2 wiper, ADC ch3 | hardware-proven electrically; calibration still incomplete |
| PC7 | footswitch, active low, use input pull-up; never drive it as an output | hardware-proven |
| PC2 + PC5 | LED, low = on; treat as a pair and never drive one high while the other is low | hardware-proven |
| FUSBDP/FUSBDM | normal USB device port | hardware-proven |

The conceptual front-panel pot numbering used by the SDK is:

```text
       [p1/RW6]     [p2/RW3]
  [p3/RW5]   [p4/RW1]   [p5/RW4]
```

## Rotary selector: what is and is not settled

RW2 is a three-legged, detented, pot-like rotary part. The wiper reaches PB1 /
ADC ch3. Outer legs were measured as the 3.3 V rail and ground. Do not short
the outer legs: shorting the stiff 3.3 V leg resets the board.

The useful capture-derived plateaus with PB1 pulls off are approximately:

| detent | ADC centre |
| --- | ---: |
| 1 | 8 |
| 2 | 150 |
| 3 | 270 |
| 4 | 396 |
| 5 | 515* |
| 6 | 640* |
| 7 | 760* |
| 8 | 880 |
| 9 | 1007 |

`*` positions 5–7 are interpolations/weak evidence, not clean long plateaus in
the saved captures. The table in `board/miniuniverse/mu_rotary_cal.h` is
therefore deliberately labelled an initial estimate.

Important unresolved measurement issue: enabling PB1's internal pull-down
compresses the ladder into much lower ADC counts and invalidates the table.
Some later experiments assumed the pull-down was part of the stock design, but
that was never proven. Treat the correct pull configuration as an open hardware
question. Capture evidence is in `captures/`; `docs/CONTROL-EVIDENCE.md`
explains how to read it.

## ADC channel map (JieLi AC79 io_table)

```text
ch0=PA7   ch1=PA8   ch2=PA10  ch3=PB1
ch4=PB6   ch5=PB7   ch6=PC0   ch7=PC1
ch8=PC9   ch9=PC10  ch10=PH0  ch11=PH3
ch12+ are internal sources, not external GPIO
```

PA7/PA8 are audio data pins on this pedal even though they are ADC-capable.
PH0/PH3 do not exist on the AC7911B8 package (see below), so ch10/ch11 are not
usable expansion inputs here.

## AC7911B8 bonding and pins that exist

The B8 variant is not the generic AC7911B pin bonding. JieLi's B8 reference
schematic says that, because flash is inside the B8 package, pad positions used
for external flash on B0 are rebonded on B8. Vendor-source plus physical
inspection:

- pins 37/38/39 are **PB7/PB6/PB5**, free GPIO;
- pins 40/41 are **HUSBDM/HUSBDP**, the unused USB-host port;
- the internal flash does not use external pads on this variant.

Do not configure Port D assuming those signals are externally available.
Earlier research notes sometimes described them as “internal flash — never
touch”; that was a safe but inaccurate intermediate model.

GPIOs present according to the B8 documentation: PA0–PA10; PB1, PB5, PB6, PB7,
PB8; PC0, PC1, PC2, PC5–PC10; PH4, PH6–PH9. PA11–15, PB0, PB2–4, PC3, PC4,
PC11–15 and PH0–3 are not bonded out on this variant. The generic-B datasheet
omits PB5/6/7 and is the wrong document for this chip.

## Physical expansion anchors

Visual inspection of the pedal PCB found these unconnected or usefully exposed
pins:

| pin # | pin | use |
| ---: | --- | --- |
| 41/40 | HUSBDP/HUSBDM | free USB-host port |
| 39 | PB5 | free GPIO, CAP0 timer capture, SPI1_DI(A) |
| 38 | PB6 | **free ADC ch4**, UART2_TXC, UART1_CTS, SPI1_CLKA |
| 37 | PB7 | **free ADC ch5**, UART2_RXC, UART1_RTS, SPI1_DOA |
| 24 | WFRF | radio antenna, unconnected |
| 20 | PH6/PH4 | free GPIO; PH6 has UART1_TXA and PWM2, PH4 has AMUX3 |
| 19 | PH8/PH7 | free GPIO/mic pins; PH7 has UART1_RXA and AMUX1 |
| 18 | PH9 | free MIC1P |
| 13 | DACL | internal DAC left output, unused |
| 12 | PA0 | free GPIO, AMUX0 analog input |
| 11 | PA1 | free GPIO, MIC0N |
| 10 | PA2 | free GPIO, MIC0P, SPI2_DI(C) |
| 9 | PA3 | **TP1**, the only test pad found; muxes UART0_TXC, SPI2_CLKC, MIC2P |

Most valuable expansion facts:

- **PB6/PB7 are the only free general-purpose ADC channels** (ch4/ch5).
- **PH6/PH7 are the only completely free UART pair** (UART1 TX/RX), suitable for
  hardware MIDI.
- **PA3/TP1 is the best factory/debug probe point**.
- HUSBDP/HUSBDM expose the chip's second USB port for USB-host experiments.
- DACL is spare audio-output capacity.

## Radio

The chip contains BT 5.0 BR/EDR/BLE and WiFi 802.11b/g/n radios. WFRF (pin 24)
is unconnected on the pedal. JieLi's B8 WiFi-speaker reference RF network is
minimal: WFRF through a pi-network footprint with only a small series inductor
populated, optional low-capacitance ESD diode, then antenna. This is
vendor-source information, not yet pedal-tested. Radio firmware is outside this
minimal SDK; see the references in `docs/REFERENCES.md`.

## Datasheet facts worth keeping close

- GPIO drive strength is selectable per pin: 24/16/8/2.4 mA.
- GPIOs have individual pull-up/down, Schmitt inputs, and wake/interrupt support.
- VBAT maximum is 5.5 V; GPIO logic is in the 3.3 V domain.
- The chip has 3 UARTs, 3 SPIs, 1 IIC, SPDIF RX and SD host controllers, muxed
  as described in JieLi's datasheet.

JieLi documentation is not copied into this repository. Use the official
fw-AC79_AIoT_SDK documentation/source linked from `docs/REFERENCES.md`.
