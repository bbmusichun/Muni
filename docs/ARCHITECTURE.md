# Firmware architecture and implementation gates

## Current baseline

Muni imports the control/USB-CDC diagnostic application and hardware control
layer from miniuniverse-open. The original source reports that the controls,
boot, CDC identity and live control streaming were tested on the reference
Mini Universe. The import itself has not yet been rebuilt or flashed from Muni.

## DSP core

dsp/ is portable C and has no target-specific register access. The first
component is a Q15 sine wavetable oscillator with Q0.32 phase, millihertz
frequency input, linear table interpolation and a bounded gain ramp. It is
host-tested. It is not yet connected to the pedal audio DMA.

## Audio hardware gate

Before audio integration:
1. Read the exact external codec part marking and obtain its datasheet.
2. Confirm Mini Universe codec power/reset/enable and PA9 amplifier gating.
3. Confirm the I2S slot, word width, alignment, polarity and sample rate.
4. Confirm the DMA buffer layout, half-buffer ownership and IRQ timing.
5. Start with muted zero buffers, then low-level sine, then ADC input capture.
6. Measure output and input with external equipment and save raw evidence.

The known pin map is PA4 MCLK, PA5 SCLK, PA6 LRCK, PA7 data out, PA8 data in,
PA9 amplifier enable. This does not settle the codec's serial format.

## Bass-to-synth gate

Pitch tracking is not enabled until the input path is measured. A tracker must
be evaluated on recorded bass DI samples, especially low E1 (41.20 Hz), with
latency, octave errors, note-on/off and slide response measured. Only then
should it drive the oscillator.
