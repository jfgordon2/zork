#include "route_warnings.h"

#include <stddef.h>

#include "../chapter.h"
#include "../interaction.h"
#include "../story/attributes.h"
#include "../story/zork1/ids.h"
#include "../story/zork2/ids.h"
#include "../story/zork3/ids.h"
#include "../travel_rules.h"
#include "../world_graph.h"
#include "../zmachine.h"
#include "map_view.h"
#include "ui_state.h"

const char *route_rope_hint(void) {
    if (world_route_len && dome_descent(here.chapter, here.room_object, world_route_direction) &&
        !z_global(ZORK1_DOME_ROPE_TIED))
        return "Tie rope to railing";
    return NULL;
}

static bool portable_light_in(unsigned owner, unsigned depth) {
    for (unsigned item = z_child(owner), remaining = z_object_count();
         item && remaining; item = z_sibling(item), remaining--) {
        if (z_attr(item, ATTR_LIT)) return true;
        if (depth && (z_attr(item, ATTR_OPEN) || story_transparent(here.chapter, item)) &&
            portable_light_in(item, depth - 1)) return true;
    }
    return false;
}

const char *route_light_hint(void) {
    if (!world_route_len || z_attr(world_route_rooms[0], ATTR_LIT) ||
        z_player_can_see_in_darkness()) return NULL;
    // Entering one dark room from light is safe. Ask before a second dark
    // step would be required, unless the player is carrying a light.
    if (!here.dark && (world_route_len < 2 || z_attr(world_route_rooms[1], ATTR_LIT) ||
                 portable_light_in(chapters[here.chapter].player, 16))) return NULL;
    static const uint8_t lanterns[] = {146, 149, 126};
    static const uint8_t matchbooks[] = {17, 23};
    static const uint8_t match_counts[] = {77, 79};
    unsigned lantern = lanterns[here.chapter];
    if (reachable_in_bag(here.chapter, lantern) && z_attr(lantern, ATTR_LIGHT) && z_lantern_has_fuel())
        return "Turn on lantern";
    if (here.chapter < 2 && reachable_in_bag(here.chapter, matchbooks[here.chapter]) &&
        z_global(match_counts[here.chapter]))
        return "Light a match";
    return "No usable light";
}

const char low_air_warning[] = "Low air - surface";
const char flood_warning[] = "Flood - go S";
const char vista_return_warning[] = "Vista return next";
const char wide_ledge_warning_text[] = "Ledge unstable";

static bool low_on_air(void) {
    return here.chapter == 2 && here.room_object == ZORK3_UNDERWATER &&
           z_lake_air_turns_remaining() == 1;
}

const char *room_hazard_warning(unsigned *escape) {
    if (escape) *escape = GRAPH_DIR_OTHER;
    if (scenic_vista_turns_remaining(here.chapter, here.room_object) == 1) return vista_return_warning;
    if (here.chapter == 1 && here.room_object == ZORK2_GAS_CAGE) {
        unsigned robot_room = z_parent(ZORK2_ROBOT);
        return robot_room == ZORK2_DINGY_CLOSET || robot_room == ZORK2_GAS_CAGE
            ? "Gas - robot, lift cage" : "Poison gas";
    }
    if (here.chapter == 0 && here.room_object == ZORK1_MAINTENANCE_ROOM &&
        z_global(ZORK1_MAINTENANCE_WATER_LEVEL) >= ZORK1_FLOOD_CHEST_HIGH) {
        if (escape) *escape = 2; // South and West reach the same lobby. Paths lists South.
        return flood_warning;
    }
    if (here.chapter == 2 && here.room_object == ZORK3_UNDERWATER && z_lake_roc_pending())
        return low_on_air() ? "Low air - roc above" : "Roc above";
    if (low_on_air()) {
        if (escape) *escape = 8;
        return low_air_warning;
    }
    // The burning black string only makes an explosive hazard in the brick.
    enum { BLACK_STRING = 213, BRICK = 225 };
    if (here.chapter != 1 || here.room_object != ZORK2_DUSTY_ROOM || z_parent(BLACK_STRING) != BRICK ||
        !zork2_fuse_burning())
        return NULL;
    unsigned player = chapters[here.chapter].player;
    for (unsigned depth = 0, parent = z_parent(BRICK); parent && depth < TARGET_LIMIT;
         depth++, parent = z_parent(parent)) {
        if (parent == player) return "Fuse burning";
        if (parent == ZORK2_DUSTY_ROOM) {
            if (escape) *escape = 0;
            return "Fuse lit - go N";
        }
    }
    return NULL;
}

const char *wide_ledge_warning(void) {
    return here.chapter == 1 && here.room_object == ZORK2_WIDE_LEDGE && z_wide_ledge_collapse_pending()
        ? wide_ledge_warning_text : NULL;
}

const char *room_warning(void) {
    const char *warning = room_hazard_warning(NULL);
    return warning ? warning : wide_ledge_warning();
}

unsigned urgent_route_direction(void) {
    unsigned direction;
    room_hazard_warning(&direction);
    return direction;
}
