#include "hints_view.h"

#include "../text.h"
#include "../video.h"
#include "map_view.h"
#include "pause_menu.h"
#include "theme.h"
#include "widgets.h"

// Whether the browser lists this room's hints or the whole guide, which guide
// section it is in, and whether the open hint came from Next steps.
static bool hint_local, hint_from_next_steps;
static unsigned hint_menu;
unsigned hint_step, hint_offset;
const HintEntry *hint_topic;
const char *hint_context_label;
// A Next step's own words, shown as the first hint when it opens a guide
// question whose first clue says something else.
static const char *hint_lead;

const RoomHint *current_room_hint(void) {
    return here.dark ? NULL : room_hint(here.chapter, here.room_object);
}

unsigned room_hint_rows(void) {
    return hint_local && current_room_hint() != NULL;
}

static const ContextHint *room_context_hint_at(unsigned row) {
    return here.dark ? NULL : context_hint(here.chapter, here.room_object, &here.nearby, row);
}

const ContextHint *context_hint_at(unsigned row) {
    return hint_local ? room_context_hint_at(row) : NULL;
}

static bool room_has_hints(void) {
    return current_room_hint() != NULL || room_context_hint_at(0) != NULL;
}

unsigned local_hint_rows(void) {
    unsigned contextual = 0;
    while (context_hint_at(contextual)) contextual++;
    return room_hint_rows() + contextual;
}

unsigned hint_browser_count(void) {
    return hint_local ? local_hint_rows() : hint_guide(here.chapter)[hint_menu].count;
}

const HintEntry *hint_browser_entry(unsigned row) {
    const HintEntry *guide = hint_guide(here.chapter);
    if (!hint_local) return &guide[guide[hint_menu].first + row];
    unsigned room_rows = room_hint_rows();
    if (row < room_rows) return NULL;
    const ContextHint *context = context_hint_at(row - room_rows);
    return context ? &guide[context->entry] : NULL;
}

const ContextHint *hint_browser_context(unsigned row) {
    unsigned room_rows = room_hint_rows();
    return row < room_rows ? NULL : context_hint_at(row - room_rows);
}

static void hints_header(void) {
    settings_header("Hints", "Story");
    char location[Z_NAME_MAX];
    paragraph(9, 22, 222, 1, current_room_label(location), UI_BACK);
}

void draw_hint_home(void) {
    static const char *const names[] = {"Hints for this room", "Next steps", "Browse all hints"};
    static const char *const details[] = {
        "Clues about the room and its objects",
        "Suggestions based on your progress",
        "Find a question by topic"
    };
    static const char *const empty_details[] = {
        "No hints for this room", "No suggestions yet", ""
    };
    hints_header();
    unsigned enabled_rows = 0;
    for (unsigned row = 0; row < HINT_HOME_COUNT; row++) {
        int y = 35 + row * 28;
        bool active = row == nav.selected;
        bool enabled = hint_home_enabled(row);
        enabled_rows += enabled;
        if (active) draw_selected_row(8, y, 224, 24);
        label(25, y + 4, names[row], !enabled ? UI_DIM : active ? UI_FOCUS_TEXT : UI_PAPER);
        label(25, y + 13, enabled ? details[row] : empty_details[row], UI_DIM);
    }
    FOOTER({KEY_UP | KEY_DOWN, "Choose", DIM_IF(enabled_rows < 2, KEY_UP | KEY_DOWN)},
           {KEY_A, "Select", 0}, {KEY_B, "Back", 0});
}

// Hint lists and hint pages drop the art banner so questions have room to read.
static void hint_section_line(const char *section, const char *position, bool above, bool below) {
    fill(0, 0, SCREEN_W, FOOT_Y, UI_INK);
    paragraph(9, 19, 170, 1, section, UI_BACK);
    int right = 232;
    if (above || below) {
        scroll_arrows(217, 21, above, below);
        right = 213;
    }
    if (position) label(right - label_width(position), 19, position, UI_DIM);
    fill(8, 29, 224, 1, UI_LINE);
}

