#ifndef FRAMEBUFFER_H
#define FRAMEBUFFER_H

#include "qa_hooks.h"
#include "video.h"

// The frame being drawn, shared by video.c and font.c only. Text sets its
// pixels here directly: a call to pixel() for each one adds a frame to most
// screens. Everything else draws through video.h.
extern Color video_framebuffer[SCREEN_W * SCREEN_H];
extern bool video_drawing_suppressed;

static inline void set_pixel(int x, int y, Color color) {
#ifdef VISUAL_QA
    if ((unsigned)x >= SCREEN_W || (unsigned)y >= SCREEN_H) visual_qa_abort();
#endif
    video_framebuffer[y * SCREEN_W + x] = color;
}

#endif
