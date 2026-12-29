#include "hints_view.h"

#include "../audio.h"
#include "../route_guidance.h"
#include "../text.h"
#include "../zmachine.h"
#include "../video.h"
#include "map_view.h"
#include "pause_menu.h"
#include "theme.h"
#include "widgets.h"

// Whether the browser lists this room's hints or the whole guide, which guide
// section it is in, and whether the open hint came from Objectives.
static bool hint_local, hint_from_objectives;
static unsigned hint_menu;
unsigned hint_step, hint_offset;
const HintEntry *hint_topic;
const char *hint_context_label;
// An objective's next step in its own words, shown as the first hint when it opens a guide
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
    static const char *const names[] = {"Hints for this room", "Browse all hints"};
    static const char *const details[] = {
        "Clues about the room and its objects",
        "Find a question by topic"
    };
    static const char *const empty_details[] = {
        "No hints for this room", ""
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

void next_step_amount(const NextStep *step, char amount[16]) {
    const HintEntry *topic = next_step_topic(step);
    amount[0] = 0;
    // A step in its own words counts as the first hint.
    if (topic) quantity_text(amount, topic->count + (step->text != topic->clues[0]), "hint");
}

const ObjectiveList *story_objectives_list(void) {
    static ObjectiveList list;
    objectives_update(&list, here.chapter, here.room_object, 0, world.visited,
                      &world.objectives_found, &world.objectives_done);
    return &list;
}

// A finished objective keeps its hints only while one of its steps still applies.
static bool objective_has_hints(const TrackedObjective *row) {
    return (!row->done || row->live) && next_step_topic(&row->step);
}

bool objective_can_mark(const TrackedObjective *row) {
    unsigned room = row->step.room;
    if (!room || room == here.room_object) return false;
    if (room == route_destination) return true;
    return (!row->done || row->live) && room_seen(room);
}

static void check_box(int x, int y, bool done) {
    box(x, y, 7, 7, UI_PANEL, UI_LINE);
    if (!done) return;
    pixel(x + 1, y + 3, UI_GOLD);
    pixel(x + 2, y + 4, UI_GOLD);
    pixel(x + 3, y + 3, UI_GOLD);
    pixel(x + 4, y + 2, UI_GOLD);
    pixel(x + 5, y + 1, UI_GOLD);
}

// A small gold flag: this objective's room is the one marked on the map.
static void mark_flag(int x, int y) {
    fill(x, y, 1, 7, UI_GOLD);
    fill(x + 1, y, 4, 4, UI_GOLD);
}


// The tracker's lines: each objective, then while it is open the parts of it
// that are shown or done, and one line counting the rest.
enum { OBJECTIVE_LINE_MAX = OBJECTIVE_MAX * (OBJECTIVE_PART_MAX + 2), OBJECTIVE_ITSELF = 0xff,
       OBJECTIVE_MORE_STEPS = OBJECTIVE_PART_MAX };
typedef struct { uint8_t row, part; } ObjectiveLine;

static bool part_listed(const ObjectivePart *part) {
    return part->shown || part->done;
}

static unsigned objective_lines(const ObjectiveList *list, ObjectiveLine lines[OBJECTIVE_LINE_MAX]) {
    unsigned count = 0;
    for (unsigned r = 0; r < list->count; r++) {
        lines[count++] = (ObjectiveLine){(uint8_t)r, OBJECTIVE_ITSELF};
        if (list->items[r].done) continue;
        ObjectiveDetail detail;
        objective_detail(here.chapter, list->items[r].id, world.visited, &detail);
        bool more = false;
        for (unsigned p = 0; p < detail.part_count; p++) {
            if (part_listed(&detail.parts[p])) lines[count++] = (ObjectiveLine){(uint8_t)r, (uint8_t)p};
            else more = true;
        }
        if (more) lines[count++] = (ObjectiveLine){(uint8_t)r, OBJECTIVE_MORE_STEPS};
    }
    return count;
}

// A part under its objective: a dot and its words, crossed out and dimmed once
// done, or a dim count of the parts not shown yet.
static void draw_objective_part(int y, const ObjectiveDetail *detail, unsigned part) {
    if (part == OBJECTIVE_MORE_STEPS) {
        unsigned more = 0;
        for (unsigned p = 0; p < detail->part_count; p++) more += !part_listed(&detail->parts[p]);
        char text[24];
        quantity_text(text, more, "more step");
        fill(OBJECTIVE_PART_X - 6, y + 5, 2, 2, UI_LINE);
        label(OBJECTIVE_PART_X, y + 2, text, UI_LINE);
        return;
    }
    const ObjectivePart *item = &detail->parts[part];
    Color color = item->done ? UI_DIM : UI_PAPER;
    fill(OBJECTIVE_PART_X - 6, y + 5, 2, 2, color);
    label(OBJECTIVE_PART_X, y + 2, item->text, color);
    if (item->done) fill(OBJECTIVE_PART_X - 1, y + 5, label_width(item->text) + 2, 1, UI_DIM);
}

unsigned objective_notes_read_for(const TrackedObjective *row, const ObjectiveNote *notes[OBJECTIVE_NOTE_MAX]) {
    return objective_notes(here.chapter, row->id, world.clues_read, world.trips_made, notes);
}

// A small page with two lines, beside an objective that has notes.
static void note_mark(int x, int y, Color color, Color background) {
    fill(x, y, 6, 8, color);
    fill(x + 1, y + 1, 4, 6, background);
    fill(x + 4, y, 2, 2, background);
    fill(x + 4, y, 1, 2, color);
    fill(x + 5, y + 1, 1, 1, color);
    fill(x + 2, y + 3, 2, 1, color);
    fill(x + 2, y + 5, 2, 1, color);
}

// The chapter's goal and the score toward it.
static void objectives_goal(const StoryObjectives *goals) {
    fill(0, ART_Y, SCREEN_W, 23, UI_BLACK);
    label(8, 19, goals->goal, UI_GOLD);
    ObjectiveDetail goal;
    objective_detail(here.chapter, NO_OBJECTIVE, world.visited, &goal);
    if (goal.total) {
        char count[16];
        counter_text(count, goal.counted, goal.total);
        label(8 + label_width(goals->goal) + 6, 19, count, UI_PAPER);
    }
    int16_t points = (int16_t)z_global(Z_GLOBAL_SCORE);
    unsigned score = points < 0 ? 0 : (unsigned)points > goals->best_score ? goals->best_score : (unsigned)points;
    char text[32], part[8];
    text[0] = 0;
    append_text(text, sizeof text, "Score ");
    number(part, points);
    append_text(text, sizeof text, part);
    append_text(text, sizeof text, "/");
    number(part, (int)goals->best_score);
    append_text(text, sizeof text, part);
    label(232 - label_width(text), 19, text, UI_PAPER);
    // Only Zork I's ending needs a perfect score, so only there does a death
    // penalty take the place of the score bar.
    if (here.chapter == CHAPTER_ZORK1 && z_death_penalty()) {
        char warning[48] = "Death penalty: ";
        number(part, (int)goals->best_score);
        append_text(warning, sizeof warning, part);
        append_text(warning, sizeof warning, " is out of reach.");
        label(8, 29, warning, UI_GOLD);
    } else if (goals->best_score <= 10) {
        for (unsigned i = 0; i < goals->best_score; i++)
            box(8 + (int)i * 9, 29, 6, 6, i < score ? UI_GOLD : UI_PANEL, UI_LINE);
    } else {
        box(8, 29, 150, 6, UI_PANEL, UI_LINE);
        // Round 148 * score / best_score by counting, since the GBA has no divide instruction.
        unsigned width = 0;
        while (width < 148 && (width + 1) * goals->best_score <= 148 * score + goals->best_score / 2) width++;
        if (width) fill(9, 30, (int)width, 4, UI_GOLD);
    }
    fill(0, 38, SCREEN_W, 1, UI_LINE);
}

void draw_objectives(void) {
    const ObjectiveList *list = story_objectives_list();
    fill(0, 0, SCREEN_W, FOOT_Y, UI_INK);
    header("Objectives", "Story");
    objectives_goal(story_objectives(here.chapter));
    if (!list->count) {
        paragraph(8, 45, 224, 3, "No objectives yet. Explore and check back later.", UI_DIM);
        FOOTER({KEY_B, "Back", 0});
        return;
    }
    if (nav.selected >= list->count) nav.selected = list->count - 1;
    ObjectiveLine lines[OBJECTIVE_LINE_MAX];
    unsigned line_count = objective_lines(list, lines);
    // Scroll so the chosen objective shows with the parts under it.
    unsigned chosen = 0, last;
    while (lines[chosen].row != nav.selected || lines[chosen].part != OBJECTIVE_ITSELF) chosen++;
    for (last = chosen; last + 1 < line_count && lines[last + 1].row == nav.selected; last++) {}
    unsigned first = last < OBJECTIVE_ROWS ? 0 : last - OBJECTIVE_ROWS + 1;
    if (first > chosen) first = chosen;
    const StoryObjectives *goals = story_objectives(here.chapter);
    for (unsigned r = 0; r < OBJECTIVE_ROWS && first + r < line_count; r++) {
        const ObjectiveLine *line = &lines[first + r];
        const TrackedObjective *row = &list->items[line->row];
        int y = OBJECTIVE_ROW_Y + (int)r * OBJECTIVE_ROW_H;
        ObjectiveDetail detail;
        objective_detail(here.chapter, row->id, world.visited, &detail);
        if (line->part != OBJECTIVE_ITSELF) {
            draw_objective_part(y, &detail, line->part);
            continue;
        }
        bool active = line->row == nav.selected;
        if (active) draw_selected_row(7, y, 226, OBJECTIVE_ROW_H - 1);
        check_box(12, y + 2, row->done);
        bool finished = row->done && !row->live;
        label(OBJECTIVE_TITLE_X, y + 2, goals->items[row->id].title,
              active ? UI_FOCUS_TEXT : finished ? UI_DIM : UI_PAPER);
        int right = OBJECTIVE_RIGHT;
        if (row->now) {
            right -= label_width("Now");
            label(right, y + 2, "Now", UI_GOLD);
        } else if (row->here) {
            right -= label_width("Here");
            label(right, y + 2, "Here", UI_BACK);
        } else if (!finished && row->step.room && row->step.room == route_destination) {
            right -= 6;
            mark_flag(right, y + 2);
        }
        const ObjectiveNote *notes[OBJECTIVE_NOTE_MAX];
        if (objective_notes_read_for(row, notes)) {
            if (right < OBJECTIVE_RIGHT) right -= 5;
            note_mark(right - 6, y + 1, active ? UI_FOCUS_TEXT : finished ? UI_DIM : UI_BACK,
                      active ? UI_CURSOR_FILL : UI_INK);
        }
    }
    if (line_count > OBJECTIVE_ROWS)
        scroll_arrows(219, OBJECTIVE_PANEL_Y - 4, first != 0, first + OBJECTIVE_ROWS < line_count);

    // The chosen objective: where it happens, its hints, and its next step.
    const TrackedObjective *row = &list->items[nav.selected];
    bool finished = row->done && !row->live;
    unsigned room = row->step.room;
    bool marked = room && room == route_destination;
    box(8, OBJECTIVE_PANEL_Y, 224, 34, UI_PANEL, finished ? UI_LINE : UI_GOLD);
    char place[Z_NAME_MAX];
    place[0] = 0;
    if (!room) append_text(place, sizeof place, "Anywhere");
    else if (room == here.room_object) append_text(place, sizeof place, "Here");
    else if (room_seen(room) || marked) world_label((uint8_t)room, place);
    else append_text(place, sizeof place, "Not explored yet");
    int place_x = 14;
    if (marked) {
        mark_flag(14, OBJECTIVE_PANEL_Y + 3);
        place_x = 24;
    }
    char amount[16];
    if (finished) {
        amount[0] = 0;
        append_text(amount, sizeof amount, "Done");
    } else next_step_amount(&row->step, amount);
    // An open objective's count, such as "6/7", sits in gold before its hint
    // count, so the next step keeps both lines below.
    ObjectiveDetail detail;
    objective_detail(here.chapter, row->id, world.visited, &detail);
    char count[16];
    count[0] = 0;
    if (!finished && detail.total) counter_text(count, detail.counted, detail.total);
    int amount_w = amount[0] ? label_width(amount) : 0;
    int count_x = 226 - amount_w - (amount[0] ? 6 : 0) - label_width(count);
    // Notes read, with their page mark, come before the count.
    const ObjectiveNote *notes[OBJECTIVE_NOTE_MAX];
    unsigned note_count = objective_notes_read_for(row, notes);
    char note_text[16];
    note_text[0] = 0;
    if (note_count) quantity_text(note_text, note_count, "note");
    int notes_x = (count[0] ? count_x - 6 : count_x) - label_width(note_text);
    int left_edge = note_count ? notes_x - 10 : count[0] ? count_x : 226 - amount_w;
    int place_w = left_edge - 6 - place_x;
    paragraph(place_x, OBJECTIVE_PANEL_Y + 3, place_w, 1, place,
              marked ? UI_GOLD : room && room == here.room_object && !finished ? UI_BACK : UI_DIM);
    if (note_count) {
        note_mark(notes_x - 10, OBJECTIVE_PANEL_Y + 3, UI_BACK, UI_PANEL);
        label(notes_x, OBJECTIVE_PANEL_Y + 3, note_text, UI_BACK);
    }
    if (count[0]) label(count_x, OBJECTIVE_PANEL_Y + 3, count, UI_GOLD);
    if (amount[0]) label(226 - amount_w, OBJECTIVE_PANEL_Y + 3, amount, finished ? UI_GOLD : UI_DIM);
    if (row->step.text)
        paragraph(14, OBJECTIVE_PANEL_Y + 13, OBJECTIVE_TEXT_W, 2, row->step.text, finished ? UI_DIM : UI_PAPER);
    FOOTER({KEY_UP | KEY_DOWN, "Choose", DIM_IF(list->count < 2, KEY_UP | KEY_DOWN)},
           {KEY_SELECT, marked ? "Unmark" : "Mark", DIM_IF(!objective_can_mark(row), KEY_SELECT)},
           {KEY_R, "Notes", DIM_IF(!note_count, KEY_R)},
           {KEY_A, "Hints", DIM_IF(!objective_has_hints(row), KEY_A)},
           {KEY_B, "Back", 0});
}

// The Notes page, laid out as lines: where each note was read, then its words
// wrapped to the page, keeping the story's own line breaks and indents, then
// any gloss of the cartridge's own, set apart from the story's words.
enum { NOTE_WHERE, NOTE_TEXT, NOTE_BLANK, NOTE_GAP, NOTE_GLOSS };
enum { NOTE_LINE_MAX = 64, NOTES_TOP = 19, NOTES_BOTTOM = FOOT_Y - 2, NOTE_TEXT_X = 16, NOTE_TEXT_W = 200, NOTE_HANG = 12 };
typedef struct {
    uint8_t kind;
    uint8_t indent;
    const char *text, *end;
} NoteLine;
static unsigned notes_first;

static int note_line_height(const NoteLine *line) {
    return line->kind == NOTE_WHERE ? 11 : line->kind == NOTE_TEXT || line->kind == NOTE_GLOSS ? 10
         : line->kind == NOTE_BLANK ? 5 : 6;
}

static unsigned note_lines(const ObjectiveNote *const *notes, unsigned count, NoteLine lines[NOTE_LINE_MAX]) {
    unsigned total = 0;
    int space = label_width(" ");
    for (unsigned n = 0; n < count && total < NOTE_LINE_MAX; n++) {
        if (n) lines[total++] = (NoteLine){NOTE_GAP, 0, NULL, NULL};
        if (total < NOTE_LINE_MAX) lines[total++] = (NoteLine){NOTE_WHERE, 0, notes[n]->where, NULL};
        const char *text = notes[n]->text;
        // In a note set out in lines, a line that wraps hangs its rest inward,
        // so each line's first letter stays in one column (the black book's
        // lines spell a name down the left edge).
        bool set_in_lines = false;
        for (const char *c = text; *c && !set_in_lines; c++) set_in_lines = *c == '\n';
        while (*text && total < NOTE_LINE_MAX) {
            unsigned spaces = 0;
            while (text[spaces] == ' ') spaces++;
            if (text[spaces] == '\n' || !text[spaces]) {
                lines[total++] = (NoteLine){NOTE_BLANK, 0, NULL, NULL};
                text += spaces + (text[spaces] == '\n');
                continue;
            }
            // Each line the story starts keeps its indent while it wraps.
            int indent = (int)spaces * space;
            text += spaces;
            bool first = true;
            while (*text && *text != '\n' && total < NOTE_LINE_MAX) {
                const char *end;
                int line_indent = indent + (!first && set_in_lines && !spaces ? NOTE_HANG : 0);
                const char *next = wrap_line(text, NOTE_TEXT_W - line_indent, &end);
                lines[total++] = (NoteLine){NOTE_TEXT, (uint8_t)line_indent, text, end};
                first = false;
                // wrap_line skips the next line's indent, which this page keeps.
                if (*end == '\n') {
                    text = end + 1;
                    break;
                }
                text = next;
            }
        }
        const char *gloss = notes[n]->gloss;
        if (gloss && *gloss && total < NOTE_LINE_MAX) lines[total++] = (NoteLine){NOTE_GAP, 0, NULL, NULL};
        while (gloss && *gloss && total < NOTE_LINE_MAX) {
            const char *end;
            const char *next = wrap_line(gloss, NOTE_TEXT_W + NOTE_TEXT_X - 8, &end);
            lines[total++] = (NoteLine){NOTE_GLOSS, 0, gloss, end};
            gloss = next;
        }
    }
    return total;
}

// The first line that shows the last lines at the bottom of the page.
static unsigned notes_last_first(const NoteLine *lines, unsigned count) {
    int room = NOTES_BOTTOM - NOTES_TOP;
    unsigned first = count;
    while (first && room >= note_line_height(&lines[first - 1])) room -= note_line_height(&lines[--first]);
    return first;
}

static unsigned chosen_note_lines(NoteLine lines[NOTE_LINE_MAX]) {
    const ObjectiveList *list = story_objectives_list();
    if (nav.selected >= list->count) return 0;
    const ObjectiveNote *notes[OBJECTIVE_NOTE_MAX];
    unsigned count = objective_notes_read_for(&list->items[nav.selected], notes);
    return note_lines(notes, count, lines);
}

bool objective_notes_scroll_down(void) {
    NoteLine lines[NOTE_LINE_MAX];
    unsigned count = chosen_note_lines(lines);
    return notes_first < notes_last_first(lines, count);
}

void draw_objective_notes(void) {
    const ObjectiveList *list = story_objectives_list();
    const TrackedObjective *row = &list->items[nav.selected];
    fill(0, 0, SCREEN_W, FOOT_Y, UI_INK);
    header(story_objectives(here.chapter)->items[row->id].title, "Objectives");
    NoteLine lines[NOTE_LINE_MAX] = {{0}};
    unsigned count = chosen_note_lines(lines);
    unsigned last_first = notes_last_first(lines, count);
    if (notes_first > last_first) notes_first = last_first;
    int y = NOTES_TOP;
    for (unsigned i = notes_first; i < count && y + note_line_height(&lines[i]) <= NOTES_BOTTOM; i++) {
        const NoteLine *line = &lines[i];
        if (line->kind == NOTE_WHERE) {
            label(8, y, line->text, UI_BACK);
        } else if (line->kind == NOTE_GLOSS) {
            char text[96];
            unsigned length = 0;
            for (const char *c = line->text; c < line->end && length + 1 < sizeof text; c++) text[length++] = *c;
            text[length] = 0;
            label(8, y, text, UI_DIM);
        } else if (line->kind != NOTE_GAP) {
            // A gold bar beside the story's words, the way a quotation is set off.
            fill(10, y, 1, note_line_height(line), UI_GOLD);
            if (line->kind == NOTE_TEXT) {
                char text[96];
                unsigned length = 0;
                for (const char *c = line->text; c < line->end && length + 1 < sizeof text; c++) text[length++] = *c;
                text[length] = 0;
                label(NOTE_TEXT_X + line->indent, y, text, UI_PAPER);
            }
        }
        y += note_line_height(line);
    }
    bool more = notes_first < last_first;
    if (notes_first || more) scroll_arrows(219, NOTES_BOTTOM - 6, notes_first != 0, more);
    FOOTER({KEY_UP | KEY_DOWN, "Scroll", (uint16_t)(DIM_IF(!notes_first, KEY_UP) | DIM_IF(!more, KEY_DOWN))},
           {KEY_A, "Hints", DIM_IF(!objective_has_hints(row), KEY_A)},
           {KEY_B, "Back", 0});
}

bool hint_home_enabled(unsigned row) {
    if (row == ROOM_HINTS) return room_has_hints();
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
    const char *section = hint_from_objectives ? "Objectives" :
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
    hint_local = hint_from_objectives = false;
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

// Opens the objective's guide question from Objectives or its Notes page; B
// comes back to Objectives.
static void open_objective_hints(const TrackedObjective *row) {
    if (!objective_has_hints(row)) return;
    const NextStep *step = &row->step;
    const HintEntry *topic = next_step_topic(step);
    open_hint(topic, NULL);
    hint_from_objectives = true;
    // The step's own words are the first hint, already revealed, so the
    // next press shows the guide's clues in order.
    if (step->text != topic->clues[0]) hint_lead = step->text;
    hint_step = 1;
}

void objectives_press(uint16_t pressed) {
    const ObjectiveList *list = story_objectives_list();
    unsigned count = list->count;
    if ((pressed & KEY_UP) && count > 1) rotate(&nav.selected, count, false);
    else if ((pressed & KEY_DOWN) && count > 1) rotate(&nav.selected, count, true);
    else if (nav.selected >= count) return;
    else if (pressed & KEY_SELECT) {
        const TrackedObjective *row = &list->items[nav.selected];
        if (!objective_can_mark(row)) return;
        // The map's own mark: the route guidance leads there until it is reached or cleared.
        route_destination = route_destination == row->step.room ? 0 : row->step.room;
        refresh_route_guidance();
        audio_play_ui_cue(AUDIO_CUE_CONFIRM);
    } else if (pressed & KEY_R) {
        const ObjectiveNote *notes[OBJECTIVE_NOTE_MAX];
        if (!objective_notes_read_for(&list->items[nav.selected], notes)) return;
        notes_first = 0;
        nav.screen = OBJECTIVE_NOTES;
    } else if (pressed & KEY_A) {
        open_objective_hints(&list->items[nav.selected]);
    }
}

void objective_notes_press(uint16_t pressed) {
    const ObjectiveList *list = story_objectives_list();
    if (nav.selected >= list->count) return;
    if ((pressed & KEY_UP) && notes_first) notes_first--;
    else if ((pressed & KEY_DOWN) && objective_notes_scroll_down()) notes_first++;
    else if (pressed & KEY_A) open_objective_hints(&list->items[nav.selected]);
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
        hint_local = nav.selected == ROOM_HINTS;
        hint_from_objectives = false;
        hint_menu = 0;
        nav.screen = HINT_BROWSER;
        nav.selected = 0;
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
        case HINTS: nav.screen = hint_from_objectives ? OBJECTIVES : HINT_BROWSER; break;
        case OBJECTIVES: nav.screen = PAUSE; nav.selected = PAUSE_OBJECTIVES_ROW; hint_from_objectives = false; break;
        case OBJECTIVE_NOTES: nav.screen = OBJECTIVES; break;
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
