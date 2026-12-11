#ifndef ZORK_STORY_CHAPTER_RULES_H
#define ZORK_STORY_CHAPTER_RULES_H

#include <stdbool.h>
#include <stdint.h>
#include "../achievements.h"
#include "../audio.h"
#include "../hints.h"

// What makes each story different from the others. Generic code asks the
// running story's rules, chapter_rules[chapter], instead of testing which
// chapter it is; each story's rules live in story/zorkN/.
typedef struct {
    // Adds every Next steps suggestion that applies now, in story order.
    void (*next_steps)(NextStepList *list, unsigned player);
    // Achievements: note the story state just before a command, apply the
    // finished command, and say whether a hidden award's puzzle has been found.
    void (*award_before_turn)(unsigned player_parent);
    void (*award_turn)(const AwardTurn *turn, uint8_t visited[VISITED_BYTES]);
    bool (*award_hinted)(unsigned id, const uint8_t visited[VISITED_BYTES], unsigned room);
    // The music for a room on the story screen.
    AudioTrack (*music)(unsigned room, bool dark);
} ChapterRules;

extern const ChapterRules chapter_rules[CHAPTERS];

// A story's music table entry for room, or the exploration bed when unlisted.
static inline AudioTrack story_room_music(const uint8_t music[256], unsigned room) {
    uint8_t track = music[room];
    return track ? (AudioTrack)track : AUDIO_CAVE;
}

#endif
