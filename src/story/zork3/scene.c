#include "rules.h"
#include "ids.h"
#include "../../chapter.h"
#include "../../scenes.h"

// Zork III's room backgrounds, and the story state they and other screens read.

bool zork3_mirror_panel_open(void) {
    // In the bundled Zork III story, global 107 tracks the Hallway 169
    // mirror panel. The panel is not a Z-machine OPEN object, so ATTR_OPEN
    // remains clear even while the story says it has swung outward.
    return z_global(ZORK3_MIRROR_PANEL_OPEN) != 0;
}

// What fills the north end of a mirror hallway. The mirror box stands in one
// hallway at a time and turns; the hallway south of it sees a long mirrored
// side, or a wooden end with a passage on either side of it.
HallView zork3_hall_view(unsigned here) {
    static const uint8_t halls[] = {ZORK3_HALLWAY_169, ZORK3_HALLWAY_113, ZORK3_GUARDIANS_SOUTH, ZORK3_GUARDIANS_HALL,
                                    ZORK3_GUARDIANS_NORTH};
    for (unsigned i = 0; i + 1 < sizeof(halls); i++) {
        if (halls[i] != here || z_global(ZORK3_MIRROR_HALLWAY) != halls[i + 1]) continue;
        unsigned heading = z_global(ZORK3_MIRROR_HEADING);
        if (heading % 180 == 0) return HALL_WOODEN_WALL;
        return heading > 180 && zork3_mirror_panel_open() ? HALL_PANEL_OPEN : HALL_MIRROR;
    }
    return HALL_CLEAR;
}

bool zork3_great_door_cleft_open(void) {
    return z_global(ZORK3_EARTHQUAKE_DONE) != 0; // The earthquake opens the passage to the museum.
}

bool zork3_figure_defenseless(void) {
    return z_global(ZORK3_FIGURE_STRENGTH) == 1; // S-STRENGTH in the bundled Zork III release.
}

bool zork3_cliff_man_visible(void) {
    return z_global(Z_GLOBAL_LOCATION) == ZORK3_CLIFF_LEDGE && z_global(ZORK3_CLIFF_MAN_HERE) != 0; // MAN-FLAG
}

bool zork3_cliff_rope_lowered(void) {
    return z_global(ZORK3_CLIFF_ROPE_LOWERED) != 0;
}

bool zork3_chest_tied(void) {
    return z_global(ZORK3_CHEST_TIED) && z_parent(ZORK3_CHEST) == ZORK3_CLIFF_LEDGE;
}

