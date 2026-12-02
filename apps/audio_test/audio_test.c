/* SPDX-License-Identifier: MIT
 * Standalone audio test build: reuses the known-good control/USB/boot harness. */
#define MU_AUDIO_TEST 1
#include "../../board/miniuniverse/mu_audio.h"
#include "../control_demo/control_demo.c"
#include "../../board/miniuniverse/mu_audio.c"
