/* kaossdj.c -- KAOSS DJ Linux ALSA rawmidi backend. */
#include "kaossdj.h"

#include <alsa/asoundlib.h>
#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

struct KaossLink {
    int fd;
    char node[32];
    KaossDecoder dec;
    bool gone;
};

static bool read_small(const char *path, char *buf, size_t n) {
    const int fd = open(path, O_RDONLY | O_CLOEXEC);
    if (fd < 0) return false;
    const ssize_t got = read(fd, buf, n - 1);
    close(fd);
    if (got <= 0) return false;
    buf[got] = '\0';
    for (ssize_t i = 0; i < got; i++) {
        if (buf[i] == '\n' || buf[i] == '\r') {
            buf[i] = '\0';
            break;
        }
    }
    return true;
}

static bool contains_ci(const char *hay, const char *needle) {
    if (!hay || !needle) return false;
    const size_t nl = strlen(needle);
    if (nl == 0) return false;
    for (const char *p = hay; *p; p++) {
        size_t i = 0;
        while (i < nl && p[i]) {
            char a = p[i], b = needle[i];
            if (a >= 'A' && a <= 'Z') a = (char)(a - 'A' + 'a');
            if (b >= 'A' && b <= 'Z') b = (char)(b - 'A' + 'a');
            if (a != b) break;
            i++;
        }
        if (i == nl) return true;
    }
    return false;
}

static bool card_is_kaoss(int card) {
    char path[128];
    char id[128] = "";
    char product[128] = "";
    char vid[32] = "";

    snprintf(path, sizeof(path), "/sys/class/sound/card%d/id", card);
    const bool have_id = read_small(path, id, sizeof(id));
    snprintf(path, sizeof(path), "/sys/class/sound/card%d/device/../product",
             card);
    const bool have_product = read_small(path, product, sizeof(product));
    snprintf(path, sizeof(path), "/sys/class/sound/card%d/device/../idVendor",
             card);
    const bool have_vid = read_small(path, vid, sizeof(vid));

    if (have_id && contains_ci(id, "kaoss")) return true;
    if (have_product && contains_ci(product, "kaoss")) return true;
    if (have_id && have_vid && strcmp(vid, "0944") == 0 &&
        (contains_ci(id, "dj") || contains_ci(product, "dj")))
        return true;
    return false;
}

static void trace_message(void *user, uint8_t status, uint8_t d1, uint8_t d2) {
    (void)user;
    fprintf(stderr, "kaoss: status=%02X d1=%u d2=%u\n",
            (unsigned)status, (unsigned)d1, (unsigned)d2);
}

static bool open_named(const char *name, KaossLink **out) {
    char ent[64];
    if (strncmp(name, "midi", 4) == 0)
        snprintf(ent, sizeof(ent), "%s", name);
    else
        snprintf(ent, sizeof(ent), "midi%s", name);
    char path[64];
    snprintf(path, sizeof(path), "/dev/snd/%s", ent);
    const int fd = open(path, O_RDWR | O_NONBLOCK | O_CLOEXEC);
    if (fd < 0) return false;
    KaossLink *k = (KaossLink *)calloc(1, sizeof(*k));
    if (!k) {
        close(fd);
        return false;
    }
    k->fd = fd;
    const char *node = ent;
    if (strncmp(node, "midi", 4) == 0) node += 4;
    snprintf(k->node, sizeof(k->node), "%s", node);
    kaossdj_decoder_init(&k->dec);
    if (getenv("FIRETRACKER_KAOSS_LOG") != NULL)
        kaossdj_decoder_set_trace(&k->dec, trace_message, NULL);
    *out = k;
    return true;
}

bool kaossdj_open(const char *want, KaossLink **out) {
    if (out) *out = NULL;
    if (!out) return false;
    if (want && *want) return open_named(want, out);

    DIR *dir = opendir("/dev/snd");
    if (!dir) return false;
    struct dirent *ent;
    bool opened = false;
    while (!opened && (ent = readdir(dir)) != NULL) {
        int card = -1, dev = -1;
        if (sscanf(ent->d_name, "midiC%dD%d", &card, &dev) != 2) continue;
        if (dev != 0) continue;
        if (!card_is_kaoss(card)) continue;
        opened = open_named(ent->d_name, out);
    }
    closedir(dir);
    return opened;
}