void draw_hint_browser(void) {
    unsigned count = hint_browser_count();
    unsigned first = nav.selected / HINT_BROWSER_ROWS * HINT_BROWSER_ROWS;
    char position[16];
    counter_text(position, nav.selected + 1, count);
    bool paged = count > HINT_BROWSER_ROWS;
    char location[Z_NAME_MAX];
    hint_section_line(hint_local ? current_room_label(location) : hint_guide(here.chapter)[hint_menu].title,
                      count ? position : NULL, paged && first != 0,
                      paged && first + HINT_BROWSER_ROWS < count);
    header(hint_local ? "Hints for this room" : "Browse all hints", "Hints");
    if (!count) label(9, 36, "No hints for this room yet.", UI_DIM);
    for (unsigned i = first; i < count && i < first + HINT_BROWSER_ROWS; i++) {
        const HintEntry *entry = hint_browser_entry(i);
        const ContextHint *context = hint_browser_context(i);
        int y = 33 + (int)(i - first) * 28;
        if (i == nav.selected) draw_selected_row(7, y, 226, 26);
        const char *title = context ? context->label : entry ? entry->title :
                            "Hints for this room";
        paragraph(14, y + 3, 170, 2, title, i == nav.selected ? UI_FOCUS_TEXT : UI_PAPER);
        // Each row says how much is inside: clues for a question, topics for a section.
        char amount[16];
        if (!entry) quantity_text(amount, HINT_STEPS, "hint");
        else quantity_text(amount, entry->count, entry->clues ? "hint" : "topic");
        label(231 - label_width(amount), y + 3, amount, UI_DIM);
    }
    FootHint hints[4] = {
        {KEY_UP | KEY_DOWN, "Choose", DIM_IF(count < 2, KEY_UP | KEY_DOWN)},
        {KEY_A, "Select", DIM_IF(count == 0, KEY_A)},
        {KEY_B, "Back", 0},
        {KEY_L | KEY_R, "Page", 0},
    };
    footer_hints(hints, paged ? 4 : 3);
}

static unsigned hint_count(void) {
    return hint_topic ? hint_topic->count + (hint_lead != NULL) : HINT_STEPS;
}

static const char *hint_clue(unsigned index) {
    if (!hint_topic) return current_room_hint()->steps[index];
    if (hint_lead) return index ? hint_topic->clues[index - 1] : hint_lead;
    return hint_topic->clues[index];
}

unsigned story_next_steps(NextStep steps[NEXT_STEP_LIMIT]) {
    return next_steps_ranked(here.chapter, here.room_object, world.visited, steps);
}

// The guide question a suggestion links to, or NULL when it has none.
const HintEntry *next_step_topic(const NextStep *step) {
    return next_step_hint(here.chapter, step);
}

int next_step_first_width(const char *amount) {
    return NEXT_STEP_RIGHT - NEXT_STEP_X - (amount[0] ? label_width(amount) + 6 : 0);
}

void next_step_amount(const NextStep *step, char amount[16]) {
    const HintEntry *topic = next_step_topic(step);
    amount[0] = 0;
    // A step in its own words counts as the first hint.
    if (topic) quantity_text(amount, topic->count + (step->text != topic->clues[0]), "hint");
}

void draw_next_steps(void) {
    settings_header("Next steps", "Hints");
    NextStep steps[NEXT_STEP_LIMIT];
    unsigned count = story_next_steps(steps);
    if (!count) paragraph(8, 27, 224, 3, "No suggestions yet. Explore and check back later.", UI_DIM);
    bool linked = false;
    for (unsigned i = 0; i < count; i++) {
        int y = 19 + (int)i * NEXT_STEP_ROW_H;
        bool active = i == nav.selected;
        if (active) draw_selected_row(7, y, 226, 26);
        char amount[16];
        next_step_amount(&steps[i], amount);
        if (active) linked = amount[0] != 0;
        Color color = active ? UI_FOCUS_TEXT : UI_PAPER;
        const char *end;
        const char *rest = wrap_line(steps[i].text, next_step_first_width(amount), &end);
        paragraph(NEXT_STEP_X, y + 3, next_step_first_width(amount), 1, steps[i].text, color);
        paragraph(NEXT_STEP_X, y + 13, NEXT_STEP_RIGHT - NEXT_STEP_X, 1, rest, color);
        if (amount[0]) label(NEXT_STEP_RIGHT - label_width(amount), y + 3, amount, UI_DIM);
    }
    FootHint hints[3] = {
        {KEY_UP | KEY_DOWN, "Choose", DIM_IF(count < 2, KEY_UP | KEY_DOWN)},
        {KEY_A, "Select", DIM_IF(!linked, KEY_A)},
        {KEY_B, "Back", 0},
    };
    footer_hints(hints, count ? 3 : 1);
}

bool hint_home_enabled(unsigned row) {
    if (row == ROOM_HINTS) return room_has_hints();
    if (row == NEXT_STEP_HINTS) {
        NextStep steps[NEXT_STEP_LIMIT];
        return story_next_steps(steps) != 0;
    }
    return true;
}

const char *hint_text(void) {
    if (!hint_step) return "Each hint gives away a little more.";
    return hint_clue(hint_step - 1);
}