const Color *zork3_scene(const char *room) {
    unsigned here = z_global(Z_GLOBAL_LOCATION);
    if (here == ZORK3_ENGRAVINGS_ROOM)
        return z_attr(ZORK3_ENGRAVINGS_SECRET_DOOR, ATTR_OPEN) ? art_engravings_open : art_engravings;
    if (here == ZORK3_LAND_OF_SHADOW_23) return art_z3_land_of_shadow_23;
    if (here == ZORK3_LAND_OF_SHADOW_134) return art_z3_land_of_shadow_134;
    if (here == ZORK3_LAND_OF_SHADOW_186) return art_z3_land_of_shadow_186;
    if (here == ZORK3_LAND_OF_SHADOW_30) return art_z3_land_of_shadow_30;
    if (here == ZORK3_LAND_OF_SHADOW_63) return art_z3_land_of_shadow_63;
    if (here == ZORK3_LAND_OF_SHADOW_123) return art_z3_land_of_shadow_123;
    if (here == ZORK3_MUSEUM_ENTRANCE) return art_z3_museum_entrance_unfinished;
    // Room 173 precedes the earthquake cleft.
    if (here == ZORK3_MUSEUM_ENTRANCE_ALT) return art_museum_entrance;
    if (here == ZORK3_MUSEUM_ENTRANCE_PRESENT) return art_z3_museum_cleft;
    if (here == ZORK3_CREEPY_CRAWL) return art_z3_creepy_crawl;
    if (here == ZORK3_LAND_OF_SHADOW_69) return art_z3_land_of_shadow_69;
    // clifftop over the ocean, ruined wall to the north
    if (here == ZORK3_LAND_OF_SHADOW_170) return art_z3_shadow_cliff;
    if (here == ZORK3_KEY_ROOM) return art_z3_key_room;
    if (here == ZORK3_TIGHT_SQUEEZE) return art_z3_tight_squeeze;
    if (here == ZORK3_EAST_CORRIDOR) return art_z3_east_corridor;
    if (here == ZORK3_HAIRPIN_LOOP) return art_z3_hairpin_loop;
    if (here == ZORK3_DEAD_END_86) return art_z3_dead_end;
    if (here == ZORK3_BARREN_AREA) return art_z3_barren_area;
    if (here == ZORK3_HALLWAY_169 || here == ZORK3_HALLWAY_113 || here == ZORK3_GUARDIANS_SOUTH ||
        here == ZORK3_GUARDIANS_HALL || here == ZORK3_GUARDIANS_NORTH) {
        HallView view = zork3_hall_view(here);
        return view == HALL_PANEL_OPEN  ? art_z3_mirror_hall_open :
               view == HALL_MIRROR      ? art_z3_mirror_hall_closed :
               view == HALL_WOODEN_WALL ? art_z3_mirror_hall_wood : art_z3_guardian_hallway_v3;
    }
    if (here == ZORK3_NARROW_CORRIDOR) return art_z3_narrow_corridor;
    if (here == ZORK3_WEST_CORRIDOR) return art_z3_west_corridor;
    if (here == ZORK3_SOUTH_CORRIDOR) // cell 4 brings its bronze door to this corridor
        return z_global(ZORK3_ACTIVE_CELL) == 4 ? art_z3_south_corridor_bronze : art_z3_south_corridor;
    if (here == ZORK3_ROYAL_PUZZLE_ROOM) return art_z3_puzzle_room;
    if (here == ZORK3_LADDER_TOP) return art_z3_ladder_top;
    if (here == ZORK3_LADDER_BOTTOM) return art_z3_ladder_bottom;
    if (here == ZORK3_MINE_DEAD_END) return art_z3_mine_dead_end;
    if (here == ZORK3_SIDE_ROOM || here == ZORK3_SIDE_ROOM_ALT) return art_z3_side_room;
    if (here == ZORK3_UNDERWATER) return zork3_lake_roc_pending() ? art_z3_underwater_roc : art_z3_underwater;
    if (here == ZORK3_LAKE) return zork3_lake_roc_pending() ? art_z3_lake_roc : art_z3_lake_surface;
    if (here == ZORK3_WEST_SHORE) return art_z3_west_shore;
    if (here == ZORK3_SOUTH_SHORE) return art_z3_south_shore;
    if (here == ZORK3_AQUEDUCT) return art_z3_aqueduct;
    if (here == ZORK3_HIGH_ARCH)
        return z_global(ZORK3_AQUEDUCT_LINK_OPEN) ? art_z3_high_arch : art_z3_high_arch_broken;
    if (here == ZORK3_WATER_SLIDE)
        return z_global(ZORK3_AQUEDUCT_LINK_OPEN) ? art_z3_water_slide : art_z3_water_slide_broken;
    if (here == ZORK3_DAMP_PASSAGE) return art_z3_damp_passage;
    if (here == ZORK3_AQUEDUCT_VIEW)
        return z_global(ZORK3_AQUEDUCT_LINK_OPEN) ? art_z3_aqueduct_view : art_z3_aqueduct_view_broken;
    if (here == ZORK3_SCENIC_VISTA) return art_z3_scenic_vista;
    if (here == ZORK3_ROOM_8) return art_z2_room8;
    if (here == ZORK3_TECHNOLOGY_PAST) return art_z3_technology_unfinished;
    if (here == ZORK3_TECHNOLOGY_947) return art_z3_technology_open;
    if (here == ZORK3_TECHNOLOGY_PRESENT) return art_z3_technology_later;
    if (here == ZORK3_JEWEL_PAST) return art_z3_jewel_unfinished;
    // Once the ring is stolen in the past, the cage was never built and the story hides it.
    if (here == ZORK3_JEWEL_947 || here == ZORK3_JEWEL_PRESENT)
        return z_attr(ZORK3_STEEL_CAGE, ZORK3_ATTR_INVISIBLE) ? art_z3_jewel_unfinished : art_z3_jewel_museum;
    if (here == ZORK3_TREASURY) return art_z3_treasury;
    if (here == ZORK3_CRYSTAL_GROTTO) return art_z3_crystal_grotto;
    if (here == ZORK3_FOGGY_ROOM) return art_z3_foggy_room;
    if (here == ZORK3_GREAT_DOOR)
        return zork3_great_door_cleft_open() ? art_z3_great_door_cleft : art_z3_great_door;
    if (here == ZORK3_ENDLESS_STAIR) return art_z3_endless_stair;
    if (here == ZORK3_NORTH_CORRIDOR)
        return z_attr(ZORK3_CELL_DOOR, ATTR_OPEN) ? art_z3_marble_hall_prison_open : art_z3_marble_hall;
    if (here == ZORK3_BEAM_ROOM) return art_z3_beam_room;
    if (here == ZORK3_BUTTON_ROOM) return art_z3_button_room;
    if (here == ZORK3_TIMBER_ROOM) return art_z3_timber_room;
    if (here == ZORK3_PARAPET) return art_z3_parapet;
    if (here == ZORK3_PRISON_CELL)
        return z_attr(ZORK3_CELL_DOOR, ATTR_OPEN) ? art_z3_prison_cell_open : art_z3_prison_cell_closed;
    if (here == ZORK3_PRISON_CELL_ALT) return art_z3_prison_cell_bronze;   // "On the south wall is a bronze door"
    if (here == ZORK3_PRISON_CELL_ISOLATED) return art_z3_prison_cell_closed;
    if (here == ZORK3_PUZZLE_ENTRANCE || here == ZORK3_PUZZLE_ENTRANCE_ALT) return art_z3_royal_puzzle_entrance;
    if (here == ZORK3_ROYAL_HALL) return art_z3_royal_hall;
    if (text_equal(room, "Royal Hall")) return art_z3_royal_hall;
    if (text_equal(room, "Prison Cell")) return art_z3_prison_cell_closed;
    if (text_equal(room, "Narrow Room")) {
        const Color *narrow = art_z3_narrow_mirror;
        if (here == ZORK3_NARROW_GUARDIANS_EAST || here == ZORK3_NARROW_GUARDIANS_WEST)
            narrow = art_z3_narrow_mirror_guardians;
        else if (here == ZORK3_NARROW_STATUES_EAST || here == ZORK3_NARROW_STATUES_WEST)
            narrow = art_z3_narrow_mirror_guardians_north;
        if (here == ZORK3_NARROW_ROOM_51 || here == ZORK3_NARROW_GUARDIANS_WEST ||
            here == ZORK3_NARROW_STATUES_WEST || here == ZORK3_NARROW_ROOM_221) {
            if (narrow == art_z3_narrow_mirror_guardians)
                return art_z3_narrow_mirror_guardians_west;
            if (narrow == art_z3_narrow_mirror_guardians_north)
                return art_z3_narrow_mirror_guardians_north_west;
            return art_z3_narrow_mirror_west;
        }
        return narrow;
    }
    if (text_equal(room, "Endless Stair")) return art_stairway;
    if (text_equal(room, "Junction")) return art_junction;
    if (text_equal(room, "Technology Museum")) return art_technology_museum;
    if (text_equal(room, "Museum Entrance")) return art_museum_entrance;
    if (text_equal(room, "Inside Mirror")) return art_mirror_room_v2;
    if (text_equal(room, "Parapet")) return art_z3_parapet;
    if (text_equal(room, "Lake Shore")) return art_lake_shore;
    if (text_equal(room, "Jewel Room")) return art_jewel_room;
    if (text_equal(room, "Cliff Ledge")) return art_cliff_ledge_upper_shelf;
    if (text_equal(room, "Cliff")) return art_cliff_top;
    if (text_equal(room, "Cliff Base")) return art_cliff_base;
    if (text_equal(room, "Engravings Room")) return art_engravings;
    if (text_equal(room, "Land of Shadow")) return art_land_of_shadow;
    if (text_equal(room, "Dungeon Entrance")) return art_dungeon_entrance;
    if (text_equal(room, "Flathead Ocean"))
        return z_attr(ZORK3_VIKING_SHIP, ZORK3_ATTR_INVISIBLE) ? art_flathead_ocean : art_flathead_ship;
    return NULL;
}

