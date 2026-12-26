#include "video.h"

#include <stddef.h>

#include "framebuffer.h"
#include "qa_hooks.h"
#include "ui/theme.h"

#define REG16(address) (*(volatile uint16_t *)(address))
#define REG32(address) (*(volatile uint32_t *)(address))
#define VRAM ((Color *)0x06000000)

Color video_framebuffer[SCREEN_W * SCREEN_H] __attribute__((aligned(4)));
bool video_drawing_suppressed;

void video_suppress_drawing(bool suppress) {
    video_drawing_suppressed = suppress;
}

static void copy_words(void *dst, const void *src, unsigned words) {
#ifdef VISUAL_QA
    // Host replay builds have no GBA DMA registers; copy directly.
    uint16_t *out = dst;
    const uint16_t *in = src;
    for (unsigned i = 0; i < words; i++) out[i] = in[i];
#else
    // Short DMA3 bounds give the audio FIFO interrupt time to run.
    while (words) {
        unsigned chunk = words > 512 ? 512 : words;
        REG32(0x040000D4) = (uint32_t)(uintptr_t)src;
        REG32(0x040000D8) = (uint32_t)(uintptr_t)dst;
        __asm__ volatile("" ::: "memory");
        REG32(0x040000DC) = 0x84000000 | chunk;
        __asm__ volatile("" ::: "memory");
        src = (const uint8_t *)src + chunk * 4;
        dst = (uint8_t *)dst + chunk * 4;
        words -= chunk;
    }
#endif
}

void video_init(void) {
    REG16(0x04000208) = 0;
    // The ROM is in wait-state area 0. Use standard Game Pak 3/1 timing
    // and instruction prefetch, keeping the save-memory timing intact.
    uint16_t wait_control = REG16(0x04000204);
    REG16(0x04000204) = (wait_control & ~0x001Cu) | 0x4014u;
    REG16(0x04000000) = 0x0080;
}

void wait_frame(void) {
    while (REG16(0x04000006) >= 160) {}
    while (REG16(0x04000006) < 160) {}
}

void present(void) {
    wait_frame();
    copy_words(VRAM, video_framebuffer, SCREEN_W * SCREEN_H / 2);
    REG16(0x04000000) = 0x0403;
}

uint16_t buttons(void) {
    return ~REG16(0x04000130) & 0x03FF;
}

void scene_rows(int y, const Color *pixels, int rows) {
#ifdef VISUAL_QA
    // Host replay tests render complete frames without GBA DMA registers.
    for (int row = 0; row < rows; row++)
        for (int col = 0; col < SCREEN_W; col++)
            video_framebuffer[(y + row) * SCREEN_W + col] = pixels[row * SCREEN_W + col];
#else
    copy_words(video_framebuffer + y * SCREEN_W, pixels, SCREEN_W * rows / 2);
#endif
}

void draw_masked_pixels(int x, int y, int width, int height, const Color *pixels, bool mirrored) {
    if (video_drawing_suppressed) return;
    int left = x < 0 ? -x : 0;
    int right = x + width > SCREEN_W ? SCREEN_W - x : width;
    int top = y < 0 ? -y : 0;
    int bottom = y + height > SCREEN_H ? SCREEN_H - y : height;
    if (left >= right || top >= bottom) return;
    int direction = mirrored ? -1 : 1;
    int start = mirrored ? width - 1 - left : left;
    for (int row = top; row < bottom; row++) {
        const Color *source = pixels + row * width;
        Color *dest = video_framebuffer + (y + row) * SCREEN_W + (x + left);
        for (int col = left, i = start; col < right; col++, i += direction, dest++) {
            // Packed sprites mark opaque RGB555 pixels with bit 15.
            if (source[i] & 0x8000) *dest = source[i] & 0x7fff;
        }
    }
}

// Four fractional bits, with 16 representing full opacity.
static Color blend(Color foreground, Color background, unsigned opacity) {
    enum { RED_BLUE = 0x7c1f, GREEN = 0x03e0 };
    unsigned behind = 16 - opacity;
    unsigned rb = ((foreground & RED_BLUE) * opacity + (background & RED_BLUE) * behind) >> 4;
    unsigned g = ((foreground & GREEN) * opacity + (background & GREEN) * behind) >> 4;
    return (Color)((rb & RED_BLUE) | (g & GREEN));
}