static const char *hint_question(void) {
    return hint_context_label ? hint_context_label : hint_topic ? hint_topic->title : "Hints for this room";
}

static unsigned wrapped_lines(const char *text, int width, unsigned limit) {
    unsigned lines = 0;
    while (*text && lines < limit) {
        const char *end;
        text = wrap_line(text, width, &end);
        lines++;
    }
    return lines ? lines : 1;
}

// The hint card sits below the question. From the second hint on, the previous
// clue stays at the top of the card so each new clue reads in context.
typedef struct { int top, text_y; unsigned lines; } HintLayout;
enum { HINT_CARD_BOTTOM = 142, HINT_TEXT_W = 212 };

static HintLayout hint_layout(void) {
    HintLayout layout;
    layout.top = 24 + (int)wrapped_lines(hint_question(), 222, 3) * 10;
    layout.text_y = layout.top + (hint_step >= 2 ? 45 : 17);
    layout.lines = 0;
    while (layout.text_y + (int)layout.lines * 10 + 7 <= HINT_CARD_BOTTOM - 3) layout.lines++;
    return layout;
}

unsigned next_hint_page(const char *text, unsigned offset) {
    const char *line = text + offset;
    unsigned lines = hint_layout().lines;
    for (unsigned i = 0; i < lines && *line; i++) {
        const char *end;
        line = wrap_line(line, HINT_TEXT_W, &end);
    }
    return *line ? (unsigned)(line - text) : offset;
}

static void draw_previous_hint(int y, const char *text) {
    const char *end;
    const char *second = wrap_line(text, HINT_TEXT_W, &end);
    const char *rest = wrap_line(second, HINT_TEXT_W, &end);
    while (*rest == ' ' || *rest == '\n') rest++;
    if (!*rest) {
        paragraph(14, y, HINT_TEXT_W, 2, text, UI_DIM);
        return;
    }

    paragraph(14, y, HINT_TEXT_W, 1, text, UI_DIM);
    static const char ellipsis[] = "...";
    wrap_line(second, HINT_TEXT_W - label_width(ellipsis), &end);
    while (end > second && end[-1] == ' ') end--;
    char preview[HINT_TEXT_W + sizeof(ellipsis)];
    unsigned length = (unsigned)(end - second);
    for (unsigned i = 0; i < length; i++) preview[i] = second[i];
    preview[length] = 0;
    append_text(preview, sizeof(preview), ellipsis);
    label(14, y + 10, preview, UI_DIM);
}

void draw_hints(void) {
    fill(0, 0, SCREEN_W, FOOT_Y, UI_INK);
    // Guide topics name their section; room hints name the room.
    char location[Z_NAME_MAX];
    const char *section = hint_from_next_steps ? "Next steps" :
                          hint_local || !hint_topic ? current_room_label(location) :
                          hint_guide(here.chapter)[hint_topic->parent].title;
    header(section, "Hints");
    paragraph(9, 19, 222, 3, hint_question(), UI_GOLD);
    HintLayout layout = hint_layout();
    box(8, layout.top, 224, HINT_CARD_BOTTOM - layout.top, UI_PANEL, UI_LINE);
    char progress[16];
    if (hint_step) {
        char position[16];
        counter_text(position, hint_step, hint_count());
        progress[0] = 0;
        append_text(progress, sizeof(progress), "Hint ");
        append_text(progress, sizeof(progress), position);
    } else quantity_text(progress, hint_count(), "hint");
    label(16, layout.top + 5, progress, UI_BACK);
    if (hint_count() <= 8)
        for (unsigned i = 0; i < hint_count(); i++)
            box(222 - (hint_count() - i) * 9, layout.top + 6, 6, 5, i < hint_step ? UI_GOLD : UI_INK, UI_LINE);
    if (hint_step >= 2) {
        draw_previous_hint(layout.top + 17, hint_clue(hint_step - 2));
        fill(14, layout.top + 40, HINT_TEXT_W, 1, UI_LINE);
    }
    const char *message = hint_text();
    paragraph(14, layout.text_y, HINT_TEXT_W, layout.lines, message + hint_offset, UI_PAPER);
    bool more_text = next_hint_page(message, hint_offset) != hint_offset;
    FOOTER({KEY_LEFT | KEY_RIGHT, "Text",
            (uint16_t)(DIM_IF(!hint_offset, KEY_LEFT) | DIM_IF(!more_text, KEY_RIGHT))},
           {KEY_L, "Prev", DIM_IF(hint_step <= 1, KEY_L)},
           {KEY_A, hint_step ? "Next hint" : "Reveal hint", DIM_IF(hint_step >= hint_count(), KEY_A)},
           {KEY_B, "Back", 0});
}

