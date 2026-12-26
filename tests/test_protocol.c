/* KAOSS DJ decoder tests. */

#include "kaossdj_protocol.h"

#include <stdio.h>
#include <string.h>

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

static int feed_count(KaossDecoder *d, const uint8_t *msg, int len,
                      KaossEvent *events, int max) {
    return kaossdj_decoder_feed(d, msg, (size_t)len, events, max);
}

static void test_global_ccs(void) {
    printf("Global controls:\n");
    KaossDecoder d;
    kaossdj_decoder_init(&d);
    KaossEvent ev[KAOSS_MAX_EVENTS];
    int n;

    const uint8_t cross[3] = {0xB6, KAOSSDJ_CC_CROSSFADER, 64};
    n = feed_count(&d, cross, 3, ev, KAOSS_MAX_EVENTS);
    CHECK(n == 1 && ev[0].type == KAOSS_EV_CROSSFADER &&
              ev[0].deck == -1 && ev[0].value == 64,
          "crossfader CC 23 on global channel 6");

    const uint8_t master[3] = {0xB6, KAOSSDJ_CC_MASTER, 127};
    n = feed_count(&d, master, 3, ev, KAOSS_MAX_EVENTS);
    CHECK(n == 1 && ev[0].type == KAOSS_EV_MASTER && ev[0].value == 127,
          "master CC 22 decodes");

    const uint8_t balance[3] = {0xB6, KAOSSDJ_CC_BALANCE, 32};
    n = feed_count(&d, balance, 3, ev, KAOSS_MAX_EVENTS);
    CHECK(n == 1 && ev[0].type == KAOSS_EV_BALANCE && ev[0].value == 32,
          "balance CC 21 decodes");

    const uint8_t phone[3] = {0xB6, KAOSSDJ_CC_HEADPHONE, 90};
    n = feed_count(&d, phone, 3, ev, KAOSS_MAX_EVENTS);
    CHECK(n == 1 && ev[0].type == KAOSS_EV_PFL_LEVEL && ev[0].value == 90,
          "headphone knob CC 20 is PFL level");

    const uint8_t tx[3] = {0xB6, KAOSSDJ_CC_TOUCHPAD_X, 10};
    const uint8_t ty[3] = {0xB6, KAOSSDJ_CC_TOUCHPAD_Y, 20};
    n = feed_count(&d, tx, 3, ev, KAOSS_MAX_EVENTS);
    CHECK(n == 1 && ev[0].type == KAOSS_EV_TOUCHPAD_X && ev[0].value == 10,
          "touchpad X CC 12 decodes");
    n = feed_count(&d, ty, 3, ev, KAOSS_MAX_EVENTS);
    CHECK(n == 1 && ev[0].type == KAOSS_EV_TOUCHPAD_Y && ev[0].value == 20,
          "touchpad Y CC 13 decodes");

    const uint8_t browse_up[3] = {0xB6, KAOSSDJ_CC_BROWSE, 1};
    const uint8_t browse_dn[3] = {0xB6, KAOSSDJ_CC_BROWSE, 0x7F};
    n = feed_count(&d, browse_up, 3, ev, KAOSS_MAX_EVENTS);
    CHECK(n == 1 && ev[0].type == KAOSS_EV_BROWSE && ev[0].value == 1,
          "browse knob value 1 is +1");
    n = feed_count(&d, browse_dn, 3, ev, KAOSS_MAX_EVENTS);
    CHECK(n == 1 && ev[0].type == KAOSS_EV_BROWSE && ev[0].value == -1,
          "browse knob 0x7F is -1");

    const uint8_t program[3] = {0xB6, KAOSSDJ_CC_PROGRAM, 0x7F};
    n = feed_count(&d, program, 3, ev, KAOSS_MAX_EVENTS);
    CHECK(n == 1 && ev[0].type == KAOSS_EV_PROGRAM && ev[0].value == -1,
          "program knob 0x7F is -1");
}

