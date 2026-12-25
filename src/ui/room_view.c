#include "room_view.h"

#include <stddef.h>

#include "../achievements.h"
#include "../chapter.h"
#include "../difficulty.h"
#include "../iwram.h"
#include "../room_visuals.h"
#include "../story/attributes.h"
#include "../story/chapter_rules.h"
#include "../story/screens.h"
#include "../story_pages.h"
#include "../text.h"
#include "../transcript.h"
#include "../travel_rules.h"
#include "../video.h"
#include "../zmachine.h"
#include "map_view.h"
#include "../route_guidance.h"
#include "paths.h"
#include "route_warnings.h"
#include "theme.h"
#include "ui_state.h"
#include "widgets.h"

static const StoryScreens *screens(void) { return chapter_rules[here.chapter].screens; }

// The story's closing scene, drawn without the room's details or exits.
static bool ending_scene(void) { return screens()->ending_scene && screens()->ending_scene(); }

// Whether the room's scene shows even in the dark.
static bool dark_scene(void) { return screens()->dark_scene && screens()->dark_scene(here.room_object); }

static bool puzzle_room(void) {
    return here.room_object && here.room_object == chapter_rules[here.chapter].puzzle_room;
}

unsigned focus;
static uint8_t focus_order[TARGET_LIMIT];
static bool focus_order_valid;
unsigned room_text_page IWRAM_DATA, room_text_pages IWRAM_DATA;
bool show_room_text IWRAM_DATA;

static int direction_label_width(unsigned direction, const char *const directions[12]) {
    if (direction >= GRAPH_DIR_NORTHEAST && direction <= GRAPH_DIR_NORTHWEST) return label_width(directions[0]);
    return label_width(directions[direction]);
}

