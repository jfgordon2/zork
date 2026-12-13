#include "rules.h"
#include "ids.h"
#include "../../chapter.h"

// Zork II's achievements: what each award watches for, and when a hidden
// one is far enough along to show in the list.

static bool award_bank(unsigned room) {
    switch (room) {
        case ZORK2_VAULT: case ZORK2_CHAIRMANS_OFFICE: case ZORK2_BANK_SMALL_ROOM: case ZORK2_BANK_ENTRANCE:
        case ZORK2_EAST_VIEWING_ROOM: case ZORK2_WEST_TELLER: case ZORK2_DEPOSITORY: case ZORK2_WEST_VIEWING_ROOM:
        case ZORK2_EAST_TELLER:
            return true;
        default: return false;
    }
}

void zork2_award_before_turn(unsigned player_parent) {
    award_state_before = player_parent == ZORK2_BALLOON;
}

void zork2_award_turn(const AwardTurn *turn, const uint8_t visited[VISITED_BYTES], uint8_t *notes) {
    (void)visited;
    unsigned before = turn->before;
    unsigned after = turn->after;
    const char *response = turn->response;
    uint16_t previous_spells = turn->previous_spells;
    bool victory = turn->victory;
    unsigned player = chapters[1].player;
    unsigned parent = z_parent(player);
    bool moved = before != after;
    bool lit = !story_dark(1);
    if (text_has(response, "The Wizard appears, floating nonchalantly") ||
        text_has(response, "The Wizard draws forth his wand")) award_unlock(Z2_A_WIZARD_APPEARS);
    if (zork2_wizard_spells() != previous_spells) award_unlock(Z2_SPELL_LEARNER);
    if (((previous_spells & (1u << 1)) || (*notes & ZORK2_NOTE_WHITE_BOOK_READ)) &&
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
}

bool zork2_award_hinted(unsigned id, const uint8_t visited[VISITED_BYTES], unsigned notes, unsigned room) {
    (void)room;
    switch (id) {
        case Z2_SPELL_LEARNER: return zork2_wizard_spells() != 0;
        case Z2_SPELLBOOK_IN_PRACTICE:
            return zork2_wizard_spells() != 0 || (notes & ZORK2_NOTE_WHITE_BOOK_READ);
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
        default: return false;
    }
}
