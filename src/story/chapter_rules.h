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

// How a move that reached a new room came about. ARRIVAL_RETURNED and
// ARRIVAL_CARRIED moved the player without an exit; the story's reply
// can still overrule a carry. ARRIVAL_FORCED took the player somewhere no
// exit names.
enum { ARRIVAL_BY_EXIT, ARRIVAL_RETURNED, ARRIVAL_FORCED, ARRIVAL_CARRIED };
// Passages routes check against the live exits instead of trusting a recorded
// walk: a way back that opens and closes, and a one-way descent. A fixed
// descent is one-way but always there.
enum { PASSAGE_ORDINARY, PASSAGE_LIVE_RETURN, PASSAGE_LIVE_DESCENT, PASSAGE_FIXED_DESCENT };

// How one story's paths behave. Each hook may be NULL when the story has no
// such rule. travel_rules.c holds the parts the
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
    // The headings PUSH takes for such a container, which rolls along the
    // room's exits: a bit per GRAPH_DIR_ value, or 0 where the story has none.
    uint16_t push_headings;
    // A recorded move that carried the player rather than following an exit.
    bool (*observed_transfer)(const GraphEdge *edge);
    // An exit whose destination Paths should never plan around.
    bool (*unplanned_exit)(unsigned room, unsigned direction);
    // The story's last word on a plain exit, after checking live passages (0 if unknown).
    unsigned (*known_destination)(unsigned room, unsigned direction, unsigned destination);
    // A room whose listed exits to one destination are not interchangeable.
    bool (*path_alias_blocked)(unsigned room, unsigned destination);
    // An exit Paths ranks first among those that reach the same room.
    bool (*preferred_path)(unsigned room, unsigned direction);
    // The exit that shares a routine exit's behavior (direction if none).
    unsigned (*routine_path)(unsigned room, unsigned direction);
    // A fixed answer for which direction a recorded move took, or GRAPH_DIR_OTHER.
    unsigned (*fixed_traversal)(unsigned room, unsigned direction, unsigned destination);
    // The direction and destination for swimming from a shore, and its command.
    unsigned (*swim_direction)(unsigned room);
    uint8_t swim_destination;
    const char *swim_command;
    // The room where Dive does something other than the story's stock
    // reply to jumping (Zork III's lake), or 0. Room actions offers Dive there.
    uint8_t dive_room;
    // A way out of a room taken with a command rather than a direction, such
    // as launching a boat from a shore or praying at an altar: where it leads
    // from room (0 where there is none), with the name Paths lists after the
    // exits and the command it sends.
    unsigned (*command_exit)(unsigned room, const char **name, const char **command);
    // A route that can be prepared by tying a rope, and that rope's descent.
    unsigned (*rope_landing)(const uint8_t visited[VISITED_BYTES]);
    bool (*rope_descent)(unsigned room, unsigned direction);
    // An exit whose bare command only explains how to go (the stream needs the boat).
    bool (*instruction_exit)(unsigned room, unsigned direction);
    // A room that spins, so the story picks its exits at random until it stops.
    bool (*spinning_room)(unsigned room);
    bool (*spin_stopped)(void);
    // A hatch that always goes up or down, whichever command took it, or
    // GRAPH_DIR_OTHER; and the exit back it shuts behind the player, or GRAPH_DIR_OTHER.
    unsigned (*hatch_direction)(unsigned from, unsigned to);
    unsigned (*shut_behind)(unsigned from, unsigned to);
    // How the player came to arrive somewhere new after a command: an ARRIVAL_ value.
    unsigned (*arrival)(unsigned from, unsigned to, const char *response, unsigned events);
    // A room that moves the player, so a refused exit there is not a dead end.
    bool (*moving_room)(unsigned room);
    // A passage routes treat specially: a PASSAGE_ value.
    unsigned (*passage_kind)(unsigned from, unsigned direction, unsigned to);
    // Turns before a timed event takes the player back from room, or 0.
    unsigned (*turns_until_return)(unsigned room);
    // A maze whose passages turn with the player, in a stable order: Paths
    // offers every direction there and the map draws it in fixed slots.
    const uint8_t *angled_rooms;
    unsigned angled_room_count;
    // A maze whose rooms the map numbers and spells out the way through.
    const uint8_t *maze_rooms;
    unsigned maze_room_count;
} TravelRules;

