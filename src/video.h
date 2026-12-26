#ifndef VIDEO_H
#define VIDEO_H

#include <stdbool.h>
#include <stdint.h>

enum { SCREEN_W = 240, SCREEN_H = 160, SCENE_H = 102 };
typedef uint16_t Color;
#define RGB(r, g, b) ((Color)(((r) >> 3) | (((g) >> 3) << 5) | (((b) >> 3) << 10)))

void video_init(void);
void wait_frame(void);
void present(void);
uint16_t buttons(void);
enum {
    KEY_A = 1 << 0, KEY_B = 1 << 1, KEY_SELECT = 1 << 2, KEY_START = 1 << 3,
    KEY_RIGHT = 1 << 4, KEY_LEFT = 1 << 5, KEY_UP = 1 << 6, KEY_DOWN = 1 << 7,
    KEY_R = 1 << 8, KEY_L = 1 << 9
};

void scene_rows(int y, const Color *pixels, int rows);
void video_suppress_drawing(bool suppress);
void draw_masked_pixels(int x, int y, int width, int height, const Color *pixels, bool mirrored);
// Blends a layer into the scene. `strengths` (0 to 16 a pixel) may be NULL for a
// solid layer, and `strength` scales the whole of it. Where `background` is
// given, a pixel that no longer shows it belongs to something the layer covers,
// and shows through at `covered` strength.
void draw_layer(int x, int y, int width, int height, const Color *pixels, const uint8_t *strengths,
                unsigned strength, const Color *background, unsigned covered);
void ground_shadow(int x, int y, int width);
void tint_rect(int x, int y, int width, int height, Color color, unsigned opacity);
void fill(int x, int y, int w, int h, Color color);
void box(int x, int y, int w, int h, Color background, Color edge);
void dpad_badge(int x, int y, int size, uint16_t direction, Color background, Color edge, Color ink);
void pixel(int x, int y, Color color);

// Text in the game's pixel font, from font.c.
void label(int x, int y, const char *text, Color color);
void title(int x, int y, const char *text, Color color, int scale);
int label_width(const char *text);
// The same for the text from text up to end.
int text_span_width(const char *text, const char *end);
const char *wrap_line(const char *text, int width, const char **line_end);
void paragraph(int x, int y, int width, int lines, const char *text, Color color);
// paragraph with rows pitch pixels apart instead of 10.
void paragraph_spaced(int x, int y, int width, int lines, int pitch, const char *text, Color color);
// The rows text needs at width, counting up to limit.
int paragraph_rows(const char *text, int width, int limit);
// wrap_line and paragraph for story text, where base is the start of the text.
// When verse is set (text the player read, like a book or a plaque), a row that
// continues a line set out among lines is indented so each line's first letter
// lines up. indent is that row's indent in pixels.
const char *story_wrap_line(const char *base, const char *text, int width, bool verse, const char **line_end,
                            int *indent);
void story_paragraph(int x, int y, int width, int lines, const char *base, const char *text, bool verse, Color color);

#endif
