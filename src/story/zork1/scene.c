#include "rules.h"
#include "ids.h"
#include "../../chapter.h"
#include "../../scenes.h"

// Zork I's room backgrounds, and the story state they and other screens read.

bool zork1_barrow_finished(void) {
    // Release 119 enters a separate end-of-game prompt without changing HERE.
    if (z_global(Z_GLOBAL_LOCATION) != ZORK1_STONE_BARROW_244) return false;
    unsigned pc = z_resume().pc;
    return pc == 0x74ba || pc == 0x74f6;
}

bool zork1_villain_unconscious(unsigned object) {
    const uint8_t *strength;
    // Release 119 stores STRENGTH as a signed word in property 7.
    return z_property(object, ZORK1_STRENGTH, &strength) == 2 && (strength[0] & 0x80);
}

static const Color *zork1_living_room(void) {
    bool shortcut = z_global(ZORK1_CYCLOPS_FLED) != 0;  // CYCLOPS-FLED
    if (z_attr(ZORK1_TRAP_DOOR, ZORK1_ATTR_INVISIBLE)) return shortcut ? art_z1_living_shortcut : art_living;
    if (z_attr(ZORK1_TRAP_DOOR, ATTR_OPEN)) return shortcut ? art_z1_hatch_open_shortcut : art_z1_hatch_open;
    return shortcut ? art_z1_living_moved_shortcut : art_living_moved;
}

static const Color *zork1_dam_scene(unsigned room) {
    bool low = z_global(ZORK1_RESERVOIR_DRAINED) != 0;
    bool sluices = z_global(ZORK1_SLUICES_OPEN) != 0;
    if (room == ZORK1_DAM) {
        if (low) return sluices ? art_z1_dam_low : art_z1_dam_refill;
        return sluices ? art_z1_dam_open : art_dam;
    }
    if (room == ZORK1_RESERVOIR_SOUTH) return low ? art_z1_reservoir_south_dry : art_z1_reservoir_south;
    return low ? art_z1_reservoir_drained : art_z1_reservoir_north;
}

