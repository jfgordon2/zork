#ifndef ZORK_CONTROL_TIPS_H
#define ZORK_CONTROL_TIPS_H

#include <stdbool.h>
#include <stdint.h>

void control_tips_load(const volatile uint8_t *sram);
void control_tips_reset(void);
bool control_tips_enabled(void);
bool control_tips_showing(void);
bool control_tips_toggle(volatile uint8_t *sram);
void control_tips_input(volatile uint8_t *sram, uint16_t pressed);
bool control_tips_tick(volatile uint8_t *sram);
void draw_control_tip(bool carrying);

#endif
