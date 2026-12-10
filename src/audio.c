#include "audio.h"

#include <stdbool.h>
#include <stdint.h>

static uint8_t music_level, effect_level;

#if defined(__arm__) && !defined(VISUAL_QA) && !defined(PROFILE)
#define REG16(address) (*(volatile uint16_t *)(address))
#define REG32(address) (*(volatile uint32_t *)(address))

enum {
    SAMPLE_PERIOD = 1398,
    REFILL_SAMPLES = 16,
    TIMER1_IRQ = 1u << 4,
    LATE_TICKS = 34,
    FIFO_A_RESET = 1u << 11,
    FIFO_B_RESET = 1u << 15
};

extern const uint32_t audio_title[], audio_title_end[];
extern const uint32_t audio_cave[], audio_cave_end[];
extern const uint32_t audio_forest[], audio_forest_end[];
extern const uint32_t audio_ominous[], audio_ominous_end[];
extern const uint32_t audio_mirror[], audio_mirror_end[];
extern const uint32_t audio_click[], audio_click_end[];
extern const uint32_t audio_tick[], audio_tick_end[];
extern const uint32_t audio_roar[], audio_roar_end[];
extern const uint32_t audio_echo_sample[], audio_echo_sample_end[];
#define STORY_SAMPLE(name) extern const uint32_t audio_##name[], audio_##name##_end[]
STORY_SAMPLE(pickup);
STORY_SAMPLE(latch);
STORY_SAMPLE(mat);
STORY_SAMPLE(wall);
STORY_SAMPLE(ignition);
STORY_SAMPLE(victory);
STORY_SAMPLE(book);
STORY_SAMPLE(cyclops_sleep);
STORY_SAMPLE(cyclops_flee);
STORY_SAMPLE(bat);
STORY_SAMPLE(glass);
STORY_SAMPLE(troll_hit);
STORY_SAMPLE(troll_defeat);
STORY_SAMPLE(dragon_finale);
STORY_SAMPLE(death);
STORY_SAMPLE(revival);
STORY_SAMPLE(dam);
STORY_SAMPLE(leak);
STORY_SAMPLE(spell);
STORY_SAMPLE(blast);
STORY_SAMPLE(well);
STORY_SAMPLE(beam);
STORY_SAMPLE(mirror_rotate);
STORY_SAMPLE(demon);
STORY_SAMPLE(tether);
STORY_SAMPLE(collar);
STORY_SAMPLE(fusion);
STORY_SAMPLE(banish);
STORY_SAMPLE(lake);
STORY_SAMPLE(slide);
STORY_SAMPLE(hood_hit);
STORY_SAMPLE(hood_reveal);
STORY_SAMPLE(cage);
STORY_SAMPLE(candles);
STORY_SAMPLE(gnome);
STORY_SAMPLE(drop);
STORY_SAMPLE(gem);
STORY_SAMPLE(stand);
STORY_SAMPLE(lock);
STORY_SAMPLE(match);
STORY_SAMPLE(fuse);
STORY_SAMPLE(lamp);
STORY_SAMPLE(coins);
STORY_SAMPLE(egg);
STORY_SAMPLE(jewel);
STORY_SAMPLE(menhir);
STORY_SAMPLE(quake);
STORY_SAMPLE(chest);
STORY_SAMPLE(time_travel);
STORY_SAMPLE(knock);
STORY_SAMPLE(manual);
STORY_SAMPLE(colored_book);
STORY_SAMPLE(ancient_book);
STORY_SAMPLE(troll_arrival);
STORY_SAMPLE(thief_injury);
STORY_SAMPLE(dragon_pursuit);
STORY_SAMPLE(riddle);
STORY_SAMPLE(trap_door);
STORY_SAMPLE(mailbox);
STORY_SAMPLE(robot_machine);
STORY_SAMPLE(rope);
STORY_SAMPLE(secret);
STORY_SAMPLE(thief_hit);
STORY_SAMPLE(violin);
STORY_SAMPLE(tool);
STORY_SAMPLE(container);
STORY_SAMPLE(vial);
STORY_SAMPLE(cloth);
STORY_SAMPLE(cyclops_arrival);
STORY_SAMPLE(cerberus_arrival);
STORY_SAMPLE(fill);
STORY_SAMPLE(drink);
STORY_SAMPLE(wreck);
STORY_SAMPLE(thief_arrival);
STORY_SAMPLE(rockfall);
STORY_SAMPLE(water);
STORY_SAMPLE(house);
STORY_SAMPLE(balloon);
STORY_SAMPLE(volcano);
STORY_SAMPLE(museum);
STORY_SAMPLE(still_water);
STORY_SAMPLE(pool_hiss);
STORY_SAMPLE(hades_bell);
STORY_SAMPLE(balloon_lift);
STORY_SAMPLE(balloon_land);
STORY_SAMPLE(carousel);
STORY_SAMPLE(cell_door);
STORY_SAMPLE(thief_defeat);
STORY_SAMPLE(mine_ambience);
STORY_SAMPLE(bank_theme);
STORY_SAMPLE(wizard_theme);
STORY_SAMPLE(aragain_falls);
STORY_SAMPLE(mine_basket);
STORY_SAMPLE(repellent);
STORY_SAMPLE(puzzle_ladder);
STORY_SAMPLE(underwater);
STORY_SAMPLE(ocean);
STORY_SAMPLE(machinery);
STORY_SAMPLE(puzzle_ambience);
STORY_SAMPLE(maze_ambience);
STORY_SAMPLE(angled_theme);
STORY_SAMPLE(dive);
STORY_SAMPLE(surface);
STORY_SAMPLE(diamond_machine);
STORY_SAMPLE(trophy_deposit);
STORY_SAMPLE(ice_caverns);
STORY_SAMPLE(royal_theme);
STORY_SAMPLE(endless_stair);
STORY_SAMPLE(rainbow);
STORY_SAMPLE(sword_glow);
STORY_SAMPLE(pit_fire);
STORY_SAMPLE(canyon_wind);
STORY_SAMPLE(parapet_dial);
STORY_SAMPLE(parapet_button);
STORY_SAMPLE(encounter);
STORY_SAMPLE(panel);
STORY_SAMPLE(send);
STORY_SAMPLE(back);
STORY_SAMPLE(page);
STORY_SAMPLE(hint);
STORY_SAMPLE(saved);
STORY_SAMPLE(error);
#undef STORY_SAMPLE

