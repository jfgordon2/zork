#ifndef ZORK_STORY_SCREENS_H
#define ZORK_STORY_SCREENS_H

#include <stdbool.h>
#include <stdint.h>
#include "chapters.h"
#include "../world_graph.h"
#include "../world_map.h"
#include "../zmachine.h"

// What one story's screens show that the others' don't: the story screen's
// titles and endings, the map's room labels and links, the Paths menu's exits
// and cues, and the warnings about the player's room. The screens in ui/ ask
// these hooks through chapter_rules[chapter].screens; any hook may be NULL
// when the story has nothing of its kind.

// Something in plain sight that stops the player taking an exit: a troll in
// the doorway. Paths names it only while the player can focus on the object,
// so an exit the story keeps secret is never explained.
typedef struct {
    uint8_t room, object;
    uint16_t directions; // PATH_BIT of each exit it stops
    const char *label;
} PathBlocker;
#define PATH_BIT(direction) (1u << (direction))

// A passage the map draws in a fixed direction, whichever way it was walked.
typedef struct {
    uint8_t from, to, direction;
} MapPassage;

typedef struct StoryScreens {
    // The story screen's title when the game is over: won, or else lost
    // (lost_title NULL: the story only ends by winning).
    const char *won_title, *lost_title;
    // A closing scene drawn without the room's details or exits (Zork I's barrow),
    // and the title it shows.
    bool (*ending_scene)(void);
    const char *ending_title;
    // A room whose scene still shows in the dark (Zork II's crypt).
    bool (*dark_scene)(unsigned room);
    // Extra art over the room's scene after the reply, and the final scene's
    // art when the game is won (stage from scene_animation_stage()).
    void (*scene_overlay)(unsigned room, const char *response);
    void (*ending_art)(unsigned room, bool won, unsigned stage);
    // Which step of an animated ending the reply's page shows: 0 before it,
    // 1 during and 2 after. first and end bound the page in text.
    unsigned (*animation_stage)(unsigned room, bool won, const char *text, unsigned size,
                                unsigned first, unsigned end);
    // A clearer name for a focused object than its story name, or false.
    bool (*focus_name)(unsigned room, unsigned object, char out[Z_NAME_MAX]);

    // A name that tells apart rooms the story names alike, or NULL. With an
    // index (1 and up) the name is a prefix for it, as in "Forest 2".
    const char *(*room_label)(unsigned room, unsigned *index);
    // The map's name for the room whose grid it surveys (ChapterRules.puzzle_room).
    const char *puzzle_label;
    // The room the map lays out from, small areas it always draws the same
    // way, and passages it draws in a fixed direction.
    uint8_t map_first_room;
    // A room the map starts from instead once seen, since its spokes have
    // fixed bearings (Zork II's Carousel), or 0.
    uint8_t map_hub_room;
    WorldPatterns map_patterns;
    const MapPassage *map_passages;
    unsigned map_passage_count;
    // A room whose exits are scrambled, so the map draws them by where they lead.
    bool (*scrambled_room)(unsigned room);
    // An up or down exit whose destination comes from the story's state.
    bool (*stateful_vertical)(unsigned room, unsigned direction);
    // Whether a room above is reached by climbing ("Above" instead of "Up").
    bool (*climb_above)(unsigned room, unsigned destination);
    // What the player should do first to prepare a route with an untied rope.
    const char *(*route_hint)(unsigned room, unsigned direction);
    // What the map calls a move that carried the player (NULL: "Past ride").
    const char *(*transfer_label)(const GraphEdge *edge);
    // A danger on the route's first step, and the map's note about the room
    // selected when nothing else needs saying (NULL for none).
    const char *(*entry_warning)(unsigned room, unsigned direction);
    const char *(*map_note)(unsigned selected, const WorldGraph *graph);

    // An exit the Paths menu leaves out, a hint it shows instead of a
    // destination, and the cue beside an exit (dark: the room is unlit).
    bool hides_loops; // Leave out exits that lead straight back into the room.
    bool (*path_hidden)(unsigned room, unsigned direction);
    const char *(*path_hint)(unsigned room);
    const char *(*movement_cue)(unsigned room, unsigned direction, bool dark);
    const PathBlocker *path_blockers;
    unsigned path_blocker_count;
    // The same for a refusal that depends on more than an object being there:
    // what the player carries, or how the mirror is turned. NULL when the story
    // would let them through, or gives no reason. Not asked in the dark.
    const char *(*path_refusal)(unsigned room, unsigned direction);

    // A danger in the player's room, with the direction out when escape is not
    // NULL (left as GRAPH_DIR_OTHER when there is none), and a danger with no
    // single way out.
    const char *(*hazard)(unsigned room, unsigned *escape);
    const char *(*unsteady_ground)(unsigned room);
} StoryScreens;

extern const StoryScreens zork1_screens, zork2_screens, zork3_screens;

#endif
