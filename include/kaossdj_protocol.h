/*
 * KAOSS DJ MIDI protocol decoder. Header-only.
 * Feed bytes from any MIDI transport. Does not use ALSA or hardware.
 */

#ifndef KAOSSDJ_PROTOCOL_H
#define KAOSSDJ_PROTOCOL_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define KAOSSDJ_VENDOR_ID 0x0944
#define KAOSSDJ_PRODUCT_ID 0x0301

#define KAOSSDJ_MSG_MAX 128
#define KAOSS_MAX_EVENTS 32

/* Default channels: global 6, Deck A 7, Deck B 8. 5/6/7 is also detected. */
#define KAOSSDJ_GLOBAL_CHANNEL 6
#define KAOSSDJ_DECK_A_CHANNEL 7
#define KAOSSDJ_DECK_B_CHANNEL 8

/* Global CC numbers. */
#define KAOSSDJ_CC_TOUCHPAD_X 12
#define KAOSSDJ_CC_TOUCHPAD_Y 13
#define KAOSSDJ_CC_HEADPHONE 20
#define KAOSSDJ_CC_BALANCE 21
#define KAOSSDJ_CC_MASTER 22
#define KAOSSDJ_CC_CROSSFADER 23
#define KAOSSDJ_CC_BROWSE 30
#define KAOSSDJ_CC_PROGRAM 31

/* Deck CC numbers. */
#define KAOSSDJ_CC_PLATTER_SEARCH 14
#define KAOSSDJ_CC_PLATTER_PITCH 15
#define KAOSSDJ_CC_PLATTER_SCRATCH 16
#define KAOSSDJ_CC_DECK_LEVEL 24
#define KAOSSDJ_CC_DECK_PITCH 25
#define KAOSSDJ_CC_DECK_GAIN 26
#define KAOSSDJ_CC_DECK_EQ_HI 27
#define KAOSSDJ_CC_DECK_EQ_MID 28
#define KAOSSDJ_CC_DECK_EQ_LO 29

/* Button notes. */
#define KAOSSDJ_NOTE_TAP 11
#define KAOSSDJ_NOTE_LOOP_LEFT 0x0F
#define KAOSSDJ_NOTE_LOOP_CENTER 0x10
#define KAOSSDJ_NOTE_LOOP_RIGHT 0x11
#define KAOSSDJ_NOTE_LOAD 0x14
#define KAOSSDJ_NOTE_PFL 0x19
#define KAOSSDJ_NOTE_PLAY 0x1B
#define KAOSSDJ_NOTE_SYNC 0x1D
#define KAOSSDJ_NOTE_CUE 0x1E
#define KAOSSDJ_NOTE_TOUCHPAD 0x20
#define KAOSSDJ_NOTE_LOAD_LONG 0x23

typedef enum {
    KAOSS_EV_NONE = 0,
    KAOSS_EV_CROSSFADER,
    KAOSS_EV_MASTER,
    KAOSS_EV_BALANCE,
    KAOSS_EV_DECK_LEVEL,
    KAOSS_EV_DECK_GAIN,
    KAOSS_EV_DECK_EQ_HI,
    KAOSS_EV_DECK_EQ_MID,
    KAOSS_EV_DECK_EQ_LO,
    KAOSS_EV_DECK_SCRUB,       /* value = signed rows */
    KAOSS_EV_DECK_PLAY_TOGGLE,
    KAOSS_EV_DECK_CUE,
    KAOSS_EV_DECK_PFL,         /* headphone cue button (preview/PFL) */
    KAOSS_EV_DECK_SYNC,
    KAOSS_EV_DECK_LOOP_TOGGLE, /* pattern/song mode */
    KAOSS_EV_DECK_LOAD,
    KAOSS_EV_DECK_LOAD_LONG,
    KAOSS_EV_DECK_PITCH,
    KAOSS_EV_PFL_LEVEL,        /* headphone knob */
    KAOSS_EV_TOUCHPAD_TOUCH,
    KAOSS_EV_TOUCHPAD_X,
    KAOSS_EV_TOUCHPAD_Y,
    KAOSS_EV_TAP,
    KAOSS_EV_BROWSE,           /* value = +1 / -1 */
    KAOSS_EV_PROGRAM           /* value = +1 / -1 */
} KaossEventType;