static void test_deck_ccs(void) {
    printf("Deck controls:\n");
    KaossDecoder d;
    kaossdj_decoder_init(&d);
    KaossEvent ev[KAOSS_MAX_EVENTS];
    int n;

    const uint8_t level_a[3] = {0xB7, KAOSSDJ_CC_DECK_LEVEL, 99};
    n = feed_count(&d, level_a, 3, ev, KAOSS_MAX_EVENTS);
    CHECK(n == 1 && ev[0].type == KAOSS_EV_DECK_LEVEL &&
              ev[0].deck == 0 && ev[0].value == 99,
          "Deck A level CC 24 decodes");

    const uint8_t pitch_a[3] = {0xB7, KAOSSDJ_CC_DECK_PITCH, 70};
    n = feed_count(&d, pitch_a, 3, ev, KAOSS_MAX_EVENTS);
    CHECK(n == 1 && ev[0].type == KAOSS_EV_DECK_PITCH &&
              ev[0].deck == 0 && ev[0].value == 70,
          "Deck A pitch/tempo CC 25 decodes");

    const uint8_t gain_a[3] = {0xB7, KAOSSDJ_CC_DECK_GAIN, 80};
    n = feed_count(&d, gain_a, 3, ev, KAOSS_MAX_EVENTS);
    CHECK(n == 1 && ev[0].type == KAOSS_EV_DECK_GAIN &&
              ev[0].deck == 0 && ev[0].value == 80,
          "Deck A gain CC 26 decodes");

    const uint8_t eq_hi[3] = {0xB7, KAOSSDJ_CC_DECK_EQ_HI, 10};
    const uint8_t eq_mid[3] = {0xB7, KAOSSDJ_CC_DECK_EQ_MID, 64};
    const uint8_t eq_lo[3] = {0xB7, KAOSSDJ_CC_DECK_EQ_LO, 120};
    n = feed_count(&d, eq_hi, 3, ev, KAOSS_MAX_EVENTS);
    CHECK(n == 1 && ev[0].type == KAOSS_EV_DECK_EQ_HI && ev[0].band == 0,
          "Deck A EQ hi CC 27 decodes");
    n = feed_count(&d, eq_mid, 3, ev, KAOSS_MAX_EVENTS);
    CHECK(n == 1 && ev[0].type == KAOSS_EV_DECK_EQ_MID && ev[0].band == 1,
          "Deck A EQ mid CC 28 decodes with band 1");
    n = feed_count(&d, eq_lo, 3, ev, KAOSS_MAX_EVENTS);
    CHECK(n == 1 && ev[0].type == KAOSS_EV_DECK_EQ_LO && ev[0].band == 2,
          "Deck A EQ lo CC 29 decodes with band 2");

    const uint8_t level_b[3] = {0xB8, KAOSSDJ_CC_DECK_LEVEL, 55};
    const uint8_t pitch_b[3] = {0xB8, KAOSSDJ_CC_DECK_PITCH, 64};
    n = feed_count(&d, level_b, 3, ev, KAOSS_MAX_EVENTS);
    CHECK(n == 1 && ev[0].type == KAOSS_EV_DECK_LEVEL &&
              ev[0].deck == 1 && ev[0].value == 55,
          "Deck B level CC 24 decodes");
    n = feed_count(&d, pitch_b, 3, ev, KAOSS_MAX_EVENTS);
    CHECK(n == 1 && ev[0].type == KAOSS_EV_DECK_PITCH &&
              ev[0].deck == 1 && ev[0].value == 64,
          "Deck B pitch CC 25 decodes");
}