static const struct {
    const uint32_t *start;
    const uint32_t *end;
} tracks[] = {
    [AUDIO_SILENCE] = {0, 0},
    [AUDIO_TITLE] = {audio_title, audio_title_end},
    [AUDIO_CAVE] = {audio_cave, audio_cave_end},
    [AUDIO_FOREST] = {audio_forest, audio_forest_end},
    [AUDIO_OMINOUS] = {audio_ominous, audio_ominous_end},
    [AUDIO_MIRROR] = {audio_mirror, audio_mirror_end},
    [AUDIO_LOUD_ROOM_ROAR] = {audio_roar, audio_roar_end},
    [AUDIO_WATER] = {audio_water, audio_water_end},
    [AUDIO_HOUSE] = {audio_house, audio_house_end},
    [AUDIO_BALLOON] = {audio_balloon, audio_balloon_end},
    [AUDIO_VOLCANO] = {audio_volcano, audio_volcano_end},
    [AUDIO_MUSEUM] = {audio_museum, audio_museum_end},
    [AUDIO_STILL_WATER] = {audio_still_water, audio_still_water_end},
    [AUDIO_MINE] = {audio_mine_ambience, audio_mine_ambience_end},
    [AUDIO_BANK] = {audio_bank_theme, audio_bank_theme_end},
    [AUDIO_WIZARD] = {audio_wizard_theme, audio_wizard_theme_end},
    [AUDIO_FALLS] = {audio_aragain_falls, audio_aragain_falls_end},
    [AUDIO_UNDERWATER] = {audio_underwater, audio_underwater_end},
    [AUDIO_OCEAN] = {audio_ocean, audio_ocean_end},
    [AUDIO_MACHINERY] = {audio_machinery, audio_machinery_end},
    [AUDIO_PUZZLE] = {audio_puzzle_ambience, audio_puzzle_ambience_end},
    [AUDIO_MAZE] = {audio_maze_ambience, audio_maze_ambience_end},
    [AUDIO_ANGLED] = {audio_angled_theme, audio_angled_theme_end},
    [AUDIO_ICE_CAVERNS] = {audio_ice_caverns, audio_ice_caverns_end},
    [AUDIO_ROYAL] = {audio_royal_theme, audio_royal_theme_end},
    [AUDIO_STAIR] = {audio_endless_stair, audio_endless_stair_end},
    [AUDIO_PIT_FIRE] = {audio_pit_fire, audio_pit_fire_end},
    [AUDIO_CANYON_WIND] = {audio_canyon_wind, audio_canyon_wind_end},
    [AUDIO_ENCOUNTER] = {audio_encounter, audio_encounter_end}
};

