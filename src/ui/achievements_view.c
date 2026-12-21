#include "achievements_view.h"

#include "../achievements.h"
#include "../story/chapter_rules.h"
#include "../text.h"
#include "pause_menu.h"
#include "theme.h"
#include "widgets.h"

unsigned award_chapter;
bool award_from_launcher;
AwardResetStatus award_reset_status;

void open_achievements(unsigned chapter, bool from_launcher) {
    award_chapter = chapter;
    award_from_launcher = from_launcher;
    nav.screen = ACHIEVEMENTS;
    nav.selected = 0;
}

bool title_achievement_screen(Screen s) {
    return s == TRILOGY_ACHIEVEMENTS || s == ACHIEVEMENT_RESET_CONFIRM ||
           (award_from_launcher && (s == ACHIEVEMENTS || s == ACHIEVEMENT_DETAIL));
}

bool award_revealed(unsigned id) {
    if (award_earned(id) || awards[id].visible) return true;
    if (award_from_launcher || award_chapter != here.chapter) return false;
    return award_hinted(id, world.visited, world.notes, here.room_object);
}

static unsigned award_rows(unsigned *rows) {
    unsigned count = 0, base = award_chapter * AWARDS_PER_CHAPTER;
    for (unsigned i = base; i < base + AWARDS_PER_CHAPTER; i++) {
        if (!award_revealed(i)) continue;
        if (rows) rows[count] = i;
        count++;
    }
    if (count < AWARDS_PER_CHAPTER) {
        if (rows) rows[count] = AWARD_COUNT;
        count++;
    }
    return count;
}

void award_mark_read(volatile uint8_t *sram) {
    if (award_clear_unread(award_chapter)) save_write_achievements(sram, award_ledger);
}

static void draw_award_check(int x, int y, bool earned, bool fresh) {
    box(x, y, 7, 7, UI_PANEL, fresh ? UI_GOLD : UI_LINE);
    if (!earned) return;
    pixel(x + 1, y + 3, UI_GOLD);
    pixel(x + 2, y + 4, UI_GOLD);
    pixel(x + 3, y + 3, UI_GOLD);
    pixel(x + 4, y + 2, UI_GOLD);
    pixel(x + 5, y + 1, UI_GOLD);
}

