#ifndef ZORK_TIMERS_H
#define ZORK_TIMERS_H

#include <stdint.h>

// A 16.384 kHz timer that bounds menu-filter work per frame. VISUAL_QA builds
// advance it by a set amount on each read, so tests can run the budget.
void menu_budget_timer_start(void);
uint16_t menu_budget_timer_read(void);
void menu_budget_timer_stop(void);

// PROFILE builds only: 16-bit timers around the menu build, input tokenizing
// and story instructions. All of these are no-ops in normal and VISUAL_QA builds.
#if defined(PROFILE) && !defined(VISUAL_QA)
void profile_timer_start(void);
uint16_t profile_timer_read(void);
void profile_token_timer_start(void);
uint16_t profile_token_timer_read(void);
void profile_trace_start(void);
uint16_t profile_trace_read(void);
void profile_vm_start(void);
uint16_t profile_vm_read(void);
#else
static inline void profile_timer_start(void) {}
static inline uint16_t profile_timer_read(void) { return 0; }
static inline void profile_token_timer_start(void) {}
static inline uint16_t profile_token_timer_read(void) { return 0; }
static inline void profile_trace_start(void) {}
static inline uint16_t profile_trace_read(void) { return 0; }
static inline void profile_vm_start(void) {}
static inline uint16_t profile_vm_read(void) { return 0; }
#endif

#endif
