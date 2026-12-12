#include "profile.h"

#ifdef PROFILE
#include "interaction.h"
#include "text.h"
#include "video.h"
#include "ui/theme.h"
#include "ui/widgets.h"

uint16_t z_profile_tokenize_ticks, z_profile_hash_ticks, z_profile_restore_ticks;
uint32_t z_profile_vm_ticks, z_profile_vm_instructions;
#ifdef PROFILE_TRACE
uint16_t z_profile_slow_pc, z_profile_slow_ticks;
uint8_t z_profile_slow_opcode;
#endif

void profile_story_peaks_reset(void) {
    z_profile_tokenize_ticks = 0;
    z_profile_hash_ticks = 0;
    z_profile_restore_ticks = 0;
#ifdef PROFILE_TRACE
    z_profile_slow_pc = z_profile_slow_ticks = 0;
    z_profile_slow_opcode = 0;
#endif
}

static struct {
    uint32_t total_ticks;
    uint16_t ticks, peak_ticks, probes, effects;
    uint8_t offers, cache_hit;
    uint16_t builds;
} menu_profile;

void menu_profile_start(unsigned offers, bool cache_hit) {
    menu_profile.total_ticks = 0;
    menu_profile.ticks = 0;
    menu_profile.peak_ticks = 0;
    menu_profile.probes = 0;
    menu_profile.effects = 0;
    menu_profile.offers = (uint8_t)offers;
    menu_profile.cache_hit = cache_hit;
}

void menu_profile_step(uint16_t ticks) {
    menu_profile.total_ticks += ticks;
    if (ticks > menu_profile.peak_ticks) menu_profile.peak_ticks = ticks;
    menu_profile.ticks = menu_profile.total_ticks > 0xFFFFu ? 0xFFFFu : (uint16_t)menu_profile.total_ticks;
    menu_profile.probes = (uint16_t)story_menu_probes_used();
    menu_profile.effects = (uint16_t)story_menu_effect_probes_used();
}

void menu_profile_finish(unsigned offers, bool cache_hit) {
    menu_profile.offers = (uint8_t)offers;
    menu_profile.cache_hit = cache_hit;
    menu_profile.builds++;
}

void draw_menu_profile(void) {
    char text[48] = "menu ", n[8];
    number(n, menu_profile.probes);
    append_text(text, sizeof(text), n);
    append_text(text, sizeof(text), "p ");
    number(n, menu_profile.effects);
    append_text(text, sizeof(text), n);
    append_text(text, sizeof(text), "e ");
    unsigned ms = ((unsigned)menu_profile.ticks * 1000u + 8192u) / 16384u;
    number(n, (int)ms);
    append_text(text, sizeof(text), n);
    append_text(text, sizeof(text), "ms pk ");
    ms = ((unsigned)menu_profile.peak_ticks * 1000u + 8192u) / 16384u;
    number(n, (int)ms);
    append_text(text, sizeof(text), n);
    append_text(text, sizeof(text), "ms ");
    number(n, menu_profile.offers);
    append_text(text, sizeof(text), n);
    append_text(text, sizeof(text), "a");
    if (menu_profile.cache_hit) append_text(text, sizeof(text), " cache");
    fill(0, ART_Y, 190, 9, UI_INK);
    label(3, ART_Y + 1, text, UI_GOLD);
}
#endif