static uintptr_t music_cursor, click_cursor, click_end;
static uint16_t last_tick;
static uint8_t current_track;
static volatile uint8_t click_requested;
static uint8_t active_cue;
static uint8_t move_cooldown;

static const struct {
    const uint32_t *start, *end;
} cues[] = {
    [AUDIO_CUE_CONFIRM] = {audio_click, audio_click_end},
    [AUDIO_CUE_BACK] = {audio_back, audio_back_end},
    [AUDIO_CUE_MOVE] = {audio_tick, audio_tick_end},
    [AUDIO_CUE_PAGE] = {audio_page, audio_page_end},
    [AUDIO_CUE_HINT] = {audio_hint, audio_hint_end},
    [AUDIO_CUE_SAVED] = {audio_saved, audio_saved_end},
    [AUDIO_CUE_ERROR] = {audio_error, audio_error_end},
    [AUDIO_CUE_PANEL] = {audio_panel, audio_panel_end},
    [AUDIO_CUE_SEND] = {audio_send, audio_send_end},
    [AUDIO_CUE_ECHO] = {audio_echo_sample, audio_echo_sample_end},
    [AUDIO_CUE_PICKUP] = {audio_pickup, audio_pickup_end},
    [AUDIO_CUE_LATCH] = {audio_latch, audio_latch_end},
    [AUDIO_CUE_MAT] = {audio_mat, audio_mat_end},
    [AUDIO_CUE_WALL] = {audio_wall, audio_wall_end},
    [AUDIO_CUE_IGNITION] = {audio_ignition, audio_ignition_end},
    [AUDIO_CUE_VICTORY] = {audio_victory, audio_victory_end},
    [AUDIO_CUE_BOOK] = {audio_book, audio_book_end},
    [AUDIO_CUE_CYCLOPS_SLEEP] = {audio_cyclops_sleep, audio_cyclops_sleep_end},
    [AUDIO_CUE_CYCLOPS_FLEE] = {audio_cyclops_flee, audio_cyclops_flee_end},
    [AUDIO_CUE_BAT] = {audio_bat, audio_bat_end},
    [AUDIO_CUE_GLASS] = {audio_glass, audio_glass_end},
    [AUDIO_CUE_TROLL_HIT] = {audio_troll_hit, audio_troll_hit_end},
    [AUDIO_CUE_TROLL_DEFEAT] = {audio_troll_defeat, audio_troll_defeat_end},
    [AUDIO_CUE_DRAGON] = {audio_dragon_finale, audio_dragon_finale_end},
    [AUDIO_CUE_DEATH] = {audio_death, audio_death_end},
    [AUDIO_CUE_REVIVAL] = {audio_revival, audio_revival_end},
    [AUDIO_CUE_DAM] = {audio_dam, audio_dam_end},
    [AUDIO_CUE_LEAK] = {audio_leak, audio_leak_end},
    [AUDIO_CUE_SPELL] = {audio_spell, audio_spell_end},
    [AUDIO_CUE_BLAST] = {audio_blast, audio_blast_end},
    [AUDIO_CUE_WELL] = {audio_well, audio_well_end},
    [AUDIO_CUE_BEAM] = {audio_beam, audio_beam_end},
    [AUDIO_CUE_MIRROR] = {audio_mirror_rotate, audio_mirror_rotate_end},
    [AUDIO_CUE_DEMON] = {audio_demon, audio_demon_end},
    [AUDIO_CUE_TETHER] = {audio_tether, audio_tether_end},
    [AUDIO_CUE_COLLAR] = {audio_collar, audio_collar_end},
    [AUDIO_CUE_FUSION] = {audio_fusion, audio_fusion_end},
    [AUDIO_CUE_BANISH] = {audio_banish, audio_banish_end},
    [AUDIO_CUE_LAKE] = {audio_lake, audio_lake_end},
    [AUDIO_CUE_SLIDE] = {audio_slide, audio_slide_end},
    [AUDIO_CUE_HOOD_HIT] = {audio_hood_hit, audio_hood_hit_end},
    [AUDIO_CUE_HOOD_REVEAL] = {audio_hood_reveal, audio_hood_reveal_end},
    [AUDIO_CUE_CAGE] = {audio_cage, audio_cage_end},
    [AUDIO_CUE_CANDLES] = {audio_candles, audio_candles_end},
    [AUDIO_CUE_GNOME] = {audio_gnome, audio_gnome_end},
    [AUDIO_CUE_DROP] = {audio_drop, audio_drop_end},
    [AUDIO_CUE_GEM] = {audio_gem, audio_gem_end},
    [AUDIO_CUE_STAND] = {audio_stand, audio_stand_end},
    [AUDIO_CUE_LOCK] = {audio_lock, audio_lock_end},
    [AUDIO_CUE_MATCH] = {audio_match, audio_match_end},
    [AUDIO_CUE_FUSE] = {audio_fuse, audio_fuse_end},
    [AUDIO_CUE_LAMP] = {audio_lamp, audio_lamp_end},
    [AUDIO_CUE_COINS] = {audio_coins, audio_coins_end},
    [AUDIO_CUE_EGG] = {audio_egg, audio_egg_end},
    [AUDIO_CUE_JEWEL] = {audio_jewel, audio_jewel_end},
    [AUDIO_CUE_TROPHY] = {audio_trophy_deposit, audio_trophy_deposit_end},
    [AUDIO_CUE_MENHIR] = {audio_menhir, audio_menhir_end},
    [AUDIO_CUE_QUAKE] = {audio_quake, audio_quake_end},
    [AUDIO_CUE_CHEST] = {audio_chest, audio_chest_end},
    [AUDIO_CUE_TIME_TRAVEL] = {audio_time_travel, audio_time_travel_end},
    [AUDIO_CUE_KNOCK] = {audio_knock, audio_knock_end},
    [AUDIO_CUE_MANUAL] = {audio_manual, audio_manual_end},
    [AUDIO_CUE_COLORED_BOOK] = {audio_colored_book, audio_colored_book_end},
    [AUDIO_CUE_ANCIENT_BOOK] = {audio_ancient_book, audio_ancient_book_end},
    [AUDIO_CUE_TROLL_ARRIVAL] = {audio_troll_arrival, audio_troll_arrival_end},
    [AUDIO_CUE_THIEF_INJURY] = {audio_thief_injury, audio_thief_injury_end},
    [AUDIO_CUE_DRAGON_PURSUIT] = {audio_dragon_pursuit, audio_dragon_pursuit_end},
    [AUDIO_CUE_RIDDLE] = {audio_riddle, audio_riddle_end},
    [AUDIO_CUE_CELL_DOOR] = {audio_cell_door, audio_cell_door_end},
    [AUDIO_CUE_TRAP_DOOR] = {audio_trap_door, audio_trap_door_end},
    [AUDIO_CUE_MAILBOX] = {audio_mailbox, audio_mailbox_end},
    [AUDIO_CUE_ROBOT_MACHINE] = {audio_robot_machine, audio_robot_machine_end},
    [AUDIO_CUE_ROPE] = {audio_rope, audio_rope_end},
    [AUDIO_CUE_SECRET] = {audio_secret, audio_secret_end},
    [AUDIO_CUE_THIEF_HIT] = {audio_thief_hit, audio_thief_hit_end},
    [AUDIO_CUE_THIEF_DEFEAT] = {audio_thief_defeat, audio_thief_defeat_end},
    [AUDIO_CUE_VIOLIN] = {audio_violin, audio_violin_end},
    [AUDIO_CUE_TOOL] = {audio_tool, audio_tool_end},
    [AUDIO_CUE_CONTAINER] = {audio_container, audio_container_end},
    [AUDIO_CUE_VIAL] = {audio_vial, audio_vial_end},
    [AUDIO_CUE_CLOTH] = {audio_cloth, audio_cloth_end},
    [AUDIO_CUE_CYCLOPS_ARRIVAL] = {audio_cyclops_arrival, audio_cyclops_arrival_end},
    [AUDIO_CUE_CERBERUS_ARRIVAL] = {audio_cerberus_arrival, audio_cerberus_arrival_end},
    [AUDIO_CUE_FILL] = {audio_fill, audio_fill_end},
    [AUDIO_CUE_DRINK] = {audio_drink, audio_drink_end},
    [AUDIO_CUE_WRECK] = {audio_wreck, audio_wreck_end},
    [AUDIO_CUE_THIEF_ARRIVAL] = {audio_thief_arrival, audio_thief_arrival_end},
    [AUDIO_CUE_ROCKFALL] = {audio_rockfall, audio_rockfall_end},
    [AUDIO_CUE_POOL_HISS] = {audio_pool_hiss, audio_pool_hiss_end},
    [AUDIO_CUE_HADES_BELL] = {audio_hades_bell, audio_hades_bell_end},
    [AUDIO_CUE_BALLOON_LIFT] = {audio_balloon_lift, audio_balloon_lift_end},
    [AUDIO_CUE_BALLOON_LAND] = {audio_balloon_land, audio_balloon_land_end},
    [AUDIO_CUE_CAROUSEL] = {audio_carousel, audio_carousel_end},
    [AUDIO_CUE_MINE_BASKET] = {audio_mine_basket, audio_mine_basket_end},
    [AUDIO_CUE_REPELLENT] = {audio_repellent, audio_repellent_end},
    [AUDIO_CUE_PUZZLE_LADDER] = {audio_puzzle_ladder, audio_puzzle_ladder_end},
    [AUDIO_CUE_DIVE] = {audio_dive, audio_dive_end},
    [AUDIO_CUE_SURFACE] = {audio_surface, audio_surface_end},
    [AUDIO_CUE_DIAMOND_MACHINE] = {audio_diamond_machine, audio_diamond_machine_end},
    [AUDIO_CUE_RAINBOW] = {audio_rainbow, audio_rainbow_end},
    [AUDIO_CUE_SWORD_GLOW] = {audio_sword_glow, audio_sword_glow_end},
    [AUDIO_CUE_PARAPET_DIAL] = {audio_parapet_dial, audio_parapet_dial_end},
    [AUDIO_CUE_PARAPET_BUTTON] = {audio_parapet_button, audio_parapet_button_end},
};

