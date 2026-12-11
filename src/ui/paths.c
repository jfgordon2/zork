#include "paths.h"

#include <stddef.h>

#include "../chapter.h"
#include "../iwram.h"
#include "../story/attributes.h"
#include "../story/zork1/ids.h"
#include "../story/zork2/ids.h"
#include "../story/zork3/ids.h"
#include "../text.h"
#include "../travel_rules.h"
#include "../video.h"
#include "../zmachine.h"
#include "map_view.h"
#include "route_warnings.h"
#include "theme.h"
#include "ui_state.h"
#include "widgets.h"

uint8_t path_options[12];
unsigned path_count;
uint8_t path_alias[12] IWRAM_DATA;

unsigned direction_to_previous_room(void) {
    if (!graph.last_to || graph.last_to != here.room_object) return GRAPH_DIR_OTHER;
    if (here.dark && !z_attr(graph.last_from, ATTR_LIT)) return GRAPH_DIR_OTHER;

    for (unsigned i = 0; i < path_count; i++) {
        unsigned direction = path_options[i];
        if (available_travel_destination(here.room_object, direction) == graph.last_from)
            return direction;
    }
    return GRAPH_DIR_OTHER;
}

unsigned displayed_route_direction(void) {
    unsigned escape;
    if (room_hazard_warning(&escape)) return escape;
    if (!world_route_len || route_light_hint() || route_rope_hint() ||
        world_route_direction >= sizeof(path_alias))
        return GRAPH_DIR_OTHER;
    unsigned direction = path_alias[world_route_direction];
    if (direction == world_route_direction ||
        available_travel_destination(here.room_object, direction) == world_route_rooms[0])
        return direction;
    return GRAPH_DIR_OTHER;
}

void collect_paths(void) {
    static const uint8_t clockwise[] = {0, 4, 1, 5, 2, 6, 3, 7, 8, 9, 10, 11};
    path_count = 0;
    const uint8_t *exit;
    for (unsigned i = 0; i < sizeof(path_alias); i++) path_alias[i] = i;

    // The Zork II angular maze accepts every direction and reorients passages.
    if (angled_room_number(here.chapter, here.room_object)) {
        for (unsigned i = 0; i < sizeof(clockwise); i++)
            path_options[path_count++] = clockwise[i];
        return;
    }

    static const uint8_t puzzle_neighbor[8] = {1, 5, 7, 3, 2, 8, 6, 0};
    bool royal_puzzle = here.chapter == 2 && here.room_object == ZORK3_ROYAL_PUZZLE_ROOM;
    unsigned available = 0;
    for (unsigned direction = 0; direction < 12; direction++) {
        if (stream_boat_instruction(here.chapter, here.room_object, direction)) {
            path_alias[direction] = GRAPH_DIR_OTHER;
            continue;
        }
        if (here.chapter == 1 && here.room_object == ZORK2_LOW_ROOM && !carousel_stopped(here.chapter) &&
            direction != 1 && direction != 5 && direction != 11)
            continue;
        if (always_refused(here.chapter, here.room_object, direction) && !refusal_worth_reading(here.chapter, here.room_object, direction)) continue;
        size_t size = z_property(here.room_object, path_properties[direction], &exit);
        // Zork I has passages that lead straight back to the room they start in.
        if (here.chapter == 0 && size == 1 && exit[0] == here.room_object) continue;
        // Exit routines can still reject a candidate based on story state.
        if (royal_puzzle && world.puzzle_map.valid &&
            direction < 8 && world.puzzle_map.tiles[puzzle_neighbor[direction]] == PUZZLE_UNKNOWN)
            continue;
        if (!royal_puzzle && !carousel_room(here.chapter, here.room_object))
            path_alias[direction] = size == 1
                ? canonical_fixed_path(here.chapter, here.room_object, direction, exit[0])
                : canonical_routine_path(here.chapter, here.room_object, direction);
        if (size) {
            available |= 1u << direction;
        } else if (carousel_room(here.chapter, here.room_object) &&
                   (direction == 10 || direction == 11)) {
            // The Carousel's In/Out commands choose a random passage in the story.
            available |= 1u << direction;
        }
    }
    for (unsigned i = 0; i < sizeof(clockwise); i++) {
        unsigned direction = clockwise[i];
        if (!(available & (1u << direction))) continue;
        if (path_alias[direction] == direction)
            path_options[path_count++] = direction;
    }
}

