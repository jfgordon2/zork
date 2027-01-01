#include "paths.h"

#include <stddef.h>

#include "../chapter.h"
#include "../iwram.h"
#include "../story/chapter_rules.h"
#include "../story/screens.h"
#include "../story/attributes.h"
#include "../text.h"
#include "../travel_rules.h"
#include "../video.h"
#include "../zmachine.h"
#include "map_view.h"
#include "../route_guidance.h"
#include "route_warnings.h"
#include "theme.h"
#include "ui_state.h"
#include "widgets.h"

static const StoryScreens *screens(void) { return chapter_rules[here.chapter].screens; }

// The room whose sliding-wall grid the map surveys, where the Paths menu shows the grid instead.
static bool puzzle_room(unsigned room) { return room && room == chapter_rules[here.chapter].puzzle_room; }

uint8_t path_options[PATH_ROWS];
unsigned path_count;
uint8_t path_alias[12] IWRAM_DATA;

static unsigned command_path_destination(void);

unsigned direction_to_previous_room(void) {
    if (!graph.last_to || graph.last_to != here.room_object) return GRAPH_DIR_OTHER;
    if (here.dark && !z_attr(graph.last_from, ATTR_LIT)) return GRAPH_DIR_OTHER;

    for (unsigned i = 0; i < path_count; i++) {
        unsigned direction = path_options[i];
        unsigned destination = direction == PATH_COMMAND ? command_path_destination()
                                                         : available_travel_destination(here.room_object, direction);
        if (destination == graph.last_from) return direction;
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
    static const uint8_t clockwise[] = {
        GRAPH_DIR_NORTH, GRAPH_DIR_NORTHEAST, GRAPH_DIR_EAST, GRAPH_DIR_SOUTHEAST, GRAPH_DIR_SOUTH,
        GRAPH_DIR_SOUTHWEST, GRAPH_DIR_WEST, GRAPH_DIR_NORTHWEST, GRAPH_DIR_UP, GRAPH_DIR_DOWN,
        GRAPH_DIR_IN, GRAPH_DIR_OUT};
    path_count = 0;
    const uint8_t *exit;
    for (unsigned i = 0; i < sizeof(path_alias); i++) path_alias[i] = i;

    // An angled maze accepts every direction and reorients passages.
    if (angled_room_number(here.chapter, here.room_object)) {
        for (unsigned i = 0; i < sizeof(clockwise); i++)
            path_options[path_count++] = clockwise[i];
        return;
    }

    static const uint8_t puzzle_neighbor[8] = {1, 5, 7, 3, 2, 8, 6, 0};
    bool royal_puzzle = puzzle_room(here.room_object);
    unsigned available = 0;
    for (unsigned direction = 0; direction < GRAPH_DIR_OTHER; direction++) {
        if (instruction_exit(here.chapter, here.room_object, direction)) {
            path_alias[direction] = GRAPH_DIR_OTHER;
            continue;
        }
        if (screens()->path_hidden && screens()->path_hidden(here.room_object, direction)) continue;
        if (always_refused(here.chapter, here.room_object, direction) && !refusal_worth_reading(here.chapter, here.room_object, direction)) continue;
        size_t size = z_property(here.room_object, path_properties[direction], &exit);
        // Zork I has passages that lead straight back to the room they start in.
        if (screens()->hides_loops && size == 1 && exit[0] == here.room_object) continue;
        // Exit routines can still reject a candidate based on story state.
        if (royal_puzzle && world.puzzle_map.valid &&
            direction < GRAPH_DIR_UP && world.puzzle_map.tiles[puzzle_neighbor[direction]] == PUZZLE_UNKNOWN)
            continue;
        if (!royal_puzzle && !spinning_room(here.chapter, here.room_object))
            path_alias[direction] = size == 1
                ? canonical_fixed_path(here.chapter, here.room_object, direction, exit[0])
                : canonical_routine_path(here.chapter, here.room_object, direction);
        if (size) {
            available |= 1u << direction;
        } else if (spinning_room(here.chapter, here.room_object) &&
                   (direction == GRAPH_DIR_IN || direction == GRAPH_DIR_OUT)) {
            // A spinning room's In/Out commands choose a random passage in the story.
            available |= 1u << direction;
        }
    }
    for (unsigned i = 0; i < sizeof(clockwise); i++) {
        unsigned direction = clockwise[i];
        if (!(available & (1u << direction))) continue;
        if (path_alias[direction] == direction)
            path_options[path_count++] = direction;
    }
    // A shore where the story launches a boat, an altar where prayer moves the
    // player, or a door only the room's own routine opens, such as Zork I's
    // barrow, lists that command after the exits.
    if (command_exit(here.chapter, here.room_object, NULL, NULL)) path_options[path_count++] = PATH_COMMAND;
}

uint8_t heading_options[12];
unsigned heading_count;

void collect_headings(unsigned object, const char *verb) {
    unsigned headings = verb && text_equal(verb, "push") ? push_headings(here.chapter, object) : 0;
    heading_count = 0;
    if (!headings) {
        for (unsigned direction = 0; direction < sizeof(heading_options); direction++)
            heading_options[heading_count++] = (uint8_t)direction;
        return;
    }
    // A listed exit PUSH cannot name, such as stairs down that also go south,
    // is taken by a heading it understands that leads the same way.
    collect_paths();
    unsigned listed = 0;
    for (unsigned i = 0; i < path_count; i++)
        if (path_options[i] < GRAPH_DIR_OTHER) listed |= 1u << path_options[i];
    unsigned usable = 0;
    for (unsigned direction = 0; direction < GRAPH_DIR_OTHER; direction++)
        if ((headings & (1u << direction)) && path_alias[direction] < GRAPH_DIR_OTHER &&
            (listed & (1u << path_alias[direction])))
            usable |= 1u << direction;
    static const uint8_t clockwise[] = {
        GRAPH_DIR_NORTH, GRAPH_DIR_NORTHEAST, GRAPH_DIR_EAST, GRAPH_DIR_SOUTHEAST,
        GRAPH_DIR_SOUTH, GRAPH_DIR_SOUTHWEST, GRAPH_DIR_WEST, GRAPH_DIR_NORTHWEST};
    for (unsigned i = 0; i < sizeof(clockwise); i++)
        if (usable & (1u << clockwise[i])) heading_options[heading_count++] = clockwise[i];
}

const char *path_name(unsigned direction) {
    const char *name = "";
    if (direction == PATH_COMMAND) command_exit(here.chapter, here.room_object, &name, NULL);
    return direction == PATH_COMMAND ? name : path_names[direction];
}

// Where the command exit leads now, or 0 while something stands in its way,
// such as getting into the boat before launching it.
static unsigned command_path_destination(void) {
    unsigned destination = command_exit(here.chapter, here.room_object, NULL, NULL);
    return destination && !path_restriction(here.chapter, here.room_object, PATH_COMMAND, destination)
        ? destination : 0;
}

void draw_path_destination(void) {
    const char *warning = room_warning();
    const char *hint = warning ? warning : route_light_hint();
    if (!hint) hint = route_rope_hint();
    if (!hint && screens()->path_hint) hint = screens()->path_hint(here.room_object);
    if (hint) {
        fill(42, TEXT_Y + 3, 1, 7, UI_LINE);
        label(48, TEXT_Y + 3, hint, warning ? UI_WARNING : UI_PAPER);
        return;
    }
    if (nav.selected >= path_count || here.dark ||
        (spinning_room(here.chapter, here.room_object) && !spin_stopped(here.chapter)) ||
        puzzle_room(here.room_object))
        return;

    unsigned direction = path_options[nav.selected];
    unsigned destination = direction == PATH_COMMAND ? command_path_destination()
                                                     : available_travel_destination(here.room_object, direction);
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

static bool in_view(unsigned object) {
    for (unsigned i = 0; i < here.nearby.count; i++)
        if (here.nearby.id[i] == object) return true;
    return false;
}

// Why the story turns the player back before the exit's own dangers matter.
static const char *path_refusal(unsigned direction) {
    return direction < GRAPH_DIR_OTHER && !here.dark && screens()->path_refusal
        ? screens()->path_refusal(here.room_object, direction) : NULL;
}

// What the player can see stopping them at an exit the story refuses for now.
// NULL when it is open, or when only the story knows why it is not.
static const char *path_blocker(unsigned direction) {
    const uint8_t *exit;
    size_t size = z_property(here.room_object, path_properties[direction], &exit);
    if (size == EXIT_DOOR) return !z_attr(exit[1], ATTR_OPEN) && in_view(exit[1]) ? "Closed" : NULL;
    // Flags are stored as variable numbers, which start at 16 for globals.
    if (size != EXIT_FLAG || z_global(exit[1] - 16)) return NULL;
    for (unsigned i = 0; i < screens()->path_blocker_count; i++) {
        const PathBlocker *blocker = &screens()->path_blockers[i];
        if (blocker->room == here.room_object && blocker->directions & PATH_BIT(direction) &&
            in_view(blocker->object)) return blocker->label;
    }
    return NULL;
}

// What to warn about an exit that might not go where it seems to right now.
static const char *path_uncertainty(unsigned direction) {
    // A spinning room picks a passage, as its In and Out always do.
    if (spinning_room(here.chapter, here.room_object))
        return spin_stopped(here.chapter) && direction < GRAPH_DIR_UP ? NULL : "Random";
    // These have no condition to meet, or explain themselves on screen.
    if (angled_room_number(here.chapter, here.room_object) ||
        (screens()->scrambled_room && screens()->scrambled_room(here.room_object)) ||
        puzzle_room(here.room_object)) return NULL;
    if (always_refused(here.chapter, here.room_object, direction)) return "No way";
    const uint8_t *exit;
    size_t size = z_property(here.room_object, path_properties[direction], &exit);
    if (size <= 1 || known_travel_destination(here.chapter, here.room_object, direction)) return NULL;
    // Flags are stored as variable numbers, which start at 16 for globals.
    if (size == EXIT_FLAG && z_global(exit[1] - 16)) return NULL;
    if (size == EXIT_DOOR && z_attr(exit[1], ATTR_OPEN)) return NULL;
    return "Uncertain";
}

const char *path_movement_cue(unsigned direction) {
    return screens()->movement_cue ? screens()->movement_cue(here.room_object, direction, here.dark) : NULL;
}

// The marks beside one exit in the Paths menu: Route, Now or Way back, then what
// the exit asks of the player or whether it might not lead where it seems.
void draw_path_marks(unsigned direction, int y, unsigned route_direction, unsigned back_direction,
                     unsigned urgent_direction) {
    if (direction == route_direction)
        label(110, y, direction == urgent_direction ? "Now" : "Route", UI_BACK);
    else if (direction == back_direction) label(110, y, "Way back", UI_BACK);
    unsigned fixed = direction == PATH_COMMAND ? command_exit(here.chapter, here.room_object, NULL, NULL)
                                               : fixed_exit_destination(here.room_object, direction);
    const char *restriction = path_refusal(direction);
    if (!restriction) restriction = path_restriction(here.chapter, here.room_object, direction, fixed);
    if (restriction) label(165, y, restriction, UI_WARNING);
    // A command exit has no exit property to warn about or to be unsure of.
    if (restriction || direction >= GRAPH_DIR_OTHER) return;
    const char *warning = path_entry_warning(here.room_object, direction);
    const char *movement = path_movement_cue(direction);
    const char *blocker = path_blocker(direction);
    if (warning) label(165, y, warning, UI_WARNING);
    else if (movement) label(165, y, movement, UI_DIM);
    else if (blocker) label(165, y, blocker, UI_WARNING);
    else {
        const char *uncertainty = path_uncertainty(direction);
        if (uncertainty) label(165, y, uncertainty, UI_DIM);
    }
}

// The story command that takes an exit.
const char *path_command(unsigned direction) {
    if (direction == PATH_COMMAND) {
        const char *command = "";
        command_exit(here.chapter, here.room_object, NULL, &command);
        return command;
    }
    return direction == swim_direction(here.chapter, here.room_object) ? swim_command(here.chapter)
                                                                       : path_commands[direction];
}
