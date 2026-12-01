#include "../../src/video.h"
#include "playback.c"

static AudioLevel adjust(AudioLevel level, bool raise) {
    if (raise && level < AUDIO_HIGH) return level + 1;
    if (!raise && level > AUDIO_OFF) return level - 1;
    return level;
}

static bool stall_pending, stall_passed;
static volatile uint16_t stall_wraps;

static void draw_controls(void) {
    static const char *const level_names[] = {"Off", "Low", "High"};
    Color text = RGB(231, 222, 189);
    fill(0, 0, SCREEN_W, SCREEN_H, RGB(16, 24, 32));
    label(12, 20, "Audio prototype", text);
    label(12, 49, "Up/down   Music", text);
    label(128, 49, level_names[audio_music_level], text);
    label(12, 66, "Right/left   Effects", text);
    label(128, 66, level_names[audio_effect_level], text);
    label(12, 95, "A   Play a UI click", text);
    label(12, 111, "Start   Delay audio service", text);
    if (stall_pending) label(12, 132, "Waiting for loop boundary", text);
    else if (stall_passed) label(12, 132, "Playback resumed after delay", text);
    present();
}

int main(void) {
    enum { A = 1u, START = 1u << 3, RIGHT = 1u << 4, LEFT = 1u << 5, UP = 1u << 6, DOWN = 1u << 7 };
    video_init();
    audio_prototype_init();
    draw_controls();
    uint16_t previous = buttons();
    for (;;) {
        wait_frame();
        audio_prototype_tick();
        uint16_t current = buttons();
        uint16_t pressed = current & ~previous;
        AudioLevel music = audio_music_level, effects = audio_effect_level;
        if (pressed & (UP | DOWN)) music = adjust(music, (pressed & UP) != 0);
        if (pressed & (RIGHT | LEFT)) effects = adjust(effects, (pressed & RIGHT) != 0);
        if (music != audio_music_level || effects != audio_effect_level) {
            audio_set_levels(music, effects);
            draw_controls();
        }
        if (pressed & A) audio_prototype_click();
        if (pressed & START) {
            stall_pending = true;
            draw_controls();
        }
        unsigned length = (uintptr_t)prototype_music_end - (uintptr_t)prototype_music;
        if (stall_pending && audio_music_elapsed + 2400 >= length) {
            // Deliberately cross the seam without servicing the FIFO. Keep
            // the delay inside the prototype's two-second ROM guard.
            uint16_t wraps = audio_music_restarts;
            for (unsigned frame = 0; frame < 60; frame++) wait_frame();
            audio_prototype_tick();
            stall_pending = false;
            stall_passed = audio_music_restarts != wraps;
            if (stall_passed) stall_wraps++;
            draw_controls();
            current = buttons();
        }
        previous = current;
    }
}
