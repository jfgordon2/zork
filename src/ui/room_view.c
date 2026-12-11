#include "room_view.h"

#include <stddef.h>

#include "../achievements.h"
#include "../chapter.h"
#include "../difficulty.h"
#include "../iwram.h"
#include "../room_visuals.h"
#include "../story/attributes.h"
#include "../story/zork2/ids.h"
#include "../story/zork3/ids.h"
#include "../story_pages.h"
#include "../text.h"
#include "../transcript.h"
#include "../travel_rules.h"
#include "../video.h"
#include "../zmachine.h"
#include "map_view.h"
#include "paths.h"
#include "route_warnings.h"
#include "theme.h"
#include "ui_state.h"
#include "widgets.h"

unsigned focus;
static uint8_t focus_order[TARGET_LIMIT];
static bool focus_order_valid;
unsigned room_text_page IWRAM_DATA, room_text_pages IWRAM_DATA;
bool show_room_text IWRAM_DATA;

static int direction_label_width(unsigned direction, const char *const directions[12]) {
    if (direction >= 4 && direction <= 7) return label_width(directions[0]);
    return label_width(directions[direction]);
}

void draw_direction_label(int x, int y, unsigned direction, const char *const directions[12], Color color) {
    if (direction < 4 || direction > 7) {
        label(x, y, directions[direction], color);
        return;
    }

    // The right-angle corner marks the exit direction. Bit zero is on the left.
    static const uint8_t diagonal_triangles[4][5] = {
        {31, 30, 28, 24, 16}, // Northeast
        {16, 24, 28, 30, 31}, // Southeast
        {1, 3, 7, 15, 31},    // Southwest
        {31, 15, 7, 3, 1},    // Northwest
    };
    const uint8_t *rows = diagonal_triangles[direction - 4];
    for (int row = 0; row < 5; row++)
        for (int col = 0; col < 5; col++)
            if (rows[row] & (1 << col)) pixel(x + col, y + row + 1, color);
}






// Score and moves are drawn with small icons so they never read as a page count.
static const char *const score_icon[7] = {"...#...", "..###..", "#######", ".#####.", "..###..", ".##.##.", ".#...#."};
static const char *const moves_icon[7] = {"#####", ".#.#.", ".###.", "..#..", ".#.#.", ".###.", "#####"};

static int draw_icon(int x, int y, const char *const rows[7], Color color, bool draw) {
    int width = 0;
    while (rows[0][width]) width++;
    if (draw)
        for (int row = 0; row < 7; row++)
            for (int col = 0; col < width; col++)
                if (rows[row][col] == '#') pixel(x + col, y + row, color);
    return width;
}

// Measures (or draws, right-aligned to `right`) the score and moves status.
static int score_status(int right, bool draw) {
    char score[8], moves[8];
    number(score, (int16_t)z_global(Z_GLOBAL_SCORE));
    number(moves, z_global(Z_GLOBAL_MOVES));
    int width = draw_icon(0, 0, score_icon, UI_DIM, false) + 2 + label_width(score) + 6 +
                draw_icon(0, 0, moves_icon, UI_DIM, false) + 2 + label_width(moves);
    if (draw) {
        int x = right - width;
        x += draw_icon(x, 4, score_icon, UI_DIM, true) + 2;
        label(x, 4, score, UI_DIM);
        x += label_width(score) + 6;
        x += draw_icon(x, 4, moves_icon, UI_DIM, true) + 2;
        label(x, 4, moves, UI_DIM);
    }
    return width;
}