typedef struct {
    KaossEventType type;
    int deck;      /* 0 = A, 1 = B, -1 = global/touchpad */
    int value;     /* 0..127, or signed delta/step for relative controls */
    int band;      /* 0 = hi, 1 = mid, 2 = lo for EQ */
} KaossEvent;

/* Optional trace hook for each channel message. */
typedef void (*KaossTraceFn)(void *user, uint8_t status, uint8_t d1,
                             uint8_t d2);

typedef struct {
    int global_ch;          /* MIDI status nibble 0..15 */
    int deck_ch[2];
    int platter_last[2];
    int platter_acc[2];
    uint8_t msg[KAOSSDJ_MSG_MAX];
    int msg_len;
    int msg_need;
    bool in_sysex;
    KaossTraceFn trace;
    void *trace_user;
} KaossDecoder;

static inline void kaossdj_decoder_init(KaossDecoder *d) {
    if (!d) return;
    d->global_ch = KAOSSDJ_GLOBAL_CHANNEL;
    d->deck_ch[0] = KAOSSDJ_DECK_A_CHANNEL;
    d->deck_ch[1] = KAOSSDJ_DECK_B_CHANNEL;
    d->platter_last[0] = -1;
    d->platter_last[1] = -1;
    d->platter_acc[0] = 0;
    d->platter_acc[1] = 0;
    d->msg_len = 0;
    d->msg_need = 0;
    d->in_sysex = false;
    d->trace = NULL;
    d->trace_user = NULL;
}

static inline void kaossdj_decoder_set_trace(KaossDecoder *d,
                                             KaossTraceFn trace, void *user) {
    if (!d) return;
    d->trace = trace;
    d->trace_user = user;
}

/* LED channel: deck 0 = A, 1 = B, other = global. */
static inline int kaossdj_decoder_channel(const KaossDecoder *d, int deck) {
    if (!d) return 0;
    if (deck < 0 || deck > 1) return d->global_ch;
    return d->deck_ch[deck];
}

static inline void kaossdj_push_event(KaossEvent *events, int *count, int max,
                                      KaossEventType type, int deck, int value,
                                      int band) {
    if (!events || !count || *count >= max) return;
    KaossEvent *e = &events[(*count)++];
    e->type = type;
    e->deck = deck;
    e->value = value;
    e->band = band;
}

static inline int kaossdj_relative_knob(uint8_t value) {
    if (value == 1) return 1;
    if (value == 0x7F) return -1;
    if (value < 64) return 1;
    if (value > 64) return -1;
    return 0;
}

