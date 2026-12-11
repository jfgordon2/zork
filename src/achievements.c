#include "achievements.h"
#include "chapter.h"
#include "visual_state.h"

_Static_assert(AWARD_COUNT == CHAPTERS * AWARDS_PER_CHAPTER && AWARD_COUNT == 57,
               "achievement catalog does not match the SRAM layout");

uint8_t award_ledger[ACHIEVEMENT_LEDGER_BYTES], award_attempt;
unsigned award_notice, award_notice_frames;
// Story state from just before the current command, for awards that need a change.
static bool award_state_before, award_dam_before, award_troll_down_before;

const AwardInfo awards[AWARD_COUNT] = {
#define ACH(id, name, description, public) [id] = {name, description, public},
#include "achievement_catalog.def"
#undef ACH
};

bool award_earned(unsigned id) {
    return (award_ledger[id / 8] & (1u << (id % 8))) != 0;
}

unsigned award_new(void) {
    unsigned marker = award_ledger[7];
    unsigned id = (marker >> 1) & 63;
    return (marker & 128) && id && id <= AWARD_COUNT ? id - 1 : AWARD_COUNT;
}

void award_unlock(Award id) {
    if (award_earned(id)) return;
    award_ledger[id / 8] |= 1u << (id % 8);
    award_ledger[7] = (award_ledger[7] & 1) | ((id + 1) << 1) | 128;
    award_notice = id;
    award_notice_frames = AWARD_NOTICE_FRAMES;
}

bool award_clear_unread(unsigned chapter) {
    unsigned id = award_new();
    if (id == AWARD_COUNT || id / AWARDS_PER_CHAPTER != chapter) return false;
    award_ledger[7] &= 127;
    return true;
}

void award_forget_all(void) {
    for (unsigned i = 0; i < sizeof award_ledger; i++) award_ledger[i] = 0;
    award_notice_frames = 0;
}

unsigned award_unlocked_count(unsigned chapter) {
    unsigned first = chapter * AWARDS_PER_CHAPTER, count = 0;
    for (unsigned i = first; i < first + AWARDS_PER_CHAPTER; i++) count += award_earned(i);
    return count;
}

unsigned award_total_unlocked(void) {
    unsigned total = 0;
    for (unsigned chapter = 0; chapter < CHAPTERS; chapter++) total += award_unlocked_count(chapter);
    return total;
}

static bool award_room_named(unsigned room, const char *name) {
    char actual[Z_NAME_MAX];
    z_name(room, actual, sizeof(actual));
    return text_equal(actual, name);
}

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

static bool award_bank(unsigned room) {
    switch (room) {
        case ZORK2_VAULT: case ZORK2_CHAIRMANS_OFFICE: case ZORK2_BANK_SMALL_ROOM: case ZORK2_BANK_ENTRANCE:
        case ZORK2_EAST_VIEWING_ROOM: case ZORK2_WEST_TELLER: case ZORK2_DEPOSITORY: case ZORK2_WEST_VIEWING_ROOM:
        case ZORK2_EAST_TELLER:
            return true;
        default: return false;
    }
}

