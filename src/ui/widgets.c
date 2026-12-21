#include "widgets.h"

#include "../text.h"
#include "../video.h"
#include "theme.h"

bool footer_overflowed;
FooterSlot footer_drawn[FOOT_HINTS_MAX];
unsigned footer_drawn_count;

void number(char *out, int value) {
    char reverse[6];
    unsigned count = 0, n = value < 0 ? -value : value;
    if (value < 0) *out++ = '-';
    do {
        reverse[count++] = '0' + n % 10;
        n /= 10;
    } while (n);
    while (count) *out++ = reverse[--count];
    *out = 0;
}

void counter_text(char out[16], unsigned position, unsigned total) {
    char count[8];
    number(out, (int)position);
    append_text(out, 16, "/");
    number(count, (int)total);
    append_text(out, 16, count);
}

void quantity_text(char out[16], unsigned count, const char *noun) {
    number(out, (int)count);
    append_text(out, 16, " ");
    append_text(out, 16, noun);
    if (count != 1) append_text(out, 16, "s");
}

void rotate(unsigned *index, unsigned count, bool forward) {
    if (!count) return;
    if (forward) *index = *index + 1 == count ? 0 : *index + 1;
    else *index = *index ? *index - 1 : count - 1;
}

void rotate_enabled(unsigned *index, unsigned count, bool forward, bool (*enabled)(unsigned)) {
    unsigned next = *index;
    for (unsigned tries = 0; tries < count; tries++) {
        rotate(&next, count, forward);
        if (enabled(next)) {
            *index = next;
            return;
        }
    }
}

unsigned first_enabled(unsigned count, bool (*enabled)(unsigned)) {
    for (unsigned row = 0; row < count; row++)
        if (enabled(row)) return row;
    return 0;
}

void page_selection(unsigned *selected, unsigned count, unsigned page_rows, bool forward) {
    if (forward) *selected = *selected + page_rows < count ? *selected + page_rows : count - 1;
    else *selected = *selected >= page_rows ? *selected - page_rows : 0;
}

void header_bar(void) {
    fill(0, 0, SCREEN_W, ART_Y, UI_INK);
    fill(0, ART_Y - 1, SCREEN_W, 1, UI_LINE);
    fill(6, 4, 2, 7, UI_GOLD);
}

// The room header in ui/room_view.c adds exits and score; this is the same layout
// with neither, so menu titles sit exactly where room names do.
void header(const char *name, const char *right) {
    header_bar();
    int status_width = right && *right ? label_width(right) : 0;
    bool show_status = status_width != 0;
    if (show_status && label_width(name) + 6 + status_width + 8 > 221) show_status = false;
    int path_right = 233;
    if (show_status) {
        int status_x = 233 - status_width;
        label(status_x, 4, right, UI_DIM);
        path_right = status_x - 6;
    }
    int available_name = path_right - 6 - 12;
    if (available_name < 0) available_name = 0;
    paragraph(12, 4, available_name, 1, name, UI_PAPER);
}

void footer(void) {
    fill(0, FOOT_Y, SCREEN_W, SCREEN_H - FOOT_Y, UI_INK);
    fill(0, FOOT_Y, SCREEN_W, 1, UI_LINE);
}

const char *button_text(uint16_t keys) {
    if ((keys & (KEY_L | KEY_R)) == (KEY_L | KEY_R)) return "L/R";
    if (keys & KEY_L) return "L";
    if (keys & KEY_R) return "R";
    if (keys & KEY_A) return "A";
    if (keys & KEY_B) return "B";
    if (keys & KEY_SELECT) return "SEL";
    if (keys & KEY_START) return "START";
    return "";
}

static void dpad_cross_badge(int x, int y, Color ink) {
    box(x, y, BADGE_SIZE, BADGE_SIZE, UI_PANEL, UI_LINE);
    fill(x + 5, y + 2, 1, 7, ink);
    fill(x + 2, y + 5, 7, 1, ink);
}

// Draws (or, when draw is false, only measures) the badges for one hint. The full
// D-pad is a single cross badge; one or two directions get a chevron badge each.
int key_badges(int x, int y, uint16_t keys, uint16_t dim, bool draw) {
    int start = x;
    uint16_t arrows = ARROW_KEYS(keys);
    if (arrows == DPAD_KEYS) {
        if (draw) dpad_cross_badge(x, y, ARROW_KEYS(dim) == DPAD_KEYS ? UI_DIM : UI_GOLD);
        x += BADGE_SIZE + 2;
    } else {
        static const uint16_t order[] = {KEY_UP, KEY_DOWN, KEY_LEFT, KEY_RIGHT};
        for (unsigned i = 0; i < 4; i++) {
            if (!(arrows & order[i])) continue;
            if (draw) dpad_badge(x, y, BADGE_SIZE, order[i], UI_PANEL, UI_LINE, dim & order[i] ? UI_DIM : UI_GOLD);
            x += BADGE_SIZE + 2;
        }
    }
    uint16_t others = keys & ~DPAD_KEYS;
    if (others) {
        const char *text = button_text(others);
        int width = label_width(text) + 6;
        if (draw) {
            box(x, y, width, BADGE_SIZE, UI_PANEL, UI_LINE);
            label(x + 3, y + 2, text, (dim & others) == others ? UI_DIM : UI_GOLD);
        }
        x += width + 2;
    }
    return x - start - 2;
}