void open_hints(void) {
    hint_local = hint_from_next_steps = false;
    hint_menu = 0;
    nav.screen = HINT_HOME;
    nav.selected = first_enabled(HINT_HOME_COUNT, hint_home_enabled);
}

static void open_hint(const HintEntry *topic, const char *context_label) {
    hint_topic = topic;
    hint_context_label = context_label;
    hint_lead = NULL;
    hint_step = hint_offset = 0;
    nav.screen = HINTS;
}

void next_steps_press(uint16_t pressed) {
    NextStep steps[NEXT_STEP_LIMIT];
    unsigned count = story_next_steps(steps);
    if ((pressed & KEY_UP) && count > 1) rotate(&nav.selected, count, false);
    else if ((pressed & KEY_DOWN) && count > 1) rotate(&nav.selected, count, true);
    else if ((pressed & KEY_A) && nav.selected < count && next_step_topic(&steps[nav.selected])) {
        const HintEntry *topic = next_step_topic(&steps[nav.selected]);
        open_hint(topic, NULL);
        hint_from_next_steps = true;
        // The step's own words are the first hint, already revealed, so the
        // next press shows the guide's clues in order.
        if (steps[nav.selected].text != topic->clues[0]) hint_lead = steps[nav.selected].text;
        hint_step = 1;
    }
}

void hints_press(uint16_t pressed) {
    if ((pressed & KEY_A) && hint_step < hint_count()) {
        hint_step++;
        hint_offset = 0;
    } else if ((pressed & KEY_L) && hint_step > 1) {
        hint_step--;
        hint_offset = 0;
    } else if (pressed & KEY_RIGHT) {
        hint_offset = next_hint_page(hint_text(), hint_offset);
    } else if ((pressed & KEY_LEFT) && hint_offset) {
        const char *text = hint_text();
        unsigned previous = 0;
        for (unsigned next = next_hint_page(text, previous); next > previous && next < hint_offset;
             next = next_hint_page(text, previous)) previous = next;
        hint_offset = previous;
    }
}

void hint_home_press(uint16_t pressed) {
    if (pressed & KEY_UP) rotate_enabled(&nav.selected, HINT_HOME_COUNT, false, hint_home_enabled);
    else if (pressed & KEY_DOWN) rotate_enabled(&nav.selected, HINT_HOME_COUNT, true, hint_home_enabled);
    else if ((pressed & KEY_A) && hint_home_enabled(nav.selected)) {
        if (nav.selected == NEXT_STEP_HINTS) {
            nav.screen = NEXT_STEPS;
            nav.selected = 0;
        } else {
            hint_local = nav.selected == ROOM_HINTS;
            hint_from_next_steps = false;
            hint_menu = 0;
            nav.screen = HINT_BROWSER;
            nav.selected = 0;
        }
    }
}

void hint_browser_press(uint16_t pressed) {
    if (pressed & KEY_UP) rotate(&nav.selected, hint_browser_count(), false);
    else if (pressed & KEY_DOWN) rotate(&nav.selected, hint_browser_count(), true);
    else if ((pressed & (KEY_L | KEY_R)) && hint_browser_count() > HINT_BROWSER_ROWS)
        page_selection(&nav.selected, hint_browser_count(), HINT_BROWSER_ROWS, (pressed & KEY_R) != 0);
    else if ((pressed & KEY_A) && hint_browser_count()) {
        const HintEntry *entry = hint_browser_entry(nav.selected);
        if (entry && !entry->clues) {
            hint_menu = (unsigned)(entry - hint_guide(here.chapter));
            nav.selected = 0;
        } else {
            const ContextHint *context = hint_browser_context(nav.selected);
            open_hint(entry, context ? context->label : NULL);
        }
    }
}

void hints_back(void) {
    switch (nav.screen) {
        case HINTS: nav.screen = hint_from_next_steps ? NEXT_STEPS : HINT_BROWSER; break;
        case NEXT_STEPS: nav.screen = HINT_HOME; nav.selected = NEXT_STEP_HINTS; hint_from_next_steps = false; break;
        case HINT_HOME: nav.screen = PAUSE; nav.selected = PAUSE_HINTS_ROW; break;
        case HINT_BROWSER:
            if (hint_menu) {
                const HintEntry *guide = hint_guide(here.chapter);
                unsigned child = hint_menu;
                hint_menu = guide[child].parent;
                nav.selected = child - guide[hint_menu].first;
            } else {
                nav.screen = HINT_HOME;
                nav.selected = hint_local ? ROOM_HINTS : ALL_HINTS;
            }
            break;
        default: break;
    }
}
