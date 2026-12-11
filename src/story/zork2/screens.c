#include "rules.h"
#include "../screens.h"
#include "../../chapter.h"
#include "../../travel_rules.h"
#include "../../zmachine.h"

// What Zork II's screens show that the other stories' don't.

// The Wizard's farewell at the Landing: the page with his flare and vanishing
// is step 1, and every page after it step 2.
static unsigned zork2_animation_stage(unsigned room, bool won, const char *text, unsigned size,
                                      unsigned first, unsigned end) {
    (void)won;
    if (room != ZORK2_LANDING) return 0;
    const char *cue = "flare and disappear";
    for (unsigned i = 0; i < size; i++) {
        unsigned j = 0;
        while (cue[j] && i + j < size && text[i + j] == cue[j]) j++;
        if (!cue[j]) return i >= end ? 0 : i >= first ? 1 : 2;
    }
    // A restored final snapshot has no narrated transition left to replay.
    return 2;
}

static bool zork2_dark_scene(unsigned room) { return room == ZORK2_CRYPT; }

static const char *zork2_room_label(unsigned room, unsigned *index) {
    *index = angled_room_number(1, room);
    return *index ? "Angled " : NULL;
}

// The Low Room spins until the carousel is stopped, so its exits lead anywhere.
static bool zork2_scrambled_room(unsigned room) { return room == ZORK2_LOW_ROOM; }

static bool zork2_path_hidden(unsigned room, unsigned direction) {
    return room == ZORK2_LOW_ROOM && !carousel_stopped(1) && direction != 1 && direction != 5 && direction != 11;
}

static const char *zork2_path_hint(unsigned room) {
    return room == ZORK2_LOW_ROOM && carousel_stopped(1) ? "Directions scrambled" : NULL;
}

static const char *zork2_movement_cue(unsigned room, unsigned direction, bool dark) {
    if ((room == ZORK2_CRYPT && direction == 2 && z_attr(ZORK2_CRYPT_SECRET_DOOR, ATTR_OPEN)) ||
        (room == ZORK2_NARROW_LEDGE && direction == 3 && zork2_volcano_escape_open()))
        return "One-way descent";
    if (dark) return NULL;
    if (room == ZORK2_TINY_ROOM && direction == 9) return "Climb down"; // 9 is down, 8 up.
    if (room == ZORK2_LEDGE_IN_RAVINE && direction == 8) return "Climb up";
    return NULL;
}

static const char *zork2_hazard(unsigned room, unsigned *escape) {
    if (room == ZORK2_GAS_CAGE) {
        unsigned robot_room = z_parent(ZORK2_ROBOT);
        return robot_room == ZORK2_DINGY_CLOSET || robot_room == ZORK2_GAS_CAGE
            ? "Gas - robot, lift cage" : "Poison gas";
    }
    // The burning black string only makes an explosive hazard in the brick.
    if (room != ZORK2_DUSTY_ROOM || z_parent(ZORK2_BLACK_STRING) != ZORK2_BRICK || !zork2_fuse_burning())
        return NULL;
    unsigned player = chapters[1].player;
    for (unsigned depth = 0, parent = z_parent(ZORK2_BRICK); parent && depth < TARGET_LIMIT;
         depth++, parent = z_parent(parent)) {
        if (parent == player) return "Fuse burning";
        if (parent == ZORK2_DUSTY_ROOM) {
            if (escape) *escape = 0;
            return "Fuse lit - go N";
        }
    }
    return NULL;
}

const char wide_ledge_warning_text[] = "Ledge unstable";

static const char *zork2_unsteady_ground(unsigned room) {
    return room == ZORK2_WIDE_LEDGE && z_wide_ledge_collapse_pending() ? wide_ledge_warning_text : NULL;
}

const StoryScreens zork2_screens = {
    .won_title = "Zork II complete",
    .dark_scene = zork2_dark_scene,
    .animation_stage = zork2_animation_stage,
    .room_label = zork2_room_label,
    .scrambled_room = zork2_scrambled_room,
    .path_hidden = zork2_path_hidden,
    .path_hint = zork2_path_hint,
    .movement_cue = zork2_movement_cue,
    .hazard = zork2_hazard,
    .unsteady_ground = zork2_unsteady_ground,
};
