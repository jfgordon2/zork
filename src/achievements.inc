// Included by trilogy.c with access to the committed story state.
typedef enum {
#define ACH(id, name, description, public) id,
#include "achievement_catalog.def"
#undef ACH
    AWARD_COUNT
} Award;

enum { AWARDS_PER_CHAPTER = 19, AWARD_NOTICE_FRAMES = 180 };
_Static_assert(AWARD_COUNT == CHAPTERS * AWARDS_PER_CHAPTER && AWARD_COUNT == 57,
               "achievement catalog does not match the SRAM layout");

// The same saved bits are reused by each chapter for its own milestones.
enum {
    Z1_RETURNED_TO_HADES_GATE = 2, Z1_SAW_CANARY = 4,
    Z2_CAGE_FREED = 2, Z2_SHRUNK = 4, Z2_BUCKET_UP = 8, Z2_BALLOON_LANDED = 16, Z2_MET_DEMON = 32,
    Z3_ERA_776 = 2, Z3_ERA_947 = 4, Z3_ERA_948 = 8, Z3_ROTATED_WITH_POLE = 16, Z3_EXITED_MIRROR = 32,
    Z3_ALL_ERAS = Z3_ERA_776 | Z3_ERA_947 | Z3_ERA_948
};

static const struct {
    const char *name, *description;
    bool visible;
} awards[] = {
#define ACH(id, name, description, public) [id] = {name, description, public},
#include "achievement_catalog.def"
#undef ACH
};

static bool award_earned(unsigned id) {
    return (award_ledger[id / 8] & (1u << (id % 8))) != 0;
}

static unsigned award_new(void) {
    unsigned marker = award_ledger[7];
    unsigned id = (marker >> 1) & 63;
    return (marker & 128) && id && id <= AWARD_COUNT ? id - 1 : AWARD_COUNT;
}

static void award_unlock(Award id) {
    if (award_earned(id)) return;
    award_ledger[id / 8] |= 1u << (id % 8);
    award_ledger[7] = (award_ledger[7] & 1) | ((id + 1) << 1) | 128;
    award_notice = id;
    award_notice_frames = AWARD_NOTICE_FRAMES;
}

static bool award_room_named(unsigned room, const char *name) {
    char actual[Z_NAME_MAX];
    z_name(room, actual, sizeof(actual));
    return text_equal(actual, name);
}

static bool award_maze(unsigned room) {
    return award_room_named(room, "Maze") || room == 141 || room == 143 || room == 147 || room == 153;
}

// Zork I's 19 treasures are the objects with both a trophy-case value
// (property 12) and a value for picking them up (property 13). Rooms have
// only the second; the sword and the broken egg and canary have only the first.
enum { ZORK1_PLATINUM_BAR = 201, ZORK1_TROPHY_CASE = 197, ZORK1_CASE_VALUE = 12, ZORK1_TAKE_VALUE = 13, ZORK1_FULL_COLLECTION_HINT = 10 };

static bool award_zork1_treasure(unsigned object) {
    const uint8_t *value;
    return z_property(object, ZORK1_CASE_VALUE, &value) && z_property(object, ZORK1_TAKE_VALUE, &value);
}

static unsigned award_case_treasures(void) {
    unsigned count = 0;
    for (unsigned id = z_child(ZORK1_TROPHY_CASE); id; id = z_sibling(id)) count += award_zork1_treasure(id);
    return count;
}

// The boat leaves the Frigid River at Sandy Beach, the Shore, or either White
// Cliffs Beach; drifting back to Dam Base is not a crossing.
static bool award_frigid_river(unsigned room) {
    return room == 37 || room == 45 || room == 53 || room == 174 || room == 182;
}

static bool award_river_landing(unsigned room) {
    return room == 30 || room == 40 || room == ZORK1_WHITE_CLIFFS_SHORE || room == ZORK1_WHITE_CLIFFS_BEACH;
}

// Out of the Maze needs real exploration: this many different maze rooms seen
// (in the saved visited map) before the player leaves.
enum { MAZE_ROOMS_TO_ESCAPE = 5 };

static unsigned award_maze_rooms_seen(void) {
    unsigned count = 0;
    for (unsigned room = 1; room <= z_object_count() && room < 256; room++)
        count += room_seen(room) && award_maze(room);
    return count;
}