void draw_path_destination(void) {
    const char *warning = room_warning();
    const char *hint = warning ? warning : route_light_hint();
    if (!hint) hint = route_rope_hint();
    if (!hint && here.chapter == 1 && here.room_object == ZORK2_LOW_ROOM && carousel_stopped(here.chapter))
        hint = "Directions scrambled";
    if (hint) {
        fill(42, TEXT_Y + 3, 1, 7, UI_LINE);
        label(48, TEXT_Y + 3, hint, warning ? UI_WARNING : UI_PAPER);
        return;
    }
    if (nav.selected >= path_count || here.dark ||
        (carousel_room(here.chapter, here.room_object) && !carousel_stopped(here.chapter)) ||
        (here.chapter == 2 && here.room_object == ZORK3_ROYAL_PUZZLE_ROOM))
        return;

    unsigned direction = path_options[nav.selected];
    unsigned destination = available_travel_destination(here.room_object, direction);
    if (!destination || destination == here.room_object) return;
    bool seen = room_seen(destination);
    if (!seen && destination != route_destination) return;

    char name[Z_NAME_MAX] = "?";
    if (seen) world_label(destination, name);
    enum { NAME_X = 48, NAME_WIDTH = 164 };
    if (label_width(name) > NAME_WIDTH) {
        const char *end;
        const char suffix[] = "...";
        wrap_line(name, NAME_WIDTH - label_width(suffix), &end);
        name[end - name] = 0;
        append_text(name, sizeof(name), suffix);
    }
    fill(42, TEXT_Y + 3, 1, 7, UI_LINE);
    label(NAME_X, TEXT_Y + 3, name, UI_PAPER);
}

// What to warn about an exit that might not go where it seems to right now.
const char *path_uncertainty(unsigned direction) {
    // The spinning Carousel picks a passage, as its In and Out always do.
    if (carousel_room(here.chapter, here.room_object))
        return carousel_stopped(here.chapter) && direction < 8 ? NULL : "Random";
    // These have no condition to meet, or explain themselves on screen.
    if (angled_room_number(here.chapter, here.room_object) ||
        (here.chapter == 1 && here.room_object == ZORK2_LOW_ROOM) ||
        (here.chapter == 2 && here.room_object == ZORK3_ROYAL_PUZZLE_ROOM)) return NULL;
    if (always_refused(here.chapter, here.room_object, direction)) return "No way";
    const uint8_t *exit;
    size_t size = z_property(here.room_object, path_properties[direction], &exit);
    if (size <= 1 || known_travel_destination(here.chapter, here.room_object, direction)) return NULL;
    // Flags are stored as variable numbers, which start at 16 for globals.
    if (size == EXIT_FLAG && z_global(exit[1] - 16)) return NULL;
    if (size == EXIT_DOOR && z_attr(exit[1], ATTR_OPEN)) return NULL;
    return "Conditional";
}

