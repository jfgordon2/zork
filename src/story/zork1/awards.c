#include "rules.h"
#include "ids.h"
#include "../../chapter.h"

// Zork I's achievements: what each award watches for, and when a hidden
// one is far enough along to show in the list.

// Whether the reservoir was drained and the troll down before this command.
static bool award_dam_before, award_troll_down_before;

bool award_maze(unsigned room) {
    return award_room_named(room, "Maze") || room == ZORK1_DEAD_END_141 || room == ZORK1_DEAD_END_143 ||
        room == ZORK1_DEAD_END_147 || room == ZORK1_DEAD_END_153;
}

// Zork I's 19 treasures are the objects with both a trophy-case value
// (property 12) and a value for picking them up (property 13). Rooms have
// only the second; the sword and the broken egg and canary have only the first.
bool award_zork1_treasure(unsigned object) {
    const uint8_t *value;
    return z_property(object, ZORK1_CASE_VALUE, &value) && z_property(object, ZORK1_TAKE_VALUE, &value);
}

unsigned award_case_treasures(void) {
    unsigned count = 0;
    for (unsigned id = z_child(ZORK1_TROPHY_CASE); id; id = z_sibling(id)) count += award_zork1_treasure(id);
    return count;
}

// The boat leaves the Frigid River at Sandy Beach, the Shore, or either White
// Cliffs Beach; drifting back to Dam Base is not a crossing.
static bool award_frigid_river(unsigned room) {
    return room == ZORK1_FRIGID_RIVER_37 || room == ZORK1_FRIGID_RIVER_45 || room == ZORK1_FRIGID_RIVER_53 ||
        room == ZORK1_FRIGID_RIVER_174 || room == ZORK1_FRIGID_RIVER_182;
}

static bool award_river_landing(unsigned room) {
    return room == ZORK1_SANDY_BEACH || room == ZORK1_SHORE || room == ZORK1_WHITE_CLIFFS_SHORE ||
        room == ZORK1_WHITE_CLIFFS_BEACH;
}

// Out of the Maze needs real exploration: MAZE_ROOMS_TO_ESCAPE different maze
// rooms seen (in the saved visited map) before the player leaves.
unsigned award_maze_rooms_seen(const uint8_t visited[VISITED_BYTES]) {
    unsigned count = 0;
    for (unsigned room = 1; room <= z_object_count() && room < 256; room++)
        count += visited_has(visited, room) && award_maze(room);
    return count;
}

static uint16_t trophy_score_before;

uint16_t zork1_trophy_score_before(void) { return trophy_score_before; }

void zork1_award_before_turn(unsigned player_parent) {
    (void)player_parent;
    trophy_score_before = (uint16_t)z_global(Z_GLOBAL_SCORE);
    award_dam_before = z_global(ZORK1_RESERVOIR_DRAINED) != 0;
    award_state_before = z_attr(ZORK1_GRATING, ATTR_OPEN);
    // The troll can come round during the turn the player walks past him.
    award_troll_down_before = !z_parent(ZORK1_TROLL) || zork1_villain_unconscious(ZORK1_TROLL);
}

