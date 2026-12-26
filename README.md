libStolper
==========

Control library for the KORG KAOSS DJ (USB vendor `0944`, product `0301`).


## Features

- Header-only MIDI decoder. No ALSA dependency.
- Linux rawmidi backend. Opens the port, wakes the unit, polls MIDI, sends LEDs.
- Decodes both decks, mixer controls, touch platters, buttons and knobs.
- Handles channel maps 6/7/8 and 5/6/7.
- Wakes the unit from standby with a short silent USB audio burst.
- Builds LED note and CC messages, and clears all LEDs at startup.
- Audio channel map: master on channels 1-2, cue/PFL on channels 3-4,
  plus a header-only master/cue interleave helper.


## Header-only decoder

```c
#include "kaossdj_protocol.h"

KaossDecoder dec;
kaossdj_decoder_init(&dec);

KaossEvent events[KAOSS_MAX_EVENTS];
int n = kaossdj_decoder_feed(&dec, midi_bytes, midi_len,
                             events, KAOSS_MAX_EVENTS);
for (int i = 0; i < n; i++) {
    if (events[i].type == KAOSS_EV_CROSSFADER)
        printf("Crossfader = %d\n", events[i].value);
    if (events[i].type == KAOSS_EV_DECK_PITCH)
        printf("Deck %c tempo = %d\n",
               events[i].deck == 0 ? 'A' : 'B', events[i].value);
}
```

## Linux rawmidi backend

```c
#include "kaossdj.h"

KaossLink *link = NULL;
if (!kaossdj_open(NULL, &link)) { /* no unit */ }
kaossdj_wake_audio(link); /* only if the app does not open audio */

for (;;) {
    KaossEvent events[KAOSS_MAX_EVENTS];
    int n = kaossdj_poll(link, events, KAOSS_MAX_EVENTS);
    /* handle events */

    kaossdj_led_note(link, 0, KAOSSDJ_NOTE_PLAY, true);
    usleep(5000);
}
kaossdj_close(link);
```

Linux needs ALSA (`libasound2-dev`). The header-only decoder has no dependency.


## Build

```sh
./run-tests.sh
./build-linux.sh
```

Monitor example:

```sh
./build/kaossdj_monitor --wake
./build/kaossdj_monitor --node C3D0
```

Set `FIRETRACKER_KAOSS_LOG=1` to trace raw messages in the backend.


## MIDI map

Channels: global 6, Deck A 7, Deck B 8. Both 5/6/7 and 6/7/8 are detected.

| Control | MIDI | Event |
| --- | --- | --- |
| Crossfader | CC 23, global | `KAOSS_EV_CROSSFADER` |
| Master | CC 22, global | `KAOSS_EV_MASTER` |
| Balance | CC 21, global | `KAOSS_EV_BALANCE` |
| Headphone knob | CC 20, global | `KAOSS_EV_PFL_LEVEL` |
| Touchpad X/Y | CC 12/13, global | `KAOSS_EV_TOUCHPAD_X/Y` |
| Browse / Program | CC 30/31, global | `KAOSS_EV_BROWSE/PROGRAM` (±1) |
| Platter | CC 14/15/16, deck | `KAOSS_EV_DECK_SCRUB` (signed rows) |
| Deck level | CC 24, deck | `KAOSS_EV_DECK_LEVEL` |
| Deck pitch | CC 25, deck | `KAOSS_EV_DECK_PITCH` |
| Deck gain | CC 26, deck | `KAOSS_EV_DECK_GAIN` |
| Deck EQ Hi/Mid/Lo | CC 27/28/29, deck | `KAOSS_EV_DECK_EQ_HI/MID/LO` |
| Tap | Note 11, global | `KAOSS_EV_TAP` |
| Load / long load | Note 0x14 / 0x23, deck | `KAOSS_EV_DECK_LOAD/_LONG` |
| Play | Note 0x1B, deck | `KAOSS_EV_DECK_PLAY_TOGGLE` |
| Sync | Note 0x1D, deck | `KAOSS_EV_DECK_SYNC` |
| Cue | Note 0x1E, deck | `KAOSS_EV_DECK_CUE` |
| Headphone cue | Note 0x19, deck | `KAOSS_EV_DECK_PFL` |
| Loop buttons | Notes 0x0F/0x10/0x11, deck | `KAOSS_EV_DECK_LOOP_TOGGLE` |
| Touchpad touch | Note 0x20, deck | `KAOSS_EV_TOUCHPAD_TOUCH` |

LED messages:

```c
uint8_t msg[3];
kaossdj_led_note_message(7, KAOSSDJ_NOTE_PLAY, true, msg);  /* 97 1B 7F */
kaossdj_led_cc_message(6, KAOSSDJ_CC_MASTER, true, msg);    /* B6 16 7F */
```

