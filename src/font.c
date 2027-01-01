#include "video.h"
#include "framebuffer.h"

// The game's one pixel font, and text set in it.

typedef struct { uint8_t width, row[7]; } Glyph;
static const Glyph glyphs[128] = {
    [' '] = {3, {0}},
    ['!'] = {1, {1,1,1,1,1,0,1}},
    ['"'] = {3, {5,5,0,0,0,0,0}},
    ['#'] = {5, {10,31,10,10,31,10,0}},
    ['%'] = {5, {3,19,8,4,2,25,24}},
    ['\''] = {2, {2,2,1,0,0,0,0}},
    ['('] = {3, {4,2,1,1,1,2,4}},
    [')'] = {3, {1,2,4,4,4,2,1}},
    ['*'] = {5, {0,21,14,31,14,21,0}},
    ['+'] = {5, {0,4,4,31,4,4,0}},
    [','] = {2, {0,0,0,0,0,2,1}},
    ['-'] = {3, {0,0,0,7,0,0,0}},
    ['.'] = {1, {0,0,0,0,0,0,1}},
    ['/'] = {4, {8,8,4,4,2,2,1}},
    ['0'] = {5, {14,17,19,21,25,17,14}},
    ['1'] = {3, {2,3,2,2,2,2,7}},
    ['2'] = {5, {14,17,16,8,4,2,31}},
    ['3'] = {5, {15,16,16,14,16,16,15}},
    ['4'] = {5, {8,12,10,9,31,8,8}},
    ['5'] = {5, {31,1,1,15,16,16,15}},
    ['6'] = {5, {14,1,1,15,17,17,14}},
    ['7'] = {5, {31,16,8,4,2,2,2}},
    ['8'] = {5, {14,17,17,14,17,17,14}},
    ['9'] = {5, {14,17,17,30,16,16,14}},
    [':'] = {1, {0,0,1,0,0,1,0}},
    [';'] = {2, {0,0,2,0,0,2,1}},
    ['<'] = {4, {0,8,4,2,4,8,0}},
    ['='] = {5, {0,0,31,0,31,0,0}},
    ['>'] = {4, {0,1,2,4,2,1,0}},
    ['?'] = {5, {14,17,16,8,4,0,4}},
    ['A'] = {5, {14,17,17,31,17,17,17}}, ['B'] = {5, {15,17,17,15,17,17,15}},
    ['C'] = {5, {14,17,1,1,1,17,14}},    ['D'] = {5, {15,17,17,17,17,17,15}},
    ['E'] = {5, {31,1,1,15,1,1,31}},    ['F'] = {5, {31,1,1,15,1,1,1}},
    ['G'] = {5, {14,17,1,29,17,17,14}},  ['H'] = {5, {17,17,17,31,17,17,17}},
    ['I'] = {3, {7,2,2,2,2,2,7}},       ['J'] = {5, {28,8,8,8,8,9,6}},
    ['K'] = {5, {17,9,5,3,5,9,17}},     ['L'] = {5, {1,1,1,1,1,1,31}},
    ['M'] = {5, {17,27,21,21,17,17,17}},['N'] = {5, {17,19,21,25,17,17,17}},
    ['O'] = {5, {14,17,17,17,17,17,14}},['P'] = {5, {15,17,17,15,1,1,1}},
    ['Q'] = {5, {14,17,17,17,21,9,22}},  ['R'] = {5, {15,17,17,15,5,9,17}},
    ['S'] = {5, {30,1,1,14,16,16,15}},  ['T'] = {5, {31,4,4,4,4,4,4}},
    ['U'] = {5, {17,17,17,17,17,17,14}},['V'] = {5, {17,17,17,17,17,10,4}},
    ['W'] = {5, {17,17,17,21,21,27,17}},['X'] = {5, {17,17,10,4,10,17,17}},
    ['Y'] = {5, {17,17,10,4,4,4,4}},    ['Z'] = {5, {31,16,8,4,2,1,31}},
    ['['] = {3, {7,1,1,1,1,1,7}},       [']'] = {3, {7,4,4,4,4,4,7}},
    ['^'] = {5, {4,10,17,0,0,0,0}},
    ['&'] = {5, {6,9,5,2,21,9,22}},
    ['_'] = {5, {0,0,0,0,0,0,31}},
    ['a'] = {4, {0,0,6,8,14,9,14}},      ['b'] = {4, {1,1,7,9,9,9,7}},
    ['c'] = {4, {0,0,14,1,1,1,14}},      ['d'] = {4, {8,8,14,9,9,9,14}},
    ['e'] = {4, {0,0,6,9,15,1,14}},      ['f'] = {3, {4,2,7,2,2,2,2}},
    ['g'] = {4, {0,0,14,9,14,8,7}},      ['h'] = {4, {1,1,7,9,9,9,9}},
    ['i'] = {1, {1,0,1,1,1,1,1}},       ['j'] = {2, {2,0,2,2,2,3,1}},
    ['k'] = {4, {1,1,9,5,3,5,9}},       ['l'] = {2, {1,1,1,1,1,1,2}},
    ['m'] = {5, {0,0,11,21,21,21,21}},  ['n'] = {4, {0,0,7,9,9,9,9}},
    ['o'] = {4, {0,0,6,9,9,9,6}},       ['p'] = {4, {0,0,7,9,7,1,1}},
    ['q'] = {4, {0,0,14,9,14,8,8}},      ['r'] = {3, {0,0,5,3,1,1,1}},
    ['s'] = {4, {0,0,14,1,6,8,7}},      ['t'] = {3, {0,2,7,2,2,2,4}},
    ['u'] = {4, {0,0,9,9,9,9,14}},      ['v'] = {5, {0,0,17,17,17,10,4}},
    ['w'] = {5, {0,0,17,21,21,21,10}},  ['x'] = {4, {0,0,9,9,6,9,9}},
    ['y'] = {4, {0,0,9,9,14,8,7}},      ['z'] = {4, {0,0,15,8,6,1,15}},
};

