/* KAOSS DJ audio channel map tests. */

#include "kaossdj_audio.h"

#include <stdio.h>

static int failures = 0;

#define CHECK(cond, what)                                              \
    do {                                                               \
        if (cond) {                                                    \
            printf("  ok   %s\n", what);                               \
        } else {                                                       \
            printf("  FAIL %s (line %d)\n", what, __LINE__);           \
            failures++;                                                \
        }                                                              \
    } while (0)

int main(void) {
    printf("==========================================================\n");
    printf("  KAOSS DJ Audio Tests\n");
    printf("==========================================================\n\n");

    const float ml[2] = {0.1f, 0.2f};
    const float mr[2] = {0.3f, 0.4f};
    const float cl[2] = {0.5f, 0.6f};
    const float cr[2] = {0.7f, 0.8f};
    float out[2 * KAOSSDJ_AUDIO_CHANNELS];

    kaossdj_audio_interleave_split(out, ml, mr, cl, cr, 2);
    CHECK(KAOSSDJ_AUDIO_CHANNELS == 4, "device has 4 output channels");
    CHECK(out[0] == 0.1f && out[1] == 0.3f && out[2] == 0.5f && out[3] == 0.7f,
          "frame 0 is master L/R then cue L/R");
    CHECK(out[4] == 0.2f && out[5] == 0.4f && out[6] == 0.6f && out[7] == 0.8f,
          "frame 1 is master L/R then cue L/R");

    kaossdj_audio_interleave_split(out, ml, mr, NULL, NULL, 1);
    CHECK(out[0] == 0.1f && out[1] == 0.3f && out[2] == 0.0f && out[3] == 0.0f,
          "missing cue bus is silent on channels 3-4");

    printf("\n%d failure(s)\n", failures);
    return failures ? 1 : 0;
}
