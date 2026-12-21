#include "pause_menu.h"

#include "../chapter.h"
#include "../text.h"
#include "../video.h"
#include "map_view.h"
#include "control_tips.h"
#include "theme.h"
#include "ui_state.h"
#include "widgets.h"

static const char *const pause_options[PAUSE_OPTION_COUNT] = {
    "Resume", "Story so far", "Save game", "Restore saved game", "Map", "Last response",
    "Enter command...", "Controls", "Return to trilogy", "Hints", "Audio", "Achievements",
    "Description length", "Adjust difficulty", "Objectives", "Control tips"
};
static const char *const pause_tabs[] = {"Game", "Story", "Tools"};
const unsigned pause_rows[PAUSE_TAB_COUNT][6] = {
    {0, PAUSE_AWARDS_ROW, 2, PAUSE_DIFFICULTY_ROW, 3, 8}, {4, 1, PAUSE_OBJECTIVES_ROW, 5, PAUSE_HINTS_ROW},
    {PAUSE_AUDIO_ROW, 7, 6, PAUSE_DESCRIPTION_ROW, PAUSE_TIPS_ROW}
};
const unsigned pause_counts[PAUSE_TAB_COUNT] = {6, 5, 5};
bool pause_has_save;

bool pause_option_enabled(unsigned option) {
    return option != 3 || pause_has_save;
}

unsigned pause_tab_for(unsigned option) {
    for (unsigned tab = 0; tab < PAUSE_TAB_COUNT; tab++)
        for (unsigned row = 0; row < pause_counts[tab]; row++)
            if (pause_rows[tab][row] == option) return tab;
    return GAME_TAB;
}

static void settings_banner(const char *name, const char *section, int art_end, int art_top) {
    const Color *art = here.dark ? NULL : story_scene(here.chapter, here.room_name) + art_top * SCREEN_W;
    menu_banner(name, section, art_end, art);
}

void draw_pause(void) {
    enum { TAB_Y = TEXT_Y + 3, TAB_HEIGHT = 13, ROW_Y = TAB_Y + TAB_HEIGHT + 2 };
    static const int tab_x[] = {32, 92, 151};
    static const int tab_width[] = {57, 56, 57};
    unsigned tab = pause_tab_for(nav.selected);
    char room_label[Z_NAME_MAX];
    const char *location = current_room_label(room_label);
    settings_banner("Paused", label_width(location) <= 174 ? location : chapters[here.chapter].title, TEXT_Y, ART_Y);
    for (unsigned i = 0; i < PAUSE_TAB_COUNT; i++) {
        bool active = i == tab;
        Color face = active ? UI_GOLD : UI_PANEL;
        box(tab_x[i], TAB_Y, tab_width[i], TAB_HEIGHT, face, active ? face : UI_LINE);
        label(tab_x[i] + (tab_width[i] - label_width(pause_tabs[i])) / 2,
              TAB_Y + 3, pause_tabs[i], active ? UI_INK : UI_PAPER);
    }
    // Gold triangles matching the scroll arrows mark that L/R switch tabs.
    for (int step = 0; step <= 2; step++) {
        fill(15 + step, TAB_Y + 6 - step, 1, 1 + step * 2, UI_GOLD);
        fill(224 - step, TAB_Y + 6 - step, 1, 1 + step * 2, UI_GOLD);
    }
    for (unsigned row = 0; row < pause_counts[tab]; row++) {
        unsigned option = pause_rows[tab][row];
        int x = row % 2 ? 122 : 9;
        int y = ROW_Y + (row / 2) * DRAWER_ROW_HEIGHT;
        bool active = option == nav.selected;
        if (active) draw_selected_row(x, y, 109, DRAWER_ROW_HEIGHT);
        const char *name = option == PAUSE_TIPS_ROW ?
            (control_tips_enabled() ? "Control tips: On" : "Control tips: Off") : pause_options[option];
        label(x + 14, y + 1, name,
              !pause_option_enabled(option) ? UI_DIM : active ? UI_FOCUS_TEXT : UI_PAPER);
    }
    FOOTER({DPAD_KEYS, "Move", 0}, {KEY_L | KEY_R, "Tabs", 0}, {KEY_A, "Select", 0},
           {KEY_B, "Resume", 0});
}

// Screens opened from the pause menu, where Start resumes the game.
bool pause_subscreen(Screen s) {
    switch (s) {
        case STORY_LOG: case MAP: case CONTROLS: case AUDIO_SETTINGS: case DESCRIPTION_SETTINGS:
        case DIFFICULTY_SETTINGS: case HINT_HOME:
        case HINT_BROWSER: case HINTS: case OBJECTIVES: case OBJECTIVE_NOTES: case TEXT_REVIEW:
        case RETURN_CONFIRM: case RESTORE_CONFIRM: case ACHIEVEMENTS: case ACHIEVEMENT_DETAIL:
            return true;
        default:
            return false;
    }
}

bool can_pause_from_room(Screen s) {
    switch (s) {
        case EXPLORE: case BAG: case NEARBY: case VERBS: case CATEGORIES: case GROUP:
        case ORDERS_MENU: case SECOND_OBJECT: case HEADING: case DIAL: case ROOM_ACTIONS:
        case SPEAK: case PATHS: case LEARNED_SPELLS:
            return true;
        default:
            return false;
    }
}

// D-pad moves within the tab's two columns, L/R switch tabs, Start resumes and A
// chooses the selected option.
PausePress pause_press(uint16_t pressed) {
    unsigned tab = pause_tab_for(nav.selected);
    unsigned row = 0;
    while (pause_rows[tab][row] != nav.selected) row++;
    if (pressed & KEY_START) return PAUSE_RESUME;
    else if (pressed & (KEY_L | KEY_R)) {
        rotate(&tab, PAUSE_TAB_COUNT, (pressed & KEY_R) != 0);
        nav.selected = pause_rows[tab][0];
    } else if (pressed & (KEY_UP | KEY_DOWN | KEY_LEFT | KEY_RIGHT)) {
        unsigned target = row ^ ((pressed & (KEY_UP | KEY_DOWN)) ? 2u : 1u);
        if (pause_counts[tab] > 4 && (pressed & (KEY_UP | KEY_DOWN))) {
            // Taller tabs stop at the column ends and step over disabled rows.
            bool down = (pressed & KEY_DOWN) != 0;
            for (target = row;;) {
                if (down ? target + 2 >= pause_counts[tab] : target < 2) { target = row; break; }
                target = down ? target + 2 : target - 2;
                if (pause_option_enabled(pause_rows[tab][target])) break;
            }
        }
        // Disabled options stay visible but the cursor never lands on them.
        if (target < pause_counts[tab] && pause_option_enabled(pause_rows[tab][target]))
            nav.selected = pause_rows[tab][target];
    } else if ((pressed & KEY_A) && pause_option_enabled(nav.selected)) return PAUSE_CHOOSE;
    return PAUSE_STAY;
}
