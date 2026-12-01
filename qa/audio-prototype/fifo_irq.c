// Bounded FIFO experiment for the instrumented trilogy benchmark.
#include <stdbool.h>
#include <stdint.h>

#define AUDIO_REG16(address) (*(volatile uint16_t *)(address))
#define AUDIO_REG32(address) (*(volatile uint32_t *)(address))
#define FIFO_A 0x040000a0u
#define FIFO_B 0x040000a4u

enum {
    AUDIO_PERIOD = 1398,
    AUDIO_REFILL_SAMPLES = 16,
    TIMER1_IRQ = 1u << 4,
    // Timer 3 advances at 16,384 Hz. A normal refill takes 22 ticks.
    AUDIO_LATE_TICKS = 34
};

extern const uint32_t prototype_music[], prototype_music_end[];
extern const uint32_t prototype_click[], prototype_click_end[];

static uintptr_t music_cursor, effect_cursor;
static uint16_t last_refill_tick;
static volatile uint16_t audio_music_restarts, audio_click_starts;
static volatile uint16_t audio_refills, audio_late_refills;
static volatile bool audio_click_active, click_requested;

static void audio_write_words(unsigned count) {
    uintptr_t music_end = (uintptr_t)prototype_music_end;
    uintptr_t click_end = (uintptr_t)prototype_click_end;
    for (unsigned i = 0; i < count; i++) {
        if (music_cursor >= music_end) {
            music_cursor = (uintptr_t)prototype_music;
            audio_music_restarts++;
        }
        AUDIO_REG32(FIFO_A) = *(const uint32_t *)music_cursor;
        music_cursor += sizeof(uint32_t);

        uint32_t effect = 0;
        if (effect_cursor < click_end) {
            effect = *(const uint32_t *)effect_cursor;
            effect_cursor += sizeof(uint32_t);
        }
        AUDIO_REG32(FIFO_B) = effect;
    }
    audio_click_active = effect_cursor < click_end;
}

// The GBA BIOS calls this through its IRQ vector and handles the IRQ return.
static void audio_fifo_irq(void) {
    AUDIO_REG16(0x04000202) = TIMER1_IRQ;
    uint16_t now = AUDIO_REG16(0x0400010c);
    bool late = (uint16_t)(now - last_refill_tick) > AUDIO_LATE_TICKS;
    last_refill_tick = now;
    if (click_requested) {
        click_requested = false;
        effect_cursor = (uintptr_t)prototype_click;
        audio_click_starts++;
    }
    if (late) {
        audio_late_refills++;
        AUDIO_REG16(0x04000106) = 0;
        AUDIO_REG16(0x04000082) = 0xbb00;
        audio_write_words(8);
        AUDIO_REG16(0x04000104) = 65536 - AUDIO_REFILL_SAMPLES;
        last_refill_tick = AUDIO_REG16(0x0400010c);
        AUDIO_REG16(0x04000106) = 0x00c4;
    } else {
        audio_write_words(AUDIO_REFILL_SAMPLES / sizeof(uint32_t));
    }
    audio_refills++;
}

static void audio_prototype_init(void) {
    AUDIO_REG16(0x04000208) = 0;
    AUDIO_REG16(0x04000102) = 0;
    AUDIO_REG16(0x04000106) = 0;
    AUDIO_REG16(0x0400010e) = 0;
    AUDIO_REG32(0x040000c4) = 0;
    AUDIO_REG32(0x040000d0) = 0;
    AUDIO_REG16(0x04000084) = 0x0080;
    AUDIO_REG16(0x04000082) = 0xbb00;
    music_cursor = (uintptr_t)prototype_music;
    effect_cursor = (uintptr_t)prototype_click_end;
    audio_write_words(8);
    AUDIO_REG32(0x03007ffc) = (uint32_t)(uintptr_t)audio_fifo_irq;
    AUDIO_REG16(0x04000202) = TIMER1_IRQ;
    AUDIO_REG16(0x04000200) = TIMER1_IRQ;
    AUDIO_REG16(0x0400010c) = 0;
    AUDIO_REG16(0x0400010e) = 0x0083;
    last_refill_tick = AUDIO_REG16(0x0400010c);
    AUDIO_REG16(0x04000104) = 65536 - AUDIO_REFILL_SAMPLES;
    AUDIO_REG16(0x04000106) = 0x00c4; // Count Timer 0 overflows and request IRQ.
    AUDIO_REG16(0x04000208) = 1;
    AUDIO_REG16(0x04000100) = 65536 - AUDIO_PERIOD;
    AUDIO_REG16(0x04000102) = 0x0080;
}

static void audio_prototype_click(void) {
    click_requested = true;
}
