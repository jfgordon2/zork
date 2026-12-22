#include "settings.h"

#include <stddef.h>

#include "../audio.h"
#include "../difficulty.h"
#include "../save.h"
#include "../text.h"
#include "../zmachine.h"
#include "theme.h"
#include "ui_state.h"
#include "widgets.h"

const DescriptionMode description_modes[DESCRIPTION_COUNT] = {
    {"Brief", "Full on your first visit.", "brief"},
    {"Verbose", "Full on every visit.", "verbose"},
    {"Superbrief", "Room name only.", "superbrief"},
};
const DifficultyChoice difficulty_choices[DIFFICULTY_COUNT] = {
    {"Increased carrying capacity", "Carry 25 more units.", DIFFICULTY_CAPACITY, DIFFICULTY_ALL_CHAPTERS},
    {"Predictable pickups", "Skip ordinary pickup fumbles.", DIFFICULTY_PICKUPS, DIFFICULTY_ALL_CHAPTERS},
    {"Longer-lasting light", "Lantern, candles, and matches burn longer.", DIFFICULTY_LIGHT, DIFFICULTY_ALL_CHAPTERS},
    {"Gentler combat", "Softer hits and fewer hostile spells.", DIFFICULTY_COMBAT, DIFFICULTY_ALL_CHAPTERS},
    // Only Zork I has the thief.
    {"Gentler thief", "The thief leaves your light sources alone.", DIFFICULTY_THIEF, 1},
    {"More time in hazards", "Selected hazards advance more slowly.", DIFFICULTY_HAZARDS, DIFFICULTY_ALL_CHAPTERS},
    {"Keep belongings on death", "Your things stay with you when you die.", DIFFICULTY_BELONGINGS,
     DIFFICULTY_ALL_CHAPTERS},
    // Zork III takes no points for dying.
    {"Forgiving deaths", "Keep your points when you die.", DIFFICULTY_FORGIVING_DEATHS, 3},
    {"Hint nudges", "Flags a room where a hint could help.", DIFFICULTY_HINTS, DIFFICULTY_ALL_CHAPTERS},
};

bool difficulty_row_applies(unsigned row) {
    return row < DIFFICULTY_COUNT && (difficulty_choices[row].chapters & (1u << here.chapter));
}

// "Only in Zork I." or "Only in Zork I and II." for an option this chapter ignores.
static void difficulty_chapters_note(char out[32], uint8_t mask) {
    out[0] = 0;
    append_text(out, 32, "Only in ");
    bool first = true;
    for (unsigned c = 0; c < 3; c++) {
        if (!(mask & (1u << c))) continue;
        // "Zork I" then " and II": the chapter titles share their first word.
        append_text(out, 32, first ? chapters[c].title : chapters[c].title + 4);
        if (first && (mask >> (c + 1))) append_text(out, 32, " and");
        first = false;
    }
    append_text(out, 32, ".");
}
unsigned controls_tab;

unsigned current_description_mode(void) {
    // VERBOSE and SUPER-BRIEF are the original story flags in the bundled releases.
    static const uint8_t verbose[] = {8, 9, 11}, superbrief[] = {5, 4, 4};
    if (z_global(superbrief[here.chapter])) return 2;
    return z_global(verbose[here.chapter]) ? 1 : 0;
}

// A round marker for a one-of-several choice, so it never reads as Difficulty's
// checkboxes: a ring, filled gold for the setting in use.
static void draw_radio(int x, int y, bool on) {
    static const char *const ring[7] = {"..###..", ".#...#.", "#.....#", "#.....#", "#.....#", ".#...#.", "..###.."};
    static const char *const dot[7] = {".......", "..###..", ".#####.", ".#####.", ".#####.", "..###..", "......."};
    for (int row = 0; row < 7; row++)
        for (int col = 0; col < 7; col++) {
            if (ring[row][col] == '#') pixel(x + col, y + row, on ? UI_GOLD : UI_LINE);
            else if (on && dot[row][col] == '#') pixel(x + col, y + row, UI_GOLD);
        }
}

static void draw_setting_choice(int y, const char *name, const char *summary, bool active, bool applied) {
    if (active) draw_selected_row(8, y, 224, 24);
    draw_radio(16, y + 4, applied);
    label(30, y + 4, name, active ? UI_FOCUS_TEXT : UI_PAPER);
    label(30, y + 14, summary, active ? UI_PAPER : UI_DIM);
}