static void route_audio(uint16_t reset) {
    uint16_t route = reset;
    // The Loud Room has no music. Its continuous roar uses the first FIFO
    // with the effects volume, leaving the second FIFO free for one-shots.
    uint8_t bed_level = current_track == AUDIO_LOUD_ROOM_ROAR ? effect_level : music_level;
    if (bed_level != AUDIO_OFF) route |= 0x0300;
    if (effect_level != AUDIO_OFF) route |= 0x3000;
    if (bed_level == AUDIO_HIGH) route |= 0x0004;
    if (effect_level == AUDIO_HIGH) route |= 0x0008;
    REG16(0x04000082) = route;
}

static void write_words(unsigned count) {
    uintptr_t start = (uintptr_t)tracks[current_track].start;
    uintptr_t end = (uintptr_t)tracks[current_track].end;
    for (unsigned i = 0; i < count; i++) {
        uint32_t music = 0, effect = 0;
        if (start) {
            if (music_cursor == end) music_cursor = start;
            music = *(const uint32_t *)music_cursor;
            music_cursor += sizeof(uint32_t);
        }
        if (click_cursor < click_end) {
            effect = *(const uint32_t *)click_cursor;
            click_cursor += sizeof(uint32_t);
        }
        REG32(0x040000a0) = music;
        REG32(0x040000a4) = effect;
    }
}