// The room screens' header: a gold tick, the title in cream, and context on the
// right. With show_exits and show_score that is the exits and score/moves;
// otherwise `right` names the parent menu or another short piece of context.
// (Other screens use header() from widgets.)
static void draw_header(const char *name, const char *right, bool show_exits, bool show_score) {
    header_bar();
    static const char *const directions[12] = {
        "N", "E", "S", "W", "NE", "SE", "SW", "NW", "U", "D", "I", "O"
    };
    int path_width = 0;
    unsigned back_direction = show_exits ? direction_to_previous_room() : GRAPH_DIR_OTHER;
    if (show_exits) {
        for (unsigned i = 0; i < path_count; i++)
            path_width += direction_label_width(path_options[i], directions) + (i ? 4 : 0);
    }

    // A divider separates exits from the score so letters and numbers never run together.
    int divider = show_exits && path_count && show_score ? 11 : 0;
    int status_width = show_score ? score_status(233, false) + divider :
                       right && *right ? label_width(right) : 0;
    int name_width = label_width(name);
    bool show_status = status_width != 0;
    // Reserve the same 6px gap that available_name subtracts below, with or without exits,
    // so a shown status never trims the room name.
    if (show_status && name_width + path_width + 6 + status_width + 8 > 221)
        show_status = false;

    int status_x = show_status ? 233 - status_width : 233;
    if (show_status && show_score) {
        score_status(233, true);
        if (divider) fill(status_x + 5, 3, 1, 9, UI_LINE);
    } else if (show_status) label(status_x, 4, right, UI_DIM);
    int path_right = show_status ? (divider ? status_x : status_x - 6) : 233;
    int path_x = path_right - path_width;
    int available_name = (show_exits && path_count ? path_x - 6 : path_right - 6) - 12;
    if (available_name < 0) available_name = 0;

    if (show_exits && path_count) {
        int x = path_x;
        unsigned route_direction = displayed_route_direction();
        for (unsigned i = 0; i < path_count; i++) {
            unsigned direction = path_options[i];
            int width = direction_label_width(direction, directions);
            bool back = direction == back_direction;
            bool guide = direction == route_direction;
            draw_direction_label(x, 4, direction, directions,
                                 back ? UI_BACK :
                                 always_refused(here.chapter, here.room_object, direction) ? UI_DIM : UI_GOLD);
            if (guide) fill(x, 12, width, 1, UI_BACK);
            x += width + 4;
        }
    }

    paragraph(12, 4, available_name, 1, name, UI_PAPER);
}

const char *const finished_options[FINISHED_OPTION_COUNT] = {
    "Restart chapter", "Restore saved game", "Return to trilogy"
};

static const char *finished_title(void) {
    if (here.chapter == 0) return "Zork I complete";
    if (here.chapter == 1) return "Zork II complete";
    return status.successful_ending ? "Zork III complete" : "Timeline ended";
}

const char *room_entry_text(void) {
    return transcript_room_text(here.room_name);
}

unsigned scene_animation_stage(void) {
    if (here.chapter == 2 && here.room_object == ZORK3_TREASURY && status.successful_ending) {
        const char *twins = text_find(response, "two identical mages");
        const char *dissolve = text_find(response, "your counterpart dissolves into a mist and disappears");
        unsigned first = page_offsets[page];
        unsigned end = page + 1 < page_count ? page_offsets[page + 1] : response_size;
        unsigned twin_at = twins ? (unsigned)(twins - response) : response_size;
        unsigned dissolve_at = dissolve ? (unsigned)(dissolve - response) : response_size;
        if (twins && twin_at >= first && twin_at < end) return 1;
        if (dissolve && dissolve_at < first) return 2;
        if (twins && twin_at < first && (!dissolve || dissolve_at >= end)) return 1;
        if (dissolve && dissolve_at < end) return 2;
        return 0;
    }
    if (here.chapter != 1 || here.room_object != ZORK2_LANDING) return 0;
    const char *cue = "flare and disappear";
    unsigned end = page + 1 < page_count ? page_offsets[page + 1] : response_size;
    for (unsigned i = 0; i < response_size; i++) {
        unsigned j = 0;
        while (cue[j] && i + j < response_size && response[i + j] == cue[j]) j++;
        if (!cue[j]) return i >= end ? 0 : i >= page_offsets[page] ? 1 : 2;
    }
    // A restored final snapshot has no narrated transition left to replay.
    return 2;
}

void forget_focus_order(void) {
    focus_order_valid = false;
}

void open_room_entry_text(void) {
    focus = here.nearby.count;
    show_room_text = true;
    room_text_page = room_text_pages = 0;
    const char *line = room_entry_text();
    do {
        room_text_pages++;
        line = next_story_page(line);
    } while (*line);
}

void cycle_room_focus(bool forward) {
    if (!here.nearby.count) {
        focus = 0;
        return;
    }
    if (!focus_order_valid) {
        const PuzzleMap *map = !here.dark && here.chapter == 2 && here.room_object == ZORK3_ROYAL_PUZZLE_ROOM
            ? &world.puzzle_map : NULL;
        const Color *art = !map && (!here.dark || (here.chapter == 1 && here.room_object == ZORK2_CRYPT))
            ? story_scene(here.chapter, here.room_name) : NULL;
        room_focus_order(here.chapter, here.room_object, art, map, &here.nearby, focus_order);
        focus_order_valid = true;
    }

    // Room Actions follows the rightmost target in the circular focus order.
    // B remains a direct shortcut back to Room focus.
    if (focus == here.nearby.count) {
        focus = focus_order[forward ? 0 : here.nearby.count - 1];
        return;
    }

    unsigned row = 0;
    while (row < here.nearby.count && focus_order[row] != focus) row++;
    if (row == here.nearby.count) {
        focus = focus_order[forward ? 0 : here.nearby.count - 1];
    } else if (forward) {
        focus = row + 1 < here.nearby.count ? focus_order[row + 1] : here.nearby.count;
    } else {
        focus = row ? focus_order[row - 1] : here.nearby.count;
    }
}