static bool zork3_target_hidden(unsigned id, unsigned here) {
    // In the Engravings Room, the staircase exists only after the secret door
    // opens; before that, the target belongs to the carved wall and is misleading.
    if (id == ZORK3_STAIRS && here == ZORK3_ENGRAVINGS_ROOM && !z_attr(ZORK3_ENGRAVINGS_SECRET_DOOR, ATTR_OPEN))
        return true;
    // From the Button Room, the secret door is out of view at the top of the stairs.
    if (id == ZORK3_ENGRAVINGS_SECRET_DOOR && here == ZORK3_BUTTON_ROOM) return true;
    // In the Jewel Room, the time machine's seat is visually part of the
    // machine but the story parser explicitly says no seat is visible there.
    if (id == ZORK3_MACHINE_SEAT && here == ZORK3_JEWEL_PRESENT) return true;
    if (id == ZORK3_CLIFF_MAN && !zork3_cliff_man_visible()) return true;
    if (id == ZORK3_DUNGEON_MASTER_11 && here == ZORK3_DUNGEON_ENTRANCE) return true;
    // The Inside Mirror view lists the guardians locally but does not show them.
    if (id == ZORK3_GUARDIANS && here == ZORK3_MIRROR_INTERIOR) return true;
    // These narrow rooms are too far along the corridor for the story to mention them.
    if (id == ZORK3_GUARDIANS && (here == ZORK3_NARROW_ROOM_51 || here == ZORK3_NARROW_ROOM_119 ||
                                  here == ZORK3_NARROW_ROOM_178 || here == ZORK3_NARROW_ROOM_221))
        return true;
    // The North Corridor and Parapet local lists mention the prison-cell Master,
    // but the actor (object 1) is the only real presence there. When the actor is
    // absent the proxy is a stale mention, so don't offer "Dungeon Master" at all.
    // The cell views keep the proxy because he is outside the shut door there.
    return id == ZORK3_DUNGEON_MASTER_11 && (here == ZORK3_NORTH_CORRIDOR || here == ZORK3_PARAPET) &&
           z_parent(ZORK3_DUNGEON_MASTER_1) != here;
}

// Once the ring is stolen in the past, the cage is never built and the story
// hides it, but the bronze plaque it held is still here, fastened to a wall.
static unsigned zork3_target_kept(unsigned here) {
    bool jewel = here == ZORK3_JEWEL_947 || here == ZORK3_JEWEL_PRESENT;
    return jewel && z_attr(ZORK3_STEEL_CAGE, ZORK3_ATTR_INVISIBLE) ? ZORK3_BRONZE_PLAQUE : 0;
}

const StoryTargetRules zork3_targets = {
    .hidden = zork3_target_hidden,
    .kept = zork3_target_kept,
    // Zork III has both an actor and a room-local proxy for the Dungeon Master.
    .twin = {ZORK3_DUNGEON_MASTER_1, ZORK3_DUNGEON_MASTER_11},
    // The Royal Puzzle's walls are pushed by direction rather than by their objects.
    .wall_room = ZORK3_ROYAL_PUZZLE_ROOM,
    .walls = {ZORK3_NORTHERN_WALL_187, ZORK3_EASTERN_WALL_42, ZORK3_SOUTHERN_WALL_115, ZORK3_WESTERN_WALL_104},
};
