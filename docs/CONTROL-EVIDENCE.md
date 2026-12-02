# Control-measurement evidence

The CSV files in `captures/` are evidence, not clean reference data. Several
capture generations contradict one another because the rotary pull configuration
and ADC timing were still being discovered. Another likely factor is mechanical:
many noisy/ghosting captures were made while the board was outside its metal
casing; after reassembly in the casing, the rotary readings became reliable.
Treat that as a strong user observation, not a controlled isolation test. Do not
fit code to the noisy captures blindly.

## Stream format

Most sweep files use this column order:

```text
ms,rot_raw,p1r,p2r,p3r,p4r,p5r,rot_pos,p1,p2,p3,p4,p5,fs
```

Event lines, when present, use:

```text
ev,ms,code,value
```

Rotary events are `101..109` for positions 1..9, pot events are `41..45`, and
footswitch down/up are `20`/`21`.

## What the important files show

| file | interpretation |
| --- | --- |
| `rotary_sweep_usb_20261125-134528.csv` | Early 100 Hz rotary sweep. Strong plateaus near raw 7, 150, 268, 395, 884 and 1005; middle positions are short/ghosted. This is the origin of the initial centre table. |
| `rotary_pulloff_sweep.csv` | Explicit pull-off sweep. Stable dwells near 150, 269, 386, 877 and 979. Strong evidence that the initial centre scale belongs to PB1 with pulls off. |
| `rotary_cal_usb_*.csv` | Automated interactive calibration attempts. Ranges overlap heavily and are not valid calibrations; keep them as negative evidence. |
| `rotary_transient*.csv` | Later transient/pull-configuration experiments. They show low-count compressed states and long periods where the decoder collapses to position 1. They are why the pull-down theory must not be presented as settled fact. |
| `rotary_sweep_live.csv`, `rotary_sweep_part2.csv` | Long exploratory captures. Useful for seeing ghosting, gaps and failure modes; not a clean detent-by-detent calibration. |
| `rotary_sweep_usbpower*.csv` | USB-power comparison captures. `rotary_sweep_usbpower_main.csv` is malformed/truncated and should not be used numerically. |
| `wobble_test.csv` | Mechanical/noise wobble evidence. Treat as exploratory. |
| `control-demo-first-boot-20261126.csv` | First public-SDK control_demo boot baseline. Position 1 raw 23 was stable for 5 s; status showed no crash/guard failure. |
| `control-demo-renamed-boot-20261126.csv` | Renamed-USB control_demo baseline. Position 5 raw 512 was stable for about 4 s, close to the initial centre 515; useful support, not a full calibration. |
| user observation, 2026-11-26 | The user rotated through the full range and observed the serial console tracking all positions 1–9 correctly. No raw CSV was saved, so this is qualitative hardware evidence for decoder operation, not numeric calibration data. |

## Conclusions supported by the data

1. The five pots and footswitch are solidly mapped and useful.
2. PB1 is definitely the rotary wiper channel.
3. The rotary is a high-source-impedance input; discard at least one
   conversion after channel selection and average several. Much of the extreme
   noise/ghosting in older captures may have resulted from running the board
   outside its metal casing rather than being inherent behavior.
4. The shipped centres are only initial estimates for the pulls-off scale.
5. Rotary decoding is user-observed working across positions 1–9. Position 5
   also has one stable captured raw observation close to the estimated centre.
   A careful manually paced raw 1–9 capture is still needed before treating the
   numeric centre table as calibrated.
6. The internal pull-down changes the scale. Any future calibration file must
   state the pull configuration, ADC clocking, discard count and power source.

## Hardware gate

`tools/ctl_gate.py` implements the acceptance checks used in this project:
idle stability, rotary crank order/endpoints, pot endpoints and footswitch
press counting. A passing host test does not prove hardware behavior; capture
real data and run the gate before trusting a change.
