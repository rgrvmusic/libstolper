/* kaossdj_audio.c -- direct KAOSS DJ ALSA playback. */
#include "kaossdj_audio.h"

#include <alsa/asoundlib.h>
#include <stdio.h>
#include <stdlib.h>

struct KaossAudio {
    snd_pcm_t *pcm;
    int channels;
};

bool kaossdj_audio_open(const char *node, int rate, int channels,
                        KaossAudio **out) {
    if (out) *out = NULL;
    if (!out || !node || !*node) return false;
    if (channels < 1 || channels > KAOSSDJ_AUDIO_CHANNELS) return false;
    if (rate <= 0) return false;

    char pcm_name[32];
    if (strncmp(node, "hw:", 3) == 0) {
        snprintf(pcm_name, sizeof pcm_name, "%s", node);
    } else {
        int card = -1, dev = 0;
        const char *p = node;
        if (strncmp(p, "midi", 4) == 0) p += 4;
        if (sscanf(p, "C%dD%d", &card, &dev) != 2 || card < 0) return false;
        snprintf(pcm_name, sizeof pcm_name, "hw:%d,%d", card, dev);
    }

    snd_pcm_t *pcm = NULL;
    if (snd_pcm_open(&pcm, pcm_name, SND_PCM_STREAM_PLAYBACK, 0) < 0)
        return false;
    int rc = snd_pcm_set_params(pcm, SND_PCM_FORMAT_S24_3LE,
                                SND_PCM_ACCESS_RW_INTERLEAVED,
                                (unsigned)channels, (unsigned)rate, 0, 50000);
    if (rc < 0) {
        snd_pcm_close(pcm);
        return false;
    }
    KaossAudio *a = (KaossAudio *)calloc(1, sizeof(*a));
    if (!a) {
        snd_pcm_close(pcm);
        return false;
    }
    a->pcm = pcm;
    a->channels = channels;
    *out = a;
    return true;
}

void kaossdj_audio_close(KaossAudio *audio) {
    if (!audio) return;
    if (audio->pcm) {
        snd_pcm_drain(audio->pcm);
        snd_pcm_close(audio->pcm);
    }
    free(audio);
}

bool kaossdj_audio_write_f32(KaossAudio *audio, const float *interleaved,
                             size_t frames) {
    if (!audio || !audio->pcm || !interleaved || frames == 0) return false;
    const size_t max_frames = 256;
    uint8_t bytes[max_frames * KAOSSDJ_AUDIO_CHANNELS * 3];
    size_t done = 0;
    while (done < frames) {
        size_t n = frames - done;
        if (n > max_frames) n = max_frames;
        const size_t ch = (size_t)audio->channels;
        for (size_t i = 0; i < n; i++) {
            for (size_t c = 0; c < ch; c++) {
                float v = interleaved[(done + i) * ch + c];
                if (v > 1.0f) v = 1.0f;
                if (v < -1.0f) v = -1.0f;
                int32_t s = (int32_t)(v * 8388607.0f);
                uint32_t u = (uint32_t)s;
                uint8_t *b = &bytes[(i * ch + c) * 3];
                b[0] = (uint8_t)(u & 0xff);
                b[1] = (uint8_t)((u >> 8) & 0xff);
                b[2] = (uint8_t)((u >> 16) & 0xff);
            }
        }
        size_t off = 0;
        while (off < n) {
            snd_pcm_sframes_t w = snd_pcm_writei(
                audio->pcm, bytes + off * ch * 3, (snd_pcm_uframes_t)(n - off));
            if (w < 0) {
                w = snd_pcm_recover(audio->pcm, (int)w, 1);
                if (w < 0) return false;
                continue;
            }
            if (w == 0) continue;
            off += (size_t)w;
        }
        done += n;
    }
    return true;
}
