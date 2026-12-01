// Experimental playback for the mGBA benchmark build. This is not linked
// into either release ROM.
#include <stdbool.h>
#include <stdint.h>

#define AUDIO_REG16(address) (*(volatile uint16_t *)(address))
#define AUDIO_REG32(address) (*(volatile uint32_t *)(address))

enum { AUDIO_PERIOD = 1398, AUDIO_FIFO_DMA = 0xb6400000u };

extern const int8_t prototype_music[], prototype_music_end[];
extern const int8_t prototype_click[], prototype_click_end[];

static uint16_t audio_last_sample;
static uint32_t audio_music_elapsed, audio_click_elapsed;
static volatile uint16_t audio_music_restarts, audio_click_starts;
static bool audio_click_active;

typedef enum { AUDIO_OFF, AUDIO_LOW, AUDIO_HIGH } AudioLevel;
static AudioLevel audio_music_level, audio_effect_level;

static void audio_apply_levels(uint16_t reset) {
    uint16_t control = reset;
    if (audio_music_level != AUDIO_OFF) control |= 0x0300;
    if (audio_effect_level != AUDIO_OFF) control |= 0x3000;
    if (audio_music_level == AUDIO_HIGH) control |= 0x0004;
    if (audio_effect_level == AUDIO_HIGH) control |= 0x0008;
    AUDIO_REG16(0x04000082) = control;
}

static void audio_stop_click(void) {
    AUDIO_REG32(0x040000d0) = 0;
    audio_apply_levels(0x8000);
    audio_click_active = false;
}

static void audio_set_levels(AudioLevel music, AudioLevel effects) {
    audio_music_level = music;
    audio_effect_level = effects;
    if (effects == AUDIO_OFF && audio_click_active) audio_stop_click();
    else audio_apply_levels(0);
}

static void audio_dma_start(unsigned channel, const int8_t *samples) {
    unsigned dma = 0x040000bc + 12 * channel;
    AUDIO_REG32(dma + 8) = 0;
    AUDIO_REG32(dma) = (uint32_t)(uintptr_t)samples;
    AUDIO_REG32(dma + 4) = 0x040000a0 + 4 * channel;
    AUDIO_REG32(dma + 8) = AUDIO_FIFO_DMA;
}

static void audio_prototype_init(void) {
    AUDIO_REG16(0x04000102) = 0;
    AUDIO_REG16(0x04000106) = 0;
    AUDIO_REG16(0x04000084) = 0x0080;
    audio_set_levels(AUDIO_LOW, AUDIO_LOW);
    audio_apply_levels(0x8800); // Reset both FIFOs.
    AUDIO_REG16(0x04000104) = 0;
    AUDIO_REG16(0x04000106) = 0x0084; // Count Timer 0 overflows.
    audio_last_sample = 0;
    audio_dma_start(0, prototype_music);
    AUDIO_REG16(0x04000100) = 65536 - AUDIO_PERIOD;
    AUDIO_REG16(0x04000102) = 0x0080;
}

static void audio_prototype_tick(void) {
    uint16_t sample = AUDIO_REG16(0x04000104);
    unsigned elapsed = (uint16_t)(sample - audio_last_sample);
    audio_last_sample = sample;
    audio_music_elapsed += elapsed;
    unsigned length = (uintptr_t)prototype_music_end - (uintptr_t)prototype_music;
    if (audio_music_elapsed >= length) {
        // The ROM appends a copy of the head as a read-ahead guard.
        // Restart on the closest aligned sample after the nominal seam.
        unsigned offset = (audio_music_elapsed - length) & ~3u;
        if (offset >= length) offset = 0;
        AUDIO_REG32(0x040000c4) = 0;
        audio_apply_levels(0x0800);
        audio_dma_start(0, prototype_music + offset);
        audio_music_elapsed = offset;
        audio_music_restarts++;
    }
    if (audio_click_active) {
        audio_click_elapsed += elapsed;
        if (audio_click_elapsed >= ((uintptr_t)prototype_click_end - (uintptr_t)prototype_click)) {
            audio_stop_click();
        }
    }
}

static void audio_prototype_click(void) {
    if (audio_effect_level == AUDIO_OFF) return;
    audio_stop_click();
    audio_dma_start(1, prototype_click);
    audio_click_elapsed = 0;
    audio_click_active = true;
    audio_click_starts++;
}