void draw_achievements(void) {
    unsigned rows[AWARDS_PER_CHAPTER];
    unsigned count = award_rows(rows);
    bool detail = nav.screen == ACHIEVEMENT_DETAIL;
    fill(0, 0, SCREEN_W, FOOT_Y, UI_INK);
    // The right of the header names the screen these were opened from; the
    // chapter being shown leads the gold line below.
    header(detail ? "Achievement" : "Achievements", award_from_launcher ? "Trilogy" : "Game");
    if (detail) {
        unsigned id = rows[nav.selected];
        bool earned = award_earned(id);
        // One card: name with its status on the right, then the description. A
        // story can give an award it lists early a status of its own.
        const ChapterRules *rules = &chapter_rules[award_chapter];
        const char *clue = !earned && rules->award_status ? rules->award_status(id) : NULL;
        const char *status = earned ? "Unlocked" : clue ? clue : "Not yet earned";
        box(8, 22, 224, 80, UI_PANEL, earned ? UI_GOLD : UI_LINE);
        draw_award_check(15, 29, earned, false);
        label(28, 29, awards[id].name, UI_FOCUS_TEXT);
        label(225 - label_width(status), 29, status,
              earned || clue ? UI_GOLD : UI_DIM);
        fill(15, 42, 210, 1, UI_LINE);
        paragraph(15, 49, 208, 4, awards[id].description, UI_PAPER);
        FOOTER({KEY_B, "Back", 0});
        return;
    }

    unsigned unlocked = award_unlocked_count(award_chapter);
    fill(0, ART_Y, SCREEN_W, 33, UI_BLACK);
    char chapter_line[64];
    chapter_line[0] = 0;
    append_text(chapter_line, sizeof chapter_line, chapters[award_chapter].title);
    append_text(chapter_line, sizeof chapter_line, ": ");
    append_text(chapter_line, sizeof chapter_line, chapters[award_chapter].subtitle);
    label(8, 21, chapter_line, UI_GOLD);
    char progress[32], total[8];
    number(progress, unlocked);
    append_text(progress, sizeof(progress), "/");
    number(total, AWARDS_PER_CHAPTER);
    append_text(progress, sizeof(progress), total);
    append_text(progress, sizeof(progress), " unlocked");
    label(8, 34, progress, UI_PAPER);
    box(115, 34, 116, 8, UI_PANEL, UI_LINE);
    if (unlocked) fill(117, 36, (112 * unlocked + 9) / AWARDS_PER_CHAPTER, 4, UI_GOLD);
    fill(0, 47, SCREEN_W, 1, UI_LINE);

    enum { ROWS_ON_SCREEN = 7 };
    unsigned first = nav.selected < ROWS_ON_SCREEN ? 0 : nav.selected - ROWS_ON_SCREEN + 1;
    unsigned fresh = award_new();
    if (count > ROWS_ON_SCREEN) scroll_arrows(212, 22, first != 0, first + ROWS_ON_SCREEN < count);
    for (unsigned i = first; i < count && i < first + ROWS_ON_SCREEN; i++) {
        unsigned id = rows[i];
        int y = 50 + (int)(i - first) * 13;
        if (i == nav.selected) draw_selected_row(7, y, 226, 11);
        if (id == AWARD_COUNT) {
            label(13, y + 2, "?", UI_DIM);
            label(24, y + 2, "Undiscovered", UI_DIM);
            continue;
        }
        draw_award_check(12, y + 2, award_earned(id), id == fresh);
        label(24, y + 2, awards[id].name, i == nav.selected ? UI_FOCUS_TEXT : award_earned(id) ? UI_PAPER : UI_DIM);
        if (id == fresh) label(202, y + 2, "New", UI_GOLD);
    }
    FootHint move = {KEY_UP | KEY_DOWN, "Choose",
                     DIM_IF(!nav.selected, KEY_UP) | DIM_IF(nav.selected + 1 == count, KEY_DOWN)};
    FootHint details = {KEY_A, "Select", DIM_IF(rows[nav.selected] == AWARD_COUNT, KEY_A)};
    if (award_from_launcher)
        FOOTER(move, details, {KEY_B, "Back", 0});
    else
        FOOTER(move, {KEY_L | KEY_R, "Chapter",
                      (uint16_t)(DIM_IF(!award_chapter, KEY_L) | DIM_IF(award_chapter + 1 == CHAPTERS, KEY_R))},
               details, {KEY_B, "Back", 0});
}

void draw_trilogy_achievements(void) {
    bool confirming = nav.screen == ACHIEVEMENT_RESET_CONFIRM;
    unsigned total = award_total_unlocked();
    unsigned row = confirming ? CHAPTERS : nav.selected;
    char progress[32];
    fill(0, 0, SCREEN_W, FOOT_Y, UI_INK);
    header("Achievements", "Trilogy");
    box(8, 23, 224, 20, UI_PANEL, UI_LINE);
    draw_award_star(16, 29);
    counter_text(progress, total, AWARD_COUNT);
    append_text(progress, sizeof progress, " unlocked");
    label(28, 29, progress, UI_PAPER);
    for (unsigned game = 0; game < CHAPTERS; game++) {
        int y = 49 + (int)game * 15;
        if (game == row) draw_selected_row(8, y, 224, 13);
        label(15, y + 3, chapters[game].title, game == row ? UI_FOCUS_TEXT : UI_PAPER);
        counter_text(progress, award_unlocked_count(game), AWARDS_PER_CHAPTER);
        label(223 - label_width(progress), y + 3, progress, UI_BACK);
        fill(8, y + 13, 224, 1, UI_LINE);
    }
    if (row == CHAPTERS) draw_selected_row(8, 100, 224, 13);
    label(15, 103, "Reset all achievements", !total ? UI_DIM : row == CHAPTERS ? UI_FOCUS_TEXT : UI_PAPER);
    if (award_reset_status == AWARD_RESET_DONE) label(15, 122, "Achievements reset.", UI_BACK);
    if (award_reset_status == AWARD_RESET_FAILED) label(15, 122, "Could not reset achievements.", UI_WARNING);

    if (confirming) {
        tint_rect(0, ART_Y, SCREEN_W, FOOT_Y - ART_Y, UI_BLACK, 10);
        box(8, 36, 224, 87, UI_INK, UI_LINE);
        fill(9, 37, 222, 14, UI_PANEL);
        label(15, 40, "Reset all achievements?", UI_GOLD);
        char prompt[64] = "Clear ";
        number(progress, total);
        append_text(prompt, sizeof prompt, progress);
        append_text(prompt, sizeof prompt, total == 1 ? " unlock across all three games?" :
                                                       " unlocks across all three games?");
        paragraph(15, 57, 210, 2, prompt, UI_PAPER);
        label(15, 76, "Saved games and settings are kept.", UI_DIM);
        draw_selected_row(12, nav.selected ? 103 : 88, 216, 13);
        label(20, 91, "Cancel", nav.selected ? UI_PAPER : UI_FOCUS_TEXT);
        label(20, 106, "Reset achievements", UI_WARNING);
    }
    unsigned last_row = confirming ? 1 : total ? CHAPTERS : CHAPTERS - 1;
    FOOTER({KEY_UP | KEY_DOWN, "Choose", DIM_IF(!nav.selected, KEY_UP) | DIM_IF(nav.selected == last_row, KEY_DOWN)},
           {KEY_A, "Select", 0}, {KEY_B, "Back", 0});
}