void draw_description_settings(void) {
    unsigned current = current_description_mode();
    settings_header("Description length", "Tools");
    label(8, 21, "Room descriptions when you enter", UI_GOLD);
    for (unsigned i = 0; i < DESCRIPTION_COUNT; i++) {
        draw_setting_choice(43 + i * 28, description_modes[i].name, description_modes[i].summary,
                            i == nav.selected, i == current);
    }
    label(8, 131, "You can still use Look for a full description.", UI_DIM);
    FOOTER({KEY_UP | KEY_DOWN, "Choose", 0}, {KEY_A, "Apply", DIM_IF(nav.selected == current, KEY_A)},
           {KEY_B, "Back", 0});
}

void draw_difficulty_settings(void) {
    unsigned options = z_difficulty();
    menu_banner("Adjust difficulty", "Game", ART_Y, NULL);
    enum { ROW_TOP = 20, ROW_HEIGHT = 20, ROWS_ON_SCREEN = (FOOT_Y - ROW_TOP) / ROW_HEIGHT };
    unsigned first = nav.selected < ROWS_ON_SCREEN ? 0 : nav.selected - ROWS_ON_SCREEN + 1;
    // The chevrons sit in the header, just left of the section name.
    if ((unsigned)DIFFICULTY_COUNT > ROWS_ON_SCREEN)
        scroll_arrows(233 - label_width("Game") - 21, 6, first != 0, first + ROWS_ON_SCREEN < DIFFICULTY_COUNT);
    for (unsigned i = first; i < DIFFICULTY_COUNT && i < first + ROWS_ON_SCREEN; i++) {
        int y = ROW_TOP + (int)(i - first) * ROW_HEIGHT;
        bool active = i == nav.selected;
        bool checked = (options & difficulty_choices[i].option) != 0;
        bool applies = difficulty_row_applies(i);
        Color mark = applies ? UI_GOLD : UI_DIM;
        if (active) draw_selected_row(8, y, 224, ROW_HEIGHT - 1);
        box(16, y + 3, 8, 8, checked ? mark : UI_INK, checked ? mark : UI_LINE);
        if (checked) {
            pixel(18, y + 6, UI_INK);
            pixel(19, y + 7, UI_INK);
            pixel(20, y + 6, UI_INK);
            pixel(21, y + 5, UI_INK);
        }
        char note[32];
        const char *summary = difficulty_choices[i].summary;
        if (!applies) {
            difficulty_chapters_note(note, difficulty_choices[i].chapters);
            summary = note;
        }
        label(30, y + 2, difficulty_choices[i].name, !applies ? UI_DIM : active ? UI_FOCUS_TEXT : UI_PAPER);
        label(30, y + 11, summary, active && applies ? UI_PAPER : UI_DIM);
    }
    FOOTER({KEY_UP | KEY_DOWN, "Choose", 0}, {KEY_A, "Toggle", 0}, {KEY_B, "Back", 0});
}

void draw_audio_settings(void) {
    static const char *const levels[] = {"Off", "Low", "High"};
    settings_header("Audio", "Tools");
    for (unsigned row = 0; row < 2; row++) {
        int y = 24 + row * 32;
        bool active = nav.selected == row;
        AudioLevel level = row ? audio_effect_level() : audio_music_level();
        if (active) draw_selected_row(8, y, 224, 26);
        label(24, y + 9, row ? "Sound effects" : "Music", active ? UI_FOCUS_TEXT : UI_PAPER);
        for (unsigned i = 0; i < 3; i++) {
            int x = 106 + i * 39;
            // Solid gold marks the chosen level on the focused row; an idle row outlines it.
            bool chosen = i == level;
            box(x, y + 5, 36, 16, chosen && active ? UI_GOLD : UI_INK, chosen ? UI_GOLD : UI_LINE);
            label(x + (36 - label_width(levels[i])) / 2, y + 9, levels[i],
                  chosen ? (active ? UI_INK : UI_GOLD) : UI_DIM);
        }
    }
    AudioLevel level = nav.selected ? audio_effect_level() : audio_music_level();
    FOOTER({KEY_UP | KEY_DOWN, "Choose", 0},
           {KEY_LEFT | KEY_RIGHT, "Level",
            (uint16_t)(DIM_IF(level == AUDIO_OFF, KEY_LEFT) | DIM_IF(level == AUDIO_HIGH, KEY_RIGHT))},
           {KEY_B, "Back", 0});
}