typedef struct {
    // Adds every Next steps suggestion that applies now, in story order.
    void (*next_steps)(NextStepList *list, unsigned player);
    // Achievements: note the story state just before a command, apply the
    // finished command, and say whether a hidden award's puzzle has been found.
    void (*award_before_turn)(unsigned player_parent);
    void (*award_turn)(const AwardTurn *turn, const uint8_t visited[VISITED_BYTES], uint8_t *notes);
    bool (*award_hinted)(unsigned id, const uint8_t visited[VISITED_BYTES], unsigned notes, unsigned room);
    // The status a hidden award shows in place of "Not yet earned" once the
    // list shows it, or NULL for the usual one (Zork I's altar clue). May be NULL.
    const char *(*award_status)(unsigned id);
    // The music for a room on the story screen.
    AudioTrack (*music)(unsigned room, bool dark);
    // The room puzzles Hints can help with on the spot.
    const StoryHints *hints;
    // The goals the Objectives tracker lists, which next_steps tracks.
    const StoryObjectives *objectives;
    const TravelRules *travel;
    const struct RoomArt *art; // room_art.h
    const struct StorySounds *sounds; // sounds.h
    const struct StoryScreens *screens; // screens.h
    // What a finished command's reply teaches. clue_found notes a clue the
    // first time the player reads it (Zork I's cyclops commandment) and says
    // so; learn_spells notes the spells the player overheard. Either may be NULL.
    bool (*clue_found)(const char *response);
    void (*learn_spells)(const char *response);
    // The spells a player can learn, in the order the saved spell bits use,
    // and the bits of those the player knows now (NULL where there are none).
    uint16_t (*known_spells)(void);
    const char *const *spell_names;
    unsigned spell_count;
    // A word the speech keyboard keeps hidden until a clue reveals it, or NULL.
    bool (*word_hidden)(const char *word);
    // A command the story's parser turns down although the story can do what
    // it asks, put in words the story takes. Writes them to out and returns
    // true, or returns false to send the command as it is. May be NULL.
    bool (*command_alias)(const char *line, char *out, unsigned capacity);
    // Objects in other rooms a command about object may name, like what Zork
    // II's demon can fetch. Fills ids and returns how many (at most 4), or NULL.
    unsigned (*distant_targets)(unsigned room, unsigned object, const uint8_t visited[VISITED_BYTES], uint16_t ids[4]);
    // The global holding the last command's direct object, or 0 after one without.
    uint8_t direct_object;
    // The room whose sliding-wall grid the map surveys, or 0.
    unsigned puzzle_room;
    // The story's light sources, which the bag's light meters and the route's
    // light hint look at: the lantern and the turns a full one lasts, the
    // matchbook and the global that counts its matches, and the candles and
    // their turns. 0 where the story has none.
    uint8_t lantern, matchbook, match_count, candles;
    uint16_t lantern_turns, candle_turns;
    // Turns the candles have left, and whether the player sees without a
    // light (Zork I's spirit, Zork II's Fluoresce spell). Either may be NULL.
    unsigned (*candle_turns_remaining)(void);
    bool (*sees_in_darkness)(void);
    // The story's sword glows when danger is near.
    bool glowing_sword;
    // What a finished command did, as TURN_ bits (story/turn_events.h): the
    // story's victory, a bat carry, a wreck, a revival or a dungeon admission.
    // The sounds, the map and the achievements all read the same bits.
    unsigned (*turn_events)(unsigned before, unsigned after, const char *response);
    // Why the chapter can no longer be won, for the first dead end not in
    // alerted, or NULL. kind is its bit. seen is the story's own record of
    // the run so far, cleared when a game starts or is restored. May be NULL.
    const char *(*dead_end)(uint64_t *seen, uint64_t alerted, uint64_t *kind);
} ChapterRules;

extern const ChapterRules chapter_rules[CHAPTERS];

// The running story's light: matches left to strike (the last one never
// lights), turns the candles have left, and whether the player needs no light.
unsigned matches_remaining(unsigned chapter);
unsigned candle_turns_remaining(unsigned chapter);
bool sees_in_darkness(unsigned chapter);

// A story's music table entry for room, or the exploration bed when unlisted.
static inline AudioTrack story_room_music(const uint8_t music[256], unsigned room) {
    uint8_t track = music[room];
    return track ? (AudioTrack)track : AUDIO_CAVE;
}

#endif