const char *path_movement_cue(unsigned direction) {
    if (direction == shore_swim_direction(here.chapter, here.room_object)) return "Enter lake";
    if (here.chapter == 0 && fixed_exit_destination(here.room_object, direction) == ZORK1_DOME_ROOM &&
        z_zork1_player_is_ghost()) return "Pulled down";
    if (here.chapter == 1 &&
        ((here.room_object == ZORK2_CRYPT && direction == 2 && z_attr(ZORK2_CRYPT_SECRET_DOOR, ATTR_OPEN)) ||
         (here.room_object == ZORK2_NARROW_LEDGE && direction == 3 && zork2_volcano_escape_open())))
        return "One-way descent";
    if (here.dark) return 0;
    if (zork1_maze_descent(here.chapter, here.room_object, direction) ||
        altar_descent(here.chapter, here.room_object, direction))
        return "One-way descent";

    enum { UP = 1 << 8, DOWN = 1 << 9, IN = 1 << 10, OUT = 1 << 11 };
    static const struct {
        uint8_t chapter, room;
        uint16_t directions;
        const char *cue;
    } cues[] = {
        {0, ZORK1_BEHIND_HOUSE, IN, "Window"},
        {0, ZORK1_KITCHEN, OUT, "Window"},
        {0, ZORK1_LIVING_ROOM, DOWN, "Trap door"},
        {0, ZORK1_CELLAR, UP, "Trap door"},
        {0, ZORK1_GRATING_CLEARING, DOWN, "Grating"},
        {0, ZORK1_GRATING_ROOM, UP, "Grating"},
        {0, ZORK1_DOME_ROOM, DOWN, "Climb rope"},
        {0, ZORK1_LADDER_TOP, DOWN, "Ladder"},
        {0, ZORK1_LADDER_BOTTOM, UP, "Ladder"},
        {0, ZORK1_FOREST_PATH, UP, "Climb tree"},
        {0, ZORK1_UP_A_TREE, DOWN, "Climb down"},
        {1, ZORK2_TINY_ROOM, DOWN, "Climb down"},
        {1, ZORK2_LEDGE_IN_RAVINE, UP, "Climb up"},
        {2, ZORK3_KEY_ROOM, DOWN, "Manhole"},
        {2, ZORK3_WATER_SLIDE, DOWN, "Slide down"},
        {2, ZORK3_LAKE, DOWN, "Dive"},
        {2, ZORK3_UNDERWATER, UP, "Surface"},
    };

    for (unsigned i = 0; i < sizeof(cues) / sizeof(*cues); i++) {
        if (cues[i].chapter != here.chapter || cues[i].room != here.room_object ||
            !(cues[i].directions & (1u << direction))) continue;
        // Keep scenery concealed until the story uncovers or sets it up.
        if (here.chapter == 0 &&
            ((here.room_object == ZORK1_LIVING_ROOM && z_attr(ZORK1_TRAP_DOOR, ZORK1_ATTR_INVISIBLE)) ||
             (here.room_object == ZORK1_GRATING_CLEARING && z_attr(ZORK1_GRATING, ZORK1_ATTR_INVISIBLE)))) return 0;
        return cues[i].cue;
    }
    return 0;
}

// The marks beside one exit in the Paths menu: Route, Now or Way back, then what
// the exit asks of the player or whether it might not lead where it seems.
void draw_path_marks(unsigned direction, int y, unsigned route_direction, unsigned back_direction,
                     unsigned urgent_direction) {
    if (direction == route_direction)
        label(110, y, direction == urgent_direction ? "Now" : "Route", UI_BACK);
    else if (direction == back_direction) label(110, y, "Way back", UI_BACK);
    const char *restriction = path_restriction(here.chapter, here.room_object, direction,
                                               fixed_exit_destination(here.room_object, direction));
    const char *warning = path_entry_warning(here.room_object, direction);
    const char *movement = path_movement_cue(direction);
    if (restriction) label(165, y, restriction, UI_WARNING);
    else if (warning) label(165, y, warning, UI_WARNING);
    else if (movement) label(165, y, movement, UI_DIM);
    else {
        const char *uncertainty = path_uncertainty(direction);
        if (uncertainty) label(165, y, uncertainty, UI_DIM);
    }
}

// The story command that takes an exit.
const char *path_command(unsigned direction) {
    return direction == shore_swim_direction(here.chapter, here.room_object) ? "enter lake" : path_commands[direction];
}