void trilogy_achievements_press(uint16_t pressed) {
    unsigned last_row = award_total_unlocked() ? CHAPTERS : CHAPTERS - 1;
    if (pressed & KEY_B) nav.screen = LAUNCHER;
    else if ((pressed & KEY_UP) && nav.selected) nav.selected--;
    else if ((pressed & KEY_DOWN) && nav.selected < last_row) nav.selected++;
    else if (pressed & KEY_A) {
        if (nav.selected < CHAPTERS) open_achievements(nav.selected, true);
        else if (last_row == CHAPTERS) {
            nav.screen = ACHIEVEMENT_RESET_CONFIRM;
            nav.selected = 0;
        }
    }
}

void achievement_reset_press(uint16_t pressed, volatile uint8_t *sram) {
    if (pressed & KEY_B) {
        nav.screen = TRILOGY_ACHIEVEMENTS;
        nav.selected = CHAPTERS;
    } else if (pressed & KEY_UP) nav.selected = 0;
    else if (pressed & KEY_DOWN) nav.selected = 1;
    else if (pressed & KEY_A) {
        nav.screen = TRILOGY_ACHIEVEMENTS;
        if (nav.selected) {
            const uint8_t empty[ACHIEVEMENT_LEDGER_BYTES] = {0};
            if (save_write_achievements(sram, empty)) {
                award_forget_all();
                award_reset_status = AWARD_RESET_DONE;
                nav.selected = here.chapter;
                return;
            }
            award_reset_status = AWARD_RESET_FAILED;
        }
        nav.selected = CHAPTERS;
    }
}

void achievements_press(uint16_t pressed, volatile uint8_t *sram) {
    if (nav.screen != ACHIEVEMENTS) return;
    unsigned count = award_rows(0);
    if (!award_from_launcher && (pressed & KEY_L) && award_chapter) {
        award_mark_read(sram);
        award_chapter--;
        nav.selected = 0;
    } else if (!award_from_launcher && (pressed & KEY_R) && award_chapter + 1 < CHAPTERS) {
        award_mark_read(sram);
        award_chapter++;
        nav.selected = 0;
    } else if ((pressed & KEY_UP) && nav.selected) nav.selected--;
    else if ((pressed & KEY_DOWN) && nav.selected + 1 < count) nav.selected++;
    else if (pressed & KEY_A) {
        unsigned rows[AWARDS_PER_CHAPTER];
        award_rows(rows);
        if (rows[nav.selected] != AWARD_COUNT) nav.screen = ACHIEVEMENT_DETAIL;
    }
}

void achievements_back(volatile uint8_t *sram) {
    if (nav.screen == ACHIEVEMENT_DETAIL) {
        nav.screen = ACHIEVEMENTS;
        return;
    }
    award_mark_read(sram);
    if (award_from_launcher) {
        nav.screen = TRILOGY_ACHIEVEMENTS;
        nav.selected = award_chapter;
    } else {
        nav.screen = PAUSE;
        nav.selected = PAUSE_AWARDS_ROW;
    }
}