static void refill_from_empty(void) {
    REG16(0x04000106) = 0;
    route_audio(FIFO_A_RESET | FIFO_B_RESET);
    write_words(8);
    REG16(0x04000104) = 65536 - REFILL_SAMPLES;
    last_tick = REG16(0x0400010c);
    REG16(0x04000106) = 0x00c4;
}

// The refill runs every 1.3 ms or so, which makes it a convenient place to
// notice taps too short for a busy main loop to see. A key counts once it has
// been steady for several samples, so contact bounce does not.
static volatile uint16_t button_taps;

static void sample_buttons(void) {
    static uint16_t last;
    static uint8_t steady;
    uint16_t keys = ~REG16(0x04000130) & 0x03FF;
    if (keys != last) {
        last = keys;
        steady = 0;
    } else if (steady < 8) steady++;
    else button_taps |= keys;
}

uint16_t audio_take_button_taps(void) {
    uint16_t taps = button_taps;
    button_taps = 0;
    return taps;
}

// The BIOS IRQ wrapper saves the exception state and calls this as ARM code.
static void refill_irq(void) {
    REG16(0x04000202) = TIMER1_IRQ;
    sample_buttons();
    uint16_t now = REG16(0x0400010c);
    bool late = (uint16_t)(now - last_tick) > LATE_TICKS;
    last_tick = now;
    if (move_cooldown) move_cooldown--;
    uint8_t effect = click_requested;
    if (effect != AUDIO_CUE_NONE) {
        click_requested = AUDIO_CUE_NONE;
        bool can_replace = effect >= AUDIO_CUE_SAVED || active_cue < AUDIO_CUE_ECHO || click_cursor == click_end;
        if (can_replace && (effect != AUDIO_CUE_MOVE || !move_cooldown)) {
            if (effect == AUDIO_CUE_MOVE) move_cooldown = 53; // About 70 ms at 16 samples per IRQ.
            active_cue = effect;
            click_cursor = (uintptr_t)cues[effect].start;
            click_end = (uintptr_t)cues[effect].end;
        }
    }
    if (late) refill_from_empty();
    else write_words(REFILL_SAMPLES / sizeof(uint32_t));
}