static inline void kaossdj_decoder_handle_message(
    KaossDecoder *d, const uint8_t *msg, int len, KaossEvent *events,
    int *count, int max) {
    if (!d || !msg || len < 2) return;
    const uint8_t status = msg[0];
    const uint8_t kind = status & 0xF0;
    const int ch = status & 0x0F;
    const uint8_t d0 = msg[1];
    const uint8_t d1 = len >= 3 ? msg[2] : 0;

    if (d->trace) d->trace(d->trace_user, status, d0, d1);

    if (kind == 0xB0) {
        /* Detect 6/7/8 vs 5/6/7 from global and deck CCs. */
        const bool global_cc = (d0 == 12 || d0 == 13 || d0 == 20 ||
                                d0 == 21 || d0 == 22 || d0 == 23 ||
                                d0 == 30 || d0 == 31);
        const bool deck_cc = (d0 >= 14 && d0 <= 16) ||
                             (d0 >= 24 && d0 <= 29);
        if (global_cc && ch >= 4 && ch <= 9 && ch != d->global_ch) {
            d->global_ch = ch;
            d->deck_ch[0] = ch + 1;
            d->deck_ch[1] = ch + 2;
        } else if (deck_cc && ch == d->global_ch) {
            /* Deck CC on the assumed global channel: use 5/6/7. */
            d->global_ch = ch - 1;
            d->deck_ch[0] = ch;
            d->deck_ch[1] = ch + 1;
        }
        if (ch == d->global_ch) {
            switch (d0) {
            case KAOSSDJ_CC_CROSSFADER:
                kaossdj_push_event(events, count, max, KAOSS_EV_CROSSFADER, -1, d1, 0);
                break;
            case KAOSSDJ_CC_MASTER:
                kaossdj_push_event(events, count, max, KAOSS_EV_MASTER, -1, d1, 0);
                break;
            case KAOSSDJ_CC_BALANCE:
                kaossdj_push_event(events, count, max, KAOSS_EV_BALANCE, -1, d1, 0);
                break;
            case KAOSSDJ_CC_HEADPHONE:
                kaossdj_push_event(events, count, max, KAOSS_EV_PFL_LEVEL, -1, d1, 0);
                break;
            case KAOSSDJ_CC_TOUCHPAD_X:
                kaossdj_push_event(events, count, max, KAOSS_EV_TOUCHPAD_X, -1, d1, 0);
                break;
            case KAOSSDJ_CC_TOUCHPAD_Y:
                kaossdj_push_event(events, count, max, KAOSS_EV_TOUCHPAD_Y, -1, d1, 0);
                break;
            case KAOSSDJ_CC_BROWSE:
                kaossdj_push_event(events, count, max, KAOSS_EV_BROWSE, -1,
                                   kaossdj_relative_knob(d1), 0);
                break;
            case KAOSSDJ_CC_PROGRAM:
                kaossdj_push_event(events, count, max, KAOSS_EV_PROGRAM, -1,
                                   kaossdj_relative_knob(d1), 0);
                break;
            default:
                break;
            }
            return;
        }
        int deck = -1;
        if (ch == d->deck_ch[0]) deck = 0;
        else if (ch == d->deck_ch[1]) deck = 1;
        if (deck < 0) return;
        switch (d0) {
        case KAOSSDJ_CC_PLATTER_SEARCH:
        case KAOSSDJ_CC_PLATTER_PITCH:
        case KAOSSDJ_CC_PLATTER_SCRATCH: {
            /* Platter is absolute; emit relative scrub rows. */
            int v = d1;
            int prev = d->platter_last[deck];
            d->platter_last[deck] = v;
            if (prev < 0) return;
            int diff = v - prev;
            if (diff > 64) diff -= 128;
            if (diff < -64) diff += 128;
            d->platter_acc[deck] += diff;
            const int step = 4;
            int rows = 0;
            while (d->platter_acc[deck] >= step) {
                d->platter_acc[deck] -= step;
                rows++;
            }
            while (d->platter_acc[deck] <= -step) {
                d->platter_acc[deck] += step;
                rows--;
            }
            if (rows != 0)
                kaossdj_push_event(events, count, max, KAOSS_EV_DECK_SCRUB,
                                   deck, rows, 0);
            break;
        }
        case KAOSSDJ_CC_DECK_LEVEL:
            kaossdj_push_event(events, count, max, KAOSS_EV_DECK_LEVEL, deck, d1, 0);
            break;
        case KAOSSDJ_CC_DECK_PITCH:
            kaossdj_push_event(events, count, max, KAOSS_EV_DECK_PITCH, deck, d1, 0);
            break;
        case KAOSSDJ_CC_DECK_GAIN:
            kaossdj_push_event(events, count, max, KAOSS_EV_DECK_GAIN, deck, d1, 0);
            break;
        case KAOSSDJ_CC_DECK_EQ_HI:
            kaossdj_push_event(events, count, max, KAOSS_EV_DECK_EQ_HI, deck, d1, 0);
            break;
        case KAOSSDJ_CC_DECK_EQ_MID:
            kaossdj_push_event(events, count, max, KAOSS_EV_DECK_EQ_MID, deck, d1, 1);
            break;
        case KAOSSDJ_CC_DECK_EQ_LO:
            kaossdj_push_event(events, count, max, KAOSS_EV_DECK_EQ_LO, deck, d1, 2);
            break;
        default:
            break;
        }
        return;
    }

    if (kind != 0x90 && kind != 0x80) return;
    const bool on = kind == 0x90 && d1 > 0;
    if (!on) return;

    if (d0 == KAOSSDJ_NOTE_TAP) { /* Tap is global. */
        if (ch >= 4 && ch <= 8) {
            d->global_ch = ch;
            d->deck_ch[0] = ch + 1;
            d->deck_ch[1] = ch + 2;
        }
        if (ch == d->global_ch)
            kaossdj_push_event(events, count, max, KAOSS_EV_TAP, -1, 1, 0);
        return;
    }

    int deck = -1;
    if (ch == d->deck_ch[0]) deck = 0;
    else if (ch == d->deck_ch[1]) deck = 1;
    if (deck < 0) return;

    switch (d0) {
    case KAOSSDJ_NOTE_LOAD:
        kaossdj_push_event(events, count, max, KAOSS_EV_DECK_LOAD, deck, 1, 0);
        break;
    case KAOSSDJ_NOTE_LOAD_LONG:
        kaossdj_push_event(events, count, max, KAOSS_EV_DECK_LOAD_LONG, deck, 1, 0);
        break;
    case KAOSSDJ_NOTE_PLAY:
        kaossdj_push_event(events, count, max, KAOSS_EV_DECK_PLAY_TOGGLE, deck, 1, 0);
        break;
    case KAOSSDJ_NOTE_SYNC:
        kaossdj_push_event(events, count, max, KAOSS_EV_DECK_SYNC, deck, 1, 0);
        break;
    case KAOSSDJ_NOTE_CUE:
        kaossdj_push_event(events, count, max, KAOSS_EV_DECK_CUE, deck, 1, 0);
        break;
    case KAOSSDJ_NOTE_PFL:
        kaossdj_push_event(events, count, max, KAOSS_EV_DECK_PFL, deck, 1, 0);
        break;
    case KAOSSDJ_NOTE_LOOP_LEFT:
    case KAOSSDJ_NOTE_LOOP_CENTER:
    case KAOSSDJ_NOTE_LOOP_RIGHT:
        /* Loop touch buttons toggle pattern/song mode. */
        kaossdj_push_event(events, count, max, KAOSS_EV_DECK_LOOP_TOGGLE, deck, 1, 0);
        break;
    case KAOSSDJ_NOTE_TOUCHPAD:
        kaossdj_push_event(events, count, max, KAOSS_EV_TOUCHPAD_TOUCH, deck, 1, 0);
        break;
    default:
        break;
    }
}