// The Pause menu's tabs: centered, with gold triangles marking that L/R switch them.
static void settings_tabs(const char *const names[3], unsigned active, int y) {
    static const int tab_x[] = {32, 92, 151};
    static const int tab_width[] = {57, 56, 57};
    for (unsigned i = 0; i < 3; i++) {
        Color face = i == active ? UI_GOLD : UI_PANEL;
        box(tab_x[i], y, tab_width[i], 13, face, i == active ? face : UI_LINE);
        label(tab_x[i] + (tab_width[i] - label_width(names[i])) / 2, y + 3, names[i], i == active ? UI_INK : UI_PAPER);
    }
    for (int step = 0; step <= 2; step++) {
        fill(15 + step, y + 6 - step, 1, 1 + step * 2, UI_GOLD);
        fill(224 - step, y + 6 - step, 1, 1 + step * 2, UI_GOLD);
    }
}

void draw_controls(void) {
    static const char *const tabs[] = {"Explore", "Paths", "Commands"};
    // Button rows use the footer's badges; legend rows name a color or symbol instead.
    static const struct {
        uint16_t keys;
        const char *legend, *action;
    } rows[][7] = {
        {
            {KEY_UP, NULL, "Paths: choose where to go"},
            {KEY_L | KEY_R, NULL, "Focus on something nearby"},
            {KEY_A, NULL, "Act on what's in focus"},
            {KEY_LEFT | KEY_RIGHT, NULL, "Turn the story page"},
            {KEY_B, NULL, "Clear focus or switch room/reply"},
            {KEY_SELECT, NULL, "Open your bag"},
            {KEY_START, NULL, "Pause: save, map and hints"},
        }, {
            {DPAD_KEYS, NULL, "Choose a direction"},
            {KEY_A, NULL, "Travel"},
            {KEY_SELECT, NULL, "Open the map"},
            {KEY_B, NULL, "Return to the room"},
            {0, "Diagonals", "Triangles in the top bar"},
            {0, "Teal", "Known way back"},
            {0, "Dim", "Exit that never opens"},
        }, {
            {DPAD_KEYS, NULL, "Move between letters or words"},
            {KEY_A, NULL, "Type a letter or add a word"},
            {KEY_L | KEY_R, NULL, "Page through word lists"},
            {KEY_LEFT, NULL, "Return from words to keys"},
            {KEY_B, NULL, "Delete on keys, or go back"},
            {KEY_SELECT, NULL, "Jump between keys and words"},
            {KEY_START, NULL, "Send the command"},
        }
    };
    settings_header("Controls", "Tools");
    settings_tabs(tabs, controls_tab, 19);
    for (unsigned i = 0; i < 7 && rows[controls_tab][i].action; i++) {
        int y = 35 + i * 12;
        const char *legend = rows[controls_tab][i].legend;
        // Badges end at a shared right edge, as on How to play's Controls page.
        if (legend) {
            int w = label_width(legend) + 6;
            Color color = controls_tab == 1 && i == 5 ? UI_BACK :
                          controls_tab == 1 && i == 6 ? UI_DIM : UI_GOLD;
            box(54 - w, y, w, BADGE_SIZE, UI_PANEL, UI_LINE);
            label(57 - w, y + 2, legend, color);
        } else {
            int w = key_badges(0, y, rows[controls_tab][i].keys, 0, false);
            key_badges(52 - w, y, rows[controls_tab][i].keys, 0, true);
        }
        label(60, y + 2, rows[controls_tab][i].action, UI_PAPER);
        fill(8, y + 11, 224, 1, UI_PANEL);
    }
    if (controls_tab == 2) label(10, 122, "Move right past the keys to browse words", UI_BACK);
    FOOTER({KEY_L | KEY_R, "Tabs", 0}, {KEY_B, "Back", 0});
}

// Left and Right step the selected row's level, save it and play a sample cue.
void audio_settings_press(uint16_t pressed, volatile uint8_t *sram) {
    AudioLevel music = audio_music_level(), effects = audio_effect_level();
    AudioLevel *level = nav.selected ? &effects : &music;
    AudioLevel previous_level = *level;
    if ((pressed & KEY_RIGHT) && *level < AUDIO_HIGH) (*level)++;
    else if ((pressed & KEY_LEFT) && *level > AUDIO_OFF) (*level)--;
    if (*level != previous_level) {
        audio_set_levels(music, effects);
        save_write_audio(sram, music, effects);
        if (nav.selected && effects != AUDIO_OFF) audio_play_ui_cue(AUDIO_CUE_CONFIRM);
        if (!nav.selected && effects != AUDIO_OFF) audio_play_ui_cue(AUDIO_CUE_MOVE);
    }
}

// L and R switch between the Explore, Paths and Commands tabs.
void controls_press(uint16_t pressed) {
    if (pressed & KEY_L) rotate(&controls_tab, 3, false);
    else if (pressed & KEY_R) rotate(&controls_tab, 3, true);
}