void audio_init(void) {
    audio_shutdown();
    music_level = effect_level = AUDIO_LOW;
    current_track = AUDIO_SILENCE;
    click_cursor = click_end = 0;
    click_requested = AUDIO_CUE_NONE;
    active_cue = AUDIO_CUE_NONE;
    move_cooldown = 0;
    REG16(0x04000084) = 0x0080;
    REG32(0x03007ffc) = (uint32_t)(uintptr_t)refill_irq;
    REG16(0x04000202) = TIMER1_IRQ;
    REG16(0x04000200) |= TIMER1_IRQ;
    REG16(0x0400010c) = 0;
    REG16(0x0400010e) = 0x0083;
    refill_from_empty();
    REG16(0x04000100) = 65536 - SAMPLE_PERIOD;
    REG16(0x04000102) = 0x0080;
    REG16(0x04000208) = 1;
}

void audio_shutdown(void) {
    REG16(0x04000208) = 0;
    REG16(0x04000200) &= ~TIMER1_IRQ;
    REG16(0x04000102) = 0;
    REG16(0x04000106) = 0;
    REG16(0x0400010e) = 0;
    REG16(0x04000202) = TIMER1_IRQ;
    REG16(0x04000082) = FIFO_A_RESET | FIFO_B_RESET;
    REG16(0x04000084) = 0;
}