static inline int kaossdj_midi_message_length(uint8_t status) {
    switch (status & 0xF0) {
    case 0x80: case 0x90: case 0xA0: case 0xB0: case 0xE0: return 3;
    case 0xC0: case 0xD0: return 2;
    default: break;
    }
    switch (status) {
    case 0xF1: case 0xF3: return 2;
    case 0xF2: return 3;
    default: return 1;
    }
}

/* Feed raw MIDI bytes. Returns the event count. Keeps partial state. */
static inline int kaossdj_decoder_feed(KaossDecoder *d, const uint8_t *buf,
                                       size_t len, KaossEvent *events,
                                       int max_events) {
    if (!d || !buf || !events || max_events <= 0) return 0;
    int count = 0;
    for (size_t i = 0; i < len; i++) {
        const uint8_t b = buf[i];
        if (b >= 0xF8) continue; /* real-time messages can appear anywhere */
        if (d->in_sysex) {
            if (b == 0xF7) {
                d->in_sysex = false;
                d->msg_len = 0;
                d->msg_need = 0;
            }
            continue;
        }
        if (b == 0xF0) {
            d->in_sysex = true;
            d->msg_len = 0;
            d->msg_need = 0;
            continue;
        }
        if (b & 0x80) {
            d->msg_len = 0;
            d->msg_need = kaossdj_midi_message_length(b);
            d->msg[d->msg_len++] = b;
            if (d->msg_need <= 1) {
                d->msg_len = 0;
                d->msg_need = 0;
            }
            continue;
        }
        if (d->msg_need == 0) continue;
        if (d->msg_len >= KAOSSDJ_MSG_MAX) {
            d->msg_len = 0;
            d->msg_need = 0;
            continue;
        }
        d->msg[d->msg_len++] = b;
        if (d->msg_len >= d->msg_need) {
            kaossdj_decoder_handle_message(d, d->msg, d->msg_len, events,
                                           &count, max_events);
            d->msg_len = 0;
            d->msg_need = 0;
        }
    }
    return count;
}

/* LED message builders. Return 3 and fill out. */
static inline int kaossdj_led_note_message(int channel, uint8_t note, bool on,
                                           uint8_t out[3]) {
    if (!out) return 0;
    out[0] = (uint8_t)(0x90 | (channel & 0x0F));
    out[1] = note;
    out[2] = (uint8_t)(on ? 0x7F : 0);
    return 3;
}

static inline int kaossdj_led_cc_message(int channel, uint8_t cc, bool on,
                                         uint8_t out[3]) {
    if (!out) return 0;
    out[0] = (uint8_t)(0xB0 | (channel & 0x0F));
    out[1] = cc;
    out[2] = (uint8_t)(on ? 0x7F : 0);
    return 3;
}

#ifdef __cplusplus
}
#endif

#endif /* KAOSSDJ_PROTOCOL_H */
