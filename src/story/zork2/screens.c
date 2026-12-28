#include "rules.h"
#include "ids.h"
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
    return room == ZORK2_LOW_ROOM && !carousel_stopped(1) && direction != GRAPH_DIR_EAST &&
           direction != GRAPH_DIR_SOUTHEAST && direction != GRAPH_DIR_OUT;
}

static const char *zork2_path_hint(unsigned room) {
    return room == ZORK2_LOW_ROOM && carousel_stopped(1) ? "Directions scrambled" : NULL;
}

static const char *zork2_movement_cue(unsigned room, unsigned direction, bool dark) {
    if ((room == ZORK2_CRYPT && direction == GRAPH_DIR_SOUTH && z_attr(ZORK2_CRYPT_SECRET_DOOR, ATTR_OPEN)) ||
        ((room == ZORK2_NARROW_LEDGE || room == ZORK2_WIDE_LEDGE) && direction == GRAPH_DIR_WEST &&
         zork2_volcano_escape_open()))
        return "One-way descent";
    if (dark) return NULL;
    if (room == ZORK2_TINY_ROOM && direction == GRAPH_DIR_DOWN) return "Climb down";
    if (room == ZORK2_LEDGE_IN_RAVINE && direction == GRAPH_DIR_UP) return "Climb up";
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
            if (escape) *escape = GRAPH_DIR_NORTH;
            return "Fuse lit - go N";
        }
    }
    return NULL;
}

const char wide_ledge_warning_text[] = "Ledge unstable";

static const char *zork2_unsteady_ground(unsigned room) {
    return room == ZORK2_WIDE_LEDGE && zork2_wide_ledge_collapse_pending() ? wide_ledge_warning_text : NULL;
}

// Passages the map draws in a fixed direction, whichever way they were walked.
static const MapPassage zork2_map_passages[] = {
    {ZORK2_TINY_ROOM, ZORK2_DREARY_ROOM, 0},       // Tiny Room to Dreary Room.
    {ZORK2_COBWEBBY_CORRIDOR, ZORK2_LAVA_TUBE, 0}, // Cobwebby Corridor to Lava Tube.
    {ZORK2_LOW_ROOM, ZORK2_MACHINE_ROOM, 1},
    {ZORK2_LOW_ROOM, ZORK2_TEA_ROOM, 5},
    {ZORK2_DEPOSITORY, ZORK2_EAST_TELLER, 1},
    {ZORK2_DEPOSITORY, ZORK2_WEST_TELLER, 3},
};

// Small areas with steady geography, drawn the same way however they are explored.
static const WorldPatternRoom zork2_map_patterns[] = {
    // The bank: viewing rooms above the tellers, the Chairman's Office (49) and
    // Bank Entrance (92) below the Safety Depository.
    {0, ZORK2_DEPOSITORY, 0, 0}, {0, ZORK2_WEST_TELLER, -1, 0}, {0, ZORK2_EAST_TELLER, 1, 0},
    {0, ZORK2_WEST_VIEWING_ROOM, -1, -1}, {0, ZORK2_EAST_VIEWING_ROOM, 1, -1}, {0, ZORK2_CHAIRMANS_OFFICE, 0, 1},
    {0, ZORK2_BANK_ENTRANCE, 0, 2},
};

static const char *zork2_transfer_label(const GraphEdge *edge) {
    if (bank_portal(1, edge->from, edge->to)) return "Past portal";
    if (banker_escort(1, edge->from, edge->to)) return "Past banker escort";
    if (cage_transfer(1, edge->from, edge->to))
        return edge->from == ZORK2_GAS_CAGE ? "Past cage rescue" : "Past cage trap";
    return NULL;
}

static const PathBlocker zork2_path_blockers[] = {
    {ZORK2_DRAGON_ROOM, ZORK2_DRAGON, PATH_BIT(GRAPH_DIR_NORTH) | PATH_BIT(GRAPH_DIR_IN), "Dragon"},
    {ZORK2_CERBERUS_ROOM, ZORK2_CERBERUS, PATH_BIT(GRAPH_DIR_EAST) | PATH_BIT(GRAPH_DIR_IN), "Huge dog"},
    {ZORK2_ICE_ROOM, ZORK2_GLACIER, PATH_BIT(GRAPH_DIR_WEST), "Ice"},
    {ZORK2_MENHIR_ROOM, ZORK2_MENHIR_84, PATH_BIT(GRAPH_DIR_SOUTHWEST), "Menhir"},
};

// A moored balloon keeps a player sitting in its basket from going anywhere.
static const char *zork2_path_refusal(unsigned room, unsigned direction) {
    (void)direction;
    bool ledge = room == ZORK2_NARROW_LEDGE || room == ZORK2_WIDE_LEDGE;
    return ledge && z_global(ZORK2_BALLOON_TIED) &&
           z_parent(chapters[1].player) == ZORK2_BALLOON ? "Tied" : NULL;
}

const StoryScreens zork2_screens = {
    .path_refusal = zork2_path_refusal,
    .path_blockers = zork2_path_blockers,
    .path_blocker_count = sizeof zork2_path_blockers / sizeof *zork2_path_blockers,
    .won_title = "Zork II complete",
    .lost_title = "Zork II ended",
    .dark_scene = zork2_dark_scene,
    .animation_stage = zork2_animation_stage,
    .room_label = zork2_room_label,
    .map_first_room = ZORK2_INSIDE_THE_BARROW,
    .map_hub_room = ZORK2_CAROUSEL,
    .map_patterns = {zork2_map_patterns, sizeof zork2_map_patterns / sizeof *zork2_map_patterns},
    .map_passages = zork2_map_passages,
    .map_passage_count = sizeof zork2_map_passages / sizeof *zork2_map_passages,
    .scrambled_room = zork2_scrambled_room,
    .transfer_label = zork2_transfer_label,
    .path_hidden = zork2_path_hidden,
    .path_hint = zork2_path_hint,
    .movement_cue = zork2_movement_cue,
    .hazard = zork2_hazard,
    .unsteady_ground = zork2_unsteady_ground,
};