static const Glyph *glyph(unsigned char ch) {
    if (ch < 128 && glyphs[ch].width) return &glyphs[ch];
    return &glyphs['?'];
}

static int advance(char ch) {
    return glyph(ch)->width + 1;
}

#ifndef VISUAL_QA
// Draws only the part of a letter that is on screen. Kept out of letter() so the
// usual case stays fast.
__attribute__((noinline)) static void clipped_letter(int x, int y, const Glyph *g, Color color, int scale) {
    for (int row = 0; row < 7; row++)
        for (int col = 0; col < g->width; col++)
            if (g->row[row] & (1 << col))
                for (int py = y + row * scale; py < y + (row + 1) * scale; py++)
                    for (int px = x + col * scale; px < x + (col + 1) * scale; px++)
                        if ((unsigned)px < SCREEN_W && (unsigned)py < SCREEN_H) set_pixel(px, py, color);
}
#endif

// Inlined: as a separate call it makes most screens a frame slower.
__attribute__((always_inline)) static inline int letter(int x, int y, char ch, Color color, int scale) {
    const Glyph *g = glyph(ch);
    int next = x + (g->width + 1) * scale;
    if (video_drawing_suppressed) return next;
    if (x < 0 || y < 0 || x + g->width * scale > SCREEN_W || y + 7 * scale > SCREEN_H) {
#ifdef VISUAL_QA
        // Single pixels already check their bounds in set_pixel(). Scaled
        // glyphs use fill(), which has no bounds check.
        if (scale != 1) visual_qa_abort();
#else
        clipped_letter(x, y, g, color, scale);
        return next;
#endif
    }
    for (int row = 0; row < 7; row++) {
        for (int col = 0; col < g->width; col++) {
            if (g->row[row] & (1 << col)) {
                if (scale == 1) set_pixel(x + col, y + row, color);
                else fill(x + col * scale, y + row * scale, scale, scale, color);
            }
        }
    }
    return next;
}

void label(int x, int y, const char *text, Color color) {
    if (video_drawing_suppressed) return;
    while (*text) x = letter(x, y, *text++, color, 1);
}

void title(int x, int y, const char *text, Color color, int scale) {
    while (*text) x = letter(x, y, *text++, color, scale);
}

