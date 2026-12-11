#include "timers.h"
#include "qa_hooks.h"

// The hardware timers the game reads: one bounds menu-filter work per frame,
// and the others time story work in PROFILE builds.

#define REG16(address) (*(volatile uint16_t *)(address))

// TM2, prescaler 1024 (~16.384 kHz). Used to bound menu-filter work per frame.
#if defined(VISUAL_QA)
static uint16_t qa_menu_timer_data, qa_menu_timer_control, qa_menu_ticks_per_poll;
#define MENU_TIMER_DATA qa_menu_timer_data
#define MENU_TIMER_CONTROL qa_menu_timer_control

void visual_qa_menu_timer_set_ticks_per_poll(uint16_t ticks) {
    qa_menu_ticks_per_poll = ticks;
}
#else
#define MENU_TIMER_DATA REG16(0x04000108)
#define MENU_TIMER_CONTROL REG16(0x0400010A)
#endif

enum { MENU_TIMER_ENABLE = 0x0080, MENU_TIMER_PRESCALER = 3 };

void menu_budget_timer_start(void) {
    MENU_TIMER_CONTROL = 0;
    MENU_TIMER_DATA = 0;
    MENU_TIMER_CONTROL = MENU_TIMER_ENABLE | MENU_TIMER_PRESCALER;
}

uint16_t menu_budget_timer_read(void) {
#if defined(VISUAL_QA)
    if (MENU_TIMER_CONTROL & MENU_TIMER_ENABLE) MENU_TIMER_DATA += qa_menu_ticks_per_poll;
#endif
    return MENU_TIMER_DATA;
}

void menu_budget_timer_stop(void) {
    MENU_TIMER_CONTROL = 0;
}

#if defined(PROFILE) && !defined(VISUAL_QA)
// TM0, prescaler 1024 (~16.384 kHz). A menu build is far below the 4 s wrap.
void profile_timer_start(void) {
    REG16(0x04000100) = 0;      // TM0D
    REG16(0x04000102) = 0x0083; // enable + 1024 prescaler
}

uint16_t profile_timer_read(void) {
    uint16_t ticks = REG16(0x04000100);
    REG16(0x04000102) = 0;
    return ticks;
}

// TM1, same prescaler. Used to isolate input tokenization from story execution.
void profile_token_timer_start(void) {
    REG16(0x04000104) = 0;
    REG16(0x04000106) = 0x0083;
}

uint16_t profile_token_timer_read(void) {
    uint16_t ticks = REG16(0x04000104);
    REG16(0x04000106) = 0;
    return ticks;
}

void profile_trace_start(void) {
    REG16(0x04000104) = 0;
    REG16(0x04000106) = 0x0083;
}

uint16_t profile_trace_read(void) {
    uint16_t ticks = REG16(0x04000104);
    REG16(0x04000106) = 0;
    return ticks;
}

// TM3, prescaler 256 (65.536 kHz, a one-second wrap). Times each story run.
// PROFILE builds have no audio, so TM3 is free; TM2 bounds menu-filter work.
void profile_vm_start(void) {
    REG16(0x0400010c) = 0;
    REG16(0x0400010e) = 0x0082;
}

uint16_t profile_vm_read(void) {
    uint16_t ticks = REG16(0x0400010c);
    REG16(0x0400010e) = 0;
    return ticks;
}
#else
void profile_vm_start(void) {}
uint16_t profile_vm_read(void) { return 0; }
void profile_timer_start(void) {}
uint16_t profile_timer_read(void) { return 0; }
void profile_token_timer_start(void) {}
uint16_t profile_token_timer_read(void) { return 0; }
void profile_trace_start(void) {}
uint16_t profile_trace_read(void) { return 0; }
#endif