static void test_platter(void) {
    printf("Touch platter:\n");
    KaossDecoder d;
    kaossdj_decoder_init(&d);
    KaossEvent ev[KAOSS_MAX_EVENTS];
    int n;

    const uint8_t ref[3] = {0xB7, KAOSSDJ_CC_PLATTER_PITCH, 50};
    n = feed_count(&d, ref, 3, ev, KAOSS_MAX_EVENTS);
    CHECK(n == 0, "first platter report sets reference without jump");

    const uint8_t down[3] = {0xB7, KAOSSDJ_CC_PLATTER_PITCH, 46};
    n = feed_count(&d, down, 3, ev, KAOSS_MAX_EVENTS);
    CHECK(n == 1 && ev[0].type == KAOSS_EV_DECK_SCRUB &&
              ev[0].deck == 0 && ev[0].value == -1,
          "platter movement -4 is one row back");

    const uint8_t up[3] = {0xB7, KAOSSDJ_CC_PLATTER_PITCH, 58};
    n = feed_count(&d, up, 3, ev, KAOSS_MAX_EVENTS);
    CHECK(n == 1 && ev[0].type == KAOSS_EV_DECK_SCRUB &&
              ev[0].deck == 0 && ev[0].value == 3,
          "platter movement +12 is three rows forward");

    /* Wrap around 0..127 is treated as a short signed movement. */
    KaossDecoder d2;
    kaossdj_decoder_init(&d2);
    const uint8_t near_zero[3] = {0xB8, KAOSSDJ_CC_PLATTER_SCRATCH, 2};
    const uint8_t wrap[3] = {0xB8, KAOSSDJ_CC_PLATTER_SCRATCH, 126};
    feed_count(&d2, near_zero, 3, ev, KAOSS_MAX_EVENTS);
    n = feed_count(&d2, wrap, 3, ev, KAOSS_MAX_EVENTS);
    CHECK(n == 1 && ev[0].type == KAOSS_EV_DECK_SCRUB &&
              ev[0].deck == 1 && ev[0].value == -1,
          "platter wrap 2 -> 126 is one row back on Deck B");
}

static void test_buttons(void) {
    printf("Buttons:\n");
    KaossDecoder d;
    kaossdj_decoder_init(&d);
    KaossEvent ev[KAOSS_MAX_EVENTS];
    int n;

    const uint8_t play_a[3] = {0x97, KAOSSDJ_NOTE_PLAY, 0x7F};
    n = feed_count(&d, play_a, 3, ev, KAOSS_MAX_EVENTS);
    CHECK(n == 1 && ev[0].type == KAOSS_EV_DECK_PLAY_TOGGLE &&
              ev[0].deck == 0,
          "Deck A play note 0x1B decodes");

    const uint8_t sync_b[3] = {0x98, KAOSSDJ_NOTE_SYNC, 0x7F};
    n = feed_count(&d, sync_b, 3, ev, KAOSS_MAX_EVENTS);
    CHECK(n == 1 && ev[0].type == KAOSS_EV_DECK_SYNC && ev[0].deck == 1,
          "Deck B sync note 0x1D decodes");

    const uint8_t cue_a[3] = {0x97, KAOSSDJ_NOTE_CUE, 0x7F};
    n = feed_count(&d, cue_a, 3, ev, KAOSS_MAX_EVENTS);
    CHECK(n == 1 && ev[0].type == KAOSS_EV_DECK_CUE && ev[0].deck == 0,
          "Deck A cue note 0x1E decodes");

    const uint8_t pfl_b[3] = {0x98, KAOSSDJ_NOTE_PFL, 0x7F};
    n = feed_count(&d, pfl_b, 3, ev, KAOSS_MAX_EVENTS);
    CHECK(n == 1 && ev[0].type == KAOSS_EV_DECK_PFL && ev[0].deck == 1,
          "Deck B headphone cue note 0x19 decodes");

    const uint8_t load_a[3] = {0x97, KAOSSDJ_NOTE_LOAD, 0x7F};
    const uint8_t load_long_a[3] = {0x97, KAOSSDJ_NOTE_LOAD_LONG, 0x7F};
    n = feed_count(&d, load_a, 3, ev, KAOSS_MAX_EVENTS);
    CHECK(n == 1 && ev[0].type == KAOSS_EV_DECK_LOAD && ev[0].deck == 0,
          "Deck A load note 0x14 decodes");
    n = feed_count(&d, load_long_a, 3, ev, KAOSS_MAX_EVENTS);
    CHECK(n == 1 && ev[0].type == KAOSS_EV_DECK_LOAD_LONG &&
              ev[0].deck == 0,
          "Deck A long load note 0x23 decodes");

    const uint8_t loop_a[3] = {0x97, KAOSSDJ_NOTE_LOOP_CENTER, 0x7F};
    n = feed_count(&d, loop_a, 3, ev, KAOSS_MAX_EVENTS);
    CHECK(n == 1 && ev[0].type == KAOSS_EV_DECK_LOOP_TOGGLE &&
              ev[0].deck == 0,
          "loop-mode touch button toggles pattern/song mode");

    const uint8_t tap[3] = {0x96, KAOSSDJ_NOTE_TAP, 0x7F};
    n = feed_count(&d, tap, 3, ev, KAOSS_MAX_EVENTS);
    CHECK(n == 1 && ev[0].type == KAOSS_EV_TAP && ev[0].deck == -1,
          "tap button note 11 on global channel decodes");

    const uint8_t touch[3] = {0x97, KAOSSDJ_NOTE_TOUCHPAD, 0x7F};
    n = feed_count(&d, touch, 3, ev, KAOSS_MAX_EVENTS);
    CHECK(n == 1 && ev[0].type == KAOSS_EV_TOUCHPAD_TOUCH &&
              ev[0].deck == 0,
          "touchpad touch note 0x20 decodes");

    const uint8_t release[3] = {0x87, KAOSSDJ_NOTE_PLAY, 0x00};
    n = feed_count(&d, release, 3, ev, KAOSS_MAX_EVENTS);
    CHECK(n == 0, "note off / release sends no duplicate event");
}