// As blend, rounded to the nearest shade so faint light never darkens the scene.
static Color blend_light(Color foreground, Color background, unsigned opacity) {
    enum { RED_BLUE = 0x7c1f, GREEN = 0x03e0, HALF_RED_BLUE = 0x2008, HALF_GREEN = 0x0100 };
    unsigned behind = 16 - opacity;
    unsigned rb = ((foreground & RED_BLUE) * opacity + (background & RED_BLUE) * behind + HALF_RED_BLUE) >> 4;
    unsigned g = ((foreground & GREEN) * opacity + (background & GREEN) * behind + HALF_GREEN) >> 4;
    return (Color)((rb & RED_BLUE) | (g & GREEN));
}

void draw_layer(int x, int y, int width, int height, const Color *pixels, const uint8_t *strengths,
                unsigned strength, const Color *background, unsigned covered) {
    if (video_drawing_suppressed) return;
    // A layer that follows an item can run past the right edge.
    int visible = x + width > SCREEN_W ? SCREEN_W - x : width;
    for (int row = 0; row < height; row++, pixels += width) {
        Color *dest = video_framebuffer + (y + row) * SCREEN_W + x;
        const Color *scene = background ? background + row * SCREEN_W : NULL;
        for (int col = 0; col < visible; col++) {
            if (!(pixels[col] & 0x8000)) continue;
            unsigned opacity = strengths ? strengths[row * width + col] : 16;
            if (strength < 16) opacity = opacity * strength >> 4;
            if (scene && dest[col] != scene[col]) opacity = opacity * covered >> 4;
            dest[col] = opacity < 16 ? blend_light(pixels[col] & 0x7fff, dest[col], opacity) : pixels[col] & 0x7fff;
        }
    }
}

void tint_rect(int x, int y, int width, int height, Color color, unsigned opacity) {
    if (video_drawing_suppressed) return;
    for (int row = y; row < y + height; row++) {
        Color *line = video_framebuffer + row * SCREEN_W + x;
        for (int col = 0; col < width; col++) line[col] = blend(color, line[col], opacity);
    }
}

void ground_shadow(int x, int y, int width) {
    if (video_drawing_suppressed) return;
    static const uint8_t opacity[] = {2, 4, 5, 3, 1};
    static const uint8_t inset[] = {5, 2, 0, 2, 5};
    for (int row = 0; row < 5; row++) {
        if (y + row < 0 || y + row >= SCREEN_H) continue;
        Color *line = video_framebuffer + (y + row) * SCREEN_W;
        int left = x + inset[row], right = x + width - inset[row];
        if (left < 0) left = 0;
        if (right > SCREEN_W) right = SCREEN_W;
        for (int col = left; col < right; col++) line[col] = blend(SCENE_GROUND_SHADOW, line[col], opacity[row]);
    }
}

void pixel(int x, int y, Color color) {
    if (video_drawing_suppressed) return;
    set_pixel(x, y, color);
}

#ifdef VISUAL_QA
// Host-test hook: lets the replay QA check pixels the renderer drew.
Color visual_qa_pixel(int x, int y) { return video_framebuffer[y * SCREEN_W + x]; }
#endif

void fill(int x, int y, int w, int h, Color color) {
    if (video_drawing_suppressed) return;
    for (int row = y; row < y + h; row++) {
        Color *line = video_framebuffer + row * SCREEN_W + x;
        for (int col = 0; col < w; col++) line[col] = color;
    }
}

void box(int x, int y, int w, int h, Color background, Color edge) {
    fill(x + 1, y, w - 2, h, background);
    fill(x, y + 1, w, h - 2, background);
    fill(x + 1, y, w - 2, 1, edge);
    fill(x + 1, y + h - 1, w - 2, 1, edge);
    fill(x, y + 1, 1, h - 2, edge);
    fill(x + w - 1, y + 1, 1, h - 2, edge);
}

void dpad_badge(int x, int y, int size, uint16_t direction, Color background, Color edge, Color ink) {
    box(x, y, size, size, background, edge);
    x += size / 2;
    y += size / 2;
    bool vertical = direction == KEY_UP || direction == KEY_DOWN;
    int sign = direction == KEY_UP || direction == KEY_LEFT ? 1 : -1;
    // Rotate the same five-pixel chevron around the center of each badge.
    for (int step = 0; step <= 2; step++) {
        int depth = sign * (step - 1);
        if (vertical) {
            pixel(x - step, y + depth, ink);
            pixel(x + step, y + depth, ink);
        } else {
            pixel(x + depth, y - step, ink);
            pixel(x + depth, y + step, ink);
        }
    }
}