int text_span_width(const char *text, const char *end) {
    int width = 0;
    while (text < end) width += advance(*text++);
    return width ? width - 1 : 0;
}

int label_width(const char *text) {
    const char *end = text;
    while (*end) end++;
    return text_span_width(text, end);
}

const char *wrap_line(const char *text, int width, const char **line_end) {
    const char *end = text;
    const char *last_space = 0;
    int used = 0;
    while (*end && *end != '\n' && used + advance(*end) <= width) {
        if (*end == ' ') last_space = end;
        used += advance(*end++);
    }
    if (*end && *end != '\n' && *end != ' ' && last_space) end = last_space;
    // Always make progress: a glyph wider than the line is placed on its own row.
    if (end == text && *end && *end != '\n' && *end != ' ') end++;
    *line_end = end;
    if (*end == '\n') end++;
    while (*end == ' ') end++;
    return end;
}

// Story text set out in lines (a poem, a commandment, a list) keeps each
// line's first letter at the left edge: a row that continues such a line is
// indented. A line counts when it fits in two rows and sits in a run of at
// least STORY_VERSE_RUN such lines. Room descriptions with a few short
// paragraphs and item lines form such runs too, so callers ask for this only
// for text the player read.
enum { STORY_HANG = 12, STORY_VERSE_RUN = 4 };

static const char *source_line_start(const char *base, const char *p) {
    while (p > base && p[-1] != '\n') p--;
    return p;
}

static bool blank_source_line(const char *line) {
    while (*line == ' ') line++;
    return !*line || *line == '\n';
}

static bool fits_two_rows(const char *line, int width) {
    while (*line == ' ') line++;
    const char *end;
    const char *rest = wrap_line(line, width, &end);
    if (!*end || *end == '\n') return true;
    wrap_line(rest, width - STORY_HANG, &end);
    return !*end || *end == '\n';
}

static bool set_in_lines(const char *base, const char *line, int width) {
    if (blank_source_line(line) || !fits_two_rows(line, width)) return false;
    unsigned run = 0;
    for (const char *p = line; !blank_source_line(p) && fits_two_rows(p, width);) {
        if (++run >= STORY_VERSE_RUN) return true;
        if (p == base) break;
        p = source_line_start(base, p - 1);
    }
    const char *p = line;
    while (*p && *p != '\n') p++;
    while (*p == '\n' && !blank_source_line(p + 1) && fits_two_rows(p + 1, width)) {
        if (++run >= STORY_VERSE_RUN) return true;
        p++;
        while (*p && *p != '\n') p++;
    }
    return false;
}

const char *story_wrap_line(const char *base, const char *text, int width, bool verse, const char **line_end,
                            int *indent) {
    const char *start = source_line_start(base, text);
    while (*start == ' ' && start < text) start++;
    *indent = verse && text > start && set_in_lines(base, start, width) ? STORY_HANG : 0;
    return wrap_line(text, width - *indent, line_end);
}

void story_paragraph(int x, int y, int width, int lines, const char *base, const char *text, bool verse, Color color) {
    for (int row = 0; *text && row < lines; row++, y += 10) {
        const char *end;
        int indent;
        const char *next = story_wrap_line(base, text, width, verse, &end, &indent);
        int px = x + indent;
        while (text < end) px = letter(px, y, *text++, color, 1);
        text = next;
    }
}

void paragraph(int x, int y, int width, int lines, const char *text, Color color) {
    paragraph_spaced(x, y, width, lines, 10, text, color);
}

int paragraph_rows(const char *text, int width, int limit) {
    int rows = 0;
    while (*text && rows < limit) {
        const char *end;
        text = wrap_line(text, width, &end);
        rows++;
    }
    return rows;
}

void paragraph_spaced(int x, int y, int width, int lines, int pitch, const char *text, Color color) {
    for (int row = 0; *text && row < lines; row++, y += pitch) {
        const char *end;
        const char *next = wrap_line(text, width, &end);
        int px = x;
        while (text < end) px = letter(px, y, *text++, color, 1);
        text = next;
    }
}