static void test_channel_spelling(void) {
    printf("Channel auto-detection:\n");
    KaossEvent ev[KAOSS_MAX_EVENTS];
    int n;

    KaossDecoder d;
    kaossdj_decoder_init(&d);
    const uint8_t deck_on_6[3] = {0xB6, KAOSSDJ_CC_DECK_LEVEL, 95};
    n = feed_count(&d, deck_on_6, 3, ev, KAOSS_MAX_EVENTS);
    CHECK(n == 1 && ev[0].type == KAOSS_EV_DECK_LEVEL &&
              ev[0].deck == 0 && d.global_ch == 5 &&
              d.deck_ch[0] == 6 && d.deck_ch[1] == 7,
          "deck CC on assumed global channel switches to 5/6/7 numbering");

    const uint8_t cross_on_5[3] = {0xB5, KAOSSDJ_CC_CROSSFADER, 20};
    n = feed_count(&d, cross_on_5, 3, ev, KAOSS_MAX_EVENTS);
    CHECK(n == 1 && ev[0].type == KAOSS_EV_CROSSFADER && ev[0].value == 20,
          "global CC on channel 5 decodes after remap");

    const uint8_t pitch_b[3] = {0xB7, KAOSSDJ_CC_DECK_PITCH, 63};
    n = feed_count(&d, pitch_b, 3, ev, KAOSS_MAX_EVENTS);
    CHECK(n == 1 && ev[0].type == KAOSS_EV_DECK_PITCH &&
              ev[0].deck == 1 && ev[0].value == 63,
          "channel 7 is Deck B under 5/6/7 numbering");

    KaossDecoder d2;
    kaossdj_decoder_init(&d2);
    const uint8_t cross_on_5_first[3] = {0xB5, KAOSSDJ_CC_MASTER, 44};
    n = feed_count(&d2, cross_on_5_first, 3, ev, KAOSS_MAX_EVENTS);
    CHECK(n == 1 && ev[0].type == KAOSS_EV_MASTER && ev[0].value == 44 &&
              d2.global_ch == 5 && d2.deck_ch[0] == 6,
          "global CC first on channel 5 remaps to 5/6/7");

    KaossDecoder d3;
    kaossdj_decoder_init(&d3);
    const uint8_t cross_on_7[3] = {0xB7, KAOSSDJ_CC_CROSSFADER, 77};
    n = feed_count(&d3, cross_on_7, 3, ev, KAOSS_MAX_EVENTS);
    CHECK(n == 1 && ev[0].type == KAOSS_EV_CROSSFADER &&
              d3.global_ch == 7 && d3.deck_ch[0] == 8 &&
              d3.deck_ch[1] == 9,
          "global CC on channel 7 shifts global/decks up");
}