static unsigned hint_rank(uint16_t keys) {
    if (ARROW_KEYS(keys)) return 0;
    if (keys & (KEY_L | KEY_R)) return 1;
    if (keys & KEY_A) return 2;
    if (keys & KEY_SELECT) return 3;
    if (keys & KEY_START) return 4;
    return 5;
}

static int hint_width(const FootHint *hint, int badge_gap) {
    int width = key_badges(0, 0, hint->keys, hint->dim, false);
    return hint->action && *hint->action ? width + badge_gap + label_width(hint->action) : width;
}

static void draw_hint(int x, const FootHint *hint, int badge_gap) {
    int badges = key_badges(x, 148, hint->keys, hint->dim, true);
    if (hint->action && *hint->action)
        label(x + badges + badge_gap, 150, hint->action,
              (hint->dim & hint->keys) == hint->keys ? UI_DIM : UI_PAPER);
}

// Order is fixed: D-pad, L/R, A, Select, Start, then B in the bottom-right
// corner. Hints before B share the space evenly, up to FOOT_GAP_MAX apart.
void footer_hints(const FootHint *hints, unsigned count) {
    footer();
    const FootHint *sorted[FOOT_HINTS_MAX];
    if (count > FOOT_HINTS_MAX) count = FOOT_HINTS_MAX;
    for (unsigned i = 0; i < count; i++) {
        unsigned j = i;
        while (j && hint_rank(sorted[j - 1]->keys) > hint_rank(hints[i].keys)) {
            sorted[j] = sorted[j - 1];
            j--;
        }
        sorted[j] = &hints[i];
    }
    bool back = count && hint_rank(sorted[count - 1]->keys) == 5;
    int total = 0, badge_gap = 4;
    for (unsigned i = 0; i < count; i++) total += hint_width(sorted[i], badge_gap);
    // The widest gap up to FOOT_GAP_MAX that fits (the GBA has no divide instruction).
    int gaps = (int)count - 1, gap = FOOT_GAP_MAX;
    if (total + 2 * gaps > FOOT_RIGHT - FOOT_LEFT) {
        badge_gap = 2;
        total = 0;
        for (unsigned i = 0; i < count; i++) total += hint_width(sorted[i], badge_gap);
    }
    while (gap > 2 && total + gap * gaps > FOOT_RIGHT - FOOT_LEFT) gap--;
    if (total + gap * gaps > FOOT_RIGHT - FOOT_LEFT) footer_overflowed = true;
    int x = FOOT_LEFT;
    footer_drawn_count = count;
    for (unsigned i = 0; i < count; i++) {
        bool pinned = back && i == count - 1;
        int width = hint_width(sorted[i], badge_gap);
        int at = pinned ? FOOT_RIGHT - width : x;
        draw_hint(at, sorted[i], badge_gap);
        footer_drawn[i].keys = sorted[i]->keys;
        footer_drawn[i].x = at;
        x += width + gap;
    }
}

void scroll_arrows(int x, int y, bool above, bool below) {
    for (int step = 0; step <= 2; step++) {
        fill(x + 2 - step, y + step, 1 + step * 2, 1, above ? UI_GOLD : UI_DIM);
        fill(x + 10 + step, y + step, 5 - step * 2, 1, below ? UI_GOLD : UI_DIM);
    }
}

void draw_selected_row(int x, int y, int width, int height) {
    fill(x, y, width, height, UI_CURSOR_FILL);
    fill(x, y + 2, 2, height - 4, UI_GOLD);
}

void menu_banner(const char *name, const char *section, int art_end, const Color *art) {
    fill(0, 0, SCREEN_W, FOOT_Y, UI_INK);
    header(name, section);
    if (art) scene_rows(ART_Y, art, art_end - ART_Y);
    else fill(0, ART_Y, SCREEN_W, art_end - ART_Y, UI_BLACK);
    fill(0, art_end, SCREEN_W, 1, UI_LINE);
}

// Pause sub-screens use the plain header with no art band; the room art stays
// on the Pause screen itself.
void settings_header(const char *name, const char *section) {
    fill(0, 0, SCREEN_W, FOOT_Y, UI_INK);
    header(name, section);
}

void draw_award_star(int x, int y) {
    static const uint8_t rows[] = {0x04, 0x04, 0x1f, 0x0e, 0x0a, 0x11};
    for (unsigned row = 0; row < sizeof rows; row++)
        for (unsigned col = 0; col < 5; col++)
            if (rows[row] & (1u << col)) pixel(x + col, y + row, UI_GOLD);
}

static const char *sentence_middle(const MenuSentence *sentence) {
    return sentence->open ? "..." : sentence->live;
}

int menu_sentence_width(const MenuSentence *sentence) {
    return label_width(sentence->before) + label_width(sentence_middle(sentence)) + label_width(sentence->after);
}

void draw_menu_sentence(int x, int y, const MenuSentence *sentence) {
    label(x, y, sentence->before, UI_GOLD);
    x += label_width(sentence->before);
    label(x, y, sentence_middle(sentence), sentence->open ? UI_DIM : UI_PAPER);
    x += label_width(sentence_middle(sentence));
    label(x, y, sentence->after, UI_GOLD);
}
