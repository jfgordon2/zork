#ifndef ZORK_STORY_CHAPTER_RULES_H
#define ZORK_STORY_CHAPTER_RULES_H

#include <stdbool.h>
#include <stdint.h>
#include "../achievements.h"
#include "../audio.h"
#include "../hints.h"
#include "../world_graph.h"

// What makes each story different from the others. Generic code asks the
// running story's rules, chapter_rules[chapter], instead of testing which
// chapter it is; each story's rules live in story/zorkN/.
// How one story's paths behave. Each hook may be NULL when the story has no
// such rule, except known_destination. travel_rules.c holds the parts the
// stories share and asks these hooks for the rest.
typedef struct {
    // A refusal message the map keeps, because it tells the player something.
    bool (*refusal_worth_reading)(unsigned room, unsigned direction);
    // Why Paths will not take an exit right now (a short label), or NULL.
    const char *(*path_restriction)(unsigned room, unsigned direction, unsigned fixed);
    // Where a passage that depends on the story's state leads now, or 0.
    unsigned (*passage_destination)(unsigned room, unsigned direction);
    // A container the player can ride in, so the room's exits do not apply.
    bool (*movable_container)(unsigned container);
    // A recorded move that carried the player rather than following an exit.
    bool (*observed_transfer)(const GraphEdge *edge);
    // An exit whose destination Paths should never plan around.
    bool (*unplanned_exit)(unsigned room, unsigned direction);
    // The story's last word on a plain exit's destination (0 for unknown).
    unsigned (*known_destination)(unsigned room, unsigned direction, unsigned destination);
    // A room whose listed exits to one destination are not interchangeable.
    bool (*path_alias_blocked)(unsigned room, unsigned destination);
    // An exit Paths ranks first among those that reach the same room.
    bool (*preferred_path)(unsigned room, unsigned direction);
    // The exit that shares a routine exit's behavior (direction if none).
    unsigned (*routine_path)(unsigned room, unsigned direction);
    // A fixed answer for which direction a recorded move took, or GRAPH_DIR_OTHER.
    unsigned (*fixed_traversal)(unsigned room, unsigned direction, unsigned destination);
} TravelRules;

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
    const TravelRules *travel;
    const struct RoomArt *art; // room_art.h
    const struct StorySounds *sounds; // sounds.h
} ChapterRules;

extern const ChapterRules chapter_rules[CHAPTERS];

// A story's music table entry for room, or the exploration bed when unlisted.
static inline AudioTrack story_room_music(const uint8_t music[256], unsigned room) {
    uint8_t track = music[room];
    return track ? (AudioTrack)track : AUDIO_CAVE;
}

#endif