static void test_stream_handling(void) {
    printf("Stream handling:\n");
    KaossDecoder d;
    kaossdj_decoder_init(&d);
    KaossEvent ev[KAOSS_MAX_EVENTS];
    int n;

    const uint8_t sysex[] = {0xF0, 0x7E, 0x00, 0x06, 0x01, 0x42, 0xF7,
                             0xB6, KAOSSDJ_CC_CROSSFADER, 0x5A};
    n = feed_count(&d, sysex, (int)sizeof(sysex), ev, KAOSS_MAX_EVENTS);
    CHECK(n == 1 && ev[0].type == KAOSS_EV_CROSSFADER && ev[0].value == 0x5A,
          "SysEx is skipped and the following CC decodes");

    n = feed_count(&d, (const uint8_t[]){0xB6}, 1, ev, KAOSS_MAX_EVENTS);
    CHECK(n == 0, "partial message produces no event yet");
    n = feed_count(&d, (const uint8_t[]){KAOSSDJ_CC_MASTER}, 1, ev,
                   KAOSS_MAX_EVENTS);
    CHECK(n == 0, "second byte still partial");
    n = feed_count(&d, (const uint8_t[]){0x40}, 1, ev, KAOSS_MAX_EVENTS);
    CHECK(n == 1 && ev[0].type == KAOSS_EV_MASTER && ev[0].value == 0x40,
          "final byte completes the reassembled message");

    const uint8_t realtime[6] = {0xB6, 0xF8, KAOSSDJ_CC_MASTER, 0x10};
    n = feed_count(&d, realtime, 4, ev, KAOSS_MAX_EVENTS);
    CHECK(n == 1 && ev[0].type == KAOSS_EV_MASTER && ev[0].value == 0x10,
          "real-time byte inside a message is ignored");

    const uint8_t burst[] = {
        0xB6, KAOSSDJ_CC_MASTER, 10,
        0xB6, KAOSSDJ_CC_CROSSFADER, 20,
        0xB6, KAOSSDJ_CC_BALANCE, 30
    };
    n = feed_count(&d, burst, (int)sizeof(burst), ev, 2);
    CHECK(n == 2 && ev[0].type == KAOSS_EV_MASTER &&
              ev[1].type == KAOSS_EV_CROSSFADER,
          "max_events caps a burst of messages");
}

static void test_led_builders(void) {
    printf("LED messages:\n");
    uint8_t msg[3];

    int n = kaossdj_led_note_message(7, KAOSSDJ_NOTE_PLAY, true, msg);
    CHECK(n == 3 && msg[0] == 0x97 && msg[1] == 0x1B && msg[2] == 0x7F,
          "Deck A play LED on is 97 1B 7F");
    n = kaossdj_led_note_message(8, KAOSSDJ_NOTE_PLAY, false, msg);
    CHECK(n == 3 && msg[0] == 0x98 && msg[1] == 0x1B && msg[2] == 0x00,
          "Deck B play LED off is 98 1B 00");
    n = kaossdj_led_cc_message(6, KAOSSDJ_CC_MASTER, true, msg);
    CHECK(n == 3 && msg[0] == 0xB6 && msg[1] == 0x16 && msg[2] == 0x7F,
          "global knob LED on is B6 16 7F");

    KaossDecoder d;
    kaossdj_decoder_init(&d);
    CHECK(kaossdj_decoder_channel(&d, -1) == 6 &&
              kaossdj_decoder_channel(&d, 0) == 7 &&
              kaossdj_decoder_channel(&d, 1) == 8,
          "default LED channels are global 6 / A 7 / B 8");

    const uint8_t cross5[3] = {0xB5, KAOSSDJ_CC_CROSSFADER, 1};
    KaossEvent ev[KAOSS_MAX_EVENTS];
    feed_count(&d, cross5, 3, ev, KAOSS_MAX_EVENTS);
    CHECK(kaossdj_decoder_channel(&d, -1) == 5 &&
              kaossdj_decoder_channel(&d, 0) == 6 &&
              kaossdj_decoder_channel(&d, 1) == 7,
          "LED channels follow a 5/6/7 remap");
}

int main(void) {
    printf("==========================================================\n");
    printf("  KAOSS DJ Protocol Tests\n");
    printf("==========================================================\n\n");

    test_global_ccs();
    test_deck_ccs();
    test_platter();
    test_buttons();
    test_channel_spelling();
    test_stream_handling();
    test_led_builders();

    printf("\n%d failure(s)\n", failures);
    return failures ? 1 : 0;
}
