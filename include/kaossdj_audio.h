/*
 * KAOSS DJ USB audio channel layout. Header-only.
 * Master = channels 1-2, headphone/cue = channels 3-4.
 */

#ifndef KAOSSDJ_AUDIO_H
#define KAOSSDJ_AUDIO_H

#include <stdbool.h>
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

#define KAOSSDJ_AUDIO_CHANNELS 4
#define KAOSSDJ_AUDIO_MASTER_CHANNELS 2
#define KAOSSDJ_AUDIO_CUE_CHANNELS 2

#define KAOSSDJ_AUDIO_MASTER_LEFT 0
#define KAOSSDJ_AUDIO_MASTER_RIGHT 1
#define KAOSSDJ_AUDIO_CUE_LEFT 2
#define KAOSSDJ_AUDIO_CUE_RIGHT 3

/* Interleave master and cue into KAOSS DJ 4-channel output. */
static inline void kaossdj_audio_interleave_split(
    float *out,
    const float *master_left, const float *master_right,
    const float *cue_left, const float *cue_right,
    size_t frames) {
    if (!out) return;
    for (size_t i = 0; i < frames; i++) {
        out[i * KAOSSDJ_AUDIO_CHANNELS + KAOSSDJ_AUDIO_MASTER_LEFT] =
            master_left ? master_left[i] : 0.0f;
        out[i * KAOSSDJ_AUDIO_CHANNELS + KAOSSDJ_AUDIO_MASTER_RIGHT] =
            master_right ? master_right[i] : 0.0f;
        out[i * KAOSSDJ_AUDIO_CHANNELS + KAOSSDJ_AUDIO_CUE_LEFT] =
            cue_left ? cue_left[i] : 0.0f;
        out[i * KAOSSDJ_AUDIO_CHANNELS + KAOSSDJ_AUDIO_CUE_RIGHT] =
            cue_right ? cue_right[i] : 0.0f;
    }
}

#if defined(__linux__)
typedef struct KaossAudio KaossAudio;

/* Direct Linux ALSA playback. node is "C3D0" / "midiC3D0" / "hw:3,0".
 * channels 4 uses master 1-2 and cue 3-4. rate must be 44100 or 48000. */
bool kaossdj_audio_open(const char *node, int rate, int channels,
                        KaossAudio **out);
void kaossdj_audio_close(KaossAudio *audio);
/* Write interleaved float frames (same channel count as opened). */
bool kaossdj_audio_write_f32(KaossAudio *audio, const float *interleaved,
                             size_t frames);
#endif

#ifdef __cplusplus
}
#endif

#endif /* KAOSSDJ_AUDIO_H */
