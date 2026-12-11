#include "route_warnings.h"

#include <stddef.h>

#include "../chapter.h"
#include "../interaction.h"
#include "../story/chapter_rules.h"
#include "../story/screens.h"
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
    const ChapterRules *rules = &chapter_rules[here.chapter];
    if (reachable_in_bag(here.chapter, rules->lantern) && z_attr(rules->lantern, ATTR_LIGHT) && z_lantern_has_fuel())
        return "Turn on lantern";
    if (rules->matchbook && reachable_in_bag(here.chapter, rules->matchbook) && z_global(rules->match_count))
        return "Light a match";
    return "No usable light";
}

const char vista_return_warning[] = "Vista return next";

static const StoryScreens *screens(void) { return chapter_rules[here.chapter].screens; }

const char *room_hazard_warning(unsigned *escape) {
    if (escape) *escape = GRAPH_DIR_OTHER;
    if (scenic_vista_turns_remaining(here.chapter, here.room_object) == 1) return vista_return_warning;
    return screens()->hazard ? screens()->hazard(here.room_object, escape) : NULL;
}

const char *wide_ledge_warning(void) {
    return screens()->unsteady_ground ? screens()->unsteady_ground(here.room_object) : NULL;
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
