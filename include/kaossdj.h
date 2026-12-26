/* kaossdj.h -- KAOSS DJ rawmidi backend. */
#ifndef KAOSSDJ_H
#define KAOSSDJ_H

#include "kaossdj_protocol.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct KaossLink KaossLink;

/* Open the rawmidi port. want = node name or NULL to auto-detect. */
bool kaossdj_open(const char *want, KaossLink **out);
void kaossdj_close(KaossLink *link);
const char *kaossdj_node(const KaossLink *link);
bool kaossdj_take_gone(KaossLink *link);

/* Wake unit from standby with silent USB audio. */
bool kaossdj_wake_audio(KaossLink *link);

/* Poll MIDI. Returns event count. */
int kaossdj_poll(KaossLink *link, KaossEvent *events, int max_events);

/* Access the protocol decoder. */
KaossDecoder *kaossdj_decoder(KaossLink *link);

/* LED feedback. deck: 0 = A, 1 = B, -1 = global. */
void kaossdj_led_note(KaossLink *link, int deck, uint8_t note, bool on);
void kaossdj_led_cc(KaossLink *link, int deck, uint8_t cc, bool on);

/* Clear all button, meter and knob LEDs (for startup/reset). */
void kaossdj_clear_leds(KaossLink *link);

#ifdef __cplusplus
}
#endif

#endif /* KAOSSDJ_H */