static bool award_bank(unsigned room) {
    switch (room) {
        case 2: case 49: case 64: case 92: case 102: case 152: case 200: case 204: case 243:
            return true;
        default: return false;
    }
}

static void award_story_turn(unsigned after, uint16_t previous_spells, bool victory) {
    unsigned before = turn_room;
    if (!before || restored_snapshot || text_has(response, "You have died")) return;
    unsigned player = chapters[chapter].player;
    unsigned parent = z_parent(player);
    bool moved = before != after;
    bool lit = !story_dark(chapter);
    if (chapter == 0) {
        if (moved && after == 33) award_unlock(Z1_DOWN_THE_TRAP_DOOR);
        if (text_has(response, "WELCOME TO ZORK!") &&
            text_has(response, "ZORK is a game of adventure")) award_unlock(Z1_A_NOTE_FROM_HOME);
        if ((before == 160 || before == 216) && z_attr(29, ATTR_OPEN) &&
            !award_state_before) award_unlock(Z1_GRATE_EXPECTATIONS);
        // Either story solution quiets the Loud Room (ECHO, or a drained reservoir with the
        // gates closed); taking the bar there is the shared outcome.
        if (before == ZORK1_LOUD_ROOM && !latch_command && z_parent(ZORK1_PLATINUM_BAR) == player &&
            !(sound_state_before[ZORK1_PLATINUM_BAR >> 3] & (1u << (ZORK1_PLATINUM_BAR & 7))))
            award_unlock(Z1_SOUND_INVESTMENT);
        if (before == ZORK1_LIVING_ROOM && after == before && z_global(1) > trophy_score_before) {
            for (unsigned id = z_child(197); id; id = z_sibling(id)) {
                if (!latch_command && (sound_state_before[id >> 3] & (1u << (id & 7)))) {
                    award_unlock(Z1_A_PLACE_FOR_TREASURE);
                    break;
                }
            }
        }
        if (z_global(14) && z_global(56) && !award_dam_before) award_unlock(Z1_DAM_ENGINEER);
        if (moved && parent == ZORK1_MAGIC_BOAT && award_frigid_river(before) && award_river_landing(after))
            award_unlock(Z1_RIVERWISE);
        if ((before == 47 && after == 125) || (before == 125 && after == 47))
            award_unlock(Z1_THE_RAINBOW_ROAD);
        if (moved && lit && award_maze(before) && !award_maze(after) &&
            award_maze_rooms_seen() >= MAZE_ROOMS_TO_ESCAPE) award_unlock(Z1_OUT_OF_THE_MAZE);
        if (lit && (text_has(response, "golden clockwork canary") ||
                    text_has(response, "The canary chirps"))) award_attempt |= Z1_SAW_CANARY;
        if (text_has(response, "The canary chirps") && text_has(response, "lovely songbird"))
            award_unlock(Z1_CANARY_IN_A_COAL_MINE);
        if (before == 127 && moved && after != 33 &&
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
        if (before == 38 && text_has(response, "the spirits, sensing a greater power, flee through the walls"))
            award_unlock(Z1_BELL_BOOK_AND_CANDLE);
        if (before == 13 && after == 38) award_attempt |= Z1_RETURNED_TO_HADES_GATE;
        if (before == 38 && moved && after != 13 && (award_attempt & Z1_RETURNED_TO_HADES_GATE))
            award_unlock(Z1_BACK_FROM_THE_UNDERWORLD);
        if (before == 78 && visual_state_cyclops_clue_read() && z_global(87) &&
            text_has(response, "flees the room by knocking down the wall")) award_unlock(Z1_THE_ALTARS_LESSON);
        if ((before == ZORK1_LIVING_ROOM && after == before && z_global(1) == 350 &&
             z_global(1) > trophy_score_before) || victory) award_unlock(Z1_THE_FULL_COLLECTION);
        if (victory && z_global(1) == 350) award_unlock(Z1_350_POINTS);
    } else if (chapter == 1) {
        if (text_has(response, "The Wizard appears, floating nonchalantly") ||
            text_has(response, "The Wizard draws forth his wand")) award_unlock(Z2_A_WIZARD_APPEARS);
        if (visual_state_wizard_spells() != previous_spells) award_unlock(Z2_SPELL_LEARNER);
        if (((previous_spells & (1u << 1)) || room_seen(232)) &&
            text_has(response, "The menhir floats majestically into the air")) award_unlock(Z2_SPELLBOOK_IN_PRACTICE);
        if (before == 28 && text_has(response, "guardian greedily wolfs down the candy"))
            award_unlock(Z2_SWEET_TALK);
        if (before == 106 && after == 54 && text_has(response, "cage shakes and is hurled")) award_attempt |= Z2_CAGE_FREED;
        if (before == 87 && (award_attempt & Z2_CAGE_FREED) && text_has(response, "Whirr, buzz, click!") &&
            (text_has(response, "A dull thump is heard in the distance.") ||
             text_has(response, "The whirring increases in intensity."))) award_unlock(Z2_ROBOT_WRANGLER);
        if (before == 190 && after == 122 && text_has(response, "room appears to have become very large"))
            award_attempt |= Z2_SHRUNK;
        if (after == 190 && (award_attempt & Z2_SHRUNK) &&
            text_has(response, "room around you seems to be getting smaller")) award_unlock(Z2_A_MATTER_OF_SCALE);
        if (before == 238 && text_has(response, "stone door quietly swings open")) award_unlock(Z2_THE_RIGHT_ANSWER);
        if (before == 119 && after == 8 && parent == 52) award_attempt |= Z2_BUCKET_UP;
        if (before == 8 && after == 119 && parent == 52 && (award_attempt & Z2_BUCKET_UP))
            award_unlock(Z2_WELL_TRAVELED);
        if (moved && lit && (after == 2 || after == 49 || after == 200)) award_unlock(Z2_THE_BANK_JOB);
        if (moved && award_earned(Z2_THE_BANK_JOB) && award_bank(before) && !award_bank(after) &&
            (z_parent(56) == player || z_parent(179) == player)) award_unlock(Z2_SAFE_DEPOSIT);
        if (parent == 169 && (text_has(response, "The balloon rises slowly from the ground.") ||
                              text_has(response, "The balloon leaves the ledge."))) {
            award_attempt &= ~Z2_BALLOON_LANDED;
            award_unlock(Z2_HOT_AIR);
        }
        if (parent == 169 && text_has(response, "The balloon lands.")) award_attempt |= Z2_BALLOON_LANDED;
        if (award_state_before && parent != 169 && (award_attempt & Z2_BALLOON_LANDED))
            award_unlock(Z2_A_SAFE_LANDING);
        if ((after == 161 && text_has(response, "melting of the ice has revealed a passage")) ||
            (moved && after == 201 && z_parent(ZORK2_DRAGON) != ZORK2_DRAGON_ROOM))
            award_unlock(Z2_THE_DRAGON_OUTWITTED);
        if (before == 201 && text_has(response, "Thank you for rescuing me"))
            award_unlock(Z2_A_ROYAL_AUDIENCE);
        if (z_parent(72) == 58 && text_has(response, "The creature whines happily"))
            award_unlock(Z2_FRIEND_OF_THE_WATCHDOG);
        if (text_has(response, "The secret door opens noiselessly") ||
            text_has(response, "loose piece of marble in the wall and a large section of the wall slides away"))
            award_unlock(Z2_THE_SECRET_DOOR);
        if (before == 91 && text_has(response, "resolves into a large and somewhat formidable looking demon"))
            award_attempt |= Z2_MET_DEMON;
        if (before == 91 && text_has(response, "This will do for my fee")) award_unlock(Z2_A_DEMON_S_BARGAIN);
        if (victory) award_unlock(Z2_THE_WIZARD_S_LAST_TEST);
    } else {
        // Remember meeting the old man so A Helping Hand stays revealed after leaving.
        // His object ID is never a room, so its bit in the visited map is free.
        if (after == ZORK3_ENGRAVINGS_ROOM && z_parent(ZORK3_OLD_MAN) == after)
            visited[ZORK3_OLD_MAN >> 3] |= 1u << (ZORK3_OLD_MAN & 7);
        if (text_has(response, "takes the waybread") && text_has(response, "Perhaps what you seek is through there!"))
            award_unlock(Z3_A_HELPING_HAND);
        if (before == ZORK3_UNDERWATER && after == ZORK3_LAKE) award_unlock(Z3_LAKE_DIVER);
        if (before == ZORK3_UNDERWATER && !award_state_before && z_parent(195) == player)
            award_unlock(Z3_A_CAN_DO_ATTITUDE);
        if (moved && text_has(response, "You experience a brief period of disorientation") &&
            text_has(response, "When your vision returns")) {
            award_unlock(Z3_TIME_TRAVELER);
            if (after == ZORK3_JEWEL_PAST || after == ZORK3_TECHNOLOGY_PAST) award_attempt |= Z3_ERA_776;
            if (after == ZORK3_JEWEL_947 || after == 5) award_attempt |= Z3_ERA_947;
            if (after == ZORK3_JEWEL_PRESENT || after == 176) award_attempt |= Z3_ERA_948;
            if ((award_attempt & Z3_ALL_ERAS) == Z3_ALL_ERAS) award_unlock(Z3_THREE_TIMES_THE_VIEW);
        }
        if (text_has(response, "You find the ring under the seat") && z_parent(111) == player)
            award_unlock(Z3_A_RING_THROUGH_TIME);
        if (moved && lit && (after == 5 || after == ZORK3_TECHNOLOGY_PAST || after == 176))
            award_unlock(Z3_MUSEUM_MEMBER);
        // Either museum plaque counts. The Technology Museum's exhibit notes are part of its
        // room description, so reading its plaque (in any era) is the deliberate act here.
        if (text_has(response, "The plaque explains that this room was to be the home of the Crown Jewels") ||
            ((before == ZORK3_TECHNOLOGY_947 || before == ZORK3_TECHNOLOGY_PAST || before == ZORK3_TECHNOLOGY_PRESENT) &&
             text_has(response, "The plaque merely identifies the machines")))
            award_unlock(Z3_MUSEUM_S_MESSAGE);
        if (before == ROYAL_PUZZLE_ROOM && moved && text_has(response, "With the help of the ladder"))
            award_unlock(Z3_A_ROYAL_MOVE);
        if (moved && lit && (after == ZORK3_SIDE_ROOM || after == ZORK3_SIDE_ROOM_ALT))
            award_unlock(Z3_SIDE_ROOM_TOURIST);
        if (before == 160 && visual_state_mirror_pole_raised() &&
            (text_has(response, "The structure rotates clockwise") ||
             text_has(response, "The structure rotates counterclockwise"))) award_attempt |= Z3_ROTATED_WITH_POLE;
        if (before == 160 && moved) {
            award_unlock(Z3_THROUGH_THE_LOOKING_GLASS);
            // Only the full solution counts: the box turned with the pole raised, then
            // leaving at the Dungeon Entrance rather than backing out or stopping at a Narrow Room.
            if ((award_attempt & Z3_ROTATED_WITH_POLE) && after == ZORK3_DUNGEON_ENTRANCE)
                award_unlock(Z3_SHORT_POLE_LONG_WAY);
            award_attempt |= Z3_EXITED_MIRROR;
            if (after == ZORK3_DUNGEON_ENTRANCE) award_unlock(Z3_THE_GUARDIANS_SECRET);
        }
        if (moved && (award_attempt & Z3_EXITED_MIRROR) && award_room_named(before, "Narrow Room") &&
            (after == 160 || !award_room_named(after, "Narrow Room"))) award_unlock(Z3_A_NARROW_ESCAPE);
        if (before == ZORK3_GUARDIANS_HALL && after == ZORK3_GUARDIANS_NORTH)
            award_unlock(Z3_THE_GUARDIANS_SECRET);
        if (before == ZORK3_ENGRAVINGS_ROOM && after == ZORK3_BUTTON_ROOM) award_unlock(Z3_THE_HIDDEN_WAY);
        if ((before == 45 && moved && z_attr(183, ATTR_OPEN)) || victory) award_unlock(Z3_PRISON_BREAK);
        if (victory) {
            award_unlock(Z3_THE_FINAL_DOOR);
            award_unlock(Z3_READY_FOR_THE_MANTLE);
        }
    }
    if (victory && !(award_attempt & ATTEMPT_TYPED_COMMAND))
        award_unlock((Award)(Z1_CONTROLLER_IN_HAND + chapter * AWARDS_PER_CHAPTER));
    if (award_notice_frames) save_write_achievements(SRAM, award_ledger);
}
