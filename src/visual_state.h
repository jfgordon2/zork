#ifndef ZORK_VISUAL_STATE_H
#define ZORK_VISUAL_STATE_H

#include <stddef.h>
#include <stdint.h>

// What the stories' text has shown that the pictures draw (story/sights.h).
// Each story reads its own; story/zorkN/rules.h lists them.
void visual_state_reset(void);
void visual_state_observe(unsigned chapter, unsigned room, const char *text, size_t size);
// The running story's bits of the save's presentation byte, and its state
// kept after the story snapshot. Restoring the byte resets everything first.
uint8_t visual_state_save(unsigned chapter);
void visual_state_restore(unsigned chapter, uint8_t bits);
uint32_t visual_state_save_tail(unsigned chapter);
void visual_state_restore_tail(unsigned chapter, uint32_t tail);

#endif