void draw_direction_label(int x, int y, unsigned direction, const char *const directions[12], Color color) {
    if (direction < GRAPH_DIR_NORTHEAST || direction > GRAPH_DIR_NORTHWEST) {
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
    // The header names compass exits only; Launch stays in the Paths menu.
    unsigned exit_count = 0;
    if (show_exits) {
        while (exit_count < path_count && path_options[exit_count] < GRAPH_DIR_OTHER) exit_count++;
        for (unsigned i = 0; i < exit_count; i++)
            path_width += direction_label_width(path_options[i], directions) + (i ? 4 : 0);
    }

    // A divider separates exits from the score so letters and numbers never run together.
    int divider = show_exits && exit_count && show_score ? 11 : 0;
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
    int available_name = (show_exits && exit_count ? path_x - 6 : path_right - 6) - 12;
    if (available_name < 0) available_name = 0;

    if (show_exits && exit_count) {
        int x = path_x;
        unsigned route_direction = displayed_route_direction();
        for (unsigned i = 0; i < exit_count; i++) {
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

static const char *const finished_options[FINISHED_OPTION_COUNT] = {
    "Restore saved game", "Restart chapter", "Return to trilogy"
};

const char *finished_title(void) {
    const StoryScreens *story = screens();
    return status.successful_ending ? story->won_title : story->lost_title;
}

const char *room_entry_text(void) {
    return transcript_room_text(here.room_name);
}

unsigned scene_animation_stage(void) {
    if (!screens()->animation_stage) return 0;
    unsigned end = page + 1 < page_count ? page_offsets[page + 1] : response_size;
    return screens()->animation_stage(here.room_object, status.successful_ending, response, response_size,
                                      page_offsets[page], end);
}

void forget_focus_order(void) {
    focus_order_valid = false;
}

void open_room_entry_text(void) {
    focus = here.nearby.count;
    show_room_text = true;
    room_text_pages = 0;
    const char *base = room_entry_text(), *line = base;
    do {
        room_text_pages++;
        line = next_story_page(base, line, false);
    } while (*line);
}

static void prepare_focus_order(void) {
    if (!here.nearby.count) {
        focus = 0;
        return;
    }
    if (!focus_order_valid) {
        const PuzzleMap *map = !here.dark && puzzle_room() ? &world.puzzle_map : NULL;
        const Color *art = !map && (!here.dark || dark_scene()) ? story_scene(here.chapter, here.room_name) : NULL;
        room_focus_order(here.chapter, here.room_object, art, map, &here.nearby, focus_order);
        focus_order_valid = true;
    }
}

bool focus_revealed_objects(const Targets *previous) {
    bool revealed[TARGET_LIMIT] = {false};
    unsigned count = 0, single = 0;
    for (unsigned i = 0; i < here.nearby.count; i++) {
        unsigned j = 0;
        while (j < previous->count && previous->id[j] != here.nearby.id[i]) j++;
        if (j == previous->count) {
            revealed[i] = true;
            single = i;
            count++;
        }
    }
    if (!count) return false;
    if (count == 1) {
        focus = single;
        return true;
    }

    // Keep the new group at its leftmost member, preserving spatial order
    // within the group and among the other objects. R visits each reveal.
    prepare_focus_order();
    unsigned first = 0;
    while (!revealed[focus_order[first]]) first++;
    focus = focus_order[first];
    unsigned next = first + 1;
    for (unsigned i = next; i < here.nearby.count; i++) {
        unsigned item = focus_order[i];
        if (!revealed[item]) continue;
        for (unsigned j = i; j > next; j--) focus_order[j] = focus_order[j - 1];
        focus_order[next++] = item;
    }
    return true;
}

void cycle_room_focus(bool forward) {
    prepare_focus_order();
    if (!here.nearby.count) return;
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

static bool award_notice_shown(void) {
    return !status.busy && award_notice_frames &&
           (nav.screen == EXPLORE || nav.screen == FINISHED || nav.screen == DEATH_REPLY);
}

void draw_room_scene(unsigned focused) {
    if (here.dark) {
        fill(0, ART_Y, SCREEN_W, ART_HEIGHT, UI_BLACK);
        if (dark_scene())
            draw_room_details(here.chapter, here.room_object, story_scene(here.chapter, here.room_name),
                              &here.nearby, focused);
    }
    else if (puzzle_room())
        draw_puzzle_map(&world.puzzle_map, &here.nearby, focused,
                        nav.screen != DEAD_END && !award_notice_shown());
    else {
        const Color *art = story_scene(here.chapter, here.room_name);
        scene_rows(ART_Y, art + 10 * SCREEN_W, ART_HEIGHT);
        if (screens()->scene_overlay) screens()->scene_overlay(here.room_object, response);
        if (!ending_scene()) draw_room_details(here.chapter, here.room_object, art, &here.nearby, focused);
    }
}

unsigned shown_story_pages(void) {
    return show_room_text ? room_text_pages : page_count;
}

// Measures the last row of the page starting at line.
static int last_row_width(const char *base, const char *line, bool verse) {
    int width = 0;
    for (unsigned row = 0; *line && row < STORY_LINES; row++) {
        const char *end;
        const char *next = story_wrap_line(base, line, 224, verse, &end, &width);
        width += text_span_width(line, end);
        line = next;
    }
    return width;
}

// The focus row above a reply can name something else, so a bare "Taken.",
// "Opened." or "Closed." is shown as "Leaflet taken." Only the drawing changes:
// the reply and the story log keep the story's words. Returns false for any
// other reply.
static bool named_reply(char out[Z_NAME_MAX + 8]) {
    static const char *const replies[][2] = {
        {"Taken.", " taken."}, {"Opened.", " opened."}, {"Closed.", " closed."}
    };
    const char *ending = NULL;
    for (unsigned i = 0; i < sizeof(replies) / sizeof(replies[0]) && !ending; i++) {
        unsigned n = 0;
        while (replies[i][0][n] && response[n] == replies[i][0][n]) n++;
        if (!replies[i][0][n] && (!response[n] || response[n] == '\n')) ending = replies[i][1];
    }
    if (!ending) return false;
    // After an order ("robot, take sphere") someone else did it.
    for (const char *c = reply_command; *c; c++) if (*c == ',' || *c == '"') return false;
    unsigned object = z_global(chapter_rules[here.chapter].direct_object);
    if (!object || object > z_object_count()) return false;
    story_name(here.chapter, object, out);
    append_text(out, Z_NAME_MAX + 8, ending);
    return label_width(out) <= 224;
}

// Marks a page with more to read: an arrow in the margin beside its last row,
// and the word too when the row leaves space for it.
static void draw_more_marker(int y, int last_width) {
    static const char more[] = "More";
    int x = 231 - label_width(more);
    if (8 + last_width + 6 <= x) label(x, y, more, UI_GOLD);
    for (int col = 0; col < 4; col++) fill(233 + col, y + col, 1, 7 - 2 * col, UI_GOLD);
}

void draw_explore(bool reviewing) {
    // Only the reply matters now: the chapter is over, or an alert follows a death.
    bool closing = nav.screen == FINISHED || nav.screen == DEATH_REPLY;
    bool room_text = show_room_text && !reviewing && !closing;
    unsigned shown_page = room_text ? room_text_page : page;
    unsigned shown_pages = room_text ? room_text_pages : page_count;
    bool ending = ending_scene();
    char location[Z_NAME_MAX];
    const char *title = status.finished_prompt ? finished_title() :
                        (ending ? screens()->ending_title : current_room_label(location));
    bool show_exits = !ending && !closing;
    if (show_exits) collect_paths();
    draw_header(here.dark ? "Darkness" : title, NULL, show_exits, true);

    unsigned focused = 0;
    if (!reviewing && !ending && nav.screen != DEATH_REPLY) {
        unsigned index = nav.screen == NEARBY ? nav.selected : focus;
        if (index < here.nearby.count) focused = here.nearby.id[index];
    }

    draw_room_scene(focused);
    if (nav.screen == FINISHED && screens()->ending_art)
        screens()->ending_art(here.room_object, status.successful_ending, scene_animation_stage());
    if (!reviewing && award_notice_shown()) {
        box(8, 51, 224, 31, UI_INK, UI_GOLD);
        draw_award_star(16, 62);
        label(29, 55, "Achievement unlocked", UI_GOLD);
        label(29, 68, awards[award_notice].name, UI_FOCUS_TEXT);
    }

    fill(0, TEXT_Y, SCREEN_W, FOOT_Y - TEXT_Y, UI_PANEL);
    fill(0, TEXT_Y, SCREEN_W, 1, UI_LINE);
    bool room_strip = reviewing || (!ending && !closing);
    bool page_control = !status.busy && shown_pages > 1;
    bool response_strip = room_strip || (closing && page_control);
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
                if (screens()->focus_name) screens()->focus_name(here.room_object, focused, item);
            }
            int text_x = focused ? 22 : 8;
            paragraph(text_x, TEXT_Y + 3, text_right - text_x, 1, reviewing ? "Last response" : item, UI_GOLD);
        }
    }
    int story_y = TEXT_Y + (response_strip ? 15 : 5);
    if (status.busy) label(8, story_y, "One moment...", UI_DIM);
    else {
        const char *base = response, *line = response + page_offsets[page];
        if (room_text) {
            base = line = room_entry_text();
            for (unsigned i = 0; i < shown_page; i++) line = next_story_page(base, line, false);
        }
        bool verse = !room_text && response_is_reading;
        unsigned row = 0;
        char named[Z_NAME_MAX + 8];
        if (!room_text && line == response && named_reply(named)) {
            const char *end;
            int indent;
            label(8, story_y, named, UI_PAPER);
            line = story_wrap_line(base, line, 224, verse, &end, &indent);
            row = 1;
        }
        story_paragraph(8, story_y + 10 * (int)row, 224, STORY_LINES - (int)row, base, line, verse, UI_PAPER);
        if (shown_page + 1 < shown_pages)
            draw_more_marker(story_y + 10 * (STORY_LINES - 1),
                             last_row_width(base, room_text ? line : response + page_offsets[page], verse));
    }
    if (reviewing) {
        FOOTER({KEY_B, "Back", 0});
    } else if (nav.screen == DEATH_REPLY) {
        if (page + 1 < page_count) FOOTER({KEY_A, "Read more", 0}, {KEY_B, "Skip to end", 0});
        else FOOTER({KEY_A, "Continue", 0});
    } else if (nav.screen == FINISHED) {
        if (page + 1 < page_count && status.finished_prompt) {
            FOOTER({KEY_A, "Read more", 0}, {KEY_B, "Skip to end", 0});
        } else if (page + 1 < page_count) {
            FOOTER({KEY_A, "Read more", 0}, {KEY_SELECT, "Quit", 0}, {KEY_B, "Skip to end", 0});
        } else {
            FOOTER({KEY_A, status.finished_prompt ? "Options" : "Return to trilogy", 0});
        }
    } else {
        FOOTER({KEY_UP, "Paths", 0}, {KEY_L | KEY_R, "Focus", DIM_IF(!here.nearby.count, KEY_L | KEY_R)}, {KEY_A, "Act", 0},
               {KEY_SELECT, "Bag", 0}, {KEY_B, focused ? "Back" : room_text ? "Reply" : "Room", 0});
    }
}

void draw_dead_end(const char *reason, const char *save, unsigned selected) {
    draw_explore(false);
    // The same box an achievement notice uses.
    box(8, 51, 224, 31, UI_INK, UI_WARNING);
    label(16, 55, "This run can't be won", UI_WARNING);
    paragraph(16, 68, 208, 1, reason, UI_FOCUS_TEXT);

    static const char *const options[DEAD_END_OPTION_COUNT][2] = {
        {"Restore saved game", NULL}, {"Restart chapter", "From the start"}, {"Continue anyway", "Can't be won"},
    };
    fill(0, TEXT_Y, SCREEN_W, FOOT_Y - TEXT_Y, UI_INK);
    fill(0, TEXT_Y, SCREEN_W, 1, UI_LINE);
    label(8, TEXT_Y + 3, "Choose what to do next", UI_GOLD);
    fill(8, TEXT_Y + 12, SCREEN_W - 16, 1, UI_LINE);
    for (unsigned i = 0; i < DEAD_END_OPTION_COUNT; i++) {
        int y = TEXT_Y + 14 + (int)i * DRAWER_ROW_HEIGHT;
        bool unavailable = i == DEAD_END_RESTORE && !save;
        const char *detail = i == DEAD_END_RESTORE ? (save ? save : "No save") : options[i][1];
        if (i == selected) draw_selected_row(7, y, 226, DRAWER_ROW_HEIGHT);
        label(14, y + 1, options[i][0], unavailable ? UI_DIM : i == selected ? UI_FOCUS_TEXT : UI_PAPER);
        label(226 - label_width(detail), y + 1, detail, i == DEAD_END_CONTINUE ? UI_WARNING : UI_DIM);
    }
    FOOTER({KEY_UP | KEY_DOWN, "Choose", 0}, {KEY_A, "Select", 0});
}

void draw_finished_menu(bool can_restore) {
    draw_header(finished_title(), NULL, false, true);

    if (here.dark) fill(0, ART_Y, SCREEN_W, ART_HEIGHT, UI_BLACK);
    else {
        const Color *art = story_scene(here.chapter, here.room_name);
        scene_rows(ART_Y, art + 10 * SCREEN_W, ART_HEIGHT);
        if (!ending_scene())
            draw_room_details(here.chapter, here.room_object, art, &here.nearby, 0);
    }
    if (screens()->ending_art) screens()->ending_art(here.room_object, status.successful_ending, 2);

    fill(0, TEXT_Y, SCREEN_W, FOOT_Y - TEXT_Y, UI_PANEL);
    fill(0, TEXT_Y, SCREEN_W, 1, UI_LINE);
    paragraph(8, TEXT_Y + 3, 224, 1, "Choose what to do next", UI_GOLD);
    fill(8, TEXT_Y + 13, SCREEN_W - 16, 1, UI_LINE);
    for (unsigned i = 0; i < sizeof(finished_options) / sizeof(finished_options[0]); i++) {
        int y = TEXT_Y + 16 + (int)i * 10;
        if (i == nav.selected) draw_selected_row(7, y, 226, 10);
        bool unavailable = i == FINISHED_RESTORE && !can_restore;
        paragraph(14, y + 1, 216, 1, finished_options[i],
                  unavailable ? UI_DIM : i == nav.selected ? UI_FOCUS_TEXT : UI_PAPER);
    }
    FOOTER({KEY_UP | KEY_DOWN, "Choose", 0}, {KEY_A, "Select", 0}, {KEY_B, "Back", 0});
}
