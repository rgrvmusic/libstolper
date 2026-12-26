/* kaossdj_monitor -- print decoded KAOSS DJ events.
 * Usage: kaossdj_monitor [--node C3D0] [--wake] */

#include "kaossdj.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

static const char *event_name(KaossEventType type) {
    switch (type) {
    case KAOSS_EV_CROSSFADER: return "CROSSFADER";
    case KAOSS_EV_MASTER: return "MASTER";
    case KAOSS_EV_BALANCE: return "BALANCE";
    case KAOSS_EV_DECK_LEVEL: return "DECK_LEVEL";
    case KAOSS_EV_DECK_GAIN: return "DECK_GAIN";
    case KAOSS_EV_DECK_EQ_HI: return "DECK_EQ_HI";
    case KAOSS_EV_DECK_EQ_MID: return "DECK_EQ_MID";
    case KAOSS_EV_DECK_EQ_LO: return "DECK_EQ_LO";
    case KAOSS_EV_DECK_SCRUB: return "DECK_SCRUB";
    case KAOSS_EV_DECK_PLAY_TOGGLE: return "DECK_PLAY_TOGGLE";
    case KAOSS_EV_DECK_CUE: return "DECK_CUE";
    case KAOSS_EV_DECK_PFL: return "DECK_PFL";
    case KAOSS_EV_DECK_SYNC: return "DECK_SYNC";
    case KAOSS_EV_DECK_LOOP_TOGGLE: return "DECK_LOOP_TOGGLE";
    case KAOSS_EV_DECK_LOAD: return "DECK_LOAD";
    case KAOSS_EV_DECK_LOAD_LONG: return "DECK_LOAD_LONG";
    case KAOSS_EV_DECK_PITCH: return "DECK_PITCH";
    case KAOSS_EV_PFL_LEVEL: return "PFL_LEVEL";
    case KAOSS_EV_TOUCHPAD_TOUCH: return "TOUCHPAD_TOUCH";
    case KAOSS_EV_TOUCHPAD_X: return "TOUCHPAD_X";
    case KAOSS_EV_TOUCHPAD_Y: return "TOUCHPAD_Y";
    case KAOSS_EV_TAP: return "TAP";
    case KAOSS_EV_BROWSE: return "BROWSE";
    case KAOSS_EV_PROGRAM: return "PROGRAM";
    default: return "NONE";
    }
}

int main(int argc, char **argv) {
    const char *node = NULL;
    int wake = 0;
    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--wake") == 0) {
            wake = 1;
        } else if (strcmp(argv[i], "--node") == 0 && i + 1 < argc) {
            node = argv[++i];
        } else if (strcmp(argv[i], "-h") == 0 ||
                   strcmp(argv[i], "--help") == 0) {
            fprintf(stderr, "usage: %s [--node C3D0] [--wake]\n", argv[0]);
            return 0;
        } else {
            node = argv[i];
        }
    }

    KaossLink *link = NULL;
    if (!kaossdj_open(node, &link)) {
        fprintf(stderr, "kaossdj: no KAOSS DJ rawmidi port found\n");
        return 1;
    }
    printf("kaossdj: connected to %s\n", kaossdj_node(link));
    kaossdj_decoder(link)->trace = NULL;
    if (wake) {
        if (!kaossdj_wake_audio(link))
            fprintf(stderr, "kaossdj: audio wake failed "
                    "(is the unit in standby?)\n");
    }

    for (;;) {
        KaossEvent events[KAOSS_MAX_EVENTS];
        const int n = kaossdj_poll(link, events, KAOSS_MAX_EVENTS);
        for (int i = 0; i < n; i++) {
            const KaossEvent *e = &events[i];
            if (e->deck < 0)
                printf("%-18s value=%d\n", event_name(e->type), e->value);
            else
                printf("Deck %c %-13s value=%d band=%d\n",
                       e->deck == 0 ? 'A' : 'B', event_name(e->type),
                       e->value, e->band);
            fflush(stdout);
        }
        if (kaossdj_take_gone(link)) {
            fprintf(stderr, "kaossdj: device disconnected\n");
            break;
        }
        usleep(5000);
    }
    kaossdj_close(link);
    return 0;
}