static const Color *zork1_location_art(void) {
    unsigned room = z_global(Z_GLOBAL_LOCATION);
    switch (room) {
        case ZORK1_COAL_MINE_3: case ZORK1_COAL_MINE_90: case ZORK1_COAL_MINE_112: case ZORK1_COAL_MINE_173:
            return art_z1_coal_mine;
        case ZORK1_ROCKY_LEDGE: return art_z1_rocky_ledge;
        case ZORK1_DAMP_CAVE: return art_z1_damp_cave;
        case ZORK1_MAZE_19: case ZORK1_MAZE_34: case ZORK1_MAZE_42: case ZORK1_MAZE_50: case ZORK1_MAZE_51:
        case ZORK1_MAZE_54: case ZORK1_MAZE_81: case ZORK1_MAZE_ENTRANCE: case ZORK1_MAZE_134:
        case ZORK1_MAZE_152: case ZORK1_MAZE_158: case ZORK1_MAZE_161: case ZORK1_MAZE_170: case ZORK1_MAZE_193:
        case ZORK1_MAZE_218: return art_z1_maze;
        case ZORK1_DEAD_END_141: case ZORK1_DEAD_END_143: case ZORK1_DEAD_END_147: case ZORK1_DEAD_END_153:
            return art_z1_maze_dead_end;
        case ZORK1_TINY_CAVE: case ZORK1_CAVE_BELOW_ALTAR: return art_z1_tiny_cave;
        case ZORK1_ENGRAVINGS_CAVE: return art_z1_engraving_cave;
        case ZORK1_CANYON_BOTTOM: return art_z1_canyon_bottom;
        case ZORK1_CHASM: return art_z1_chasm_south;
        case ZORK1_EAST_WEST_PASSAGE: return art_z1_east_west_passage;
        case ZORK1_COLD_PASSAGE: return art_z1_cold_passage;
        case ZORK1_TWISTING_PASSAGE: return art_z1_twisting_passage;
        case ZORK1_WINDING_PASSAGE: return art_z1_winding_passage;
        case ZORK1_CLEARING_128: return art_z1_clearing;
        case ZORK1_SANDY_CAVE:
            switch (z_global(ZORK1_DIG_DEPTH)) {
                case 0: return art_z1_sand_shallow;
                case 1: return art_z1_sand_deep;
                case 2: case 3: return art_z1_sand_pit; // Fourth dig exposes the separate scarab.
                default: return art_z1_sandy_cave;
            }
        case ZORK1_NORTH_SOUTH_PASSAGE: return art_z1_north_south_passage;
        case ZORK1_MINE_ENTRANCE: return art_z1_mine_entrance;
        case ZORK1_NARROW_PASSAGE: return art_z1_narrow_passage;
        case ZORK1_BAT_ROOM: return art_z1_bat_room;
        case ZORK1_EAST_OF_CHASM: return art_z1_chasm_east;
        case ZORK1_TEMPLE: return art_z1_temple;
        case ZORK1_TIMBER_ROOM: return art_z3_timber_room;
        case ZORK1_UP_A_TREE: return art_z1_tree_canopy;
        case ZORK1_DOME_ROOM: return art_z1_dome;
        case ZORK1_LADDER_TOP: return art_z1_ladder_top;
        case ZORK1_TORCH_ROOM: return art_z1_torch_room;
        case ZORK1_ROUND_ROOM: return art_z1_round_room;
        case ZORK1_SLIDE_ROOM: return art_z1_slide_room;
        case ZORK1_KITCHEN: return z_attr(ZORK1_KITCHEN_WINDOW, ATTR_OPEN) ? art_kitchen : art_z1_kitchen_shut;
        case ZORK1_SANDY_BEACH: return art_z1_sandy_beach;
        case ZORK1_CELLAR: return z_attr(ZORK1_TRAP_DOOR, ATTR_OPEN) ? art_z1_cellar_hatch_open : art_z1_cellar_hatch;
        case ZORK1_FRIGID_RIVER_37:
        case ZORK1_DAM_BASE:
            // Water comes over a full dam or through its open gates, so its face
            // is only dry while a drained reservoir refills behind closed gates.
            return z_global(ZORK1_RESERVOIR_DRAINED) && !z_global(ZORK1_SLUICES_OPEN) ? art_z1_dam_base_dry
                                                                                      : art_z1_dam_base;
        case ZORK1_SHORE: return art_z1_shore;
        case ZORK1_FRIGID_RIVER_45: return art_z1_river_valley;
        case ZORK1_STREAM_VIEW: return art_z1_stream_view;
        case ZORK1_STREAM: return art_z1_stream;
        case ZORK1_GAS_ROOM: return art_z1_gas_room;
        case ZORK1_FRIGID_RIVER_53: return art_z1_river_rapids;
        case ZORK1_LADDER_BOTTOM: return art_z1_ladder_bottom;
        case ZORK1_LIVING_ROOM: return zork1_living_room();
        case ZORK1_CYCLOPS_ROOM:
            return z_global(ZORK1_CYCLOPS_FLED) ? art_z1_cyclops_fled : art_cyclops_room;
        case ZORK1_BEHIND_HOUSE: return z_attr(ZORK1_KITCHEN_WINDOW, ATTR_OPEN) ? art_z1_rear_open : art_rear;
        case ZORK1_MACHINE_ROOM:
            return z_attr(ZORK1_MACHINE, ATTR_OPEN) ? art_z1_machine_room_open : art_z1_machine_room;
        case ZORK1_SMELLY_ROOM: return art_z1_smelly_room;
        case ZORK1_RESERVOIR:
        case ZORK1_RESERVOIR_SOUTH:
        case ZORK1_DAM:
        case ZORK1_RESERVOIR_NORTH: return zork1_dam_scene(room);
        // Both Mirror Room descriptions are identical and place the same
        // enormous mirror on the south wall. Reuse one construction so the
        // duplicated route rooms do not change stone/palette between visits.
        case ZORK1_MIRROR_NORTH:
        case ZORK1_MIRROR_SOUTH:
            return z_global(ZORK1_MIRROR_BROKEN) ? art_z1_mirror_broken : art_z1_mirror_north;
        case ZORK1_STRANGE_PASSAGE: return art_z1_strange_passage;
        case ZORK1_DAM_LOBBY: return art_z1_dam_lobby;
        case ZORK1_GALLERY: return art_z1_gallery;
        case ZORK1_DEEP_CANYON: return art_z1_deep_canyon;
        case ZORK1_FOREST_167: return art_z1_forest167;
        case ZORK1_STUDIO: return art_z1_studio;
        case ZORK1_ALTAR: return art_z1_altar;
        case ZORK1_DEAD_END_156: return art_z1_mine_dead_end;
        case ZORK1_GRATING_CLEARING:
            if (z_attr(ZORK1_GRATING, ATTR_OPEN)) return art_z1_grate_clearing_open;
            if (z_attr(ZORK1_GRATING, ZORK1_ATTR_INVISIBLE) && z_parent(ZORK1_PILE_OF_LEAVES) == ZORK1_GRATING_CLEARING)
                return art_z1_grate_clearing_leaves;
            return art_z1_grate_clearing;
        case ZORK1_SQUEAKY_ROOM: return art_z1_squeaky_room;
        case ZORK1_WHITE_CLIFFS_SHORE: return art_z1_white_cliffs_south;
        case ZORK1_WHITE_CLIFFS_BEACH: return art_z1_white_cliffs;
        case ZORK1_FRIGID_RIVER_174: return art_z1_river_bend;
        case ZORK1_FRIGID_RIVER_182: return art_z1_river_beach;
        case ZORK1_FOREST_PATH: return zork1_songbird_visible() ? art_z1_forest_songbird : art_z1_forest_path;
        case ZORK1_ATTIC: return art_z1_attic;
        case ZORK1_FALLS:
            return z_global(ZORK1_RAINBOW_SOLID) ? art_z1_falls_solid : art_aragain_falls;
        case ZORK1_RAINBOW_END:
            return z_global(ZORK1_RAINBOW_SOLID) ? art_z1_rainbow_end_solid : art_end_of_rainbow;
        case ZORK1_RAINBOW: return art_z1_rainbow_top;
        case ZORK1_LOUD_ROOM: return art_z1_loud_room;
        case ZORK1_GRATING_ROOM:
            return z_attr(ZORK1_GRATING, ATTR_OPEN) ? art_z1_grate_cellar_open : art_z1_grate_cellar;
        case ZORK1_MAINTENANCE_ROOM: return art_z1_maintenance;
        case ZORK1_STONE_BARROW_244: return zork1_barrow_finished() ? art_z1_barrow_inside : art_z1_barrow_outside;
        case ZORK1_SHAFT_ROOM: return art_z1_shaft;
        case ZORK1_DRAFTY_ROOM: return art_z1_shaft_bottom;
        default: return NULL;
    }
}