void zork1_award_turn(const AwardTurn *turn, const uint8_t visited[VISITED_BYTES], uint8_t *notes) {
    (void)notes;
    unsigned before = turn->before;
    unsigned after = turn->after;
    const char *response = turn->response;
    bool victory = turn->victory;
    bool latch_command = turn->latch_command;
    const uint8_t *sound_state_before = turn->carried_before;
    unsigned player = chapters[0].player;
    unsigned parent = z_parent(player);
    bool moved = before != after;
    bool lit = !story_dark(0);
    if (moved && after == ZORK1_CELLAR) award_unlock(Z1_DOWN_THE_TRAP_DOOR);
    if (text_has(response, "WELCOME TO ZORK!") &&
        text_has(response, "ZORK is a game of adventure")) award_unlock(Z1_A_NOTE_FROM_HOME);
    if ((before == ZORK1_GRATING_CLEARING || before == ZORK1_GRATING_ROOM) && z_attr(ZORK1_GRATING, ATTR_OPEN) &&
        !award_state_before) award_unlock(Z1_GRATE_EXPECTATIONS);
    // Either story solution quiets the Loud Room (ECHO, or a drained reservoir with the
    // gates closed); taking the bar there is the shared outcome.
    if (before == ZORK1_LOUD_ROOM && !latch_command && z_parent(ZORK1_PLATINUM_BAR) == player &&
        !(sound_state_before[ZORK1_PLATINUM_BAR >> 3] & (1u << (ZORK1_PLATINUM_BAR & 7))))
        award_unlock(Z1_SOUND_INVESTMENT);
    if (before == ZORK1_LIVING_ROOM && after == before && z_global(Z_GLOBAL_SCORE) > trophy_score_before) {
        for (unsigned id = z_child(ZORK1_TROPHY_CASE); id; id = z_sibling(id)) {
            if (!latch_command && (sound_state_before[id >> 3] & (1u << (id & 7)))) {
                award_unlock(Z1_A_PLACE_FOR_TREASURE);
                break;
            }
        }
    }
    if (z_global(ZORK1_RESERVOIR_DRAINED) && z_global(ZORK1_SLUICES_OPEN) && !award_dam_before)
        award_unlock(Z1_DAM_ENGINEER);
    if (moved && parent == ZORK1_MAGIC_BOAT && award_frigid_river(before) && award_river_landing(after))
        award_unlock(Z1_RIVERWISE);
    if ((before == ZORK1_FALLS && after == ZORK1_RAINBOW_END) ||
        (before == ZORK1_RAINBOW_END && after == ZORK1_FALLS))
        award_unlock(Z1_THE_RAINBOW_ROAD);
    if (moved && lit && award_maze(before) && !award_maze(after) &&
        award_maze_rooms_seen(visited) >= MAZE_ROOMS_TO_ESCAPE) award_unlock(Z1_OUT_OF_THE_MAZE);
    if (lit && (text_has(response, "golden clockwork canary") ||
                text_has(response, "The canary chirps"))) award_attempt |= Z1_SAW_CANARY;
    if (text_has(response, "The canary chirps") && text_has(response, "lovely songbird"))
        award_unlock(Z1_CANARY_IN_A_COAL_MINE);
    if (before == ZORK1_TROLL_ROOM && moved && after != ZORK1_CELLAR &&
        (award_troll_down_before || !z_parent(ZORK1_TROLL) || zork1_villain_unconscious(ZORK1_TROLL)))
        award_unlock(Z1_A_TOLL_PAID);
    if (text_has(response, "unexpected generosity") && text_has(response, "The thief"))
        award_unlock(Z1_A_SHINY_DISTRACTION);
    // Any treasure picked up in the lair counts, not only the chalice.
    if (before == ZORK1_TREASURE_ROOM && !latch_command) {
        for (unsigned id = z_child(player); id; id = z_sibling(id)) {
            if (award_zork1_treasure(id) && !(sound_state_before[id >> 3] & (1u << (id & 7)))) {
                award_unlock(Z1_THE_THIEF_S_CACHE);
                break;
            }
        }
    }
    if (before == ZORK1_HADES_GATE &&
        text_has(response, "the spirits, sensing a greater power, flee through the walls"))
        award_unlock(Z1_BELL_BOOK_AND_CANDLE);
    if (before == ZORK1_LAND_OF_THE_DEAD && after == ZORK1_HADES_GATE) award_attempt |= Z1_RETURNED_TO_HADES_GATE;
    if (before == ZORK1_HADES_GATE && moved && after != ZORK1_LAND_OF_THE_DEAD &&
        (award_attempt & Z1_RETURNED_TO_HADES_GATE))
        award_unlock(Z1_BACK_FROM_THE_UNDERWORLD);
    if (before == ZORK1_CYCLOPS_ROOM && zork1_cyclops_clue_read() && z_global(ZORK1_CYCLOPS_FLED) &&
        text_has(response, "flees the room by knocking down the wall")) award_unlock(Z1_THE_ALTARS_LESSON);
    if ((before == ZORK1_LIVING_ROOM && after == before && z_global(Z_GLOBAL_SCORE) == 350 &&
         z_global(Z_GLOBAL_SCORE) > trophy_score_before) || victory) award_unlock(Z1_THE_FULL_COLLECTION);
    if (victory && z_global(Z_GLOBAL_SCORE) == 350) award_unlock(Z1_350_POINTS);
}

bool zork1_award_hinted(unsigned id, const uint8_t visited[VISITED_BYTES], unsigned notes, unsigned room) {
    (void)notes;
    (void)room;
    switch (id) {
        case Z1_THE_RAINBOW_ROAD: return visited_has(visited, ZORK1_FALLS) || visited_has(visited, ZORK1_RAINBOW_END);
        case Z1_SOUND_INVESTMENT: return visited_has(visited, ZORK1_LOUD_ROOM);
        case Z1_BELL_BOOK_AND_CANDLE: return visited_has(visited, ZORK1_HADES_GATE);
        case Z1_THE_FULL_COLLECTION: return award_case_treasures() >= ZORK1_FULL_COLLECTION_HINT;
        case Z1_CANARY_IN_A_COAL_MINE: return (award_attempt & Z1_SAW_CANARY) != 0;
        case Z1_A_SHINY_DISTRACTION: case Z1_THE_THIEF_S_CACHE: return visited_has(visited, ZORK1_TREASURE_ROOM);
        case Z1_BACK_FROM_THE_UNDERWORLD: return visited_has(visited, ZORK1_LAND_OF_THE_DEAD);
        case Z1_THE_ALTARS_LESSON: return zork1_cyclops_clue_read();
        default: return false;
    }
}

// The Altar's Lesson shows once its clue is read, so say so before it is earned.
const char *zork1_award_status(unsigned id) {
    return id == Z1_THE_ALTARS_LESSON ? "Clue found" : NULL;
}