bool award_hinted(unsigned id, const uint8_t visited[VISITED_BYTES], unsigned room) {
    switch (id) {
        case Z1_THE_RAINBOW_ROAD: return visited_has(visited, ZORK1_FALLS) || visited_has(visited, ZORK1_RAINBOW_END);
        case Z1_SOUND_INVESTMENT: return visited_has(visited, ZORK1_LOUD_ROOM);
        case Z1_BELL_BOOK_AND_CANDLE: return visited_has(visited, ZORK1_HADES_GATE);
        case Z1_THE_FULL_COLLECTION: return award_case_treasures() >= ZORK1_FULL_COLLECTION_HINT;
        case Z1_CANARY_IN_A_COAL_MINE: return (award_attempt & Z1_SAW_CANARY) != 0;
        case Z1_A_SHINY_DISTRACTION: case Z1_THE_THIEF_S_CACHE: return visited_has(visited, ZORK1_TREASURE_ROOM);
        case Z1_BACK_FROM_THE_UNDERWORLD: return visited_has(visited, ZORK1_LAND_OF_THE_DEAD);
        case Z1_THE_ALTARS_LESSON: return visual_state_cyclops_clue_read();
        case Z2_SPELL_LEARNER: return visual_state_wizard_spells() != 0;
        case Z2_SPELLBOOK_IN_PRACTICE:
            return visual_state_wizard_spells() != 0 || visited_has(visited, ZORK2_WHITE_BOOK);
        case Z2_SWEET_TALK: return visited_has(visited, ZORK2_GUARDED_ROOM);
        case Z2_ROBOT_WRANGLER: return visited_has(visited, ZORK2_LOW_ROOM);
        case Z2_A_MATTER_OF_SCALE:
            return visited_has(visited, ZORK2_POSTS_ROOM) || visited_has(visited, ZORK2_POOL_ROOM);
        case Z2_THE_RIGHT_ANSWER: return visited_has(visited, ZORK2_RIDDLE_ROOM);
        case Z2_WELL_TRAVELED: return visited_has(visited, ZORK2_CIRCULAR_ROOM);
        case Z2_THE_BANK_JOB: return visited_has(visited, ZORK2_BANK_ENTRANCE);
        case Z2_SAFE_DEPOSIT: return award_earned(Z2_THE_BANK_JOB);
        case Z2_HOT_AIR: return visited_has(visited, ZORK2_VOLCANO_BOTTOM);
        case Z2_A_SAFE_LANDING: return award_earned(Z2_HOT_AIR);
        case Z2_THE_DRAGON_OUTWITTED: return visited_has(visited, ZORK2_DRAGON_ROOM);
        case Z2_A_ROYAL_AUDIENCE: return visited_has(visited, ZORK2_DRAGONS_LAIR);
        case Z2_FRIEND_OF_THE_WATCHDOG: return visited_has(visited, ZORK2_CERBERUS_ROOM);
        case Z2_THE_SECRET_DOOR: return visited_has(visited, ZORK2_CRYPT) || visited_has(visited, ZORK2_MARBLE_HALL);
        case Z2_A_DEMON_S_BARGAIN: return (award_attempt & Z2_MET_DEMON) != 0;
        case Z3_A_HELPING_HAND:
            return visited_has(visited, ZORK3_OLD_MAN) ||
                   (room == ZORK3_ENGRAVINGS_ROOM && z_parent(ZORK3_OLD_MAN) == room);
        case Z3_LAKE_DIVER: return visited_has(visited, ZORK3_LAKE);
        case Z3_A_CAN_DO_ATTITUDE:
            return visited_has(visited, ZORK3_UNDERWATER) && z_parent(ZORK3_GRUE_REPELLENT) == ZORK3_UNDERWATER;
        case Z3_TIME_TRAVELER: case Z3_THREE_TIMES_THE_VIEW: return award_earned(Z3_MUSEUM_MEMBER);
        case Z3_MUSEUM_S_MESSAGE: case Z3_A_RING_THROUGH_TIME: return award_earned(Z3_MUSEUM_MEMBER);
        case Z3_A_ROYAL_MOVE: return visited_has(visited, ZORK3_ROYAL_PUZZLE_ROOM);
        case Z3_SIDE_ROOM_TOURIST:
            return visited_has(visited, ZORK3_PUZZLE_ENTRANCE) || visited_has(visited, ZORK3_PUZZLE_ENTRANCE_ALT);
        case Z3_THROUGH_THE_LOOKING_GLASS: case Z3_SHORT_POLE_LONG_WAY: case Z3_A_NARROW_ESCAPE:
            return visited_has(visited, ZORK3_MIRROR_INTERIOR);
        case Z3_THE_GUARDIANS_SECRET:
            return visited_has(visited, ZORK3_GUARDIANS_SOUTH) || visited_has(visited, ZORK3_GUARDIANS_NORTH);
        case Z3_THE_HIDDEN_WAY: return award_earned(Z3_A_HELPING_HAND);
        case Z3_PRISON_BREAK:
            return visited_has(visited, ZORK3_PRISON_CELL) || visited_has(visited, ZORK3_PRISON_CELL_ALT);
        case Z3_THE_FINAL_DOOR: return visited_has(visited, ZORK3_PRISON_CELL_ALT);
        default: return false;
    }
}