void draw_explore(bool reviewing) {
    bool room_text = show_room_text && !reviewing && nav.screen != FINISHED;
    unsigned shown_page = room_text ? room_text_page : page;
    unsigned shown_pages = room_text ? room_text_pages : page_count;
    bool barrow_ending = here.chapter == 0 && zork1_barrow_finished();
    char location[Z_NAME_MAX];
    const char *title = status.finished_prompt ? finished_title() :
                        (barrow_ending ? "Inside the Barrow" : current_room_label(location));
    bool show_exits = !barrow_ending && nav.screen != FINISHED;
    if (show_exits) collect_paths();
    draw_header(here.dark ? "Darkness" : title, NULL, show_exits, true);

    unsigned focused = 0;
    if (!reviewing && !barrow_ending) {
        unsigned index = nav.screen == NEARBY ? nav.selected : focus;
        if (index < here.nearby.count) focused = here.nearby.id[index];
    }

    if (here.dark) {
        fill(0, ART_Y, SCREEN_W, ART_HEIGHT, UI_BLACK);
        if (here.chapter == 1 && here.room_object == ZORK2_CRYPT)
            draw_room_details(here.chapter, here.room_object, story_scene(here.chapter, here.room_name),
                              &here.nearby, focused);
    }
    else if (here.chapter == 2 && here.room_object == ZORK3_ROYAL_PUZZLE_ROOM)
        draw_puzzle_map(&world.puzzle_map, &here.nearby, focused);
    else {
        const Color *art = story_scene(here.chapter, here.room_name);
        scene_rows(ART_Y, art + 10 * SCREEN_W, ART_HEIGHT);
        if (here.chapter == 2 && here.room_object == ZORK3_PUZZLE_ENTRANCE_ALT &&
            text_has(response, "With the help of the ladder, you exit the puzzle."))
            draw_puzzle_exit_ladder();
        if (!barrow_ending) draw_room_details(here.chapter, here.room_object, art, &here.nearby, focused);
    }
    if (nav.screen == FINISHED && here.chapter == 2 && here.room_object == ZORK3_TREASURY && status.successful_ending)
        draw_z3_ending_cue(scene_animation_stage());
    if (!reviewing && !status.busy && award_notice_frames && (nav.screen == EXPLORE || nav.screen == FINISHED)) {
        box(8, 51, 224, 31, UI_INK, UI_GOLD);
        draw_award_star(16, 62);
        label(29, 55, "Achievement Unlocked", UI_GOLD);
        label(29, 68, awards[award_notice].name, UI_FOCUS_TEXT);
    }

    fill(0, TEXT_Y, SCREEN_W, FOOT_Y - TEXT_Y, UI_PANEL);
    fill(0, TEXT_Y, SCREEN_W, 1, UI_LINE);
    bool room_strip = reviewing || (!barrow_ending && nav.screen != FINISHED);
    bool page_control = !status.busy && shown_pages > 1;
    bool response_strip = room_strip || (nav.screen == FINISHED && page_control);
    if (response_strip) {
        int text_right = 232;
        fill(0, TEXT_Y + 1, SCREEN_W, 11, UI_INK);
        if (page_control) {
            char counter[16];
            counter_text(counter, shown_page + 1, shown_pages);
            int arrow_width = 9;
            int next_x = text_right - arrow_width;
            int counter_x = next_x - 4 - label_width(counter);
            int previous_x = counter_x - 4 - arrow_width;
            Color previous_color = shown_page ? UI_GOLD : UI_DIM;
            Color next_color = shown_page + 1 < shown_pages ? UI_GOLD : UI_DIM;
            dpad_badge(previous_x, TEXT_Y + 2, arrow_width, KEY_LEFT, UI_PANEL, UI_LINE, previous_color);
            label(counter_x, TEXT_Y + 3, counter, UI_PAPER);
            dpad_badge(next_x, TEXT_Y + 2, arrow_width, KEY_RIGHT, UI_PANEL, UI_LINE, next_color);
            text_right = previous_x - 6;
        }
        const char *warning = !status.busy && (nav.screen == EXPLORE || reviewing) ? room_warning() : NULL;
        if (warning) {
            int warning_x = text_right - label_width(warning);
            label(warning_x, TEXT_Y + 3, warning, UI_WARNING);
            fill(warning_x - 5, TEXT_Y + 3, 1, 7, UI_LINE);
            text_right = warning_x - 8;
        }
        if (!warning && status.hint_nudge && !status.busy && !reviewing && nav.screen == EXPLORE &&
            (z_difficulty() & DIFFICULTY_HINTS)) {
            static const char nudge[] = "Hint available";
            int nudge_x = text_right - label_width(nudge);
            label(nudge_x, TEXT_Y + 3, nudge, UI_BACK);
            fill(nudge_x - 5, TEXT_Y + 3, 1, 7, UI_LINE);
            text_right = nudge_x - 8;
        }
        if (room_strip) {
            char item[Z_NAME_MAX] = "Room actions";
            if (!reviewing) draw_target_focus_box(true);
            if (focused) {
                draw_story_icon(here.chapter, focused, 8, TEXT_Y + 2);
                story_name(here.chapter, focused, item);
                if (here.chapter == 2 && here.room_object == ZORK3_PRISON_CELL && focused == ZORK3_DUNGEON_MASTER_11 &&
                    !z_attr(ZORK3_CELL_DOOR, ATTR_OPEN)) {
                    item[0] = 0;
                    append_text(item, sizeof(item), "Dungeon Master (outside)");
                }
            }
            int text_x = focused ? 22 : 8;
            paragraph(text_x, TEXT_Y + 3, text_right - text_x, 1, reviewing ? "Last response" : item, UI_GOLD);
        }
    }
    int story_y = TEXT_Y + (response_strip ? 15 : 5);
    if (status.busy) label(8, story_y, "One moment...", UI_DIM);
    else {
        const char *line = response + page_offsets[page];
        if (room_text) {
            line = room_entry_text();
            for (unsigned i = 0; i < shown_page; i++) line = next_story_page(line);
        }
        paragraph(8, story_y, 224, STORY_LINES, line, UI_PAPER);
    }
    if (reviewing) {
        FOOTER({KEY_B, "Back", 0});
    } else if (nav.screen == FINISHED) {
        if (page + 1 < page_count && status.finished_prompt) {
            FOOTER({KEY_A, "Read more", 0}, {KEY_B, "Skip to end", 0});
        } else if (page + 1 < page_count) {
            FOOTER({KEY_A, "Read more", 0}, {KEY_SELECT, "Quit", 0}, {KEY_B, "Skip to end", 0});
        } else {
            FOOTER({KEY_A, status.finished_prompt ? "Options" : "Return to trilogy", 0});
        }
    } else {
        FOOTER({KEY_UP, "Paths", 0}, {KEY_L | KEY_R, "Focus", 0}, {KEY_A, "Act", 0},
               {KEY_SELECT, "Bag", 0}, {KEY_B, "Back", 0});
    }
}

