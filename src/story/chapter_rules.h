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
    // The room puzzles Hints can help with on the spot.
    const StoryHints *hints;
    const TravelRules *travel;
    const struct RoomArt *art; // room_art.h
    const struct StorySounds *sounds; // sounds.h
    const struct StoryScreens *screens; // screens.h
    // What a finished command's reply teaches. clue_found notes a clue the
    // first time the player reads it (Zork I's cyclops commandment) and says
    // so; learn_spells notes the spells the player overheard. Either may be NULL.
    bool (*clue_found)(const char *response);
    void (*learn_spells)(const char *response);
    // The spells a player can learn, in the order the saved spell bits use.
    const char *const *spell_names;
    unsigned spell_count;
    // A word the speech keyboard keeps hidden until a clue reveals it, or NULL.
    bool (*word_hidden)(const char *word);
    // Objects in other rooms a command about object may name, like what Zork
    // II's demon can fetch. Fills ids and returns how many (at most 4), or NULL.
    unsigned (*distant_targets)(unsigned room, unsigned object, const uint8_t visited[VISITED_BYTES], uint16_t ids[4]);
    // The room whose sliding-wall grid the map surveys, or 0.
    unsigned puzzle_room;
    // The story's light sources, which the bag's light meters and the route's
    // light hint look at: the lantern and the turns a full one lasts, the
    // matchbook and the global that counts its matches, and the candles and
    // their turns. 0 where the story has none.
    uint8_t lantern, matchbook, match_count, candles;
    uint16_t lantern_turns, candle_turns;
    // The story's sword glows when danger is near.
    bool glowing_sword;
    // Words in the closing reply that mean the whole trilogy was won, or NULL.
    const char *trilogy_won;
} ChapterRules;

extern const ChapterRules chapter_rules[CHAPTERS];

// A story's music table entry for room, or the exploration bed when unlisted.
static inline AudioTrack story_room_music(const uint8_t music[256], unsigned room) {
    uint8_t track = music[room];
    return track ? (AudioTrack)track : AUDIO_CAVE;
}

#endif