void award_before_turn(unsigned chapter, unsigned player_parent) {
    if (chapter == 0) {
        award_dam_before = z_global(ZORK1_RESERVOIR_DRAINED) != 0;
        award_state_before = z_attr(ZORK1_GRATING, ATTR_OPEN);
        // The troll can come round during the turn the player walks past him.
        award_troll_down_before = !z_parent(ZORK1_TROLL) || zork1_villain_unconscious(ZORK1_TROLL);
    } else if (chapter == 1) award_state_before = player_parent == ZORK2_BALLOON;
    else award_state_before = z_parent(ZORK3_GRUE_REPELLENT) == chapters[2].player;
}

bool award_story_turn(const AwardTurn *turn, uint8_t visited[VISITED_BYTES]) {
    unsigned chapter = turn->chapter, before = turn->before, after = turn->after;
    const char *response = turn->response;
    uint16_t previous_spells = turn->previous_spells, trophy_score_before = turn->trophy_score_before;
    bool victory = turn->victory, latch_command = turn->latch_command;
    const uint8_t *sound_state_before = turn->carried_before;
    if (!before || turn->restored || text_has(response, "You have died")) return false;
    unsigned player = chapters[chapter].player;
    unsigned parent = z_parent(player);
    bool moved = before != after;
    bool lit = !story_dark(chapter);
    if (chapter == 0) {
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
        if (before == ZORK1_CYCLOPS_ROOM && visual_state_cyclops_clue_read() && z_global(ZORK1_CYCLOPS_FLED) &&
            text_has(response, "flees the room by knocking down the wall")) award_unlock(Z1_THE_ALTARS_LESSON);
        if ((before == ZORK1_LIVING_ROOM && after == before && z_global(Z_GLOBAL_SCORE) == 350 &&
             z_global(Z_GLOBAL_SCORE) > trophy_score_before) || victory) award_unlock(Z1_THE_FULL_COLLECTION);
        if (victory && z_global(Z_GLOBAL_SCORE) == 350) award_unlock(Z1_350_POINTS);
    } else if (chapter == 1) {
        if (text_has(response, "The Wizard appears, floating nonchalantly") ||
            text_has(response, "The Wizard draws forth his wand")) award_unlock(Z2_A_WIZARD_APPEARS);
        if (visual_state_wizard_spells() != previous_spells) award_unlock(Z2_SPELL_LEARNER);
        if (((previous_spells & (1u << 1)) || visited_has(visited, ZORK2_WHITE_BOOK)) &&
            text_has(response, "The menhir floats majestically into the air")) award_unlock(Z2_SPELLBOOK_IN_PRACTICE);
        if (before == ZORK2_GUARDED_ROOM && text_has(response, "guardian greedily wolfs down the candy"))
            award_unlock(Z2_SWEET_TALK);
        if (before == ZORK2_GAS_CAGE && after == ZORK2_DINGY_CLOSET && text_has(response, "cage shakes and is hurled"))
            award_attempt |= Z2_CAGE_FREED;
        if (before == ZORK2_MACHINE_ROOM && (award_attempt & Z2_CAGE_FREED) &&
            text_has(response, "Whirr, buzz, click!") &&
            (text_has(response, "A dull thump is heard in the distance.") ||
             text_has(response, "The whirring increases in intensity."))) award_unlock(Z2_ROBOT_WRANGLER);
        if (before == ZORK2_TEA_ROOM && after == ZORK2_POSTS_ROOM &&
            text_has(response, "room appears to have become very large"))
            award_attempt |= Z2_SHRUNK;
        if (after == ZORK2_TEA_ROOM && (award_attempt & Z2_SHRUNK) &&
            text_has(response, "room around you seems to be getting smaller")) award_unlock(Z2_A_MATTER_OF_SCALE);
        if (before == ZORK2_RIDDLE_ROOM && text_has(response, "stone door quietly swings open"))
            award_unlock(Z2_THE_RIGHT_ANSWER);
        if (before == ZORK2_CIRCULAR_ROOM && after == ZORK2_TOP_OF_WELL && parent == ZORK2_BUCKET)
            award_attempt |= Z2_BUCKET_UP;
        if (before == ZORK2_TOP_OF_WELL && after == ZORK2_CIRCULAR_ROOM && parent == ZORK2_BUCKET &&
            (award_attempt & Z2_BUCKET_UP))
            award_unlock(Z2_WELL_TRAVELED);
        if (moved && lit && (after == ZORK2_VAULT || after == ZORK2_CHAIRMANS_OFFICE || after == ZORK2_DEPOSITORY))
            award_unlock(Z2_THE_BANK_JOB);
        if (moved && award_earned(Z2_THE_BANK_JOB) && award_bank(before) && !award_bank(after) &&
            (z_parent(ZORK2_BANK_PORTRAIT) == player || z_parent(ZORK2_BANK_BILLS) == player))
            award_unlock(Z2_SAFE_DEPOSIT);
        if (parent == ZORK2_BALLOON && (text_has(response, "The balloon rises slowly from the ground.") ||
                              text_has(response, "The balloon leaves the ledge."))) {
            award_attempt &= ~Z2_BALLOON_LANDED;
            award_unlock(Z2_HOT_AIR);
        }
        if (parent == ZORK2_BALLOON && text_has(response, "The balloon lands.")) award_attempt |= Z2_BALLOON_LANDED;
        if (award_state_before && parent != ZORK2_BALLOON && (award_attempt & Z2_BALLOON_LANDED))
            award_unlock(Z2_A_SAFE_LANDING);
        if ((after == ZORK2_ICE_ROOM && text_has(response, "melting of the ice has revealed a passage")) ||
            (moved && after == ZORK2_DRAGONS_LAIR && z_parent(ZORK2_DRAGON) != ZORK2_DRAGON_ROOM))
            award_unlock(Z2_THE_DRAGON_OUTWITTED);
        if (before == ZORK2_DRAGONS_LAIR && text_has(response, "Thank you for rescuing me"))
            award_unlock(Z2_A_ROYAL_AUDIENCE);
        if (z_parent(ZORK2_DOG_COLLAR) == ZORK2_CERBERUS && text_has(response, "The creature whines happily"))
            award_unlock(Z2_FRIEND_OF_THE_WATCHDOG);
        if (text_has(response, "The secret door opens noiselessly") ||
            text_has(response, "loose piece of marble in the wall and a large section of the wall slides away"))
            award_unlock(Z2_THE_SECRET_DOOR);
        if (before == ZORK2_PENTAGRAM_ROOM &&
            text_has(response, "resolves into a large and somewhat formidable looking demon"))
            award_attempt |= Z2_MET_DEMON;
        if (before == ZORK2_PENTAGRAM_ROOM && text_has(response, "This will do for my fee"))
            award_unlock(Z2_A_DEMON_S_BARGAIN);
        if (victory) award_unlock(Z2_THE_WIZARD_S_LAST_TEST);
    } else {
        // Remember meeting the old man so A Helping Hand stays revealed after leaving.
        // His object ID is never a room, so its bit in the visited map is free.
        if (after == ZORK3_ENGRAVINGS_ROOM && z_parent(ZORK3_OLD_MAN) == after)
            visited[ZORK3_OLD_MAN >> 3] |= 1u << (ZORK3_OLD_MAN & 7);
        if (text_has(response, "takes the waybread") && text_has(response, "Perhaps what you seek is through there!"))
            award_unlock(Z3_A_HELPING_HAND);
        if (before == ZORK3_UNDERWATER && after == ZORK3_LAKE) award_unlock(Z3_LAKE_DIVER);
        if (before == ZORK3_UNDERWATER && !award_state_before && z_parent(ZORK3_GRUE_REPELLENT) == player)
            award_unlock(Z3_A_CAN_DO_ATTITUDE);
        if (moved && text_has(response, "You experience a brief period of disorientation") &&
            text_has(response, "When your vision returns")) {
            award_unlock(Z3_TIME_TRAVELER);
            if (after == ZORK3_JEWEL_PAST || after == ZORK3_TECHNOLOGY_PAST) award_attempt |= Z3_ERA_776;
            if (after == ZORK3_JEWEL_947 || after == ZORK3_TECHNOLOGY_947) award_attempt |= Z3_ERA_947;
            if (after == ZORK3_JEWEL_PRESENT || after == ZORK3_TECHNOLOGY_PRESENT) award_attempt |= Z3_ERA_948;
            if ((award_attempt & Z3_ALL_ERAS) == Z3_ALL_ERAS) award_unlock(Z3_THREE_TIMES_THE_VIEW);
        }
        if (text_has(response, "You find the ring under the seat") && z_parent(ZORK3_GOLDEN_RING) == player)
            award_unlock(Z3_A_RING_THROUGH_TIME);
        if (moved && lit && (after == ZORK3_TECHNOLOGY_947 || after == ZORK3_TECHNOLOGY_PAST ||
            after == ZORK3_TECHNOLOGY_PRESENT))
            award_unlock(Z3_MUSEUM_MEMBER);
        // Either museum plaque counts. The Technology Museum's exhibit notes are part of its
        // room description, so reading its plaque (in any era) is the deliberate act here.
        if (text_has(response, "The plaque explains that this room was to be the home of the Crown Jewels") ||
            ((before == ZORK3_TECHNOLOGY_947 || before == ZORK3_TECHNOLOGY_PAST ||
              before == ZORK3_TECHNOLOGY_PRESENT) &&
             text_has(response, "The plaque merely identifies the machines")))
            award_unlock(Z3_MUSEUM_S_MESSAGE);
        if (before == ZORK3_ROYAL_PUZZLE_ROOM && moved && text_has(response, "With the help of the ladder"))
            award_unlock(Z3_A_ROYAL_MOVE);
        if (moved && lit && (after == ZORK3_SIDE_ROOM || after == ZORK3_SIDE_ROOM_ALT))
            award_unlock(Z3_SIDE_ROOM_TOURIST);
        if (before == ZORK3_MIRROR_INTERIOR && visual_state_mirror_pole_raised() &&
            (text_has(response, "The structure rotates clockwise") ||
             text_has(response, "The structure rotates counterclockwise"))) award_attempt |= Z3_ROTATED_WITH_POLE;
        if (before == ZORK3_MIRROR_INTERIOR && moved) {
            award_unlock(Z3_THROUGH_THE_LOOKING_GLASS);
            // Only the full solution counts: the box turned with the pole raised, then
            // leaving at the Dungeon Entrance rather than backing out or stopping at a Narrow Room.
            if ((award_attempt & Z3_ROTATED_WITH_POLE) && after == ZORK3_DUNGEON_ENTRANCE)
                award_unlock(Z3_SHORT_POLE_LONG_WAY);
            award_attempt |= Z3_EXITED_MIRROR;
            if (after == ZORK3_DUNGEON_ENTRANCE) award_unlock(Z3_THE_GUARDIANS_SECRET);
        }
        if (moved && (award_attempt & Z3_EXITED_MIRROR) && award_room_named(before, "Narrow Room") &&
            (after == ZORK3_MIRROR_INTERIOR || !award_room_named(after, "Narrow Room")))
            award_unlock(Z3_A_NARROW_ESCAPE);
        if (before == ZORK3_GUARDIANS_HALL && after == ZORK3_GUARDIANS_NORTH)
            award_unlock(Z3_THE_GUARDIANS_SECRET);
        if (before == ZORK3_ENGRAVINGS_ROOM && after == ZORK3_BUTTON_ROOM) award_unlock(Z3_THE_HIDDEN_WAY);
        if ((before == ZORK3_PRISON_CELL && moved && z_attr(ZORK3_CELL_DOOR, ATTR_OPEN)) || victory)
            award_unlock(Z3_PRISON_BREAK);
        if (victory) {
            award_unlock(Z3_THE_FINAL_DOOR);
            award_unlock(Z3_READY_FOR_THE_MANTLE);
        }
    }
    if (victory && !(award_attempt & ATTEMPT_TYPED_COMMAND))
        award_unlock((Award)(Z1_CONTROLLER_IN_HAND + chapter * AWARDS_PER_CHAPTER));
    return award_notice_frames != 0;
}