void draw_finished_menu(void) {
    draw_header(finished_title(), NULL, false, true);

    if (here.dark) fill(0, ART_Y, SCREEN_W, ART_HEIGHT, UI_BLACK);
    else {
        const Color *art = story_scene(here.chapter, here.room_name);
        scene_rows(ART_Y, art + 10 * SCREEN_W, ART_HEIGHT);
        if (!(here.chapter == 0 && zork1_barrow_finished()))
            draw_room_details(here.chapter, here.room_object, art, &here.nearby, 0);
    }
    if (here.chapter == 2 && here.room_object == ZORK3_TREASURY && status.successful_ending)
        draw_z3_ending_cue(2);

    fill(0, TEXT_Y, SCREEN_W, FOOT_Y - TEXT_Y, UI_PANEL);
    fill(0, TEXT_Y, SCREEN_W, 1, UI_LINE);
    paragraph(8, TEXT_Y + 3, 224, 1, "Choose what to do next", UI_GOLD);
    fill(8, TEXT_Y + 13, SCREEN_W - 16, 1, UI_LINE);
    for (unsigned i = 0; i < sizeof(finished_options) / sizeof(finished_options[0]); i++) {
        int y = TEXT_Y + 16 + (int)i * 10;
        if (i == nav.selected) draw_selected_row(7, y, 226, 10);
        paragraph(14, y + 1, 216, 1, finished_options[i], i == nav.selected ? UI_FOCUS_TEXT : UI_PAPER);
    }
    FOOTER({KEY_UP | KEY_DOWN, "Choose", 0}, {KEY_A, "Select", 0}, {KEY_B, "Back", 0});
}
