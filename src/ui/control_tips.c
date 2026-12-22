#include "control_tips.h"

#include "../save.h"
#include "../zmachine.h"
#include "room_view.h"
#include "route_warnings.h"
#include "theme.h"
#include "ui_state.h"
#include "widgets.h"

// The seven low bits of each chapter byte are independent. The high bit of
// the last byte switches off all prompts without losing learned controls.
enum { FOCUS, ACT, BACK, PATHS_TIP, BAG_TIP, PAUSE_TIP, PAGE_TIP, TIP_COUNT, TIPS_OFF = 1 << 23 };
_Static_assert(CHAPTERS == 3 && TIP_COUNT < 8, "tips must fit the preference record");
static const struct {
    uint16_t keys;
    const char *text;
} tips[TIP_COUNT] = {
    {KEY_L | KEY_R, "Focus on a nearby object."},
    {KEY_A, "See what you can do with it."},
    {KEY_B, "Return to Room actions."},
    {KEY_UP, "Choose a path."},
    {KEY_SELECT, "Check what you carry."},
    {KEY_START, "Save, open the map or get hints."},
    {KEY_LEFT | KEY_RIGHT, "Turn the page to read more."},
};

static uint32_t preferences;
static unsigned current, frames;
static bool waiting;

void control_tips_reset(void) {
    frames = 0;
    waiting = true;
}

void control_tips_load(const volatile uint8_t *sram) {
    preferences = save_read_tips(sram);
    control_tips_reset();
}

bool control_tips_enabled(void) {
    return !(preferences & TIPS_OFF);
}

bool control_tips_showing(void) {
    return frames != 0;
}

bool control_tips_toggle(volatile uint8_t *sram) {
    if (!save_write_tips(sram, preferences ^ TIPS_OFF)) return false;
    preferences ^= TIPS_OFF;
    control_tips_reset();
    return true;
}

static uint32_t bit(unsigned tip) {
    return 1u << (8 * here.chapter + tip);
}

static void learned(volatile uint8_t *sram, unsigned tip) {
    if (preferences & bit(tip)) return;
    preferences |= bit(tip);
    save_write_tips(sram, preferences);
}

// Observe the room control even if its prompt has not appeared yet.
void control_tips_input(volatile uint8_t *sram, uint16_t pressed) {
    if (!control_tips_enabled()) return;
    if (frames) learned(sram, current);
    bool object = focus < here.nearby.count;
    if ((pressed & (KEY_L | KEY_R)) && here.nearby.count) learned(sram, FOCUS);
    if ((pressed & KEY_A) && object) learned(sram, ACT);
    if ((pressed & KEY_B) && object) learned(sram, BACK);
    if (pressed & KEY_UP) learned(sram, PATHS_TIP);
    if (pressed & KEY_SELECT) learned(sram, BAG_TIP);
    if (pressed & KEY_START) learned(sram, PAUSE_TIP);
    if ((pressed & (KEY_LEFT | KEY_RIGHT)) && shown_story_pages() > 1) learned(sram, PAGE_TIP);
    control_tips_reset();
}

bool control_tips_tick(volatile uint8_t *sram) {
    if (!frames) return false;
    // Each tip shows once per chapter, even if a button hides it early.
    learned(sram, current);
    return !--frames;
}

static unsigned next_tip(bool carrying) {
    if (here.dark || room_warning()) return TIP_COUNT;
    bool object = focus < here.nearby.count;
    // Unread text comes first: it can change what the player does next.
    if (shown_story_pages() > 1 && !(preferences & bit(PAGE_TIP))) return PAGE_TIP;
    if (object && !(preferences & bit(ACT))) return ACT;
    if (object && !(preferences & bit(BACK))) return BACK;
    if (!object && here.nearby.count && !(preferences & bit(FOCUS))) return FOCUS;
    if (carrying && !(preferences & bit(BAG_TIP))) return BAG_TIP;
    if (!(preferences & bit(PATHS_TIP))) return PATHS_TIP;
    if (z_global(Z_GLOBAL_MOVES) && !(preferences & bit(PAUSE_TIP))) return PAUSE_TIP;
    return TIP_COUNT;
}

void draw_control_tip(bool carrying) {
    if (!control_tips_enabled()) return;
    // Only one prompt per interaction. Animated rooms redraw the same tip.
    if (waiting) {
        waiting = false;
        current = next_tip(carrying);
        if (current != TIP_COUNT) frames = 210;
    }
    if (!frames) return;
    int keys = key_badges(0, 0, tips[current].keys, 0, false);
    int width = keys + label_width(tips[current].text) + 21;
    int x = (SCREEN_W - width) / 2;
    box(x, 20, width, 19, UI_INK, UI_LINE);
    key_badges(x + 8, 24, tips[current].keys, 0, true);
    label(x + keys + 13, 26, tips[current].text, UI_PAPER);
}
