#include "achievements.h"
#include "chapter.h"
#include "story/chapter_rules.h"

_Static_assert(AWARD_COUNT == CHAPTERS * AWARDS_PER_CHAPTER && AWARD_COUNT == 57,
               "achievement catalog does not match the SRAM layout");

uint8_t award_ledger[ACHIEVEMENT_LEDGER_BYTES], award_attempt;
unsigned award_notice, award_notice_frames;
// Story state from just before the current command, for awards that need a change.
bool award_state_before;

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

bool award_room_named(unsigned room, const char *name) {
    char actual[Z_NAME_MAX];
    z_name(room, actual, sizeof(actual));
    return text_equal(actual, name);
}

bool award_hinted(unsigned id, const uint8_t visited[VISITED_BYTES], unsigned notes, unsigned room) {
    return id < AWARD_COUNT && chapter_rules[id / AWARDS_PER_CHAPTER].award_hinted(id, visited, notes, room);
}

void award_before_turn(unsigned chapter, unsigned player_parent) {
    chapter_rules[chapter].award_before_turn(player_parent);
}

bool award_story_turn(const AwardTurn *turn, const uint8_t visited[VISITED_BYTES], uint8_t *notes) {
    if (!turn->before || turn->restored || text_has(turn->response, "You have died")) return false;
    chapter_rules[turn->chapter].award_turn(turn, visited, notes);
    if (turn->victory && !(award_attempt & ATTEMPT_TYPED_COMMAND))
        award_unlock((Award)(Z1_CONTROLLER_IN_HAND + turn->chapter * AWARDS_PER_CHAPTER));
    return award_notice_frames != 0;
}
