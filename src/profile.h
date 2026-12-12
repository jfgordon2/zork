#ifndef ZORK_PROFILE_H
#define ZORK_PROFILE_H

// PROFILE builds (make PROFILE=1) time the primary-menu build, input
// tokenizing, probe restores and hashing, and each story run on hardware, and
// show the menu numbers over the scene. PROFILE_TRACE also records the
// slowest single story instruction. Every hook here compiles to nothing in
// other builds, so the code that calls them needs no #ifdef.

#include <stdbool.h>
#include <stdint.h>
#include "timers.h"

#ifdef PROFILE
#define PROFILING 1

// Peak times since the last menu filter began, in 16.384 kHz ticks.
extern uint16_t z_profile_tokenize_ticks, z_profile_hash_ticks, z_profile_restore_ticks;
// Story execution time in 65.536 kHz ticks and the instructions it ran.
extern uint32_t z_profile_vm_ticks, z_profile_vm_instructions;
#ifdef PROFILE_TRACE
// Slowest single story instruction seen since the last menu filter began.
extern uint16_t z_profile_slow_pc, z_profile_slow_ticks;
extern uint8_t z_profile_slow_opcode;
#endif

// Keeps the larger of a peak and a new reading.
#define PROFILE_PEAK(peak, ticks) do { uint16_t ticks_ = (ticks); if (ticks_ > (peak)) (peak) = ticks_; } while (0)

// Clears the story peaks when a menu filter begins.
void profile_story_peaks_reset(void);

// The menu overlay: a new menu with its first offers, each filter step's
// time, and a finished build.
void menu_profile_start(unsigned offers, bool cache_hit);
void menu_profile_step(uint16_t ticks);
void menu_profile_finish(unsigned offers, bool cache_hit);
void draw_menu_profile(void);

#else
#define PROFILING 0
#define PROFILE_PEAK(peak, ticks) ((void)0)
static inline void profile_story_peaks_reset(void) {}
static inline void menu_profile_start(unsigned offers, bool cache_hit) { (void)offers; (void)cache_hit; }
static inline void menu_profile_step(uint16_t ticks) { (void)ticks; }
static inline void menu_profile_finish(unsigned offers, bool cache_hit) { (void)offers; (void)cache_hit; }
static inline void draw_menu_profile(void) {}
#endif

// Times each story run, unless PROFILE_TRACE is timing single instructions.
#if defined(PROFILE) && !defined(PROFILE_TRACE)
static inline void profile_story_run_start(void) { profile_vm_start(); }
static inline void profile_story_run_end(unsigned executed) {
    z_profile_vm_ticks += profile_vm_read();
    z_profile_vm_instructions += executed;
}
#else
static inline void profile_story_run_start(void) {}
static inline void profile_story_run_end(unsigned executed) { (void)executed; }
#endif

#endif
