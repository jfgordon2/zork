#ifndef ZORK_ACHIEVEMENTS_H
#define ZORK_ACHIEVEMENTS_H

#include <stdbool.h>
#include <stdint.h>
#include "save.h"

// Achievement rules and the ledger they write. Each story's own checks are in
// story/zorkN/awards.c. The screens that list them live in trilogy.c; this
// module only decides what has been earned.

typedef enum {
#define ACH(id, name, description, public) id,
#include "achievement_catalog.def"
#undef ACH
    AWARD_COUNT
} Award;

enum { AWARDS_PER_CHAPTER = 19, AWARD_NOTICE_FRAMES = 180 };

// Bits of award_attempt, saved with each run. Bit 0 is shared by all three
// stories; each story numbers its own milestones from bit 1 in its rules.h.
enum { ATTEMPT_TYPED_COMMAND = 1 };

typedef struct {
    const char *name, *description;
    bool visible; // Listed before it is earned.
} AwardInfo;

extern const AwardInfo awards[AWARD_COUNT];

// Bytes 0-6 hold one bit per award. Byte 7 marks the newest unread award.
extern uint8_t award_ledger[ACHIEVEMENT_LEDGER_BYTES];
extern uint8_t award_attempt;
// The award shown in the corner notice, and how many frames it has left.
extern unsigned award_notice, award_notice_frames;

bool award_earned(unsigned id);
// The newest award not yet seen in the list, or AWARD_COUNT.
unsigned award_new(void);
void award_unlock(Award id);
// Clears the unread marker if it belongs to this chapter. Returns true when
// the ledger changed and needs saving.
bool award_clear_unread(unsigned chapter);
// Forgets every award, as after Reset Achievements.
void award_forget_all(void);
unsigned award_unlocked_count(unsigned chapter);
unsigned award_total_unlocked(void);

// Whether the current run has reached the puzzle behind a hidden award, so
// the list can show it before it is earned. room is the player's room.
bool award_hinted(unsigned id, const uint8_t visited[VISITED_BYTES], unsigned notes, unsigned room);

// Whether room's short name is exactly name.
bool award_room_named(unsigned room, const char *name);
// Set by each story's award_before_turn and read by its award checks: a
// condition some award needs to see change during the command.
extern bool award_state_before;

// Records the story state some awards compare against. Call just before a
// command runs. player_parent is what holds the player (a room or vehicle).
void award_before_turn(unsigned chapter, unsigned player_parent);

typedef struct {
    unsigned chapter;
    unsigned before, after; // The player's room before and after; before is 0 for menu-only turns.
    const char *response;   // The story's reply to the command.
    uint16_t previous_spells; // Zork II spells known before the command.
    bool victory;           // The command won the game.
    bool restored;          // The command restored a saved game.
    bool latch_command;     // open, close, lock, unlock or shut.
    // One bit per object the player carried before the command. Only filled
    // in when latch_command is false.
    const uint8_t *carried_before;
} AwardTurn;

// Applies one finished command. May add to the story's notes (Zork III marks
// the old man met, so A Helping Hand stays revealed after leaving him). Returns
// true when the ledger should be saved: the command counted and an award
// notice is showing.
bool award_story_turn(const AwardTurn *turn, const uint8_t visited[VISITED_BYTES], uint8_t *notes);

#endif