const Color *zork1_scene(const char *room) {
    const Color *art = zork1_location_art();
    if (art) return art;
    static const struct { const char *name; const Color *image; } illustrated[] = {
        {"West of House", art_west}, {"North of House", art_north}, {"South of House", art_south},
        {"The Troll Room", art_troll_room},
        {"Canyon View", art_canyon}, {"Egyptian Room", art_egyptian},
        {"Treasure Room", art_treasure_room}, {"Atlantis Room", art_atlantis}, {"Bat Room", art_z1_bat_room},
        {"Cyclops Room", art_cyclops_room}, {"Entrance to Hades", art_hades},
        {"Land of the Dead", art_hades_inside},
    };
    for (unsigned i = 0; i < sizeof(illustrated) / sizeof(illustrated[0]); i++)
        if (text_equal(room, illustrated[i].name)) return illustrated[i].image;
    return NULL;
}

static bool zork1_target_hidden(unsigned id, unsigned here) {
    // The staircase is only exposed after the living-room trap door is
    // opened. Before that, the rug or closed hatch covers the stairs entirely.
    if (id == ZORK1_STAIRS && here == ZORK1_LIVING_ROOM && !z_attr(ZORK1_TRAP_DOOR, ATTR_OPEN)) return true;
    // The Chasm description has a crack and paths, but no stairs. Reservoir
    // North's view faces south across the basin while its stairs leave north,
    // behind the camera. Keep both routes in Paths without a false scene target.
    if (id == ZORK1_STAIRS && (here == ZORK1_CHASM || here == ZORK1_RESERVOIR_NORTH)) return true;
    return id == ZORK1_TROLL && zork1_troll_disappeared();
}

const StoryTargetRules zork1_targets = {.hidden = zork1_target_hidden};