void audio_set_track(AudioTrack track) {
    if (current_track == track) return;
    uint16_t interrupts = REG16(0x04000208);
    REG16(0x04000208) = 0;
    REG16(0x04000102) = 0;
    current_track = (uint8_t)track;
    music_cursor = (uintptr_t)tracks[track].start;
    click_requested = AUDIO_CUE_NONE;
    click_cursor = click_end;
    refill_from_empty();
    REG16(0x04000202) = TIMER1_IRQ;
    REG16(0x04000102) = 0x0080;
    REG16(0x04000208) = interrupts;
}

void audio_set_levels(AudioLevel music, AudioLevel effects) {
    uint16_t interrupts = REG16(0x04000208);
    REG16(0x04000208) = 0;
    music_level = (uint8_t)music;
    effect_level = (uint8_t)effects;
    if (effects == AUDIO_OFF) {
        click_requested = AUDIO_CUE_NONE;
        click_cursor = click_end;
    }
    route_audio(effects == AUDIO_OFF ? FIFO_B_RESET : 0);
    REG16(0x04000208) = interrupts;
}

void audio_clear_effects(void) {
    uint16_t interrupts = REG16(0x04000208);
    REG16(0x04000208) = 0;
    click_requested = AUDIO_CUE_NONE;
    click_cursor = click_end;
    route_audio(FIFO_B_RESET);
    REG16(0x04000208) = interrupts;
}

void audio_confirm(void) {
    if (effect_level != AUDIO_OFF && click_requested < AUDIO_CUE_ECHO) click_requested = AUDIO_CUE_CONFIRM;
}

void audio_move(void) {
    if (effect_level != AUDIO_OFF && click_requested < AUDIO_CUE_ECHO) click_requested = AUDIO_CUE_MOVE;
}

void audio_play_story_cue(AudioCue cue) {
    if (effect_level != AUDIO_OFF) click_requested = cue;
}

void audio_play_ui_cue(AudioCue cue) {
    if (effect_level != AUDIO_OFF && click_requested < AUDIO_CUE_ECHO) click_requested = cue;
}

#else
uint16_t audio_take_button_taps(void) { return 0; }

void audio_init(void) { music_level = effect_level = AUDIO_LOW; }
void audio_shutdown(void) {}
void audio_clear_effects(void) {}
void audio_set_track(AudioTrack track) { (void)track; }
void audio_confirm(void) {}
void audio_move(void) {}
#ifdef VISUAL_QA
static AudioCue story_cue, ui_cue;
AudioCue audio_take_story_cue(void) {
    AudioCue cue = story_cue;
    story_cue = AUDIO_CUE_NONE;
    return cue;
}
void audio_play_story_cue(AudioCue cue) { story_cue = cue; }
AudioCue audio_take_ui_cue(void) {
    AudioCue cue = ui_cue;
    ui_cue = AUDIO_CUE_NONE;
    return cue;
}
void audio_play_ui_cue(AudioCue cue) { ui_cue = cue; }
#else
void audio_play_story_cue(AudioCue cue) { (void)cue; }
void audio_play_ui_cue(AudioCue cue) { (void)cue; }
#endif

void audio_set_levels(AudioLevel music, AudioLevel effects) {
    music_level = (uint8_t)music;
    effect_level = (uint8_t)effects;
}

#endif

AudioLevel audio_music_level(void) { return (AudioLevel)music_level; }
AudioLevel audio_effect_level(void) { return (AudioLevel)effect_level; }
