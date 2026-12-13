#ifndef ZORK_STORY_SOUNDS_H
#define ZORK_STORY_SOUNDS_H

#include <stdbool.h>
#include <stdint.h>
#include "../audio.h"
#include "turn_events.h"
#include "../chapter.h"
#include "../save.h"

// One finished command, as the sound effects see it. marked_before holds a bit
// per object below 256: the objects that were open before a latch command
// (open, close, lock, unlock, shut), and otherwise what the player carried.
typedef struct {
    unsigned events;
    unsigned before, after; // The player's room before and after the command.
    const char *command, *response;
    const uint8_t *marked_before;
    const uint8_t *visited; // world.visited before this turn's rooms are marked.
    const Targets *nearby;
} SoundTurn;

// The names a story's cue code reads a turn by.
#define SOUND_TURN(turn)                                                          \
    unsigned turn_room = (turn)->before, after = (turn)->after;                   \
    const char *response = (turn)->response;                                      \
    (void)turn_room, (void)after, (void)response

static inline bool sound_marked(const SoundTurn *turn, unsigned id) {
    return id < 256 && (turn->marked_before[id >> 3] & (1u << (id & 7)));
}

// Where a story's cues sit among the generic ones, in the order trilogy.c asks:
// OPENING before the death cue, EVENTS before the match and lamp cues, LATE
// before the book and spell cues, LATCH before the generic open/close cue (latch
// commands only, and only when the player stayed put), and CARRIED before the
// pickup and drop cues.
typedef enum { CUE_OPENING, CUE_EVENTS, CUE_LATE, CUE_LATCH, CUE_CARRIED } CuePhase;

typedef struct StorySounds {
    // Notes the story state the cues compare against, just before a command.
    void (*before_turn)(unsigned room);
    // The story's cue for this phase of a finished command. Returns false to
    // let the generic cues decide; *cue may be AUDIO_CUE_NONE to stay silent.
    bool (*cue)(CuePhase phase, const SoundTurn *turn, AudioCue *cue);
    // Reading one of the story's books: the cue, and the note that marks that
    // book read so the cue plays only the first time. AUDIO_CUE_NONE otherwise.
    AudioCue (*book)(const SoundTurn *turn, unsigned *note);
    // A special pickup cue for an object the player just took, or AUDIO_CUE_NONE.
    AudioCue (*pickup)(unsigned id, const SoundTurn *turn);
} StorySounds;

extern const StorySounds zork1_sounds, zork2_sounds, zork3_sounds;

#endif