void kaossdj_close(KaossLink *link) {
    if (!link) return;
    if (link->fd >= 0) close(link->fd);
    free(link);
}

const char *kaossdj_node(const KaossLink *link) {
    return link ? link->node : "";
}

KaossDecoder *kaossdj_decoder(KaossLink *link) {
    return link ? &link->dec : NULL;
}

bool kaossdj_wake_audio(KaossLink *link) {
    if (!link || !link->node[0]) return false;
    int card = -1, dev = 0;
    if (sscanf(link->node, "C%dD%d", &card, &dev) != 2 || card < 0)
        return false;
    char pcm_name[32];
    snprintf(pcm_name, sizeof pcm_name, "hw:%d,%d", card, dev);
    snd_pcm_t *pcm = NULL;
    if (snd_pcm_open(&pcm, pcm_name, SND_PCM_STREAM_PLAYBACK, 0) < 0)
        return false;
    int rc = snd_pcm_set_params(pcm, SND_PCM_FORMAT_S24_3LE,
                                SND_PCM_ACCESS_RW_INTERLEAVED, 4, 48000, 1,
                                100000);
    if (rc < 0) {
        snd_pcm_close(pcm);
        return false;
    }
    /* 100 ms silence wakes the unit. */
    static uint8_t silence[256 * 4 * 3];
    int frames_left = 4800;
    bool ok = true;
    while (frames_left > 0) {
        const int n = frames_left > 256 ? 256 : frames_left;
        snd_pcm_sframes_t w = snd_pcm_writei(pcm, silence, (snd_pcm_uframes_t)n);
        if (w < 0) {
            w = snd_pcm_recover(pcm, (int)w, 1);
            if (w < 0) {
                ok = false;
                break;
            }
            continue;
        }
        if (w == 0) break;
        frames_left -= (int)w;
    }
    snd_pcm_drain(pcm);
    snd_pcm_close(pcm);
    return ok;
}

bool kaossdj_take_gone(KaossLink *link) {
    if (!link) return false;
    const bool gone = link->gone;
    link->gone = false;
    return gone;
}

int kaossdj_poll(KaossLink *link, KaossEvent *events, int max_events) {
    if (!link || !events || max_events <= 0) return 0;
    int count = 0;
    uint8_t buf[256];
    for (;;) {
        const ssize_t got = read(link->fd, buf, sizeof(buf));
        if (got == 0) {
            link->gone = true;
            break;
        }
        if (got < 0) {
            if (errno != EAGAIN && errno != EWOULDBLOCK && errno != EINTR)
                link->gone = true;
            break;
        }
        count += kaossdj_decoder_feed(&link->dec, buf, (size_t)got,
                                      events + count, max_events - count);
        if (count >= max_events) break;
    }
    return count;
}

static void send_msg(KaossLink *link, const uint8_t *msg, int len) {
    if (!link || link->fd < 0 || len <= 0) return;
    (void)write(link->fd, msg, (size_t)len);
}

void kaossdj_led_note(KaossLink *link, int deck, uint8_t note, bool on) {
    if (!link) return;
    const int ch = kaossdj_decoder_channel(&link->dec, deck);
    uint8_t msg[3];
    const int len = kaossdj_led_note_message(ch, note, on, msg);
    send_msg(link, msg, len);
}

void kaossdj_led_cc(KaossLink *link, int deck, uint8_t cc, bool on) {
    if (!link) return;
    const int ch = kaossdj_decoder_channel(&link->dec, deck);
    uint8_t msg[3];
    const int len = kaossdj_led_cc_message(ch, cc, on, msg);
    send_msg(link, msg, len);
}

void kaossdj_clear_leds(KaossLink *link) {
    if (!link || link->fd < 0) return;
    for (int deck = -1; deck <= 1; deck++) {
        const int ch = kaossdj_decoder_channel(&link->dec, deck);
        for (int note = 0x0B; note <= 0x43; note++) {
            uint8_t msg[3];
            kaossdj_led_note_message(ch, (uint8_t)note, false, msg);
            send_msg(link, msg, 3);
        }
        for (int cc = 20; cc <= 29; cc++) {
            uint8_t msg[3];
            kaossdj_led_cc_message(ch, (uint8_t)cc, false, msg);
            send_msg(link, msg, 3);
        }
    }
}
