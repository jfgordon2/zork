#include "rules.h"
#include "../screens.h"
#include "../../chapter.h"
#include "../../room_visuals.h"
#include "../../travel_rules.h"
#include "../../zmachine.h"

// What Zork III's screens show that the other stories' don't.

static bool final_scene(unsigned room, bool won) { return room == ZORK3_TREASURY && won; }

static void zork3_scene_overlay(unsigned room, const char *response) {
    if (room == ZORK3_PUZZLE_ENTRANCE_ALT && text_has(response, "With the help of the ladder, you exit the puzzle."))
        draw_puzzle_exit_ladder();
}

static void zork3_ending_art(unsigned room, bool won, unsigned stage) {
    if (final_scene(room, won)) draw_z3_ending_cue(stage);
}

// The Treasury's ending: the mage's twin appears (step 1), then dissolves (step 2).
static unsigned zork3_animation_stage(unsigned room, bool won, const char *text, unsigned size,
                                      unsigned first, unsigned end) {
    if (!final_scene(room, won)) return 0;
    const char *twins = text_find(text, "two identical mages");
    const char *dissolve = text_find(text, "your counterpart dissolves into a mist and disappears");
    unsigned twin_at = twins ? (unsigned)(twins - text) : size;
    unsigned dissolve_at = dissolve ? (unsigned)(dissolve - text) : size;
    if (twins && twin_at >= first && twin_at < end) return 1;
    if (dissolve && dissolve_at < first) return 2;
    if (twins && twin_at < first && (!dissolve || dissolve_at >= end)) return 1;
    if (dissolve && dissolve_at < end) return 2;
    return 0;
}

// Through the closed cell door the Dungeon Master stands in the corridor.
static bool zork3_focus_name(unsigned room, unsigned object, char out[Z_NAME_MAX]) {
    if (room != ZORK3_PRISON_CELL || object != ZORK3_DUNGEON_MASTER_11 || z_attr(ZORK3_CELL_DOOR, ATTR_OPEN))
        return false;
    out[0] = 0;
    append_text(out, Z_NAME_MAX, "Dungeon Master (outside)");
    return true;
}

static const char *zork3_room_label(unsigned room, unsigned *index) {
    // Story object order keeps the numbers stable whatever order the rooms are found in.
    static const struct {
        const char *prefix;
        uint8_t rooms[10];
    } repeated_names[] = {
        {"Hallway ", {ZORK3_GUARDIANS_HALL, ZORK3_GUARDIANS_SOUTH, ZORK3_HALLWAY_113, ZORK3_HALLWAY_169,
                      ZORK3_GUARDIANS_NORTH}},
        {"Narrow Room ", {ZORK3_NARROW_ROOM_8, ZORK3_NARROW_GUARDIANS_EAST, ZORK3_NARROW_ROOM_51,
                          ZORK3_NARROW_STATUES_EAST, ZORK3_NARROW_ROOM_100, ZORK3_NARROW_ROOM_119,
                          ZORK3_NARROW_GUARDIANS_WEST, ZORK3_NARROW_STATUES_WEST, ZORK3_NARROW_ROOM_178,
                          ZORK3_NARROW_ROOM_221}},
        {"Land of Shadow ", {ZORK3_LAND_OF_SHADOW_23, ZORK3_LAND_OF_SHADOW_30, ZORK3_LAND_OF_SHADOW_63,
                             ZORK3_LAND_OF_SHADOW_69, ZORK3_LAND_OF_SHADOW_123, ZORK3_LAND_OF_SHADOW_134,
                             ZORK3_LAND_OF_SHADOW_170, ZORK3_LAND_OF_SHADOW_186}},
        {"Prison Cell ", {ZORK3_PRISON_CELL, ZORK3_PRISON_CELL_ALT, ZORK3_PRISON_CELL_ISOLATED}},
        {"Dead End ", {ZORK3_DEAD_END_86, ZORK3_MINE_DEAD_END}},
        {"Dark Place ", {ZORK3_DARK_PLACE_155, ZORK3_DARK_PLACE_177}},
    };
    for (unsigned i = 0; i < sizeof(repeated_names) / sizeof(*repeated_names); i++) {
        *index = room_list_number(repeated_names[i].rooms, sizeof(repeated_names[i].rooms), room);
        if (*index) return repeated_names[i].prefix;
    }
    // The museum's rooms are named for their year.
    for (unsigned i = 0; room && i < MUSEUM_ERA_COUNT; i++) {
        const char *site = NULL;
        if (room == museum_eras[i].technology) site = "Museum ";
        else if (room == museum_eras[i].jewel) site = "Jewel ";
        else if (room == museum_eras[i].entrance) site = "Museum Entrance ";
        else if (room == museum_eras[i].puzzle_entrance) site = "Puzzle Entrance ";
        else if (room == museum_eras[i].side_room) site = "Side Room ";
        if (site) {
            *index = museum_eras[i].year;
            return site;
        }
    }
    *index = 0;
    return NULL;
}

static bool zork3_climb_above(unsigned room, unsigned destination) {
    return (room == ZORK3_AQUEDUCT && destination == ZORK3_KEY_ROOM) ||
           (room == ZORK3_CLIFF_LEDGE && destination == ZORK3_CLIFF_TOP);
}

static const char *zork3_movement_cue(unsigned room, unsigned direction, bool dark) {
    if (dark) return NULL;
    // 8 is up and 9 down.
    if (room == ZORK3_KEY_ROOM && direction == 9) return "Manhole";
    if (room == ZORK3_WATER_SLIDE && direction == 9) return "Slide down";
    if (room == ZORK3_LAKE && direction == 9) return "Dive";
    if (room == ZORK3_UNDERWATER && direction == 8) return "Surface";
    return NULL;
}

const char low_air_warning[] = "Low air - surface";

static const char *zork3_hazard(unsigned room, unsigned *escape) {
    if (room != ZORK3_UNDERWATER) return NULL;
    bool low_on_air = z_lake_air_turns_remaining() == 1;
    if (z_lake_roc_pending()) return low_on_air ? "Low air - roc above" : "Roc above";
    if (!low_on_air) return NULL;
    if (escape) *escape = 8;
    return low_air_warning;
}

const StoryScreens zork3_screens = {
    .won_title = "Zork III complete",
    .lost_title = "Timeline ended",
    .scene_overlay = zork3_scene_overlay,
    .ending_art = zork3_ending_art,
    .animation_stage = zork3_animation_stage,
    .focus_name = zork3_focus_name,
    .room_label = zork3_room_label,
    .puzzle_label = "Royal Puzzle",
    .climb_above = zork3_climb_above,
    .movement_cue = zork3_movement_cue,
    .hazard = zork3_hazard,
};
