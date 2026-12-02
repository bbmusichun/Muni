# Muni — Mini Universe firmware
.PHONY: toolchain vendor control_demo audio_test test dsp-test pitch-test clean

toolchain:
	sh scripts/install_toolchain.sh

vendor:
	python3 scripts/fetch_vendor.py

control_demo: toolchain vendor
	sh scripts/build_app.sh apps/control_demo control_demo

audio_test: toolchain vendor
	sh scripts/build_audio_test.sh

dsp-test:
	mkdir -p build
	cc -std=c99 -O2 -Wall -Wextra -Werror -Idsp -o build/test_oscillator tests/test_oscillator.c dsp/oscillator.c
	./build/test_oscillator
	cc -std=c99 -O2 -Wall -Wextra -Werror -Idsp -o build/test_synth_bass tests/test_synth_bass.c dsp/synth_bass.c
	./build/test_synth_bass

pitch-test:
	mkdir -p build
	cc -std=c99 -O2 -Wall -Wextra -Werror -Idsp -o build/test_pitch_yin tests/test_pitch_yin.c dsp/pitch_yin.c -lm
	./build/test_pitch_yin

test: vendor dsp-test pitch-test
	mkdir -p build
	cc -O1 -Wall -Wextra -Wno-unused-function -o build/test_controls tests/test_controls.c
	./build/test_controls
	python3 tests/test_mkapparea.py

clean:
	rm -rf build vendor/*.bin
