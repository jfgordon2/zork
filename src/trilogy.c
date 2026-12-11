#include "achievements.h"
#include "audio.h"
#include "difficulty.h"
#include "hints.h"
#include "interaction.h"
#include "room_visuals.h"
#include "ui/theme.h"
#include "ui/pause_menu.h"
#include "ui/paths.h"
#include "ui/pickers.h"
#include "ui/room_view.h"
#include "ui/route_warnings.h"
#include "ui/settings.h"
#include "ui/widgets.h"
#include "save.h"
#include "story_pages.h"
#include "iwram.h"
#include "transcript.h"
#include "transcript_codec.h"
#include "travel_rules.h"
#include "trilogy_internal.h"
#include "ui/map_view.h"
#include "ui/ui_state.h"
#include "visual_state.h"
#include "world_map.h"

TRILOGY_INTERNAL void reset_run_state(bool clear_text);
TRILOGY_INTERNAL AudioTrack current_audio_track(void);

#ifdef VISUAL_QA
uint8_t qa_sram[SRAM_SIZE];
#endif

typedef struct { Screen screen; unsigned row; } MenuCursor;

static void choose_action_list(Screen next, ActionGroup group);

// The state the screens share; ui_state.h describes each group.
Navigation nav;
Location here;
WorldKnowledge world;
TurnStatus status;

static Screen command_back;
static MenuCursor pause_origin;
static MenuCursor object_origin, room_menu_origin, category_origin, argument_origin, speech_origin;
static bool verb_is_bag;
TRILOGY_INTERNAL bool has_progress;
static bool restored_snapshot;
// Which chapter's achievement list is open, and whether the launcher opened it.
TRILOGY_INTERNAL unsigned award_chapter;
TRILOGY_INTERNAL bool award_from_launcher;
TRILOGY_INTERNAL AwardResetStatus award_reset_status;
TRILOGY_INTERNAL unsigned entropy_state;
// Hint nudges: two bits per room count the attention it has had (see
// ROOM_ATTENTION_FULL and HINT_NUDGE_TURNS in trilogy_internal.h).
static unsigned room_attention_turns;
static void update_hint_nudge(void);
#define GRAPH_STATE_SECTION IWRAM_DATA
WorldGraph graph GRAPH_STATE_SECTION;
// EWRAM is full; IWRAM had exactly this much room left above the stack reserve.
TRILOGY_INTERNAL uint8_t room_attention[ROOM_ATTENTION_BYTES] GRAPH_STATE_SECTION;
TRILOGY_INTERNAL uint8_t travel_room, travel_direction;
static uint8_t turn_room, turn_container;
static bool turn_room_look;
TRILOGY_INTERNAL Targets carried, second;
TRILOGY_INTERNAL Action action_list[MAX_ACTIONS];
static Action pending_action;
TRILOGY_INTERNAL unsigned action_count, action_object;
enum { PRIMARY_MENU_CACHE = 16 };
static PrimaryMenuCache primary_menu_cache[PRIMARY_MENU_CACHE];
static unsigned primary_menu_recent;
static uint32_t primary_menu_generation;
TRILOGY_INTERNAL bool menu_filter_running, menu_filter_armed;
// The running filter was started ahead of its menu, while the player reads.
TRILOGY_INTERNAL bool menu_prefill, menu_prefill_finished;
static unsigned menu_prefill_idle;
TRILOGY_INTERNAL bool primary_menu_refresh_needed;
static uint32_t menu_filter_ticks;
TRILOGY_INTERNAL MenuFilterKey menu_filter_key;
TRILOGY_INTERNAL void cancel_menu_filter(void) {
    if (story_menu_filter_active()) story_menu_filter_cancel();
    menu_filter_running = false;
    menu_filter_armed = false;
    menu_prefill = false;
}
TRILOGY_INTERNAL void invalidate_primary_menu_cache(void) {
    // A command can change any room/object/action interaction state; one
    // generation bump retires every entry without walking the array.
    primary_menu_generation++;
    primary_menu_refresh_needed = false;
    cancel_menu_filter();
    menu_prefill_finished = false;
    menu_prefill_idle = 0;
}
TRILOGY_INTERNAL PrimaryMenuCache *cached_primary_menu(unsigned object, bool is_carried) {
    for (unsigned i = 0; i < PRIMARY_MENU_CACHE; i++) {
        PrimaryMenuCache *entry = &primary_menu_cache[i];
        if (entry->valid && entry->generation == primary_menu_generation &&
            entry->chapter == here.chapter && entry->carried == is_carried &&
            entry->room == z_global(Z_GLOBAL_LOCATION) && entry->object == object)
            return entry;
    }
    return NULL;
}
#ifdef PROFILE
typedef struct {
    uint16_t ticks, peak_ticks, probes, effects;
    uint8_t offers, cache_hit;
    uint16_t builds;
} MenuProfile;
static MenuProfile menu_profile;
#endif
static unsigned category_row;
TRILOGY_INTERNAL Keyboard keyboard;
TRILOGY_INTERNAL SpeechPicker speech;
static Dial dial;
TRILOGY_INTERNAL unsigned hint_browser_count(void);

TRILOGY_INTERNAL unsigned page_before_review;
TRILOGY_INTERNAL char pending_command[COMMAND_SIZE];

TRILOGY_INTERNAL const RoomOption room_options[] = {
    {"Paths", PATHS, NULL}, {"Speak...", SPEAK, NULL}, {"Choose command words...", LETTERS, NULL},
    {"Nearby objects", NEARBY, NULL},
    {"Score", EXPLORE, "score"},
    {"Wait", EXPLORE, "wait"}, {"Look", EXPLORE, "look"}, {"Check health", EXPLORE, "diagnose"},
    {"Take all", EXPLORE, "take all"}, {"Drop all", EXPLORE, "drop all"},
    {"Pray", EXPLORE, "pray"}, {"Launch", EXPLORE, "launch"}, {"Dive", EXPLORE, "dive"},
    {"Listen", EXPLORE, "listen"}
};
_Static_assert(sizeof room_options / sizeof room_options[0] == ROOM_OPTION_COUNT, "room_options count");
TRILOGY_INTERNAL const SpeechOption speech_options[] = {
    {"Say...", WORDS_SAY, NULL}, {"Answer...", WORDS_ANSWER, NULL}, {"Greet...", WORDS_GREET, NULL},
    {"Yes", WORDS_SAY, "yes"}, {"No", WORDS_SAY, "no"}
};
_Static_assert(sizeof speech_options / sizeof speech_options[0] == SPEECH_OPTION_COUNT, "speech_options count");
static const char *const wizard_spell_names[] = {
    "fall", "float", "freeze", "fence", "fierce", "ferment", "fear",
    "feeble", "fumble", "filch", "fantasize", "fireproof"
};
static const char *const category_options[] = {"Inspect", "Handle", "Use", "Combine", "Use a tool", "Movement"};
TRILOGY_INTERNAL const ActionGroup groups[] = {INSPECT, HANDLE, USE, COMBINE, TOOLS, MOVE};

static bool hint_local, hint_from_next_steps;

TRILOGY_INTERNAL unsigned hint_step, hint_offset;
static unsigned hint_menu;
TRILOGY_INTERNAL const HintEntry *hint_topic;
TRILOGY_INTERNAL const char *hint_context_label;
static const char *const slot_options[] = {"Continue saved game", "New game"};
static const char *const return_options[] = {"Keep playing", "Return to trilogy"};
static const char *const restore_options[] = {"Keep playing", "Restore saved game"};

TRILOGY_INTERNAL void text_reset(void) {
    show_room_text = false;
    story_pages_clear();
}

TRILOGY_INTERNAL void story_text(const char *s, size_t size) {
    // Applying a description mode acknowledges the change in its own menu.
    if (nav.screen == DESCRIPTION_SETTINGS && status.busy) return;
    visual_state_observe(here.chapter, z_global(Z_GLOBAL_LOCATION), s, size);
    story_pages_append(s, size);
}

TRILOGY_INTERNAL void set_response(const char *message) {
    text_reset();
    unsigned n = 0;
    while (message[n]) n++;
    story_text(message, n);
}



TRILOGY_INTERNAL void transcript_clear(void) {
    transcript_log_clear();
    show_room_text = false;
    pending_command[0] = 0;
}

TRILOGY_INTERNAL void reset_run_state(bool clear_text) {
    award_attempt = 0;
    award_notice_frames = 0;
    pause_origin = (MenuCursor){EXPLORE, 0};
    invalidate_primary_menu_cache();
    if (clear_text) text_reset();
    nav.screen = EXPLORE;
    here.nearby.count = carried.count = 0;
    forget_focus_order();
    focus = here.room_object = 0;
    travel_room = travel_direction = turn_room = turn_container = 0;
    route_destination = 0;
    world_route_len = 0;
    world_graph_reset(&graph);
    world.puzzle_map.valid = false;
    restored_snapshot = false;
    status.finished_prompt = status.successful_ending = false;
    transcript_clear();
    for (unsigned i = 0; i < VISITED_BYTES; i++) world.visited[i] = 0;
    for (unsigned i = 0; i < ITEM_ROOM_COUNT; i++) world.last_seen_item_room[i] = 0;
    for (unsigned i = 0; i < ROOM_ATTENTION_BYTES; i++) room_attention[i] = 0;
    room_attention_turns = 0;
    status.hint_nudge = false;
    visual_state_reset();
}

// The story's own restart opcode has already reset the VM; clear the port's
// map, trail, transcript, and visual state without discarding this turn's text.
TRILOGY_INTERNAL void story_restarted(void) {
    audio_clear_effects();
    reset_run_state(false);
}






static void transcript_load_saved(unsigned size, bool trimmed) {
    transcript_log_load(size, trimmed);
    show_room_text = false;
    pending_command[0] = 0;
}

static void transcript_record_entry(uint8_t room_marker) {
    transcript_log_record(pending_command, response, room_marker);
    pending_command[0] = 0;
}

TRILOGY_INTERNAL void transcript_record_current(void) {
    transcript_record_entry(0);
}

static void remove_finished_parser_prompt(void) {
    static const char prompt[] = "Would you like to restart the game from the beginning";
    char *start = (char *)text_find(response, prompt);
    if (!start) return;
    response_size = (unsigned)(start - response);
    while (response_size && (response[response_size - 1] == '\n' || response[response_size - 1] == '\r' ||
                             response[response_size - 1] == ' '))
        response[--response_size] = 0;
    text_pages();
}

TRILOGY_INTERNAL void fatal_error(const char *message, unsigned pc, unsigned opcode) {
    audio_shutdown();
    fill(0, 0, SCREEN_W, SCREEN_H, UI_PANEL);
    header("Story error", NULL);
    paragraph(8, 27, 224, 3, message, UI_PAPER);
    char detail[48] = "Story address ";
    char digits[8];
    number(digits, pc);
    append_text(detail, sizeof(detail), digits);
    append_text(detail, sizeof(detail), ", opcode ");
    number(digits, opcode);
    append_text(detail, sizeof(detail), digits);
    label(8, 65, detail, UI_DIM);
    FOOTER({KEY_A, "Return to trilogy", 0});
    present();
    while (buttons() & KEY_A) wait_frame();
    while (!(buttons() & KEY_A)) wait_frame();
#ifdef VISUAL_QA
    extern void visual_qa_abort(void) __attribute__((noreturn));
    visual_qa_abort();
#else
    extern void _start(void) __attribute__((noreturn));
    _start();
#endif
}

static uint32_t entropy(void) { return (entropy_state * 747796405u) ^ 29429773u; }
TRILOGY_INTERNAL bool write_progress(void) {
    bool ok = save_write_run(SRAM, here.chapter, world.visited, &graph, &world.puzzle_map,
                                         (const uint8_t *)transcript, transcript_used, transcript_trimmed,
                                         award_attempt, route_destination, world.last_seen_item_room, room_attention);
    if (ok) has_progress = true;
    return ok;
}
TRILOGY_INTERNAL bool restore_progress(void) {
    unsigned saved_transcript_size = 0;
    bool saved_transcript_trimmed = false;
    uint8_t saved_destination;
    bool ok = save_read_run(SRAM, here.chapter, world.visited, &graph, &world.puzzle_map,
                                        (uint8_t *)transcript, sizeof(transcript),
                                        &saved_transcript_size, &saved_transcript_trimmed, &award_attempt,
                                        &saved_destination, world.last_seen_item_room, room_attention);
    if (ok) transcript_load_saved(saved_transcript_size, saved_transcript_trimmed);
    room_attention_turns = 0;
    if (ok) {
        award_notice_frames = 0;
        route_destination = saved_destination;
        world_route_len = 0;
    }
    restored_snapshot = ok;
    return ok;
}

TRILOGY_INTERNAL void restore_saved_game(void) {
    invalidate_primary_menu_cache();
    if (restore_progress()) {
        audio_clear_effects();
        // save_read restores the cached Royal Puzzle diagram with the story snapshot.
        status.finished_prompt = status.successful_ending = false;
        has_progress = true;
        set_response("Saved game restored.");
        status.busy = true;
        nav.screen = EXPLORE;
    } else {
        set_response("No save could be restored for this chapter.");
        audio_play_ui_cue(AUDIO_CUE_ERROR);
        text_pages();
        transcript_record_current();
        if (status.finished_prompt) {
            nav.screen = FINISHED;
            page = 0;
        } else {
            nav.screen = EXPLORE;
        }
    }
}

TRILOGY_INTERNAL const ZPlatform io = {story_text, fatal_error, entropy, write_progress, restore_progress,
                             story_restarted};

static bool room_item_is_accessible(unsigned item, unsigned room) {
    if (item >= ITEM_ROOM_COUNT || !z_attr(item, ATTR_PORTABLE) || z_attr(item, ATTR_ACTOR))
        return false;
    for (unsigned depth = 0, parent = z_parent(item); parent && depth < TARGET_LIMIT;
         depth++, parent = z_parent(parent)) {
        if (parent == room) return true;
        if (parent == chapters[here.chapter].player || z_attr(parent, ATTR_ACTOR) ||
            !z_attr(parent, ATTR_OPEN)) return false;
    }
    return false;
}

static void remember_room_items(unsigned room, const Targets *previous_carried, bool dropped_here) {
    // Only the current room can be checked. Remote movement is discovered on a later visit.
    for (unsigned item = 1; item < ITEM_ROOM_COUNT; item++)
        if (world.last_seen_item_room[item] &&
            ((!here.dark && world.last_seen_item_room[item] == room) ||
             player_carries_through_containers(here.chapter, item)))
            world.last_seen_item_room[item] = 0;
    if (!room_seen(room)) return;
    if (!here.dark) {
        for (unsigned i = 0; i < here.nearby.count; i++) {
            unsigned item = here.nearby.id[i];
            if (room_item_is_accessible(item, room)) world.last_seen_item_room[item] = room;
        }
    } else if (dropped_here) {
        // A successful drop identifies the location even if the player cannot see the floor.
        for (unsigned i = 0; i < previous_carried->count; i++) {
            unsigned item = previous_carried->id[i];
            if (item < ITEM_ROOM_COUNT && z_parent(item) == room && z_attr(item, ATTR_PORTABLE))
                world.last_seen_item_room[item] = room;
        }
    }
}

static void refresh_scope(void) {
    forget_focus_order();
    unsigned room = z_global(Z_GLOBAL_LOCATION);
    bool moved = room != here.room_object;
    here.room_object = room;
    here.dark = story_dark(here.chapter);
    z_name(room, here.room_name, sizeof(here.room_name));
    if (!*here.room_name) append_text(here.room_name, sizeof(here.room_name), chapters[here.chapter].title);
    // A restored snapshot carries its surveyed Royal Puzzle diagram alongside
    // the VM state. Only discard the cache after ordinary travel between rooms.
    if (moved && !restored_snapshot) world.puzzle_map.valid = false;
    restored_snapshot = false;
    if (here.chapter == 2 && room == ZORK3_ROYAL_PUZZLE_ROOM)
        puzzle_map_update(&world.puzzle_map, response, &response_size);
    if (!here.dark && room && room < 256) world.visited[room >> 3] |= 1u << (room & 7);
    update_hint_nudge();
    unsigned old = focus < here.nearby.count ? here.nearby.id[focus] : 0;
    Targets previous_carried = carried;
    story_targets(here.chapter, &here.nearby, &carried);
    remember_room_items(room, &previous_carried, !moved && text_has(response, "Dropped."));
    unsigned dropped_focus = story_focus_dropped_item(&previous_carried, room, &here.nearby);
    if (!moved && dropped_focus < here.nearby.count) {
        focus = dropped_focus;
        return;
    }
    focus = here.nearby.count;
    if (!moved && old) {
        for (unsigned i = 0; i < here.nearby.count; i++) if (here.nearby.id[i] == old) focus = i;
        if (focus == here.nearby.count && here.nearby.count) focus = 0;
    }
}

TRILOGY_INTERNAL void start_chapter_story(const uint8_t *story, size_t size, const ZPlatform *platform) {
    z_start(story, size, platform);
    z_set_difficulty(save_read_difficulty(SRAM));
}

static void begin_story(bool restore) {
    audio_clear_effects();
    reset_run_state(true);
    const Chapter *data = &chapters[here.chapter];
    start_chapter_story(data->story, (size_t)(data->end - data->story), &io);
    has_progress = restore && restore_progress();
    if (has_progress) set_response("Saved game restored.");
    else if (restore) set_response("Save could not be read. A new game is starting.\n\n");
    status.busy = true;
}

static bool progress_before_command;
static uint8_t sound_state_before[32];
static const uint8_t sphere_ids[] = {29, 31, 33};
static uint8_t sphere_parent_before[sizeof(sphere_ids)];
static bool latch_command;
static bool grate_unlocked_before;
static bool cell_door_open_before;
static uint8_t parapet_dial_before;
static bool dome_rope_tied_before;
static bool teapot_full_before;
static uint16_t trophy_score_before;

static void capture_sound_state(const char *line) {
    char verb[8];
    while (*line == ' ') line++;
    unsigned length = 0;
    while (line[length] && line[length] != ' ' && length < sizeof(verb) - 1) {
        verb[length] = line[length];
        length++;
    }
    verb[length] = 0;
    latch_command = text_equal(verb, "open") || text_equal(verb, "close") ||
                    text_equal(verb, "unlock") || text_equal(verb, "lock") ||
                    text_equal(verb, "shut");
    if (here.chapter == 0 && here.room_object == ZORK1_GRATING_ROOM)
        grate_unlocked_before = z_global(ZORK1_GRATE_UNLOCKED) != 0;
    if (here.chapter == 2 && here.room_object == ZORK3_PRISON_CELL)
        cell_door_open_before = z_attr(ZORK3_CELL_DOOR, ATTR_OPEN);
    if (here.chapter == 2 && here.room_object == ZORK3_PARAPET)
        parapet_dial_before = visual_state_parapet_dial();
    if (here.chapter == 0 && here.room_object == ZORK1_DOME_ROOM)
        dome_rope_tied_before = z_global(ZORK1_DOME_ROPE_TIED) != 0;
    if (here.chapter == 1) teapot_full_before = z_parent(ZORK2_WATER_186) == ZORK2_TEAPOT;
    if (here.chapter == 0 && here.room_object == ZORK1_LIVING_ROOM) trophy_score_before = z_global(Z_GLOBAL_SCORE);
    if (here.chapter == 1 && here.room_object == ZORK2_WORKROOM)
        for (unsigned i = 0; i < sizeof(sphere_ids); i++)
            sphere_parent_before[i] = z_parent(sphere_ids[i]);
    for (unsigned i = 0; i < sizeof(sound_state_before); i++) sound_state_before[i] = 0;
    if (latch_command) {
        for (unsigned id = 1, count = z_object_count(); id <= count && id < 256; id++)
            if (z_attr(id, ATTR_OPEN)) sound_state_before[id >> 3] |= 1u << (id & 7);
    } else {
        for (unsigned id = z_child(chapters[here.chapter].player); id; id = z_sibling(id))
            sound_state_before[id >> 3] |= 1u << (id & 7);
    }
}

static AudioCue first_book_cue(void) {
    unsigned id;
    AudioCue cue;
    if (here.chapter == 0 && text_has(response, "You are the privileged owner of ZORK I")) {
        id = 41;
        cue = AUDIO_CUE_MANUAL;
    } else if (here.chapter == 1 && text_has(response, "details the use of various magical objects")) {
        id = 232;
        cue = AUDIO_CUE_COLORED_BOOK;
    } else if (here.chapter == 1 && text_has(response, "This book is written in a tongue with which I am unfamiliar")) {
        if (text_has(response, "filled with purple prose")) id = 198;
        else if (text_has(pending_command, "blue")) id = 61;
        else if (text_has(pending_command, "green")) id = 41;
        else {
            bool green = false, blue = false;
            for (unsigned i = 0; i < here.nearby.count; i++) {
                green |= here.nearby.id[i] == 41;
                blue |= here.nearby.id[i] == 61;
            }
            green |= z_parent(ZORK2_GREEN_BOOK) == chapters[1].player;
            blue |= z_parent(ZORK2_BLUE_BOOK) == chapters[1].player;
            if (green == blue) return AUDIO_CUE_NONE;
            id = blue ? 61 : 41;
        }
        cue = AUDIO_CUE_COLORED_BOOK;
    } else if (here.chapter == 2 && text_has(response, "The words seem to change colour as you read them")) {
        id = 77;
        cue = AUDIO_CUE_ANCIENT_BOOK;
    } else return AUDIO_CUE_NONE;

    // These IDs belong to books and can never be room visits in their chapter.
    // Use their unused bits in the saved room bitmap for first-read markers.
    uint8_t mask = 1u << (id & 7);
    if (world.visited[id >> 3] & mask) return AUDIO_CUE_NONE;
    world.visited[id >> 3] |= mask;
    return cue;
}

static AudioCue committed_story_cue(unsigned after, bool found_cyclops_clue, bool heard_spell) {
    if (!turn_room) return AUDIO_CUE_NONE; // Startup and restore have no submitted turn.
    if ((here.chapter == 0 && zork1_barrow_finished() && text_has(response, "mastered the first part")) ||
        (here.chapter == 1 && after == ZORK2_LANDING && text_has(response, "conquered the Wizard of Frobozz")) ||
        (here.chapter == 2 && after == ZORK3_TREASURY && text_has(response, "Your potential is")))
        return AUDIO_CUE_VICTORY;
    if (here.chapter == 1 &&
        (text_has(response, "the balloon did not survive") ||
         text_has(response, "crash into the jagged cliffs of the Flathead Mountains") ||
         text_has(response, "Sadly, you were still attached to the ledge")))
        return AUDIO_CUE_WRECK;
    if (text_has(response, "You have died")) {
        if (here.chapter == 2 && after == ZORK3_ENDLESS_STAIR && text_has(response, "awakening"))
            return AUDIO_CUE_REVIVAL;
        return AUDIO_CUE_DEATH;
    }
    if (here.chapter == 1 && turn_room != after) {
        if (z_parent(chapters[here.chapter].player) == ZORK2_BALLOON) {
            if (text_has(response, "The balloon rises slowly from the ground.") ||
                text_has(response, "The balloon leaves the ledge."))
                return AUDIO_CUE_BALLOON_LIFT;
            if (text_has(response, "The balloon lands."))
                return AUDIO_CUE_BALLOON_LAND;
        }
        if ((after == ZORK2_CAROUSEL && text_has(response, "A loud whirring sound comes from all around")) ||
            (turn_room == ZORK2_CAROUSEL && text_has(response, "This room is very disorienting.")))
            return AUDIO_CUE_CAROUSEL;
    }
    if (here.chapter == 0 && turn_room == ZORK1_TROLL_ROOM && after == ZORK1_TROLL_ROOM) {
        if (!z_parent(ZORK1_TROLL) && text_has(response, "the troll breathes his last breath"))
            return AUDIO_CUE_TROLL_DEFEAT;
        if (text_has(response, "troll is staggered") || text_has(response, "knocks out the troll"))
            return AUDIO_CUE_TROLL_HIT;
    }
    if (here.chapter == 0 && turn_room != ZORK1_TROLL_ROOM && after == ZORK1_TROLL_ROOM &&
        !room_seen(ZORK1_TROLL_ROOM) &&
        text_has(response, "brandishing a bloody axe, blocks all passages"))
        return AUDIO_CUE_TROLL_ARRIVAL;
    if (here.chapter == 0 && turn_room != ZORK1_CYCLOPS_ROOM && after == ZORK1_CYCLOPS_ROOM &&
        !room_seen(ZORK1_CYCLOPS_ROOM) &&
        z_parent(ZORK1_CYCLOPS) == after && text_has(response, "blocks the staircase"))
        return AUDIO_CUE_CYCLOPS_ARRIVAL;
    if (here.chapter == 1 && turn_room != ZORK2_CERBERUS_ROOM && after == ZORK2_CERBERUS_ROOM &&
        !room_seen(ZORK2_CERBERUS_ROOM) &&
        z_parent(ZORK2_CERBERUS) == after && z_parent(ZORK2_DOG_COLLAR) != ZORK2_CERBERUS &&
        text_has(response, "vicious-looking dog guarding the entrance"))
        return AUDIO_CUE_CERBERUS_ARRIVAL;
    if (here.chapter == 0 && !z_parent(ZORK1_THIEF) && text_has(response, "the thief breathes his last breath"))
        return AUDIO_CUE_THIEF_DEFEAT;
    if (here.chapter == 0 && turn_room == after && z_parent(ZORK1_THIEF) == after &&
        (text_has(response, "The thief is staggered") ||
         text_has(response, "The thief is struck on the arm") ||
         text_has(response, "knocks out the thief")))
        return AUDIO_CUE_THIEF_HIT;
    if (here.chapter == 0 && z_parent(ZORK1_THIEF) == after &&
        (text_has(response, "The thief stabs a deep cut in your upper arm") ||
         text_has(response, "The stiletto touches your forehead, and the blood obscures your vision")))
        return AUDIO_CUE_THIEF_INJURY;
    if (here.chapter == 0 &&
        (text_has(response, "Someone carrying a large bag is casually leaning") ||
         text_has(response, "quietly abstracted some valuables") ||
         text_has(response, "robbed you blind first") ||
         text_has(response, "appropriated the valuables in the room")))
        return AUDIO_CUE_THIEF_ARRIVAL;
    if (here.chapter == 1 && turn_room == ZORK2_DRAGON_ROOM && after == ZORK2_STONE_BRIDGE &&
        z_parent(ZORK2_DRAGON) == after && text_has(response, "The dragon follows you"))
        return AUDIO_CUE_DRAGON_PURSUIT;
    if (here.chapter == 1 && after == ZORK2_ICE_ROOM && text_has(response, "He roars a challenge!") &&
        text_has(response, "melting of the ice has revealed a passage"))
        return AUDIO_CUE_DRAGON;
    if (here.chapter == 1 && turn_room == ZORK2_RIDDLE_ROOM && after == ZORK2_RIDDLE_ROOM &&
        z_attr(ZORK2_RIDDLE_DOOR, ATTR_OPEN) &&
        text_has(response, "a deafening clap of thunder and the stone door quietly swings open"))
        return AUDIO_CUE_RIDDLE;
    if (here.chapter == 1 && turn_room == ZORK2_POOL_ROOM && after == ZORK2_POOL_ROOM &&
        z_parent(ZORK2_POOL_OF_TEARS) != ZORK2_POOL_ROOM &&
        text_has(response, "Most of the pool evaporates"))
        return AUDIO_CUE_POOL_HISS;
    if (here.chapter == 1 && turn_room == ZORK2_MACHINE_ROOM && after == ZORK2_MACHINE_ROOM &&
        (text_has(response, "A dull thump is heard in the distance.") ||
         text_has(response, "The whirring increases in intensity.")))
        return AUDIO_CUE_ROBOT_MACHINE;
    if (here.chapter == 0 && text_has(response, "the rainbow appears to become solid"))
        return AUDIO_CUE_RAINBOW;
    if (here.chapter == 0 && turn_room == ZORK1_DOME_ROOM && after == ZORK1_DOME_ROOM &&
        !dome_rope_tied_before && z_global(ZORK1_DOME_ROPE_TIED) &&
        text_has(response, "The rope drops over the side and comes within ten feet of the floor."))
        return AUDIO_CUE_ROPE;
    if (here.chapter == 2 && turn_room == ZORK3_ENGRAVINGS_ROOM && after == ZORK3_ENGRAVINGS_ROOM &&
        text_has(response, "you now notice the bare outline of a secret door"))
        return AUDIO_CUE_SECRET;
    if (here.chapter == 2 && turn_room == ZORK3_PARAPET && after == ZORK3_PARAPET) {
        if (parapet_dial_before != visual_state_parapet_dial() && text_has(response, "The dial now points to "))
            return AUDIO_CUE_PARAPET_DIAL;
        if (text_has(response, "The button depresses with a slight click, and pops back."))
            return AUDIO_CUE_PARAPET_BUTTON;
    }
    if (here.chapter == 2 && turn_room == ZORK3_PRISON_CELL && after == ZORK3_PRISON_CELL &&
        z_attr(ZORK3_CELL_DOOR, ATTR_OPEN) != cell_door_open_before &&
        (text_has(response, "The cell door is now closed.") ||
         text_has(response, "The cell door is now open.")))
        return AUDIO_CUE_CELL_DOOR;
    if (here.chapter == 0 && turn_room == ZORK1_MACHINE_ROOM && after == ZORK1_MACHINE_ROOM &&
        text_has(response, "The machine comes to life (figuratively)"))
        return AUDIO_CUE_DIAMOND_MACHINE;
    if (here.chapter == 2 && turn_room == ZORK3_LAKE && after == ZORK3_UNDERWATER)
        return AUDIO_CUE_DIVE;
    if (here.chapter == 2 && turn_room == ZORK3_UNDERWATER && after == ZORK3_LAKE)
        return AUDIO_CUE_SURFACE;
    if (here.chapter == 0 && turn_room == ZORK1_SHAFT_ROOM && after == ZORK1_SHAFT_ROOM &&
        (text_has(response, "The basket is lowered to the bottom of the shaft.") ||
         text_has(response, "The basket is raised to the top of the shaft.")))
        return AUDIO_CUE_MINE_BASKET;
    if ((here.chapter == 1 || here.chapter == 2) &&
        text_has(response, "The spray smells like a mixture of old socks and burning rubber."))
        return AUDIO_CUE_REPELLENT;
    if (here.chapter == 2 && turn_room == ZORK3_ROYAL_PUZZLE_ROOM && after == ZORK3_PUZZLE_ENTRANCE_ALT &&
        text_has(response, "With the help of the ladder, you exit the puzzle."))
        return AUDIO_CUE_PUZZLE_LADDER;
    if (here.chapter == 0 && turn_room == ZORK1_DAM && after == ZORK1_DAM &&
        ((z_global(ZORK1_SLUICES_OPEN) && text_has(response, "sluice gates open and water pours")) ||
         (!z_global(ZORK1_SLUICES_OPEN) && text_has(response, "sluice gates close and water starts to collect"))))
        return AUDIO_CUE_DAM;
    if (here.chapter == 0 && turn_room == ZORK1_MAINTENANCE_ROOM &&
        text_has(response, "a stream of water appears to burst from the east wall"))
        return AUDIO_CUE_LEAK;
    if (here.chapter == 1 && turn_room == ZORK2_MENHIR_ROOM && after == ZORK2_MENHIR_ROOM &&
        text_has(response, "The menhir floats majestically into the air"))
        return AUDIO_CUE_SPELL;
    if (here.chapter == 1 && turn_room == ZORK2_DUSTY_ROOM && after != ZORK2_DUSTY_ROOM &&
        text_has(response, "explosion nearby"))
        return AUDIO_CUE_BLAST;
    if (here.chapter == 1 && z_parent(chapters[here.chapter].player) == ZORK2_BUCKET &&
        ((turn_room == ZORK2_CIRCULAR_ROOM && after == ZORK2_TOP_OF_WELL && text_has(response, "bucket rises")) ||
         (turn_room == ZORK2_TOP_OF_WELL && after == ZORK2_CIRCULAR_ROOM && text_has(response, "bucket descends"))))
        return AUDIO_CUE_WELL;
    if (here.chapter == 1 && !teapot_full_before && z_parent(ZORK2_WATER_186) == ZORK2_TEAPOT &&
        text_has(response, "The teapot is now full of water."))
        return AUDIO_CUE_FILL;
    if (here.chapter == 2 && !z_parent(ZORK3_INVISIBLE_LIQUID) && text_has(response, "the contents in one gulp"))
        return AUDIO_CUE_DRINK;
    if (here.chapter == 2 && turn_room == ZORK3_BEAM_ROOM && after == ZORK3_BEAM_ROOM &&
        text_has(response, "The beam is now interrupted"))
        return AUDIO_CUE_BEAM;
    if (here.chapter == 2 && turn_room == ZORK3_BUTTON_ROOM && after == ZORK3_BUTTON_ROOM &&
        zork3_mirror_panel_open() && text_has(response, "Click. Snap!"))
        return AUDIO_CUE_LATCH;
    if (here.chapter == 2 && turn_room == ZORK3_MIRROR_INTERIOR && after == ZORK3_MIRROR_INTERIOR &&
        (text_has(response, "The structure rotates clockwise") ||
         text_has(response, "The structure rotates counterclockwise")))
        return AUDIO_CUE_MIRROR;
    if (here.chapter == 1 && turn_room == ZORK2_PENTAGRAM_ROOM && after == ZORK2_PENTAGRAM_ROOM &&
        text_has(response, "resolves into a large and somewhat formidable looking demon"))
        return AUDIO_CUE_DEMON;
    if (here.chapter == 1 && turn_room == ZORK2_PENTAGRAM_ROOM && after == ZORK2_PENTAGRAM_ROOM &&
        text_has(pending_command, "menhir") &&
        text_has(response, "My little finger alone was enough") &&
        text_has(response, "his agreement fulfilled"))
        return AUDIO_CUE_MENHIR;
    if (here.chapter == 1 && (turn_room == ZORK2_NARROW_LEDGE || turn_room == ZORK2_WIDE_LEDGE) &&
        (text_has(response, "balloon is fastened to the hook") ||
         text_has(response, "wire falls off of the hook")))
        return AUDIO_CUE_TETHER;
    if (here.chapter == 1 && turn_room == ZORK2_CERBERUS_ROOM && z_parent(ZORK2_DOG_COLLAR) == ZORK2_CERBERUS &&
        text_has(response, "The creature whines happily"))
        return AUDIO_CUE_COLLAR;
    if (here.chapter == 1 && turn_room == ZORK2_WORKROOM &&
        text_has(response, "The three spheres begin to vibrate") &&
        text_has(response, "rests a strange black sphere"))
        return AUDIO_CUE_FUSION;
    if (here.chapter == 1 && turn_room == ZORK2_WORKROOM && after == ZORK2_WORKROOM) {
        for (unsigned i = 0; i < sizeof(sphere_ids); i++) {
            unsigned parent = z_parent(sphere_ids[i]);
            if (parent != sphere_parent_before[i] && (parent == ZORK2_RUBY_STAND || parent == ZORK2_DIAMOND_STAND ||
                parent == ZORK2_SAPPHIRE_STAND))
                return AUDIO_CUE_STAND;
        }
    }
    if (here.chapter == 0 && turn_room == ZORK1_DAM_BASE && after == ZORK1_FRIGID_RIVER_37 &&
        z_parent(chapters[0].player) == ZORK1_MAGIC_BOAT)
        return AUDIO_CUE_LAKE;
    if (here.chapter == 0 && turn_room == ZORK1_HADES_GATE &&
        text_has(response, "the spirits, sensing a greater power, flee through the walls"))
        return AUDIO_CUE_BANISH;
    if (here.chapter == 0 && turn_room == ZORK1_HADES_GATE && after == ZORK1_HADES_GATE &&
        z_parent(ZORK1_HOT_BELL) == ZORK1_HADES_GATE &&
        text_has(response, "The bell suddenly becomes red hot and falls to the ground"))
        return AUDIO_CUE_HADES_BELL;
    if (here.chapter == 0 && turn_room == ZORK1_HADES_GATE && text_has(response, "The candles are lit.") &&
        text_has(response, "The spirits cower"))
        return AUDIO_CUE_CANDLES;
    if (cage_transfer(here.chapter, turn_room, after) &&
        (text_has(response, "a solid steel cage falls") || text_has(response, "cage shakes and is hurled")))
        return AUDIO_CUE_CAGE;
    if (here.chapter == 1 &&
        ((turn_room == ZORK2_NARROW_LEDGE && after == ZORK2_NARROW_LEDGE &&
          text_has(response, "Thank you very much for the priceless zorkmid") &&
          text_has(response, "a door appears on the west end of the ledge")) ||
         (banker_escort(here.chapter, turn_room, after) &&
          text_has(response, "The gnome carefully places") && text_has(response, "in the deposit box"))))
        return AUDIO_CUE_GNOME;
    if (here.chapter == 0 && turn_room == ZORK1_GRATING_ROOM && after == ZORK1_GRATING_ROOM) {
        // GRUNLOCK is separate from the grating's OPEN attribute.
        bool unlocked = z_global(ZORK1_GRATE_UNLOCKED) != 0;
        if (unlocked != grate_unlocked_before) {
            if (unlocked && text_has(response, "The grate is unlocked.")) return AUDIO_CUE_LATCH;
            if (!unlocked && text_has(response, "The grate is locked.")) return AUDIO_CUE_LOCK;
        }
    }
    if (here.chapter == 2 && turn_room == ZORK3_PRISON_CELL_ALT &&
        text_has(response, "the massive bolt gives way"))
        return AUDIO_CUE_LATCH;
    if (here.chapter == 1 && turn_room == ZORK2_DUSTY_ROOM && text_has(response, "The string starts to burn.") &&
        zork2_fuse_burning())
        return AUDIO_CUE_FUSE;
    if (text_has(response, "One of the matches starts to burn.")) return AUDIO_CUE_MATCH;
    if (text_has(response, "The lamp is now on.") || text_has(response, "The lamp is now off.") ||
        text_has(response, "The brass lantern is now on.") ||
        text_has(response, "The brass lantern is now off."))
        return AUDIO_CUE_LAMP;
    if (here.chapter == 2 && after == ZORK3_LAKE &&
        (turn_room == ZORK3_LAKE_SHORE || turn_room == ZORK3_WEST_SHORE ||
         turn_room == ZORK3_SOUTH_SHORE))
        return AUDIO_CUE_LAKE;
    if (here.chapter == 2 && turn_room == ZORK3_WATER_SLIDE && after == ZORK3_DAMP_PASSAGE)
        return AUDIO_CUE_SLIDE;
    if (here.chapter == 2 && zork3_great_door_cleft_open() &&
        text_has(response, "The entire dungeon shakes violently"))
        return AUDIO_CUE_QUAKE;
    if (here.chapter == 2 && turn_room == ZORK3_CLIFF_LEDGE && after == ZORK3_CLIFF_LEDGE &&
        text_has(response, "the chest is lifted to the top of the cliff"))
        return AUDIO_CUE_CHEST;
    if (here.chapter == 2 && turn_room == ZORK3_CLIFF_LEDGE && after == ZORK3_CLIFF_LEDGE &&
        text_has(response, "A few small stones fall near your feet"))
        return AUDIO_CUE_ROCKFALL;
    if (here.chapter == 2 && after != turn_room &&
        text_has(response, "You experience a brief period of disorientation") &&
        text_has(response, "When your vision returns"))
        return AUDIO_CUE_TIME_TRAVEL;
    if (dungeon_admission(here.chapter, turn_room, after) &&
        text_has(response, "The knock reverberates along the hall") &&
        text_has(response, "I am the Master of the Dungeon"))
        return AUDIO_CUE_KNOCK;
    if (here.chapter == 2 && turn_room == ZORK3_LAND_OF_SHADOW_30 && after == ZORK3_LAND_OF_SHADOW_30) {
        if (text_has(response, "recoil in horror at the sight of your own face"))
            return AUDIO_CUE_HOOD_REVEAL;
        if (text_has(response, "hooded figure is hit with a quick slash") ||
            text_has(response, "hooded figure is badly wounded") ||
            text_has(response, "Blood trickles down the figure's arm") ||
            text_has(response, "hooded figure, fatally wounded, slumps"))
            return AUDIO_CUE_HOOD_HIT;
    }
    if (here.chapter == 0 && turn_room == ZORK1_LOUD_ROOM && after == ZORK1_LOUD_ROOM &&
        z_global(ZORK1_LOUD_ROOM_QUIET) && text_has(response, "The acoustics of the room change subtly."))
        return AUDIO_CUE_ECHO;
    if (here.chapter == 1 && text_has(response, "rusty iron key falls from it")) return AUDIO_CUE_MAT;
    if (here.chapter == 2 && turn_room == ZORK3_ROYAL_PUZZLE_ROOM && text_has(response, "wall slides forward"))
        return AUDIO_CUE_WALL;
    if (here.chapter == 1 && text_has(response, "cloth bag inflates as it fills with hot air"))
        return AUDIO_CUE_IGNITION;
    if (here.chapter == 0 && turn_room == ZORK1_CYCLOPS_ROOM) {
        if (z_global(ZORK1_CYCLOPS_FLED) && text_has(response, "flees the room by knocking down the wall"))
            return AUDIO_CUE_CYCLOPS_FLEE;
        if (text_has(response, "falls fast asleep")) return AUDIO_CUE_CYCLOPS_SLEEP;
    }
    if (here.chapter == 0 && after != turn_room && text_has(response, "bat grabs you by the scruff"))
        return AUDIO_CUE_BAT;
    if (here.chapter == 1 && turn_room == ZORK2_AQUARIUM_ROOM &&
        z_parent(ZORK2_DEAD_SERPENT) == ZORK2_AQUARIUM_ROOM && text_has(response, "shatters the glass"))
        return AUDIO_CUE_GLASS;
    if (found_cyclops_clue) return AUDIO_CUE_BOOK;
    if (heard_spell) return AUDIO_CUE_SPELL;
    AudioCue book = first_book_cue();
    if (book != AUDIO_CUE_NONE) return book;
    if (latch_command) {
        if (after != turn_room) return AUDIO_CUE_NONE;
        if (here.chapter == 2 && after == ZORK3_ENGRAVINGS_ROOM &&
            text_has(response, "The massive stone door opens noiselessly"))
            return AUDIO_CUE_NONE;
        if (here.chapter == 0 && (after == ZORK1_LIVING_ROOM || after == ZORK1_CELLAR) &&
            z_attr(ZORK1_TRAP_DOOR, ATTR_OPEN) !=
                !!(sound_state_before[ZORK1_TRAP_DOOR >> 3] & (1u << (ZORK1_TRAP_DOOR & 7))))
            return AUDIO_CUE_TRAP_DOOR;
        if (here.chapter == 0 && after == ZORK1_WEST_OF_HOUSE &&
            z_attr(ZORK1_MAILBOX, ATTR_OPEN) !=
                !!(sound_state_before[ZORK1_MAILBOX >> 3] & (1u << (ZORK1_MAILBOX & 7))))
            return AUDIO_CUE_MAILBOX;
        for (unsigned id = 1, count = z_object_count(); id <= count && id < 256; id++)
            if (z_attr(id, ATTR_OPEN) != !!(sound_state_before[id >> 3] & (1u << (id & 7))))
                return AUDIO_CUE_LATCH;
        return AUDIO_CUE_NONE;
    }
    unsigned player = chapters[here.chapter].player;
    if (here.chapter == 0 && turn_room == ZORK1_LIVING_ROOM && after == ZORK1_LIVING_ROOM &&
        z_global(Z_GLOBAL_SCORE) > trophy_score_before) {
        for (unsigned id = z_child(ZORK1_TROPHY_CASE); id; id = z_sibling(id)) {
            if (sound_state_before[id >> 3] & (1u << (id & 7))) return AUDIO_CUE_TROPHY;
        }
    }
    AudioCue pickup = AUDIO_CUE_NONE;
    for (unsigned id = z_child(player); id; id = z_sibling(id)) {
        if (sound_state_before[id >> 3] & (1u << (id & 7))) continue;
        if (here.chapter == 1 && (id == ZORK2_RUBY_SPHERE || id == ZORK2_DIAMOND_SPHERE || id == ZORK2_SAPPHIRE_SPHERE))
            return AUDIO_CUE_GEM;
        if ((here.chapter == 0 && id == ZORK1_BAG_OF_COINS) || (here.chapter == 1 && id == ZORK2_ZORKMID_COIN))
            return AUDIO_CUE_COINS;
        if (here.chapter == 0 && id == ZORK1_EGG) return AUDIO_CUE_EGG;
        if (here.chapter == 0 && (id == ZORK1_SCREWDRIVER || id == ZORK1_WRENCH)) return AUDIO_CUE_TOOL;
        if (here.chapter == 1 && id == ZORK2_VIOLIN) return AUDIO_CUE_VIOLIN;
        if ((here.chapter == 0 && id == ZORK1_BOTTLE) || (here.chapter == 1 && id == ZORK2_TEAPOT))
            return AUDIO_CUE_CONTAINER;
        if (here.chapter == 2 && id == ZORK3_VIAL) return AUDIO_CUE_VIAL;
        if (here.chapter == 2 && id == ZORK3_CLOAK) return AUDIO_CUE_CLOTH;
        if (here.chapter == 2 && (turn_room == ZORK3_JEWEL_947 || turn_room == ZORK3_JEWEL_PAST ||
                             turn_room == ZORK3_JEWEL_PRESENT) && (id == ZORK3_GOLDEN_RING || id == ZORK3_KNIFE ||
                                 id == ZORK3_SCEPTRE))
            return AUDIO_CUE_JEWEL;
        pickup = AUDIO_CUE_PICKUP;
    }
    if (pickup == AUDIO_CUE_NONE && text_has(response, "Dropped.")) {
        for (unsigned id = 1, count = z_object_count(); id <= count && id < 256; id++)
            if ((sound_state_before[id >> 3] & (1u << (id & 7))) && z_parent(id) != player)
                return AUDIO_CUE_DROP;
    }
    return pickup;
}


TRILOGY_INTERNAL void send_command(const char *line) {
    award_notice_frames = 0;
    invalidate_primary_menu_cache();
    unsigned length = 0;
    while (line[length] && length + 1 < sizeof(pending_command)) {
        pending_command[length] = line[length];
        length++;
    }
    pending_command[length] = 0;
    if (!z_submit_player_command(line)) {
        set_response("That command is too long or empty.");
        audio_play_ui_cue(AUDIO_CUE_ERROR);
        text_pages();
        transcript_record_current();
        nav.screen = EXPLORE;
        return;
    }
    travel_room = 0;
    turn_room = here.room_object;
    turn_room_look = z_submitted_room_look();
    if (nav.screen == COMMAND) award_attempt |= ATTEMPT_TYPED_COMMAND;
    unsigned parent = z_parent(chapters[here.chapter].player);
    turn_container = (uint8_t)parent;
    award_before_turn(here.chapter, parent);
    capture_sound_state(line);
    unsigned swim = shore_swim_direction(here.chapter, here.room_object);
    if (swim != GRAPH_DIR_OTHER && text_equal(line, "enter lake")) {
        travel_room = here.room_object;
        travel_direction = swim;
    }
    unsigned direction_property = z_submitted_direction_property();
    for (unsigned i = 0; !travel_room && i < GRAPH_DIR_OTHER; i++) {
        // The shore's bare compass command gives instructions. Only an
        // explicit swim can establish or block this edge.
        if (i != swim && direction_property == path_properties[i] &&
            !stream_boat_instruction(here.chapter, here.room_object, i)) {
            travel_room = here.room_object;
            travel_direction = i;
            break;
        }
    }
    text_reset();
    progress_before_command = has_progress;
    has_progress = false;
    status.finished_prompt = status.successful_ending = false;
    nav.screen = EXPLORE;
    status.busy = true;
}

static void learn_wizard_spells(void) {
    static const char *const introductions[] = {
        "The Wizard, in a deep and resonant voice, speaks the word \"",
        "The Wizard incants \"",
        "The Wizard snatches the wand away, muttering the word \""
    };
    uint16_t learned = visual_state_wizard_spells();
    for (unsigned i = 0; i < sizeof(introductions) / sizeof(introductions[0]); i++) {
        const char *word = text_find(response, introductions[i]);
        if (!word) continue;
        while (*word != '"') word++;
        word++;
        char name[12];
        unsigned length = 0;
        while (word[length] && word[length] != '!' && word[length] != '"' && length + 1 < sizeof(name)) {
            name[length] = word[length];
            length++;
        }
        if (word[length] != '!' && word[length] != '"') continue;
        name[length] = 0;
        for (unsigned spell = 0; spell < sizeof(wizard_spell_names) / sizeof(wizard_spell_names[0]); spell++)
            if (text_equal(name, wizard_spell_names[spell])) learned |= 1u << spell;
    }
    visual_state_restore_wizard_spells(learned);
}

static unsigned infer_move_direction(unsigned from, unsigned to) {
    for (unsigned i = 0; i < GRAPH_DIR_OTHER; i++) {
        if (known_travel_destination(here.chapter, from, i) == to) return i;
    }
    return GRAPH_DIR_OTHER;
}

static void record_room_arrival(unsigned after, AudioCue cue) {
    unsigned direction = travel_room ? travel_direction : infer_move_direction(turn_room, after);
    unsigned expected = direction < GRAPH_DIR_OTHER ? fixed_exit_destination(turn_room, direction) : 0;
    bool forced_surface = here.chapter == 2 && turn_room == ZORK3_UNDERWATER &&
                          after == ZORK3_LAKE && text_has(response, "run out of air");
    if (here.chapter == 2 && after == ZORK3_SCENIC_VISTA &&
        text_has(response, "suddenly find yourself back in the viewing room")) {
        world_graph_record_transfer(&graph, turn_room, after);
    } else if (forced_surface || cue == AUDIO_CUE_BAT || cue == AUDIO_CUE_DEATH || cue == AUDIO_CUE_REVIVAL ||
        cue == AUDIO_CUE_WRECK || text_has(response, "You can't go that way.")) {
        world_graph_record(&graph, turn_room, GRAPH_DIR_OTHER, after);
    } else if (river_drift(here.chapter, turn_room, after) ||
               (here.chapter == 0 && boat_occupied_at(after) &&
                text_has(response, "flow of the river carries you downstream")) ||
               movable_container(here.chapter, turn_container) || movable_container(here.chapter, z_parent(chapters[here.chapter].player)) ||
               mirror_interior(here.chapter, turn_room) || mirror_interior(here.chapter, after) ||
               zork1_mirror_crossing(here.chapter, turn_room, after) || cage_transfer(here.chapter, turn_room, after) ||
               bank_portal(here.chapter, turn_room, after) || banker_escort(here.chapter, turn_room, after) ||
               museum_time_jump(here.chapter, turn_room, after) ||
               cliff_rope_lift(here.chapter, turn_room, after) || prison_rotation(here.chapter, turn_room, after) ||
               (cue == AUDIO_CUE_KNOCK && dungeon_admission(here.chapter, turn_room, after))) {
        world_graph_record_transfer(&graph, turn_room, after);
    } else {
        // A room's timed event can fire after a directional command. Keep the
        // arrival, but do not invent a compass exit to the event's destination.
        unsigned hatch = trapdoor_direction(here.chapter, turn_room, after);
        if (hatch != GRAPH_DIR_OTHER) direction = hatch;
        else if (expected && expected != after && !carousel_room(here.chapter, turn_room) && !angled_room_number(here.chapter, turn_room))
            direction = GRAPH_DIR_OTHER;
        world_graph_record(&graph, turn_room, canonical_traversal_direction(here.chapter, turn_room, direction, after), after);
    }
    if (here.chapter == 0 && turn_room == ZORK1_LIVING_ROOM && after == ZORK1_CELLAR &&
        !trapdoor_open())
        world_graph_blocked(&graph, ZORK1_CELLAR, 8);
}

TRILOGY_INTERNAL unsigned room_attention_level(unsigned room) {
    return room < ITEM_ROOM_COUNT ? (room_attention[room >> 2] >> ((room & 3) * 2)) & 3 : 0;
}

static void note_room_attention(unsigned room, bool arrived) {
    if (arrived) room_attention_turns = 0;
    else if (++room_attention_turns < HINT_NUDGE_TURNS) return;
    else room_attention_turns = 0;
    if (room && room < ITEM_ROOM_COUNT && room_attention_level(room) < ROOM_ATTENTION_FULL)
        room_attention[room >> 2] += 1u << ((room & 3) * 2);
}

TRILOGY_INTERNAL void complete_turn(void) {
    ZResult result = z_run_player_command(6000);
    if (result == Z_BUSY) return;
    status.busy = false;
    if (nav.screen == DESCRIPTION_SETTINGS) {
        if (result == Z_PROMPT) has_progress = false;
        else audio_play_ui_cue(AUDIO_CUE_ERROR);
        return;
    }
    if (result == Z_RECOVERED) {
        audio_play_ui_cue(AUDIO_CUE_ERROR);
        travel_room = turn_room = 0;
        has_progress = progress_before_command;
        text_reset();
        if (text_equal(pending_command, "drop all"))
            set_response("DROP ALL did not work. Nothing was dropped. Try dropping items one at a time.");
        else
            set_response("That command did not work. Your progress is unchanged. Try a different action.");
        text_pages();
        transcript_record_current();
        return;
    }
    bool found_cyclops_clue = here.chapter == 0 && !visual_state_cyclops_clue_read() &&
                              text_has(response, "Commandment #12592");
    if (found_cyclops_clue)
        visual_state_mark_cyclops_clue_read();
    uint16_t known_spells = visual_state_wizard_spells();
    if (here.chapter == 1) learn_wizard_spells();
    unsigned after = z_global(Z_GLOBAL_LOCATION);
    bool restore_completed = restored_snapshot;
    bool arrived = !restore_completed && after != here.room_object;
    bool looked = result == Z_PROMPT && turn_room && turn_room_look && !restore_completed;
    bool was_dark = here.dark;
    bool restore_failed = !turn_room && text_has(response, "Save could not be read. A new game is starting.");
    AudioCue cue = committed_story_cue(after, found_cyclops_clue,
                                      known_spells != visual_state_wizard_spells());
    AwardTurn award_turn = {
        .chapter = here.chapter, .before = turn_room, .after = after, .response = response,
        .previous_spells = known_spells, .trophy_score_before = trophy_score_before,
        .victory = cue == AUDIO_CUE_VICTORY, .restored = restored_snapshot, .latch_command = latch_command,
        .carried_before = sound_state_before,
    };
    if (award_story_turn(&award_turn, world.visited)) save_write_achievements(SRAM, award_ledger);
    if (cue == AUDIO_CUE_NONE && turn_room && here.chapter < 2 &&
        text_has(response, "Your sword has begun to glow very brightly."))
        cue = AUDIO_CUE_SWORD_GLOW;
    // The Royal Puzzle's steps and ladder attempts depend on the grid square.
    // Only an actual arrival can establish an edge into or out of that room.
    if (turn_room && after != turn_room) {
        record_room_arrival(after, cue);
    } else if (travel_room && !(here.chapter == 2 && travel_room == ZORK3_ROYAL_PUZZLE_ROOM) &&
               !mirror_interior(here.chapter, travel_room) && !movable_container(here.chapter, turn_container)) {
        world_graph_blocked(&graph, travel_room, travel_direction);
    }
    travel_room = turn_room = 0;
    if (result == Z_PROMPT && !restore_completed) note_room_attention(after, arrived);
    refresh_scope();
    if (route_destination) refresh_route_guidance();
    text_pages();
    if (result == Z_ENDED) nav.screen = FINISHED;
    status.finished_prompt = text_has(response, "Would you like to restart the game from the beginning");
    status.successful_ending = here.chapter == 2 && status.finished_prompt && text_has(response, "Your potential is");
    if (status.finished_prompt) {
        remove_finished_parser_prompt();
        nav.screen = FINISHED;
    }
    uint8_t room_marker = 0;
    if (arrived || (looked && response_size && nav.screen != FINISHED))
        room_marker = TRANSCRIPT_ROOM_ENTRY;
    else if (result == Z_PROMPT && nav.screen != FINISHED && !restore_completed && (!here.dark || !was_dark)) {
        uint8_t automatic = here.dark ? TRANSCRIPT_ROOM_DARKNESS : TRANSCRIPT_ROOM_DESCRIPTION;
        if (transcript_room_heading(response, automatic, here.room_name)) room_marker = automatic;
    }
    transcript_record_entry(room_marker);
    if (cue != AUDIO_CUE_NONE) {
        audio_set_track(current_audio_track());
        audio_play_story_cue(cue);
    } else if (restore_completed || restore_failed) {
        audio_set_track(current_audio_track());
        audio_play_ui_cue(restore_completed ? AUDIO_CUE_SAVED : AUDIO_CUE_ERROR);
    }
}



TRILOGY_INTERNAL unsigned view_start(unsigned total) {
    if (total <= MENU_LINES || nav.selected < MENU_LINES / 2) return 0;
    unsigned first = nav.selected - MENU_LINES / 2;
    return first + MENU_LINES > total ? total - MENU_LINES : first;
}

static void open_menu(Screen next) {
    nav.screen = next;
    nav.selected = 0;
}

static void return_to(MenuCursor saved) {
    nav.screen = saved.screen;
    nav.selected = saved.row;
    if (saved.screen == VERBS && primary_menu_refresh_needed) {
        // The filter finished while a picker owned the screen; load the cached
        // final list instead of leaving the early progressive rows visible.
        unsigned row = saved.row;
        primary_menu_refresh_needed = false;
        choose_action_list(VERBS, PRIMARY);
        nav.selected = row < action_count ? row : (action_count ? action_count - 1 : 0);
    }
}






static void open_room_menu(Screen next) {
    room_menu_origin = (MenuCursor){nav.screen, nav.selected};
    if (next == PATHS) collect_paths();
    open_menu(next);
    unsigned escape = next == PATHS ? urgent_route_direction() : GRAPH_DIR_OTHER;
    if (escape != GRAPH_DIR_OTHER)
        for (unsigned i = 0; i < path_count; i++)
            if (path_options[i] == escape) {
                nav.selected = i;
                break;
            }
}

static void drawer_frame(const char *name, unsigned count, unsigned first) {
    fill(0, TEXT_Y, SCREEN_W, FOOT_Y - TEXT_Y, UI_INK);
    fill(0, TEXT_Y, SCREEN_W, 1, UI_LINE);
    paragraph(8, TEXT_Y + 3, 208, 1, name, UI_GOLD);
    fill(8, TEXT_Y + 12, SCREEN_W - 16, 1, UI_LINE);
    bool paged = count > MENU_LINES;
    if (paged) scroll_arrows(217, TEXT_Y + 5, first != 0, first + MENU_LINES < count);
    FootHint hints[4] = {
        {KEY_UP | KEY_DOWN, "Choose", DIM_IF(count < 2, KEY_UP | KEY_DOWN)},
        {KEY_A, "Select", DIM_IF(count == 0, KEY_A)},
        {KEY_B, "Back", 0},
        {KEY_L | KEY_R, "Page", 0},
    };
    footer_hints(hints, paged ? 4 : 3);
}

static void drawer_row(unsigned first, unsigned i, const char *name, unsigned object,
                       const char *weight, bool nested) {
    int y = TEXT_Y + 14 + (i - first) * DRAWER_ROW_HEIGHT;
    if (i == nav.selected) draw_selected_row(7, y, 226, DRAWER_ROW_HEIGHT);
    int text_x = nested ? 22 : 14;
    if (object) {
        draw_story_icon(here.chapter, object, text_x, y);
        text_x += STORY_ICON_SIZE + 4;
    }
    int text_right = 231;
    if (weight) {
        int weight_x = 229 - label_width(weight);
        label(weight_x, y + 1, weight, i == nav.selected ? UI_GOLD : UI_DIM);
        text_right = weight_x - 8;
    }
    paragraph(text_x, y + 1, text_right - text_x, 1, name, i == nav.selected ? UI_FOCUS_TEXT : UI_PAPER);
}

TRILOGY_INTERNAL const char *learned_spell_at(unsigned row) {
    uint16_t learned = visual_state_wizard_spells();
    for (unsigned i = 0; i < sizeof(wizard_spell_names) / sizeof(wizard_spell_names[0]); i++) {
        if (!(learned & (1u << i))) continue;
        if (!row) return wizard_spell_names[i];
        row--;
    }
    return NULL;
}

TRILOGY_INTERNAL unsigned list_count(void) {
    switch (nav.screen) {
        case SLOT: return 2;
        case BAG: return carried.count;
        case NEARBY: return here.nearby.count;
        case VERBS:
        case GROUP:
        case ORDERS_MENU: return action_count;
        case CATEGORIES: return sizeof(category_options) / sizeof(category_options[0]);
        case SECOND_OBJECT: return second.count;
        case HEADING: return 12;
        case SPEAK: return sizeof(speech_options) / sizeof(speech_options[0]) +
                           (here.chapter == 1 && learned_spell_at(0) != NULL);
        case LEARNED_SPELLS: {
            unsigned count = 0;
            while (learned_spell_at(count)) count++;
            return count;
        }
        case ROOM_ACTIONS: return sizeof(room_options) / sizeof(room_options[0]);
        case PATHS: return path_count;
        case PAUSE: return PAUSE_OPTION_COUNT;
        case AUDIO_SETTINGS: return 2;
        case DESCRIPTION_SETTINGS: return DESCRIPTION_COUNT;
        case DIFFICULTY_SETTINGS: return DIFFICULTY_COUNT;
        case HINT_HOME: return HINT_HOME_COUNT;
        case HINT_BROWSER: return hint_browser_count();
        case RETURN_CONFIRM: return 2;
        case RESTORE_CONFIRM: return 2;
        default: return 0;
    }
}

#ifdef PROFILE
static void draw_menu_profile(void) {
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

static bool title_achievement_screen(Screen s) {
    return s == TRILOGY_ACHIEVEMENTS || s == ACHIEVEMENT_RESET_CONFIRM ||
           (award_from_launcher && (s == ACHIEVEMENTS || s == ACHIEVEMENT_DETAIL));
}

TRILOGY_INTERNAL bool award_revealed(unsigned id) {
    if (award_earned(id) || awards[id].visible) return true;
    if (award_from_launcher || award_chapter != here.chapter) return false;
    return award_hinted(id, world.visited, here.room_object);
}

static unsigned award_rows(unsigned *rows) {
    unsigned count = 0, base = award_chapter * AWARDS_PER_CHAPTER;
    for (unsigned i = base; i < base + AWARDS_PER_CHAPTER; i++) {
        if (!award_revealed(i)) continue;
        if (rows) rows[count] = i;
        count++;
    }
    if (count < AWARDS_PER_CHAPTER) {
        if (rows) rows[count] = AWARD_COUNT;
        count++;
    }
    return count;
}

static void award_mark_read(void) {
    if (award_clear_unread(award_chapter)) save_write_achievements(SRAM, award_ledger);
}

static void draw_award_check(int x, int y, bool earned, bool fresh) {
    box(x, y, 7, 7, UI_PANEL, fresh ? UI_GOLD : UI_LINE);
    if (!earned) return;
    pixel(x + 1, y + 3, UI_GOLD);
    pixel(x + 2, y + 4, UI_GOLD);
    pixel(x + 3, y + 3, UI_GOLD);
    pixel(x + 4, y + 2, UI_GOLD);
    pixel(x + 5, y + 1, UI_GOLD);
}

static void draw_achievements(void) {
    unsigned rows[AWARDS_PER_CHAPTER];
    unsigned count = award_rows(rows);
    bool detail = nav.screen == ACHIEVEMENT_DETAIL;
    fill(0, 0, SCREEN_W, FOOT_Y, UI_INK);
    header(detail ? "Achievement" : "Achievements", chapters[award_chapter].title);
    if (detail) {
        unsigned id = rows[nav.selected];
        bool earned = award_earned(id);
        // One card: name with its status on the right, then the description. The
        // Altar's Lesson shows when its clue has been read before it is earned.
        const char *status = earned ? "Unlocked" :
                             id == Z1_THE_ALTARS_LESSON ? "Clue found" : "Not yet earned";
        box(8, 22, 224, 80, UI_PANEL, earned ? UI_GOLD : UI_LINE);
        draw_award_check(15, 29, earned, false);
        label(28, 29, awards[id].name, UI_FOCUS_TEXT);
        label(225 - label_width(status), 29, status,
              earned || id == Z1_THE_ALTARS_LESSON ? UI_GOLD : UI_DIM);
        fill(15, 42, 210, 1, UI_LINE);
        paragraph(15, 49, 208, 4, awards[id].description, UI_PAPER);
        FOOTER({KEY_B, "Back", 0});
        return;
    }

    unsigned unlocked = award_unlocked_count(award_chapter);
    fill(0, ART_Y, SCREEN_W, 33, UI_BLACK);
    label(8, 21, chapters[award_chapter].subtitle, UI_GOLD);
    char progress[32], total[8];
    number(progress, unlocked);
    append_text(progress, sizeof(progress), "/");
    number(total, AWARDS_PER_CHAPTER);
    append_text(progress, sizeof(progress), total);
    append_text(progress, sizeof(progress), " Unlocked");
    label(8, 34, progress, UI_PAPER);
    box(115, 34, 116, 8, UI_PANEL, UI_LINE);
    if (unlocked) fill(117, 36, (112 * unlocked + 9) / AWARDS_PER_CHAPTER, 4, UI_GOLD);
    fill(0, 47, SCREEN_W, 1, UI_LINE);

    enum { ROWS_ON_SCREEN = 7 };
    unsigned first = nav.selected < ROWS_ON_SCREEN ? 0 : nav.selected - ROWS_ON_SCREEN + 1;
    unsigned fresh = award_new();
    if (count > ROWS_ON_SCREEN) scroll_arrows(212, 22, first != 0, first + ROWS_ON_SCREEN < count);
    for (unsigned i = first; i < count && i < first + ROWS_ON_SCREEN; i++) {
        unsigned id = rows[i];
        int y = 50 + (int)(i - first) * 13;
        if (i == nav.selected) draw_selected_row(7, y, 226, 11);
        if (id == AWARD_COUNT) {
            label(13, y + 2, "?", UI_DIM);
            label(24, y + 2, "Undiscovered", UI_DIM);
            continue;
        }
        draw_award_check(12, y + 2, award_earned(id), id == fresh);
        label(24, y + 2, awards[id].name, i == nav.selected ? UI_FOCUS_TEXT : award_earned(id) ? UI_PAPER : UI_DIM);
        if (id == fresh) label(202, y + 2, "New", UI_GOLD);
    }
    FootHint move = {KEY_UP | KEY_DOWN, "Choose",
                     DIM_IF(!nav.selected, KEY_UP) | DIM_IF(nav.selected + 1 == count, KEY_DOWN)};
    FootHint details = {KEY_A, "Select", DIM_IF(rows[nav.selected] == AWARD_COUNT, KEY_A)};
    if (award_from_launcher)
        FOOTER(move, details, {KEY_B, "Back", 0});
    else
        FOOTER(move, {KEY_L | KEY_R, "Chapter",
                      (uint16_t)(DIM_IF(!award_chapter, KEY_L) | DIM_IF(award_chapter + 1 == CHAPTERS, KEY_R))},
               details, {KEY_B, "Back", 0});
}

static void draw_trilogy_achievements(void) {
    bool confirming = nav.screen == ACHIEVEMENT_RESET_CONFIRM;
    unsigned total = award_total_unlocked();
    unsigned row = confirming ? CHAPTERS : nav.selected;
    char progress[32];
    fill(0, 0, SCREEN_W, FOOT_Y, UI_INK);
    header("Achievements", "Trilogy");
    box(8, 23, 224, 20, UI_PANEL, UI_LINE);
    draw_award_star(16, 29);
    counter_text(progress, total, AWARD_COUNT);
    append_text(progress, sizeof progress, " Unlocked");
    label(28, 29, progress, UI_PAPER);
    for (unsigned game = 0; game < CHAPTERS; game++) {
        int y = 49 + (int)game * 15;
        if (game == row) draw_selected_row(8, y, 224, 13);
        label(15, y + 3, chapters[game].title, game == row ? UI_FOCUS_TEXT : UI_PAPER);
        counter_text(progress, award_unlocked_count(game), AWARDS_PER_CHAPTER);
        label(223 - label_width(progress), y + 3, progress, UI_BACK);
        fill(8, y + 13, 224, 1, UI_LINE);
    }
    if (row == CHAPTERS) draw_selected_row(8, 100, 224, 13);
    label(15, 103, "Reset all achievements", !total ? UI_DIM : row == CHAPTERS ? UI_FOCUS_TEXT : UI_PAPER);
    if (award_reset_status == AWARD_RESET_DONE) label(15, 122, "Achievements reset.", UI_BACK);
    if (award_reset_status == AWARD_RESET_FAILED) label(15, 122, "Could not reset achievements.", UI_WARNING);

    if (confirming) {
        tint_rect(0, ART_Y, SCREEN_W, FOOT_Y - ART_Y, UI_BLACK, 10);
        box(8, 36, 224, 87, UI_INK, UI_LINE);
        fill(9, 37, 222, 14, UI_PANEL);
        label(15, 40, "Reset all achievements?", UI_GOLD);
        char prompt[64] = "Clear ";
        number(progress, total);
        append_text(prompt, sizeof prompt, progress);
        append_text(prompt, sizeof prompt, total == 1 ? " unlock across all three games?" :
                                                       " unlocks across all three games?");
        paragraph(15, 57, 210, 2, prompt, UI_PAPER);
        label(15, 76, "Saved games and settings are kept.", UI_DIM);
        draw_selected_row(12, nav.selected ? 103 : 88, 216, 13);
        label(20, 91, "Cancel", nav.selected ? UI_PAPER : UI_FOCUS_TEXT);
        label(20, 106, "Reset achievements", UI_WARNING);
    }
    unsigned last_row = confirming ? 1 : total ? CHAPTERS : CHAPTERS - 1;
    FOOTER({KEY_UP | KEY_DOWN, "Choose", DIM_IF(!nav.selected, KEY_UP) | DIM_IF(nav.selected == last_row, KEY_DOWN)},
           {KEY_A, "Select", 0}, {KEY_B, "Back", 0});
}

// Light sources that burn down show what is left beside their weight: a bar
// for the lantern and candles (gold while lit) and a count for the matches.
TRILOGY_INTERNAL const uint8_t lantern_ids[3] = {146, 149, 126};
TRILOGY_INTERNAL const uint16_t lantern_full_turns[3] = {385, 650, 650};
TRILOGY_INTERNAL const uint8_t matchbook_ids[3] = {17, 23, 0};

// Segments to fill, rounding up so any light left shows at least one.
TRILOGY_INTERNAL unsigned light_meter_segments(unsigned remaining, unsigned full) {
    unsigned filled = 0;
    while (filled < LIGHT_METER_SEGMENTS && remaining * LIGHT_METER_SEGMENTS > filled * full) filled++;
    return filled;
}

static void draw_light_meter(unsigned id, int y) {
    if (!id) return;
    if (id == matchbook_ids[here.chapter]) {
        char text[12];
        number(text, z_matches_remaining());
        append_text(text, sizeof text, " left");
        label(LIGHT_METER_RIGHT - label_width(text), y, text, UI_DIM);
        return;
    }
    unsigned remaining, full;
    if (id == lantern_ids[here.chapter]) {
        remaining = z_lantern_turns_remaining();
        full = lantern_full_turns[here.chapter];
    } else if (here.chapter == 0 && id == ZORK1_CANDLES) {
        remaining = z_candle_turns_remaining();
        full = ZORK1_CANDLE_TURNS;
    } else return;
    unsigned filled = light_meter_segments(remaining, full);
    Color lit = z_attr(id, ATTR_LIT) ? UI_GOLD : UI_PAPER;
    int x = LIGHT_METER_RIGHT - LIGHT_METER_SEGMENTS * 4 + 1;
    for (unsigned i = 0; i < LIGHT_METER_SEGMENTS; i++)
        fill(x + (int)i * 4, y + 1, 3, 5, i < filled ? lit : UI_LINE);
}

TRILOGY_INTERNAL void draw_drawer(void) {
    char object[Z_NAME_MAX], item[Z_NAME_MAX];
    const char *title_text = "";
    unsigned count = list_count(), first = view_start(count);
    unsigned back_direction = nav.screen == PATHS ? direction_to_previous_room() : GRAPH_DIR_OTHER;
    unsigned route_direction = nav.screen == PATHS ? displayed_route_direction() : GRAPH_DIR_OTHER;
    unsigned urgent_direction = nav.screen == PATHS ? urgent_route_direction() : GRAPH_DIR_OTHER;
    switch (nav.screen) {
        case BAG: title_text = "Carried items"; break;
        case NEARBY: title_text = "Nearby objects"; break;
        case VERBS:
            story_name(here.chapter, action_object, object);
            if (menu_filter_running) append_text(object, sizeof(object), " ...");
            title_text = object;
            break;
        case GROUP: story_name(here.chapter, action_object, object); title_text = object; break;
        case CATEGORIES: title_text = "More actions"; break;
        case ORDERS_MENU: title_text = "Give an order"; break;
        case SECOND_OBJECT: title_text = pending_action.name; break;
        case HEADING: title_text = "Choose a direction"; break;
        case SPEAK: title_text = "Speak"; break;
        case LEARNED_SPELLS: title_text = "Learned spells"; break;
        case ROOM_ACTIONS: title_text = "Room actions"; break;
        case PATHS: title_text = "Paths"; break;
        case RETURN_CONFIRM: title_text = "Leave this game?"; break;
        case RESTORE_CONFIRM: title_text = "Lose unsaved progress?"; break;
        default: break;
    }
    drawer_frame(title_text, count, first);
    if (nav.screen == PATHS) draw_path_destination();
    if (nav.screen == BAG) {
        unsigned weight = story_carried_weight(here.chapter), capacity = story_carrying_capacity(here.chapter);
        char counter[16], load[24] = "Load ";
        counter_text(counter, weight, capacity);
        append_text(load, sizeof(load), counter);
        Color color = weight == capacity ? UI_GOLD : UI_PAPER;
        if (weight > capacity) color = UI_WARNING;
        label(209 - label_width(load), TEXT_Y + 3, load, color);
    }
    if (!count) {
        const char *empty = "Nothing nearby.";
        if (nav.screen == BAG) empty = "Nothing carried.";
        if (nav.screen == PATHS) empty = "No paths from here.";
        label(14, TEXT_Y + 16, empty, UI_DIM);
    }
    for (unsigned i = first; i < count && i < first + MENU_LINES; i++) {
        const char *name = item;
        unsigned id = 0;
        switch (nav.screen) {
            case BAG: id = carried.id[i]; break;
            case NEARBY: id = here.nearby.id[i]; break;
            case VERBS:
            case GROUP:
            case ORDERS_MENU: name = action_list[i].name; break;
            case CATEGORIES: name = category_options[i]; break;
            case SECOND_OBJECT: id = second.id[i]; break;
            case HEADING: name = path_names[i]; break;
            case SPEAK: name = i < sizeof(speech_options) / sizeof(speech_options[0])
                               ? speech_options[i].name : "Learned spells..."; break;
            case LEARNED_SPELLS: name = learned_spell_at(i); break;
            case ROOM_ACTIONS: name = room_options[i].name; break;
            case PATHS: name = path_names[path_options[i]]; break;
            case RETURN_CONFIRM: name = return_options[i]; break;
            case RESTORE_CONFIRM: name = restore_options[i]; break;
            default: name = "";
        }
        if (id) story_name(here.chapter, id, item);
        if (nav.screen == ROOM_ACTIONS && i == ROOM_ACTION_FIRST_TURN && i != first)
            fill(14, TEXT_Y + 13 + (i - first) * DRAWER_ROW_HEIGHT, 212, 1, UI_LINE);
        char weight[8];
        bool bag = nav.screen == BAG;
        if (bag) number(weight, story_item_weight(here.chapter, id));
        drawer_row(first, i, name, id, bag ? weight : NULL,
                   bag && z_parent(id) != chapters[here.chapter].player);
        if (bag) draw_light_meter(id, TEXT_Y + 15 + (int)(i - first) * DRAWER_ROW_HEIGHT);
        if (nav.screen == PATHS)
            draw_path_marks(path_options[i], TEXT_Y + 15 + (int)(i - first) * DRAWER_ROW_HEIGHT,
                            route_direction, back_direction, urgent_direction);
    }
#ifdef PROFILE
    if (nav.screen == VERBS || nav.screen == GROUP) draw_menu_profile();
#endif
}

static void draw_launcher(void) {
    if (nav.screen == SLOT) {
        menu_banner("Play chapter", chapters[here.chapter].title, 79,
                    chapters[here.chapter].opening + 17 * SCREEN_W);
        box(6, 22, 77, 30, UI_INK, UI_LINE);
        title(12, 27, "ZORK", UI_GOLD, 3);
        label(22, 86, chapters[here.chapter].subtitle, UI_GOLD);
        bool saved = save_exists(SRAM, here.chapter);
        for (unsigned i = 0; i < sizeof(slot_options) / sizeof(slot_options[0]); i++) {
            int y = 102 + i * 18;
            bool active = i == nav.selected;
            if (active) draw_selected_row(8, y, 224, 13);
            label(22, y + 3, slot_options[i], i == 0 && !saved ? UI_DIM : active ? UI_FOCUS_TEXT : UI_PAPER);
        }
        FOOTER({KEY_UP | KEY_DOWN, "Choose", DIM_IF(!saved, KEY_UP | KEY_DOWN)},
               {KEY_A, "Select", 0}, {KEY_B, "Back", 0});
        return;
    }

    header("Infocom Zork Trilogy", NULL);
    scene_rows(ART_Y, chapters[here.chapter].opening + 17 * SCREEN_W, 64);
    box(6, 22, 77, 30, UI_INK, UI_LINE);
    title(12, 27, "ZORK", UI_GOLD, 3);
    fill(0, 79, SCREEN_W, FOOT_Y - 79, UI_INK);
    for (unsigned i = 0; i < CHAPTERS; i++) {
        int y = 81 + i * 21;
        bool active = i == here.chapter;
        if (active) draw_selected_row(8, y, 224, 19);
        label(15, y + 3, chapters[i].title, active ? UI_FOCUS_TEXT : UI_PAPER);
        label(75, y + 3, chapters[i].subtitle, active ? UI_PAPER : UI_DIM);
        if (save_exists(SRAM, i)) label(75, y + 11, "Saved game", UI_BACK);
    }
    FOOTER({KEY_UP | KEY_DOWN, "Chapter", 0}, {KEY_A, "Select", 0},
           {KEY_SELECT, "Achievements", 0});
}

TRILOGY_INTERNAL const RoomHint *current_room_hint(void) {
    return here.dark ? NULL : room_hint(here.chapter, here.room_object);
}

TRILOGY_INTERNAL unsigned room_hint_rows(void) {
    return hint_local && current_room_hint() != NULL;
}

static const ContextHint *room_context_hint_at(unsigned row);

TRILOGY_INTERNAL const ContextHint *context_hint_at(unsigned row) {
    return hint_local ? room_context_hint_at(row) : NULL;
}

static bool room_has_hints(void) {
    return current_room_hint() != NULL || room_context_hint_at(0) != NULL;
}

static const ContextHint *room_context_hint_at(unsigned row) {
    return here.dark ? NULL : context_hint(here.chapter, here.room_object, &here.nearby, row);
}

TRILOGY_INTERNAL unsigned local_hint_rows(void) {
    unsigned contextual = 0;
    while (context_hint_at(contextual)) contextual++;
    return room_hint_rows() + contextual;
}

TRILOGY_INTERNAL unsigned hint_browser_count(void) {
    return hint_local ? local_hint_rows() : hint_guide(here.chapter)[hint_menu].count;
}

TRILOGY_INTERNAL const HintEntry *hint_browser_entry(unsigned row) {
    const HintEntry *guide = hint_guide(here.chapter);
    if (!hint_local) return &guide[guide[hint_menu].first + row];
    unsigned room_rows = room_hint_rows();
    if (row < room_rows) return NULL;
    const ContextHint *context = context_hint_at(row - room_rows);
    return context ? &guide[context->entry] : NULL;
}

TRILOGY_INTERNAL const ContextHint *hint_browser_context(unsigned row) {
    unsigned room_rows = room_hint_rows();
    return row < room_rows ? NULL : context_hint_at(row - room_rows);
}

static void hints_header(void) {
    settings_header("Hints", "Story");
    char location[Z_NAME_MAX];
    paragraph(9, 22, 222, 1, current_room_label(location), UI_BACK);
}

TRILOGY_INTERNAL bool hint_home_enabled(unsigned row);

static void draw_hint_home(void) {
    static const char *const names[] = {"Hints for this room", "Next steps", "Browse all hints"};
    static const char *const details[] = {
        "Clues about the room and its objects",
        "Suggestions based on your progress",
        "Find a question by topic"
    };
    static const char *const empty_details[] = {
        "No hints for this room", "No suggestions yet", ""
    };
    hints_header();
    unsigned enabled_rows = 0;
    for (unsigned row = 0; row < HINT_HOME_COUNT; row++) {
        int y = 35 + row * 28;
        bool active = row == nav.selected;
        bool enabled = hint_home_enabled(row);
        enabled_rows += enabled;
        if (active) draw_selected_row(8, y, 224, 24);
        label(25, y + 4, names[row], !enabled ? UI_DIM : active ? UI_FOCUS_TEXT : UI_PAPER);
        label(25, y + 13, enabled ? details[row] : empty_details[row], UI_DIM);
    }
    FOOTER({KEY_UP | KEY_DOWN, "Choose", DIM_IF(enabled_rows < 2, KEY_UP | KEY_DOWN)},
           {KEY_A, "Select", 0}, {KEY_B, "Back", 0});
}


// Hint lists and hint pages drop the art banner so questions have room to read.
static void hint_section_line(const char *section, const char *position, bool above, bool below) {
    fill(0, 0, SCREEN_W, FOOT_Y, UI_INK);
    paragraph(9, 19, 170, 1, section, UI_BACK);
    int right = 232;
    if (above || below) {
        scroll_arrows(217, 21, above, below);
        right = 213;
    }
    if (position) label(right - label_width(position), 19, position, UI_DIM);
    fill(8, 29, 224, 1, UI_LINE);
}

static void draw_hint_browser(void) {
    unsigned count = hint_browser_count();
    unsigned first = nav.selected / HINT_BROWSER_ROWS * HINT_BROWSER_ROWS;
    char position[16];
    counter_text(position, nav.selected + 1, count);
    bool paged = count > HINT_BROWSER_ROWS;
    char location[Z_NAME_MAX];
    hint_section_line(hint_local ? current_room_label(location) : hint_guide(here.chapter)[hint_menu].title,
                      count ? position : NULL, paged && first != 0,
                      paged && first + HINT_BROWSER_ROWS < count);
    header(hint_local ? "Hints for this room" : "Browse all hints", "Hints");
    if (!count) label(9, 36, "No hints for this room yet.", UI_DIM);
    for (unsigned i = first; i < count && i < first + HINT_BROWSER_ROWS; i++) {
        const HintEntry *entry = hint_browser_entry(i);
        const ContextHint *context = hint_browser_context(i);
        int y = 33 + (int)(i - first) * 28;
        if (i == nav.selected) draw_selected_row(7, y, 226, 26);
        const char *title = context ? context->label : entry ? entry->title :
                            "Hints for this room";
        paragraph(14, y + 3, 170, 2, title, i == nav.selected ? UI_FOCUS_TEXT : UI_PAPER);
        // Each row says how much is inside: clues for a question, topics for a section.
        char amount[16];
        if (!entry) quantity_text(amount, HINT_STEPS, "hint");
        else quantity_text(amount, entry->count, entry->clues ? "hint" : "topic");
        label(231 - label_width(amount), y + 3, amount, UI_DIM);
    }
    FootHint hints[4] = {
        {KEY_UP | KEY_DOWN, "Choose", DIM_IF(count < 2, KEY_UP | KEY_DOWN)},
        {KEY_A, "Select", DIM_IF(count == 0, KEY_A)},
        {KEY_B, "Back", 0},
        {KEY_L | KEY_R, "Page", 0},
    };
    footer_hints(hints, paged ? 4 : 3);
}

static unsigned hint_count(void) {
    return hint_topic ? hint_topic->count : HINT_STEPS;
}


TRILOGY_INTERNAL unsigned story_next_steps(NextStep steps[NEXT_STEP_LIMIT]) {
    return next_steps_ranked(here.chapter, here.room_object, world.visited, steps);
}

static void update_hint_nudge(void) {
    status.hint_nudge = false;
    if (room_attention_level(here.room_object) < ROOM_ATTENTION_FULL) return;
    status.hint_nudge = next_steps_nudge(here.chapter, here.room_object, world.visited);
}

// The guide question a suggestion links to, or NULL when it has none.
TRILOGY_INTERNAL const HintEntry *next_step_topic(const NextStep *step) {
    return next_step_hint(here.chapter, step);
}


TRILOGY_INTERNAL int next_step_first_width(const char *amount) {
    return NEXT_STEP_RIGHT - NEXT_STEP_X - (amount[0] ? label_width(amount) + 6 : 0);
}

TRILOGY_INTERNAL void next_step_amount(const NextStep *step, char amount[16]) {
    const HintEntry *topic = next_step_topic(step);
    amount[0] = 0;
    if (topic) quantity_text(amount, topic->count, "hint");
}

static void draw_next_steps(void) {
    settings_header("Next steps", "Hints");
    NextStep steps[NEXT_STEP_LIMIT];
    unsigned count = story_next_steps(steps);
    if (!count) paragraph(8, 27, 224, 3, "No suggestions yet. Explore and check back later.", UI_DIM);
    bool linked = false;
    for (unsigned i = 0; i < count; i++) {
        int y = 19 + (int)i * NEXT_STEP_ROW_H;
        bool active = i == nav.selected;
        if (active) draw_selected_row(7, y, 226, 26);
        char amount[16];
        next_step_amount(&steps[i], amount);
        if (active) linked = amount[0] != 0;
        Color color = active ? UI_FOCUS_TEXT : UI_PAPER;
        const char *end;
        const char *rest = wrap_line(steps[i].text, next_step_first_width(amount), &end);
        paragraph(NEXT_STEP_X, y + 3, next_step_first_width(amount), 1, steps[i].text, color);
        paragraph(NEXT_STEP_X, y + 13, NEXT_STEP_RIGHT - NEXT_STEP_X, 1, rest, color);
        if (amount[0]) label(NEXT_STEP_RIGHT - label_width(amount), y + 3, amount, UI_DIM);
    }
    FootHint hints[3] = {
        {KEY_UP | KEY_DOWN, "Choose", DIM_IF(count < 2, KEY_UP | KEY_DOWN)},
        {KEY_A, "Select", DIM_IF(!linked, KEY_A)},
        {KEY_B, "Back", 0},
    };
    footer_hints(hints, count ? 3 : 1);
}

TRILOGY_INTERNAL bool hint_home_enabled(unsigned row) {
    if (row == ROOM_HINTS) return room_has_hints();
    if (row == NEXT_STEP_HINTS) {
        NextStep steps[NEXT_STEP_LIMIT];
        return story_next_steps(steps) != 0;
    }
    return true;
}

TRILOGY_INTERNAL const char *hint_text(void) {
    if (!hint_step) return "Each hint gives away a little more.";
    return hint_topic ? hint_topic->clues[hint_step - 1] : current_room_hint()->steps[hint_step - 1];
}

static const char *hint_question(void) {
    return hint_context_label ? hint_context_label : hint_topic ? hint_topic->title : "Hints for this room";
}

static unsigned wrapped_lines(const char *text, int width, unsigned limit) {
    unsigned lines = 0;
    while (*text && lines < limit) {
        const char *end;
        text = wrap_line(text, width, &end);
        lines++;
    }
    return lines ? lines : 1;
}

// The hint card sits below the question. From the second hint on, the previous
// clue stays at the top of the card so each new clue reads in context.
typedef struct { int top, text_y; unsigned lines; } HintLayout;
enum { HINT_CARD_BOTTOM = 142, HINT_TEXT_W = 212 };

static HintLayout hint_layout(void) {
    HintLayout layout;
    layout.top = 24 + (int)wrapped_lines(hint_question(), 222, 3) * 10;
    layout.text_y = layout.top + (hint_step >= 2 ? 45 : 17);
    layout.lines = 0;
    while (layout.text_y + (int)layout.lines * 10 + 7 <= HINT_CARD_BOTTOM - 3) layout.lines++;
    return layout;
}

TRILOGY_INTERNAL unsigned next_hint_page(const char *text, unsigned offset) {
    const char *line = text + offset;
    unsigned lines = hint_layout().lines;
    for (unsigned i = 0; i < lines && *line; i++) {
        const char *end;
        line = wrap_line(line, HINT_TEXT_W, &end);
    }
    return *line ? (unsigned)(line - text) : offset;
}

static void draw_previous_hint(int y, const char *text) {
    const char *end;
    const char *second = wrap_line(text, HINT_TEXT_W, &end);
    const char *rest = wrap_line(second, HINT_TEXT_W, &end);
    while (*rest == ' ' || *rest == '\n') rest++;
    if (!*rest) {
        paragraph(14, y, HINT_TEXT_W, 2, text, UI_DIM);
        return;
    }

    paragraph(14, y, HINT_TEXT_W, 1, text, UI_DIM);
    static const char ellipsis[] = "...";
    wrap_line(second, HINT_TEXT_W - label_width(ellipsis), &end);
    while (end > second && end[-1] == ' ') end--;
    char preview[HINT_TEXT_W + sizeof(ellipsis)];
    unsigned length = (unsigned)(end - second);
    for (unsigned i = 0; i < length; i++) preview[i] = second[i];
    preview[length] = 0;
    append_text(preview, sizeof(preview), ellipsis);
    label(14, y + 10, preview, UI_DIM);
}

static void draw_hints(void) {
    fill(0, 0, SCREEN_W, FOOT_Y, UI_INK);
    // Guide topics name their section; room hints name the room.
    char location[Z_NAME_MAX];
    const char *section = hint_from_next_steps ? "Next steps" :
                          hint_local || !hint_topic ? current_room_label(location) :
                          hint_guide(here.chapter)[hint_topic->parent].title;
    header(section, "Hints");
    paragraph(9, 19, 222, 3, hint_question(), UI_GOLD);
    HintLayout layout = hint_layout();
    box(8, layout.top, 224, HINT_CARD_BOTTOM - layout.top, UI_PANEL, UI_LINE);
    char progress[16];
    if (hint_step) {
        char position[16];
        counter_text(position, hint_step, hint_count());
        progress[0] = 0;
        append_text(progress, sizeof(progress), "Hint ");
        append_text(progress, sizeof(progress), position);
    } else quantity_text(progress, hint_count(), "hint");
    label(16, layout.top + 5, progress, UI_BACK);
    if (hint_count() <= 8)
        for (unsigned i = 0; i < hint_count(); i++)
            box(222 - (hint_count() - i) * 9, layout.top + 6, 6, 5, i < hint_step ? UI_GOLD : UI_INK, UI_LINE);
    if (hint_step >= 2) {
        const char *previous = hint_topic ? hint_topic->clues[hint_step - 2] :
                               current_room_hint()->steps[hint_step - 2];
        draw_previous_hint(layout.top + 17, previous);
        fill(14, layout.top + 40, HINT_TEXT_W, 1, UI_LINE);
    }
    const char *message = hint_text();
    paragraph(14, layout.text_y, HINT_TEXT_W, layout.lines, message + hint_offset, UI_PAPER);
    bool more_text = next_hint_page(message, hint_offset) != hint_offset;
    FOOTER({KEY_LEFT | KEY_RIGHT, "Text",
            (uint16_t)(DIM_IF(!hint_offset, KEY_LEFT) | DIM_IF(!more_text, KEY_RIGHT))},
           {KEY_L, "Prev", DIM_IF(hint_step <= 1, KEY_L)},
           {KEY_A, hint_step ? "Next hint" : "Reveal hint", DIM_IF(hint_step >= hint_count(), KEY_A)},
           {KEY_B, "Back", 0});
}

TRILOGY_INTERNAL void render(void) {
    // A filter batch must never draw from speculative probe state.
    if (z_probe_menu_is_live()) z_probe_menu_flush();
    if (nav.screen == LAUNCHER || nav.screen == SLOT) draw_launcher();
    else if (nav.screen == COMMAND) keyboard_draw(&keyboard);
    else if (nav.screen == PAUSE) draw_pause();
    else if (nav.screen == AUDIO_SETTINGS) draw_audio_settings();
    else if (nav.screen == DESCRIPTION_SETTINGS) draw_description_settings();
    else if (nav.screen == DIFFICULTY_SETTINGS) draw_difficulty_settings();
    else if (nav.screen == ACHIEVEMENTS || nav.screen == ACHIEVEMENT_DETAIL) draw_achievements();
    else if (nav.screen == TRILOGY_ACHIEVEMENTS || nav.screen == ACHIEVEMENT_RESET_CONFIRM) draw_trilogy_achievements();
    else if (nav.screen == CONTROLS) draw_controls();
    else if (nav.screen == HINT_HOME) draw_hint_home();
    else if (nav.screen == HINTS) draw_hints();
    else if (nav.screen == HINT_BROWSER) draw_hint_browser();
    else if (nav.screen == NEXT_STEPS) draw_next_steps();
    else if (nav.screen == MAP) draw_map();
    else if (nav.screen == STORY_LOG) story_log_draw();
    else if (nav.screen == LETTERS || nav.screen == WORDS) speech_draw(&speech, nav.screen == WORDS);
    else if (nav.screen == DIAL) dial_draw(&dial, pending_action.name);
    else if (nav.screen == FINISHED_MENU) draw_finished_menu();
    else {
        draw_explore(nav.screen == TEXT_REVIEW);
        if (nav.screen != EXPLORE && nav.screen != TEXT_REVIEW && nav.screen != FINISHED) draw_drawer();
    }
}

#ifdef VISUAL_QA
// Host replay hook: exercise the real render() -> draw_explore() path for one
// currently available target, including the target name row and its focus box.
bool visual_qa_render_focus_frame(unsigned chapter_id, unsigned room, unsigned object) {
    if (chapter_id >= sizeof(chapters) / sizeof(chapters[0]) || z_global(Z_GLOBAL_LOCATION) != room) return false;
    here.chapter = chapter_id;
    nav.screen = EXPLORE;
    here.room_object = room;
    here.dark = story_dark(here.chapter);
    status.finished_prompt = status.successful_ending = false;
    status.busy = false;
    show_room_text = false;
    page = 0;
    page_count = 1;
    page_offsets[0] = 0;
    response[0] = 0;
    response_size = 0;
    z_name(room, here.room_name, sizeof(here.room_name));
    story_targets(here.chapter, &here.nearby, &carried);
    focus = here.nearby.count;
    for (unsigned i = 0; i < here.nearby.count; i++) {
        if (here.nearby.id[i] == object) {
            focus = i;
            break;
        }
    }
    if (focus == here.nearby.count) return false;
    render();
    return true;
}
#endif


TRILOGY_INTERNAL unsigned first_enabled(unsigned count, bool (*enabled)(unsigned)) {
    for (unsigned row = 0; row < count; row++)
        if (enabled(row)) return row;
    return 0;
}

TRILOGY_INTERNAL bool slot_row_enabled(unsigned row) {
    return row != 0 || save_exists(SRAM, here.chapter);
}

// L/R move a long list by one page, stopping at either end.
static void page_selection(unsigned count, unsigned page_rows, bool forward) {
    if (forward) nav.selected = nav.selected + page_rows < count ? nav.selected + page_rows : count - 1;
    else nav.selected = nav.selected >= page_rows ? nav.selected - page_rows : 0;
}

static void resume_from_pause(void) {
    return_to(pause_origin);
    pause_origin = (MenuCursor){EXPLORE, 0};
}

TRILOGY_INTERNAL bool action_equal(Action a, Action b) {
    if (a.kind != b.kind) return false;
    if ((!a.name) != (!b.name) || (a.name && !text_equal(a.name, b.name))) return false;
    if ((!a.verb) != (!b.verb) || (a.verb && !text_equal(a.verb, b.verb))) return false;
    if ((!a.argument) != (!b.argument) || (a.argument && !text_equal(a.argument, b.argument))) return false;
    return true;
}

static bool refresh_filter_menu(void) {
    Action previous = nav.selected < action_count ? action_list[nav.selected] : (Action){0};
    Action next[MAX_ACTIONS];
    unsigned count = story_menu_filter_display(next, MAX_ACTIONS);
    bool changed = count != action_count;
    for (unsigned i = 0; i < count; i++) {
        if (!changed && !action_equal(action_list[i], next[i])) changed = true;
        action_list[i] = next[i];
    }
    action_count = count;
    unsigned found = action_count;
    if (action_count) {
        for (unsigned i = 0; i < action_count; i++) {
            if (action_equal(previous, action_list[i])) { found = i; break; }
        }
        if (found == action_count)
            found = nav.selected < action_count ? nav.selected : action_count - 1;
    } else found = 0;
    changed |= found != nav.selected;
    nav.selected = found;
    return changed;
}

// Show state-compatible candidates immediately; the main loop advances the
// remaining filter one candidate (or effect probe) at a time.
static unsigned begin_menu_filter(unsigned object, bool is_carried, Action list[MAX_ACTIONS]) {
    unsigned count = story_actions(here.chapter, object, is_carried, PRIMARY, list);
    story_menu_filter_begin(here.chapter, object, is_carried, list, count);
    menu_filter_key.chapter = here.chapter;
    menu_filter_key.id = object;
    menu_filter_key.carried = is_carried;
    menu_filter_key.room = (uint16_t)z_global(Z_GLOBAL_LOCATION);
    menu_filter_running = true;
    menu_filter_armed = false;
    menu_filter_ticks = 0;
    menu_prefill = false;
    return story_menu_filter_display(list, MAX_ACTIONS);
}

static void choose_action_list(Screen next, ActionGroup group) {
    open_menu(next);
    if (group == PRIMARY) {
        PrimaryMenuCache *cached = cached_primary_menu(action_object, verb_is_bag);
        unsigned verified = cached ? 0 : story_verified_primary_menu(here.chapter, action_object,
                                                                       verb_is_bag, action_list);
        if (cached || verified) {
            if (verified && story_menu_filter_active()) story_menu_filter_cancel();
            action_count = cached ? cached->count : verified;
            if (cached)
                for (unsigned i = 0; i < action_count; i++) action_list[i] = cached->actions[i];
            menu_filter_running = false;
            menu_filter_armed = false;
#ifdef PROFILE
            menu_profile.ticks = 0;
            menu_profile.peak_ticks = 0;
            menu_profile.probes = 0;
            menu_profile.effects = 0;
            menu_profile.offers = (uint8_t)action_count;
            menu_profile.cache_hit = cached != NULL;
            menu_profile.builds++;
#endif
            return;
        }
        // Returning from a category while the same object is still being
        // filtered: keep the probe batch and show its current rows.
        if (story_menu_filter_active() && menu_filter_key.chapter == here.chapter &&
            menu_filter_key.id == action_object && menu_filter_key.carried == verb_is_bag &&
            menu_filter_key.room == z_global(Z_GLOBAL_LOCATION)) {
            action_count = story_menu_filter_display(action_list, MAX_ACTIONS);
            menu_filter_running = true;
            menu_filter_armed = false;
            menu_prefill = false;
            return;
        }
        action_count = begin_menu_filter(action_object, verb_is_bag, action_list);
#ifdef PROFILE
        menu_profile.cache_hit = 0;
        menu_profile.ticks = 0;
        menu_profile.peak_ticks = 0;
        menu_profile.probes = 0;
        menu_profile.effects = 0;
        menu_profile.offers = (uint8_t)action_count;
#endif
    } else action_count = story_actions_fast(here.chapter, action_object, verb_is_bag, group, action_list);
}

TRILOGY_INTERNAL void pick_object(unsigned object) {
    action_object = object;
    object_origin = (MenuCursor){nav.screen, nav.selected};
    verb_is_bag = z_parent(object) == chapters[here.chapter].player;
    choose_action_list(VERBS, PRIMARY);
}

TRILOGY_INTERNAL void open_command(Screen back) {
    command_back = back;
    keyboard_open(&keyboard);
    nav.screen = COMMAND;
}

static void run_action(Action action, const char *value) {
    char line[COMMAND_SIZE];
    if (action_command(action, action_object, value, line)) send_command(line);
}

static void add_target(unsigned id) {
    if (id == action_object || second.count == TARGET_LIMIT) return;
    for (unsigned i = 0; i < second.count; i++) if (second.id[i] == id) return;
    second.id[second.count++] = id;
}

static void collect_second(Action action) {
    second.count = 0;
    if (action.kind == PICK_ITEM) {
        for (unsigned i = 0; i < carried.count; i++) add_target(carried.id[i]);
        return;
    }
    if (action.kind == PICK_SELF) add_target(TARGET_SELF);
    bool tools_first = action.argument && text_equal(action.argument, "with");
    const Targets *first = tools_first ? &carried : &here.nearby;
    const Targets *last = tools_first ? &here.nearby : &carried;
    for (unsigned i = 0; i < first->count; i++) add_target(first->id[i]);
    if (here.chapter == 1 && here.room_object == ZORK2_PENTAGRAM_ROOM && action_object == ZORK2_DEMON) {
        // The saved exploration map records rooms the player has seen in light.
        if (room_seen(ZORK2_MENHIR_ROOM)) add_target(ZORK2_MENHIR_166); // Menhir Room
        if (room_seen(ZORK2_CERBERUS_ROOM)) add_target(ZORK2_CERBERUS_208); // Cerberus Room
        if (room_seen(ZORK2_TROPHY_ROOM)) add_target(ZORK2_TROPHY_CABINET_222);  // Trophy Room
    }
    for (unsigned i = 0; i < last->count; i++) add_target(last->id[i]);
}

TRILOGY_INTERNAL void handle_verb(void) {
    Action action = action_list[nav.selected];
    MenuCursor origin = {nav.screen, nav.selected};
    switch (action.kind) {
        case SHOW_CATEGORIES:
        case SHOW_ORDERS:
            category_origin = origin;
            if (action.kind == SHOW_ORDERS) choose_action_list(ORDERS_MENU, ORDERS);
            else open_menu(CATEGORIES);
            break;
        case DO_OBJECT:
        case DO_LITERAL: run_action(action, NULL); break;
        default:
            argument_origin = origin;
            pending_action = action;
            if (action.kind == PICK_TARGET || action.kind == PICK_SELF || action.kind == PICK_ITEM) {
                collect_second(action);
                open_menu(SECOND_OBJECT);
            } else if (action.kind == PICK_DIRECTION) open_menu(HEADING);
            else {
                dial_open(&dial, action.kind == PICK_YEAR);
                open_menu(DIAL);
            }
    }
}

static void open_word_picker(WordMode mode) {
    speech_origin = (MenuCursor){nav.screen, nav.selected};
    speech_open(&speech, mode);
    nav.screen = LETTERS;
}

// The Cyclops answer stays hidden in Zork I until the player has read its clue.
static bool speech_word_allowed(const char *word) {
    return !(here.chapter == 0 && !visual_state_cyclops_clue_read() &&
             (text_equal(word, "odysseus") || text_equal(word, "ulysses")));
}

static void speech_pressed(uint16_t pressed) {
    switch (speech_press(&speech, pressed, nav.screen == WORDS, speech_word_allowed)) {
        case SPEECH_SEND: {
            char phrase[WORDS_PER_COMMAND * Z_WORD_MAX], line[COMMAND_SIZE];
            speech_phrase(&speech, phrase);
            if (speech_command(speech.mode, phrase, line)) send_command(line);
            break;
        }
        case SPEECH_BACK: return_to(speech_origin); break;
        case SPEECH_SHOW_LETTERS: nav.screen = LETTERS; break;
        case SPEECH_SHOW_WORDS: nav.screen = WORDS; break;
        case SPEECH_STAY: break;
    }
}

static void dial_pressed(uint16_t pressed) {
    DialResult result = dial_press(&dial, pressed);
    if (result == DIAL_BACK) return_to(argument_origin);
    else if (result == DIAL_CONFIRM) {
        char out[8];
        number(out, (int)dial_value(&dial));
        run_action(pending_action, out);
    }
}

static void handle_pause(void) {
    switch (nav.selected) {
        case 0: resume_from_pause(); break;
        case 1: transcript_page = 0; nav.screen = STORY_LOG; break;
        case 2: {
            bool saved = write_progress();
            set_response(saved ? "Game saved." : "Could not save this game.");
            audio_play_ui_cue(saved ? AUDIO_CUE_SAVED : AUDIO_CUE_ERROR);
            text_pages();
            transcript_record_current();
            nav.screen = EXPLORE;
            break;
        }
        case 3:
            if (pause_has_save) {
                if (has_progress) restore_saved_game();
                else open_menu(RESTORE_CONFIRM);
            }
            break;
        case 4: open_map(); break;
        case 5: page_before_review = page; page = 0; nav.screen = TEXT_REVIEW; break;
        case 6: open_command(PAUSE); break;
        case 7: controls_tab = 0; nav.screen = CONTROLS; break;
        case 8:
            if (has_progress) nav.screen = LAUNCHER;
            else { nav.screen = RETURN_CONFIRM; nav.selected = 0; }
            break;
        case PAUSE_AUDIO_ROW: open_menu(AUDIO_SETTINGS); break;
        case PAUSE_DESCRIPTION_ROW:
            open_menu(DESCRIPTION_SETTINGS);
            nav.selected = current_description_mode();
            break;
        case PAUSE_DIFFICULTY_ROW: open_menu(DIFFICULTY_SETTINGS); break;
        case PAUSE_AWARDS_ROW:
            award_chapter = here.chapter;
            award_from_launcher = false;
            open_menu(ACHIEVEMENTS);
            break;
        case PAUSE_HINTS_ROW:
            hint_local = hint_from_next_steps = false;
            hint_menu = 0;
            open_menu(HINT_HOME);
            nav.selected = first_enabled(HINT_HOME_COUNT, hint_home_enabled);
            break;
    }
}

TRILOGY_INTERNAL void explore_pressed(uint16_t pressed) {
    unsigned *shown_page = show_room_text ? &room_text_page : &page;
    unsigned shown_pages = show_room_text ? room_text_pages : page_count;
    if (pressed & KEY_SELECT) {
        nav.selected = 0;
        nav.screen = BAG;
    } else if (pressed & KEY_UP) {
        open_room_menu(PATHS);
    } else if (pressed & KEY_R) cycle_room_focus(true);
    else if (pressed & KEY_L) cycle_room_focus(false);
    else if (pressed & KEY_A) {
        if (focus < here.nearby.count) pick_object(here.nearby.id[focus]);
        else { nav.screen = ROOM_ACTIONS; nav.selected = 0; }
    } else if (pressed & KEY_B) open_room_entry_text();
    else if ((pressed & KEY_LEFT) && *shown_page) (*shown_page)--;
    else if ((pressed & KEY_RIGHT) && *shown_page + 1 < shown_pages) (*shown_page)++;
}

static void keyboard_pressed(uint16_t pressed) {
    KeyboardResult result = keyboard_press(&keyboard, pressed);
    if (result == KEYBOARD_BACK) nav.screen = command_back;
    else if (result == KEYBOARD_SEND) send_command(keyboard.text);
}

static void clamp_action_row(void) {
    if (nav.screen != VERBS && nav.screen != GROUP && nav.screen != ORDERS_MENU) return;
    if (!action_count) nav.selected = 0;
    else if (nav.selected >= action_count) nav.selected = action_count - 1;
}

TRILOGY_INTERNAL void back_out(void) {
    switch (nav.screen) {
        case SLOT: nav.screen = LAUNCHER; break;
        case PAUSE: resume_from_pause(); break;
        case VERBS:
            if (story_menu_filter_active()) cancel_menu_filter();
            return_to(object_origin);
            break;
        case ORDERS_MENU:
        case CATEGORIES:
            choose_action_list(VERBS, PRIMARY);
            return_to(category_origin);
            break;
        case GROUP: nav.screen = CATEGORIES; nav.selected = category_row; break;
        case SECOND_OBJECT:
        case HEADING: return_to(argument_origin); break;
        case SPEAK:
        case PATHS:
        case NEARBY: return_to(room_menu_origin); break;
        case LEARNED_SPELLS:
            nav.screen = SPEAK;
            nav.selected = sizeof(speech_options) / sizeof(speech_options[0]);
            break;
        case ACHIEVEMENT_DETAIL: nav.screen = ACHIEVEMENTS; break;
        case ACHIEVEMENTS:
            award_mark_read();
            if (award_from_launcher) {
                nav.screen = TRILOGY_ACHIEVEMENTS;
                nav.selected = award_chapter;
            } else {
                nav.screen = PAUSE;
                nav.selected = PAUSE_AWARDS_ROW;
            }
            break;
        case STORY_LOG: nav.screen = PAUSE; nav.selected = 1; break;
        case CONTROLS: nav.screen = PAUSE; nav.selected = 7; break;
        case AUDIO_SETTINGS: nav.screen = PAUSE; nav.selected = PAUSE_AUDIO_ROW; break;
        case DESCRIPTION_SETTINGS: nav.screen = PAUSE; nav.selected = PAUSE_DESCRIPTION_ROW; break;
        case DIFFICULTY_SETTINGS: nav.screen = PAUSE; nav.selected = PAUSE_DIFFICULTY_ROW; break;
        case HINTS: nav.screen = hint_from_next_steps ? NEXT_STEPS : HINT_BROWSER; break;
        case NEXT_STEPS: nav.screen = HINT_HOME; nav.selected = NEXT_STEP_HINTS; hint_from_next_steps = false; break;
        case HINT_HOME: nav.screen = PAUSE; nav.selected = PAUSE_HINTS_ROW; break;
        case HINT_BROWSER:
            if (hint_menu) {
                const HintEntry *guide = hint_guide(here.chapter);
                unsigned child = hint_menu;
                hint_menu = guide[child].parent;
                nav.selected = child - guide[hint_menu].first;
            } else {
                nav.screen = HINT_HOME;
                nav.selected = hint_local ? ROOM_HINTS : ALL_HINTS;
            }
            break;
        case TEXT_REVIEW: page = page_before_review; nav.screen = PAUSE; nav.selected = 5; break;
        case RETURN_CONFIRM: nav.screen = PAUSE; nav.selected = 8; break;
        case RESTORE_CONFIRM: nav.screen = PAUSE; nav.selected = 3; break;
        case FINISHED_MENU:
            nav.screen = FINISHED;
            page = page_count ? page_count - 1 : 0;
            break;
        default:
            if (story_menu_filter_active()) cancel_menu_filter();
            nav.screen = EXPLORE;
            break;
    }
    clamp_action_row();
}

TRILOGY_INTERNAL void handle_input(uint16_t pressed) {
    clamp_action_row();
    if (nav.screen == LAUNCHER) {
        if (pressed & (KEY_UP | KEY_LEFT)) rotate(&here.chapter, CHAPTERS, false);
        else if (pressed & (KEY_DOWN | KEY_RIGHT)) rotate(&here.chapter, CHAPTERS, true);
        else if (pressed & KEY_SELECT) {
            award_reset_status = AWARD_RESET_NONE;
            nav.screen = TRILOGY_ACHIEVEMENTS;
            nav.selected = here.chapter;
        } else if (pressed & (KEY_A | KEY_START)) {
            nav.selected = save_exists(SRAM, here.chapter) ? 0 : 1;
            nav.screen = SLOT;
        }
        return;
    }
    if (nav.screen == TRILOGY_ACHIEVEMENTS) {
        unsigned last_row = award_total_unlocked() ? CHAPTERS : CHAPTERS - 1;
        if (pressed & KEY_B) nav.screen = LAUNCHER;
        else if ((pressed & KEY_UP) && nav.selected) nav.selected--;
        else if ((pressed & KEY_DOWN) && nav.selected < last_row) nav.selected++;
        else if (pressed & KEY_A) {
            if (nav.selected < CHAPTERS) {
                award_chapter = nav.selected;
                award_from_launcher = true;
                open_menu(ACHIEVEMENTS);
            } else if (last_row == CHAPTERS) open_menu(ACHIEVEMENT_RESET_CONFIRM);
        }
        return;
    }
    if (nav.screen == ACHIEVEMENT_RESET_CONFIRM) {
        if (pressed & KEY_B) {
            nav.screen = TRILOGY_ACHIEVEMENTS;
            nav.selected = CHAPTERS;
        } else if (pressed & KEY_UP) nav.selected = 0;
        else if (pressed & KEY_DOWN) nav.selected = 1;
        else if (pressed & KEY_A) {
            nav.screen = TRILOGY_ACHIEVEMENTS;
            if (nav.selected) {
                const uint8_t empty[ACHIEVEMENT_LEDGER_BYTES] = {0};
                if (save_write_achievements(SRAM, empty)) {
                    award_forget_all();
                    award_reset_status = AWARD_RESET_DONE;
                    nav.selected = here.chapter;
                    return;
                }
                award_reset_status = AWARD_RESET_FAILED;
            }
            nav.selected = CHAPTERS;
        }
        return;
    }
    if (nav.screen == AUDIO_SETTINGS && (pressed & (KEY_LEFT | KEY_RIGHT))) {
        audio_settings_press(pressed, SRAM);
        return;
    }
    if ((pressed & KEY_START) && pause_subscreen(nav.screen) && !title_achievement_screen(nav.screen)) {
        if (nav.screen == TEXT_REVIEW) page = page_before_review;
        if (nav.screen == ACHIEVEMENTS || nav.screen == ACHIEVEMENT_DETAIL) award_mark_read();
        resume_from_pause();
        return;
    }
    if ((pressed & KEY_START) && can_pause_from_room(nav.screen)) {
        award_notice_frames = 0;
        pause_origin = (MenuCursor){nav.screen, nav.selected};
        pause_has_save = save_exists(SRAM, here.chapter);
        open_menu(PAUSE);
        return;
    }
    if (nav.screen == ACHIEVEMENTS || nav.screen == ACHIEVEMENT_DETAIL) {
        if (pressed & KEY_B) back_out();
        else if (nav.screen == ACHIEVEMENTS) {
            unsigned count = award_rows(0);
            if (!award_from_launcher && (pressed & KEY_L) && award_chapter) {
                award_mark_read();
                award_chapter--;
                nav.selected = 0;
            } else if (!award_from_launcher && (pressed & KEY_R) && award_chapter + 1 < CHAPTERS) {
                award_mark_read();
                award_chapter++;
                nav.selected = 0;
            } else if ((pressed & KEY_UP) && nav.selected) nav.selected--;
            else if ((pressed & KEY_DOWN) && nav.selected + 1 < count) nav.selected++;
            else if (pressed & KEY_A) {
                unsigned rows[AWARDS_PER_CHAPTER];
                award_rows(rows);
                if (rows[nav.selected] != AWARD_COUNT) nav.screen = ACHIEVEMENT_DETAIL;
            }
        }
        return;
    }
    if (nav.screen == EXPLORE) {
        if (pressed & (KEY_LEFT | KEY_RIGHT)) award_notice_frames = 0;
        explore_pressed(pressed);
        return;
    }
    if (nav.screen == MAP) { map_pressed(pressed); return; }
    if (nav.screen == STORY_LOG) {
        if (pressed & KEY_B) back_out();
        else if ((pressed & (KEY_R | KEY_RIGHT)) && transcript_page + 1 < transcript_page_count()) transcript_page++;
        else if ((pressed & (KEY_L | KEY_LEFT)) && transcript_page) transcript_page--;
        return;
    }
    if (nav.screen == COMMAND) { keyboard_pressed(pressed); return; }
    if (nav.screen == NEXT_STEPS) {
        NextStep steps[NEXT_STEP_LIMIT];
        unsigned count = story_next_steps(steps);
        if (pressed & KEY_B) back_out();
        else if ((pressed & KEY_UP) && count > 1) rotate(&nav.selected, count, false);
        else if ((pressed & KEY_DOWN) && count > 1) rotate(&nav.selected, count, true);
        else if ((pressed & KEY_A) && nav.selected < count && next_step_topic(&steps[nav.selected])) {
            hint_topic = next_step_topic(&steps[nav.selected]);
            hint_context_label = NULL;
            hint_step = hint_offset = 0;
            hint_from_next_steps = true;
            nav.screen = HINTS;
        }
        return;
    }
    if (nav.screen == HINTS) {
        if (pressed & KEY_B) back_out();
        else if ((pressed & KEY_A) && hint_step < hint_count()) {
            hint_step++;
            hint_offset = 0;
        } else if ((pressed & KEY_L) && hint_step > 1) {
            hint_step--;
            hint_offset = 0;
        } else if (pressed & KEY_RIGHT) {
            hint_offset = next_hint_page(hint_text(), hint_offset);
        } else if ((pressed & KEY_LEFT) && hint_offset) {
            const char *text = hint_text();
            unsigned previous = 0;
            for (unsigned next = next_hint_page(text, previous); next > previous && next < hint_offset;
                 next = next_hint_page(text, previous)) previous = next;
            hint_offset = previous;
        }
        return;
    }
    if (nav.screen == CONTROLS) {
        if (pressed & KEY_B) back_out();
        else controls_press(pressed);
        return;
    }
    if (nav.screen == HINT_HOME) {
        if (pressed & KEY_B) back_out();
        else if (pressed & KEY_UP) rotate_enabled(&nav.selected, HINT_HOME_COUNT, false, hint_home_enabled);
        else if (pressed & KEY_DOWN) rotate_enabled(&nav.selected, HINT_HOME_COUNT, true, hint_home_enabled);
        else if ((pressed & KEY_A) && hint_home_enabled(nav.selected)) {
            if (nav.selected == NEXT_STEP_HINTS) {
                nav.screen = NEXT_STEPS;
                nav.selected = 0;
            } else {
                hint_local = nav.selected == ROOM_HINTS;
                hint_from_next_steps = false;
                hint_menu = 0;
                open_menu(HINT_BROWSER);
            }
        }
        return;
    }
    if (nav.screen == HINT_BROWSER) {
        if (pressed & KEY_B) back_out();
        else if (pressed & KEY_UP) rotate(&nav.selected, hint_browser_count(), false);
        else if (pressed & KEY_DOWN) rotate(&nav.selected, hint_browser_count(), true);
        else if ((pressed & (KEY_L | KEY_R)) && hint_browser_count() > HINT_BROWSER_ROWS)
            page_selection(hint_browser_count(), HINT_BROWSER_ROWS, (pressed & KEY_R) != 0);
        else if ((pressed & KEY_A) && hint_browser_count()) {
            const HintEntry *entry = hint_browser_entry(nav.selected);
            if (entry && !entry->clues) {
                hint_menu = (unsigned)(entry - hint_guide(here.chapter));
                nav.selected = 0;
            } else {
                hint_topic = entry;
                const ContextHint *context = hint_browser_context(nav.selected);
                hint_context_label = context ? context->label : NULL;
                hint_step = hint_offset = 0;
                nav.screen = HINTS;
            }
        }
        return;
    }
    if (nav.screen == LETTERS || nav.screen == WORDS) { speech_pressed(pressed); return; }
    if (nav.screen == DIAL) { dial_pressed(pressed); return; }
    if (nav.screen == FINISHED_MENU) {
        if (pressed & KEY_UP) rotate(&nav.selected, FINISHED_OPTION_COUNT, false);
        else if (pressed & KEY_DOWN) rotate(&nav.selected, FINISHED_OPTION_COUNT, true);
        else if (pressed & KEY_B) back_out();
        else if (pressed & KEY_A) {
            if (nav.selected == 0) begin_story(false);
            else if (nav.selected == 1) restore_saved_game();
            else {
                nav.selected = here.chapter;
                nav.screen = LAUNCHER;
            }
        }
        return;
    }
    if (nav.screen == FINISHED) {
        if (pressed) award_notice_frames = 0;
        if (pressed & (KEY_R | KEY_RIGHT) && page + 1 < page_count) page++;
        else if (pressed & (KEY_L | KEY_LEFT) && page) page--;
        else if (pressed & (KEY_A | KEY_B)) {
            if (page + 1 < page_count) {
                if (pressed & KEY_A) page++;
                else page = page_count - 1;
            } else if (status.finished_prompt) {
                if (pressed & KEY_A) {
                    nav.selected = 0;
                    nav.screen = FINISHED_MENU;
                }
            } else if (pressed & KEY_A) nav.screen = LAUNCHER;
        } else if ((pressed & KEY_SELECT) && !status.finished_prompt) {
            nav.screen = LAUNCHER;
        }
        return;
    }
    if (pressed & KEY_B) { back_out(); return; }
    if (nav.screen == TEXT_REVIEW) {
        if (pressed & (KEY_R | KEY_RIGHT | KEY_A) && page + 1 < page_count) page++;
        else if (pressed & (KEY_L | KEY_LEFT) && page) page--;
        return;
    }
    if (nav.screen == PAUSE) {
        PausePress choice = pause_press(pressed);
        if (choice == PAUSE_RESUME) resume_from_pause();
        else if (choice == PAUSE_CHOOSE) handle_pause();
        return;
    }
    unsigned count = list_count();
    if (nav.screen == SLOT && (pressed & (KEY_UP | KEY_DOWN))) {
        rotate_enabled(&nav.selected, count, (pressed & KEY_DOWN) != 0, slot_row_enabled);
        return;
    }
    if (pressed & KEY_UP) { rotate(&nav.selected, count, false); return; }
    if (pressed & KEY_DOWN) { rotate(&nav.selected, count, true); return; }
    if (nav.screen != DIFFICULTY_SETTINGS && count > MENU_LINES && (pressed & (KEY_L | KEY_R))) {
        page_selection(count, MENU_LINES, (pressed & KEY_R) != 0);
        return;
    }
    if (!(pressed & KEY_A) || !count) return;
    switch (nav.screen) {
        case DIFFICULTY_SETTINGS: {
            unsigned options = z_difficulty() ^ difficulty_choices[nav.selected].option;
            invalidate_primary_menu_cache();
            // Pending object actions may have been filtered with the old difficulty.
            if (pause_origin.screen >= VERBS && pause_origin.screen <= DIAL)
                pause_origin = (MenuCursor){EXPLORE, 0};
            z_set_difficulty(options);
            save_write_difficulty(SRAM, options);
            audio_play_ui_cue(AUDIO_CUE_CONFIRM);
            break;
        }
        case DESCRIPTION_SETTINGS:
            if (nav.selected != current_description_mode()) {
                invalidate_primary_menu_cache();
                pause_origin = (MenuCursor){EXPLORE, 0};
                if (z_submit_player_command(description_modes[nav.selected].command)) {
                    status.busy = true;
                    audio_play_ui_cue(AUDIO_CUE_CONFIRM);
                } else audio_play_ui_cue(AUDIO_CUE_ERROR);
            }
            break;
        case SLOT:
            if (nav.selected == 1 || save_exists(SRAM, here.chapter)) begin_story(nav.selected == 0);
            break;
        case BAG: pick_object(carried.id[nav.selected]); break;
        case NEARBY: focus = nav.selected; pick_object(here.nearby.id[nav.selected]); break;
        case VERBS:
        case GROUP:
        case ORDERS_MENU: handle_verb(); break;
        case CATEGORIES:
            category_row = nav.selected;
            choose_action_list(GROUP, groups[nav.selected]);
            break;
        case SECOND_OBJECT: {
            char noun[Z_NAME_MAX];
            story_parser_noun(second.id[nav.selected], noun);
            run_action(pending_action, noun);
            break;
        }
        case HEADING: run_action(pending_action, path_names[nav.selected]); break;
        case ROOM_ACTIONS:
            if (room_options[nav.selected].command) send_command(room_options[nav.selected].command);
            else if (room_options[nav.selected].destination == LETTERS) open_word_picker(WORDS_COMMAND);
            else open_room_menu(room_options[nav.selected].destination);
            break;
        case SPEAK:
            if (nav.selected == sizeof(speech_options) / sizeof(speech_options[0])) open_menu(LEARNED_SPELLS);
            else if (speech_options[nav.selected].command) send_command(speech_options[nav.selected].command);
            else open_word_picker(speech_options[nav.selected].mode);
            break;
        case LEARNED_SPELLS: {
            char line[COMMAND_SIZE];
            const char *spell = learned_spell_at(nav.selected);
            if (spell && speech_command(WORDS_SAY, spell, line)) send_command(line);
            break;
        }
        case PATHS: {
            send_command(path_command(path_options[nav.selected]));
            break;
        }
        case RETURN_CONFIRM:
            if (nav.selected) nav.screen = LAUNCHER;
            else back_out();
            break;
        case RESTORE_CONFIRM:
            if (nav.selected) restore_saved_game();
            else back_out();
            break;
        default: break;
    }
}

TRILOGY_INTERNAL bool update(uint16_t pressed) {
    Screen before = nav.screen;
    unsigned old_controls_tab = controls_tab, old_award_chapter = award_chapter;
    unsigned row = nav.selected, old_page = page, old_log_page = transcript_page;
    unsigned old_room_text_page = room_text_page;
    unsigned old_hint_step = hint_step, old_hint_offset = hint_offset;
    unsigned old_key = keyboard.cursor, old_letter = speech.letter, old_word = speech.word;
    unsigned old_spoken_count = speech.spoken_count;
    bool old_word_delete = speech.delete_focused;
    unsigned old_focus = focus, old_map_node = world_selected;
    unsigned old_dial_cursor = dial.cursor;
    unsigned old_dial_digit = before == DIAL ? dial.digits[dial.cursor] : 0;
    bool command_had_text = before == COMMAND && keyboard.text[0];
    bool save_or_restore = (pressed & KEY_A) &&
        ((before == PAUSE && (row == 2 || (row == 3 && pause_has_save && has_progress))) ||
         (before == RESTORE_CONFIRM && row == 1) ||
         (before == FINISHED_MENU && row == 1) || (before == SLOT && row == 0));

    handle_input(pressed);
    if (save_or_restore) return true;
    if (!status.busy && before != nav.screen && (pressed & KEY_B)) {
        audio_play_ui_cue(AUDIO_CUE_BACK);
        return true;
    }
    if (status.busy && (pressed & KEY_START) && (before == COMMAND || before == LETTERS || before == WORDS)) {
        audio_play_ui_cue(AUDIO_CUE_SEND);
        return true;
    }
    if ((nav.screen == PAUSE && before != PAUSE && (pressed & KEY_START)) ||
        (before == EXPLORE && nav.screen == BAG) ||
        (before == PAUSE && (nav.screen == MAP || nav.screen == HINT_HOME)) ||
        (before == LAUNCHER && nav.screen == TRILOGY_ACHIEVEMENTS) ||
        (before == ROOM_ACTIONS && (nav.screen == PATHS || nav.screen == NEARBY))) {
        audio_play_ui_cue(AUDIO_CUE_PANEL);
        return true;
    }
    if (status.busy || before != nav.screen) return false;
    if ((nav.screen == PAUSE && row != nav.selected && (pressed & (KEY_L | KEY_R))) ||
        (nav.screen == CONTROLS && old_controls_tab != controls_tab) ||
        (nav.screen == ACHIEVEMENTS && award_chapter != old_award_chapter)) {
        audio_play_ui_cue(AUDIO_CUE_PAGE);
        return true;
    }
    if ((nav.screen == EXPLORE && old_focus != focus && (pressed & (KEY_L | KEY_R))) ||
        (nav.screen == MAP && old_map_node != world_selected &&
         (pressed & (KEY_UP | KEY_DOWN | KEY_LEFT | KEY_RIGHT | KEY_L | KEY_R)))) {
        audio_play_ui_cue(AUDIO_CUE_MOVE);
        return true;
    }
    if (nav.screen == WORDS && (pressed & (KEY_L | KEY_R)) && old_word / WORD_PAGE != speech.word / WORD_PAGE) {
        audio_play_ui_cue(AUDIO_CUE_PAGE);
        return true;
    }
    bool picker_moved = (pressed & (KEY_UP | KEY_DOWN | KEY_LEFT | KEY_RIGHT)) &&
        ((nav.screen == COMMAND && keyboard.cursor != old_key) ||
         (nav.screen == LETTERS && (speech.letter != old_letter || old_word_delete != speech.delete_focused)) ||
         (nav.screen == WORDS && (speech.word != old_word || old_word_delete != speech.delete_focused)) ||
         (nav.screen == DIAL && (dial.cursor != old_dial_cursor || dial.digits[dial.cursor] != old_dial_digit)));
    bool word_erased = (nav.screen == LETTERS || nav.screen == WORDS) && speech.spoken_count < old_spoken_count;
    bool word_delete_pressed = (nav.screen == LETTERS || nav.screen == WORDS) && old_word_delete && (pressed & KEY_A);
    bool keyboard_erase = nav.screen == COMMAND &&
        !(pressed & (KEY_START | KEY_B | DPAD_KEYS)) &&
        ((pressed & KEY_SELECT) || ((pressed & (KEY_A | KEY_R)) == KEY_A && old_key == KEYBOARD_DELETE));
    if (picker_moved || word_erased || (keyboard_erase && command_had_text))
        audio_play_ui_cue(AUDIO_CUE_MOVE);
    if (picker_moved || word_erased || word_delete_pressed || keyboard_erase) return true;
    if (nav.screen == HINTS && hint_step > old_hint_step) {
        audio_play_ui_cue(AUDIO_CUE_HINT);
        return true;
    }
    if (nav.screen == EXPLORE && show_room_text && pressed == KEY_B) {
        audio_play_ui_cue(AUDIO_CUE_BACK);
        return true;
    }
    if (((nav.screen == EXPLORE || nav.screen == TEXT_REVIEW || nav.screen == FINISHED) && page != old_page) ||
        (nav.screen == EXPLORE && show_room_text && room_text_page != old_room_text_page) ||
        (nav.screen == STORY_LOG && transcript_page != old_log_page) ||
        (nav.screen == HINTS && (hint_step != old_hint_step || hint_offset != old_hint_offset))) {
        audio_play_ui_cue(AUDIO_CUE_PAGE);
        return true;
    }
    return (pressed & KEY_A) && (nav.screen == HINTS || nav.screen == TEXT_REVIEW);
}

static void remember_primary_menu(void) {
    Action filtered[MAX_ACTIONS];
    unsigned count = story_menu_filter_display(filtered, MAX_ACTIONS);
    // Slots fill in turn, so the one after the newest is the oldest.
    unsigned slot = (primary_menu_recent + 1) % PRIMARY_MENU_CACHE;
    for (unsigned i = 0; i < PRIMARY_MENU_CACHE; i++) {
        PrimaryMenuCache *entry = &primary_menu_cache[i];
        if (!entry->valid || entry->generation != primary_menu_generation) {
            slot = i;
            break;
        }
    }
    PrimaryMenuCache *entry = &primary_menu_cache[slot];
    entry->valid = true;
    entry->generation = primary_menu_generation;
    entry->chapter = (uint8_t)here.chapter;
    entry->carried = menu_filter_key.carried;
    entry->room = menu_filter_key.room;
    entry->object = (uint16_t)menu_filter_key.id;
    entry->count = (uint8_t)count;
    for (unsigned i = 0; i < count; i++) entry->actions[i] = filtered[i];
    primary_menu_recent = slot;
}

TRILOGY_INTERNAL uint16_t repeat_dpad(uint16_t held) {
    static uint16_t direction;
    static Screen origin;
    static unsigned countdown;
    uint16_t next = held & (KEY_UP | KEY_DOWN | KEY_LEFT | KEY_RIGHT);
    if (next != direction) {
        direction = next;
        origin = nav.screen;
        countdown = DPAD_REPEAT_DELAY;
        return 0;
    }
    if (nav.screen != origin) {
        origin = nav.screen;
        countdown = DPAD_REPEAT_DELAY;
    }
    if (!countdown || !direction || (direction & (direction - 1))) return 0;
    unsigned shown_pages = nav.screen == EXPLORE && show_room_text ? room_text_pages : page_count;
    bool paging = (nav.screen == EXPLORE || nav.screen == TEXT_REVIEW || nav.screen == FINISHED) &&
                  shown_pages > 1 && (direction & (KEY_LEFT | KEY_RIGHT));
    if (nav.screen == STORY_LOG && transcript_page_count() > 1 &&
        (direction & (KEY_LEFT | KEY_RIGHT))) paging = true;
    if (nav.screen == HINTS && (direction & (KEY_LEFT | KEY_RIGHT)) &&
        (hint_offset || next_hint_page(hint_text(), 0) != 0)) paging = true;
    if (nav.screen == ACHIEVEMENTS) paging = (direction & (KEY_UP | KEY_DOWN)) != 0;
    if (!paging && !list_count() && nav.screen != LAUNCHER && nav.screen != FINISHED_MENU &&
        nav.screen != MAP && nav.screen != COMMAND && nav.screen != LETTERS &&
        nav.screen != WORDS && nav.screen != DIAL) return 0;
    if (--countdown) return 0;
    countdown = DPAD_REPEAT_INTERVAL;
    return direction;
}


static bool run_menu_filter(unsigned budget) {
    if (!menu_filter_running || !story_menu_filter_active()) return false;
    if (!menu_filter_armed) { menu_filter_armed = true; return false; }

    story_menu_filter_batch_begin();
    menu_budget_timer_start();
    bool done = false;
    unsigned steps = 0;
    do {
#ifdef PROFILE
        video_profile_timer_start();
#endif
        done = story_menu_filter_step();
#ifdef PROFILE
        uint16_t step_ticks = video_profile_timer_read();
        menu_filter_ticks += step_ticks;
        if (step_ticks > menu_profile.peak_ticks) menu_profile.peak_ticks = step_ticks;
        menu_profile.ticks = menu_filter_ticks > 0xFFFFu ? 0xFFFFu : (uint16_t)menu_filter_ticks;
        menu_profile.probes = (uint16_t)story_menu_probes_used();
        menu_profile.effects = (uint16_t)story_menu_effect_probes_used();
#endif
        steps++;
    } while (!done && steps < MENU_FILTER_MAX_STEPS &&
             menu_budget_timer_read() < budget);
    menu_budget_timer_stop();
    story_menu_filter_batch_end();

    bool changed = nav.screen == VERBS && refresh_filter_menu();
    if (done) {
        menu_filter_running = false;
        menu_filter_armed = false;
        if (nav.screen != VERBS && !menu_prefill) primary_menu_refresh_needed = true;
        menu_prefill = false;
        remember_primary_menu();
        if (nav.screen == VERBS)
            nav.selected = nav.selected < action_count ? nav.selected :
                       (action_count ? action_count - 1 : 0);
#ifdef PROFILE
        menu_profile.offers = primary_menu_cache[primary_menu_recent].count;
        menu_profile.cache_hit = 0;
        menu_profile.builds++;
#endif
    }
    return changed || (done && nav.screen == VERBS);
}

TRILOGY_INTERNAL bool step_primary_menu_filter(void) {
    return run_menu_filter(MENU_FILTER_BUDGET_TICKS);
}

// While the player reads the room or a list of objects, work out the action
// menus they might open next. Batches are short so animation and input keep up,
// and wait for a pause so that moving quickly costs nothing.

TRILOGY_INTERNAL bool menu_prefill_screen(void) {
    return nav.screen == EXPLORE || nav.screen == NEARBY || nav.screen == BAG;
}

// The object whose menu A would open now, or 0.
static unsigned highlighted_object(void) {
    if (nav.screen == EXPLORE) return focus < here.nearby.count ? here.nearby.id[focus] : 0;
    if (nav.screen == NEARBY) return nav.selected < here.nearby.count ? here.nearby.id[nav.selected] : 0;
    if (nav.screen == BAG) return nav.selected < carried.count ? carried.id[nav.selected] : 0;
    return 0;
}

TRILOGY_INTERNAL bool object_is_carried(unsigned object) {
    return z_parent(object) == chapters[here.chapter].player;
}

// Ready, or better left until the player asks for it.
TRILOGY_INTERNAL bool skip_menu_prefill(unsigned object) {
    Action list[MAX_ACTIONS];
    bool is_carried = object_is_carried(object);
    return cached_primary_menu(object, is_carried) || story_actions_block(here.chapter, object, is_carried) ||
           story_verified_primary_menu(here.chapter, object, is_carried, list);
}

static unsigned next_menu_to_prefill(void) {
    unsigned object = highlighted_object();
    if (object && !skip_menu_prefill(object)) return object;
    // Only the highlighted object may push out an older menu; otherwise a
    // crowded room would rebuild its menus forever.
    unsigned current = 0;
    for (unsigned i = 0; i < PRIMARY_MENU_CACHE; i++)
        if (primary_menu_cache[i].valid && primary_menu_cache[i].generation == primary_menu_generation)
            current++;
    if (current == PRIMARY_MENU_CACHE) return 0;
    for (unsigned i = 0; i < here.nearby.count; i++)
        if (!skip_menu_prefill(here.nearby.id[i])) return here.nearby.id[i];
    for (unsigned i = 0; i < carried.count; i++)
        if (!skip_menu_prefill(carried.id[i])) return carried.id[i];
    return 0;
}

// Returns whether it did any work. Call once per idle frame.
TRILOGY_INTERNAL bool prefill_menus(void) {
#ifdef PROFILE
    menu_prefill_finished = true; // Time menus worked out on demand.
#endif
    if (status.busy || !menu_prefill_screen() || menu_prefill_finished) return false;
    if (story_menu_filter_active()) {
        if (!menu_prefill) return false;
        run_menu_filter(MENU_PREFILL_BUDGET_TICKS);
        return true;
    }
    if (menu_prefill_idle < MENU_PREFILL_DELAY) {
        menu_prefill_idle++;
        return false;
    }
    unsigned object = next_menu_to_prefill();
    if (!object) {
        menu_prefill_finished = true;
        return true;
    }
    Action list[MAX_ACTIONS];
    begin_menu_filter(object, object_is_carried(object), list);
    menu_prefill = true;
    return true;
}

// Input owns the story state. Keep early work only if this press opens that
// very menu, which then carries on from where it got to.
TRILOGY_INTERNAL void menu_prefill_before_input(uint16_t pressed) {
    menu_prefill_idle = 0;
    menu_prefill_finished = false;
    if (menu_prefill && !(pressed == KEY_A && highlighted_object() == menu_filter_key.id))
        cancel_menu_filter();
}

// Room defaults apply across visual variants. Story state can override them.
// Unlisted rooms use the exploration bed.
static const uint8_t room_music[CHAPTERS][256] = {
    [0] = {
        [5] = AUDIO_FOREST, [27] = AUDIO_HOUSE,
        [32] = AUDIO_FOREST, [64] = AUDIO_FOREST, [74] = AUDIO_WATER,
        [75] = AUDIO_HOUSE, [85] = AUDIO_FOREST, [87] = AUDIO_FOREST,
        [122] = AUDIO_HOUSE, [220] = AUDIO_HOUSE,
        [30] = AUDIO_WATER, [37] = AUDIO_WATER, [40] = AUDIO_WATER,
        [45] = AUDIO_WATER, [47] = AUDIO_FALLS, [53] = AUDIO_WATER,
        [67] = AUDIO_WATER, [86] = AUDIO_WATER, [95] = AUDIO_STILL_WATER,
        [111] = AUDIO_WATER, [123] = AUDIO_STILL_WATER, [125] = AUDIO_WATER,
        [166] = AUDIO_WATER, [174] = AUDIO_WATER, [178] = AUDIO_WATER,
        [182] = AUDIO_WATER, [184] = AUDIO_WATER, [191] = AUDIO_STILL_WATER, [202] = AUDIO_WATER,
        [128] = AUDIO_FOREST, [137] = AUDIO_FOREST, [160] = AUDIO_FOREST,
        [167] = AUDIO_FOREST, [187] = AUDIO_HOUSE, [209] = AUDIO_FOREST,
        [221] = AUDIO_FOREST, [238] = AUDIO_FOREST, [244] = AUDIO_FOREST,
        [13] = AUDIO_OMINOUS, [38] = AUDIO_OMINOUS,
        [2] = AUDIO_MIRROR, [52] = AUDIO_MIRROR, [110] = AUDIO_MIRROR,
        [129] = AUDIO_MIRROR, [4] = AUDIO_MIRROR, [11] = AUDIO_MIRROR,
        [18] = AUDIO_MIRROR, [241] = AUDIO_MIRROR,
        [3] = AUDIO_MINE, [46] = AUDIO_MINE, [90] = AUDIO_MINE, [112] = AUDIO_MINE,
        [156] = AUDIO_MINE, [173] = AUDIO_MINE, [188] = AUDIO_MINE,
        [245] = AUDIO_MINE, [249] = AUDIO_MINE, [8] = AUDIO_MINE, [16] = AUDIO_MINE,
        [31] = AUDIO_MINE, [72] = AUDIO_MINE, [171] = AUDIO_MINE, [235] = AUDIO_MINE,
        [120] = AUDIO_MACHINERY, [224] = AUDIO_MACHINERY,
        [21] = AUDIO_CANYON_WIND, [22] = AUDIO_CANYON_WIND,
        [106] = AUDIO_CANYON_WIND, [162] = AUDIO_CANYON_WIND, [247] = AUDIO_CANYON_WIND,
        [19] = AUDIO_MAZE, [34] = AUDIO_MAZE, [42] = AUDIO_MAZE, [50] = AUDIO_MAZE,
        [51] = AUDIO_MAZE, [54] = AUDIO_MAZE, [81] = AUDIO_MAZE, [104] = AUDIO_MAZE,
        [134] = AUDIO_MAZE, [141] = AUDIO_MAZE, [143] = AUDIO_MAZE, [147] = AUDIO_MAZE,
        [152] = AUDIO_MAZE, [153] = AUDIO_MAZE, [158] = AUDIO_MAZE, [161] = AUDIO_MAZE,
        [170] = AUDIO_MAZE, [193] = AUDIO_MAZE, [218] = AUDIO_MAZE,
        // Ordinary caves and passages retain the exploration loop.
        [15] = AUDIO_CAVE, [25] = AUDIO_CAVE, [33] = AUDIO_CAVE, [62] = AUDIO_CAVE,
        [102] = AUDIO_CAVE, [130] = AUDIO_CAVE, [139] = AUDIO_CAVE, [145] = AUDIO_CAVE,
        [155] = AUDIO_CAVE, [175] = AUDIO_CAVE, [176] = AUDIO_CAVE, [228] = AUDIO_CAVE,
        [78] = AUDIO_CAVE, [82] = AUDIO_CAVE, [127] = AUDIO_CAVE,
        [69] = AUDIO_CAVE, [89] = AUDIO_CAVE, [93] = AUDIO_CAVE, [117] = AUDIO_CAVE,
        [216] = AUDIO_CAVE,
    },
    [1] = {
        [16] = AUDIO_FOREST, [157] = AUDIO_FOREST, [218] = AUDIO_FOREST, [234] = AUDIO_FOREST,
        [8] = AUDIO_WATER, [21] = AUDIO_WATER, [53] = AUDIO_WATER, [80] = AUDIO_WATER,
        [119] = AUDIO_WATER, [82] = AUDIO_STILL_WATER,
        [ZORK2_AQUARIUM_ROOM] = AUDIO_STILL_WATER,
        [15] = AUDIO_ICE_CAVERNS, [161] = AUDIO_ICE_CAVERNS,
        [172] = AUDIO_ICE_CAVERNS, [184] = AUDIO_ICE_CAVERNS,
        [212] = AUDIO_WATER, [231] = AUDIO_WATER,
        [91] = AUDIO_OMINOUS, [125] = AUDIO_OMINOUS, [162] = AUDIO_OMINOUS,
        [194] = AUDIO_OMINOUS, [201] = AUDIO_OMINOUS, [248] = AUDIO_OMINOUS,
        [210] = AUDIO_OMINOUS, [237] = AUDIO_UNDERWATER,
        [2] = AUDIO_BANK, [49] = AUDIO_BANK, [64] = AUDIO_BANK, [92] = AUDIO_BANK,
        [152] = AUDIO_BANK, [200] = AUDIO_BANK, [243] = AUDIO_BANK,
        [45] = AUDIO_WIZARD, [69] = AUDIO_WIZARD, [94] = AUDIO_WIZARD,
        [51] = AUDIO_ROYAL, [136] = AUDIO_HOUSE, [190] = AUDIO_HOUSE,
        [30] = AUDIO_WATER, [124] = AUDIO_CANYON_WIND, [171] = AUDIO_ICE_CAVERNS,
        [46] = AUDIO_OMINOUS, [59] = AUDIO_OMINOUS, [128] = AUDIO_OMINOUS,
        [63] = AUDIO_WIZARD, [230] = AUDIO_WIZARD,
        [141] = AUDIO_MIRROR, [159] = AUDIO_PUZZLE, [238] = AUDIO_PUZZLE,
        [224] = AUDIO_MIRROR, [227] = AUDIO_MIRROR, [228] = AUDIO_MIRROR,
        [13] = AUDIO_VOLCANO, [34] = AUDIO_VOLCANO, [86] = AUDIO_VOLCANO,
        [102] = AUDIO_VOLCANO, [113] = AUDIO_VOLCANO, [117] = AUDIO_VOLCANO,
        [143] = AUDIO_VOLCANO, [176] = AUDIO_VOLCANO, [177] = AUDIO_VOLCANO,
        [204] = AUDIO_VOLCANO,
        [54] = AUDIO_MACHINERY, [87] = AUDIO_MACHINERY, [106] = AUDIO_MACHINERY,
        [19] = AUDIO_ANGLED, [75] = AUDIO_ANGLED, [95] = AUDIO_ANGLED,
        [121] = AUDIO_ANGLED, [142] = AUDIO_ANGLED, [185] = AUDIO_ANGLED,
        [202] = AUDIO_ANGLED, [226] = AUDIO_ANGLED, [242] = AUDIO_ANGLED,
        [158] = AUDIO_CAVE, [168] = AUDIO_CAVE, [183] = AUDIO_CAVE, [240] = AUDIO_CAVE,
        [28] = AUDIO_CAVE, [38] = AUDIO_CAVE, [122] = AUDIO_CAVE, [144] = AUDIO_CAVE,
        [182] = AUDIO_CAVE, [187] = AUDIO_CAVE, [206] = AUDIO_CAVE, [207] = AUDIO_CAVE,
    },
    [2] = {
        [ZORK3_LAKE_SHORE] = AUDIO_STILL_WATER, [ZORK3_WEST_SHORE] = AUDIO_STILL_WATER,
        [ZORK3_SOUTH_SHORE] = AUDIO_STILL_WATER, [ZORK3_LAKE] = AUDIO_STILL_WATER,
        [ZORK3_UNDERWATER] = AUDIO_UNDERWATER, [181] = AUDIO_OCEAN,
        [ZORK3_AQUEDUCT_VIEW] = AUDIO_WATER, [ZORK3_AQUEDUCT] = AUDIO_WATER,
        [ZORK3_WATER_SLIDE] = AUDIO_WATER, [ZORK3_DAMP_PASSAGE] = AUDIO_WATER,
        [ZORK3_HIGH_ARCH] = AUDIO_WATER,
        [ZORK3_BEAM_ROOM] = AUDIO_MIRROR, [ZORK3_BUTTON_ROOM] = AUDIO_MIRROR,
        [ZORK3_GREAT_DOOR] = AUDIO_MIRROR, [ZORK3_ENGRAVINGS_ROOM] = AUDIO_MIRROR,
        [ZORK3_PUZZLE_ENTRANCE] = AUDIO_PUZZLE, [143] = AUDIO_PUZZLE,
        [ZORK3_ROYAL_PUZZLE_ROOM] = AUDIO_PUZZLE,
        [ZORK3_CRYSTAL_GROTTO] = AUDIO_ROYAL, [ZORK3_ROYAL_HALL] = AUDIO_ROYAL,
        [ZORK3_JEWEL_947] = AUDIO_ROYAL, [ZORK3_JEWEL_PAST] = AUDIO_ROYAL,
        [ZORK3_JEWEL_PRESENT] = AUDIO_ROYAL, [ZORK3_ENDLESS_STAIR] = AUDIO_STAIR,
        [ZORK3_TREASURY] = AUDIO_ROYAL, [ZORK3_TIMBER_ROOM] = AUDIO_MINE,
        [ZORK3_FOGGY_ROOM] = AUDIO_OMINOUS, [ZORK3_ROOM_8] = AUDIO_MACHINERY,
        [ZORK3_SIDE_ROOM] = AUDIO_MUSEUM, [ZORK3_SIDE_ROOM_ALT] = AUDIO_MUSEUM,
        [ZORK3_LADDER_TOP] = AUDIO_MINE, [ZORK3_LADDER_BOTTOM] = AUDIO_MINE,
        [ZORK3_MINE_DEAD_END] = AUDIO_MINE, [70] = AUDIO_MACHINERY, [228] = AUDIO_MINE,
        [5] = AUDIO_MUSEUM, [8] = AUDIO_MIRROR, [19] = AUDIO_MIRROR,
        [28] = AUDIO_MUSEUM, [43] = AUDIO_MIRROR, [44] = AUDIO_MIRROR,
        [51] = AUDIO_MIRROR, [54] = AUDIO_MIRROR, [58] = AUDIO_MIRROR,
        [66] = AUDIO_MUSEUM, [100] = AUDIO_MIRROR, [113] = AUDIO_MIRROR,
        [119] = AUDIO_MIRROR, [124] = AUDIO_MIRROR, [159] = AUDIO_MIRROR,
        [160] = AUDIO_MIRROR, [161] = AUDIO_MIRROR, [162] = AUDIO_MIRROR,
        [169] = AUDIO_MIRROR, [173] = AUDIO_MUSEUM, [176] = AUDIO_MUSEUM,
        [178] = AUDIO_MIRROR, [190] = AUDIO_MIRROR, [221] = AUDIO_MIRROR,
        [224] = AUDIO_MIRROR, [227] = AUDIO_MUSEUM,
        [ZORK3_NARROW_GUARDIANS_EAST] = AUDIO_MIRROR,
        [ZORK3_NARROW_GUARDIANS_WEST] = AUDIO_MIRROR,
        [ZORK3_PARAPET] = AUDIO_PIT_FIRE, [45] = AUDIO_PIT_FIRE,
        [ZORK3_PRISON_CELL_ALT] = AUDIO_PIT_FIRE,
        [23] = AUDIO_OMINOUS, [30] = AUDIO_OMINOUS,
        [63] = AUDIO_OMINOUS, [69] = AUDIO_OMINOUS, [73] = AUDIO_OMINOUS,
        [105] = AUDIO_OMINOUS, [109] = AUDIO_OMINOUS, [123] = AUDIO_OMINOUS,
        [134] = AUDIO_OMINOUS, [170] = AUDIO_OMINOUS, [186] = AUDIO_OMINOUS,
        [210] = AUDIO_OMINOUS, [218] = AUDIO_OMINOUS, [225] = AUDIO_OMINOUS,
        [40] = AUDIO_CAVE, [55] = AUDIO_CAVE, [78] = AUDIO_CAVE, [86] = AUDIO_CAVE,
        [39] = AUDIO_CAVE, [112] = AUDIO_CAVE, [155] = AUDIO_CAVE, [177] = AUDIO_CAVE,
        [217] = AUDIO_CAVE,
    },
};

static bool zork1_encounter_active(unsigned room) {
    if (room == ZORK1_CYCLOPS_ROOM && z_parent(ZORK1_CYCLOPS) == room &&
        !z_attr(ZORK1_CYCLOPS, ZORK1_ATTR_INVISIBLE) && !z_global(ZORK1_CYCLOPS_PASSABLE))
        return true;
    if (room == ZORK1_TROLL_ROOM && z_parent(ZORK1_TROLL) == room && !z_attr(ZORK1_TROLL, ZORK1_ATTR_INVISIBLE) &&
        !visual_state_troll_disappeared() && !zork1_villain_unconscious(ZORK1_TROLL)) return true;
    // The Thief moves between rooms and can be concealed even when present.
    return z_parent(ZORK1_THIEF) == room && !z_attr(ZORK1_THIEF, ZORK1_ATTR_INVISIBLE) &&
           !zork1_villain_unconscious(ZORK1_THIEF);
}

TRILOGY_INTERNAL AudioTrack current_audio_track(void) {
    if (nav.screen == LAUNCHER || nav.screen == SLOT || title_achievement_screen(nav.screen)) return AUDIO_TITLE;
    if (nav.screen == FINISHED || nav.screen == FINISHED_MENU) return AUDIO_SILENCE;
    if (here.chapter == 0 && zork1_barrow_finished()) return AUDIO_SILENCE;
    if (here.chapter == 0 && here.room_object == ZORK1_LOUD_ROOM) {
        // Zork I LOUD-FLAG, GATES-OPEN, and LOW-TIDE match LOUD-ROOM-FCN.
        bool quiet = z_global(ZORK1_LOUD_ROOM_QUIET) || (!z_global(ZORK1_SLUICES_OPEN) &&
            z_global(ZORK1_RESERVOIR_DRAINED));
        return quiet ? AUDIO_SILENCE : AUDIO_LOUD_ROOM_ROAR;
    }
    if (here.dark) return AUDIO_OMINOUS;
    if (here.chapter == 0 && (here.room_object == ZORK1_RESERVOIR || here.room_object == ZORK1_RESERVOIR_SOUTH ||
        here.room_object == ZORK1_RESERVOIR_NORTH) &&
        z_global(ZORK1_RESERVOIR_DRAINED)) return AUDIO_CAVE; // The reservoir is drained.
    if (here.chapter >= CHAPTERS || !here.room_object || here.room_object >= 256) return AUDIO_SILENCE;
    if (here.chapter == 0 && zork1_encounter_active(here.room_object)) return AUDIO_ENCOUNTER;
    if (here.chapter == 1 &&
        ((here.room_object == ZORK2_POOL_ROOM && z_parent(ZORK2_POOL_OF_TEARS) != ZORK2_POOL_ROOM) ||
         (here.room_object == ZORK2_AQUARIUM_ROOM && z_parent(ZORK2_SERPENT) != ZORK2_AQUARIUM)))
        return AUDIO_CAVE; // Both rooms can lose their visible water.
    // The balloon can share a room with the player while grounded or moored.
    if (here.chapter == 1 && z_parent(chapters[here.chapter].player) == ZORK2_BALLOON &&
        balloon_flight_room(here.room_object))
        return AUDIO_BALLOON;
    uint8_t track = room_music[here.chapter][here.room_object];
    return track ? (AudioTrack)track : AUDIO_CAVE;
}

TRILOGY_INTERNAL void init_audio(void) {
    audio_init();
    AudioLevel music, effects;
    if (save_read_audio(SRAM, &music, &effects)) audio_set_levels(music, effects);
}

int main(void) {
    video_init();
    init_audio();
    save_read_achievements(SRAM, award_ledger);
    audio_set_track(AUDIO_TITLE);
    render();
    present();
    uint16_t previous = buttons();
    bool continue_filter = false, in_turn = true;
    for (;;) {
        bool notice_expired = false;
        if (!continue_filter) {
            wait_frame();
            if (award_notice_frames) notice_expired = --award_notice_frames == 0;
        }
        continue_filter = false;
        entropy_state++;
        // A quick tap can start and end while the last pass was drawing or
        // working on menus. Taps made during a turn are dropped: the screen they
        // were meant for has gone.
        uint16_t tapped = audio_take_button_taps();
        uint16_t held_keys = buttons();
        uint16_t pressed = (held_keys | (in_turn ? 0 : tapped)) & ~previous;
        in_turn = status.busy;
        bool fresh_input = pressed != 0;
        previous = held_keys;
        uint16_t repeated = repeat_dpad(held_keys);
        if (!pressed) pressed = repeated;
        bool animated = !status.busy && (nav.screen == EXPLORE || nav.screen == FINISHED) &&
                        room_visuals_animate(here.chapter, here.room_object, scene_animation_stage());
        bool filtering = story_menu_filter_active() && !menu_prefill;
        if (!status.busy && !pressed && !animated && !filtering && !notice_expired) {
            if (!held_keys) prefill_menus();
            continue;
        }
        if (pressed) menu_prefill_before_input(pressed);
        bool redraw = status.busy || pressed || animated || notice_expired;
        Screen before = nav.screen;
        unsigned previous_selection = nav.selected;
        unsigned previous_chapter = here.chapter;
        bool accepted_input = !status.busy && fresh_input;
        bool feedback = false;
        if (!status.busy) {
            if (!fresh_input && repeated) handle_input(repeated);
            else feedback = update(pressed);
        }
        if (status.busy) {
            in_turn = true;
            complete_turn();
        }
        if (!status.busy) {
            audio_set_track(current_audio_track());
            bool menu_moved = before == nav.screen &&
                ((nav.screen == LAUNCHER && here.chapter != previous_chapter) ||
                 (nav.screen != EXPLORE && nav.selected != previous_selection));
            if (accepted_input && !feedback && (pressed & (KEY_A | KEY_B))) audio_confirm();
            else if (accepted_input && !feedback && (pressed & (KEY_UP | KEY_DOWN | KEY_LEFT | KEY_RIGHT)) &&
                     (before != nav.screen || menu_moved)) audio_move();
        }
        // A press that did not open the prepared menu leaves nothing behind.
        if (menu_prefill && !menu_prefill_screen()) cancel_menu_filter();
        bool drawer_changed = !menu_prefill && step_primary_menu_filter();
        if (redraw) render();
        else if (drawer_changed) draw_drawer();
        else {
            // The display is unchanged. Let the next batch start after the
            // next input poll without waiting for another VBlank.
            continue_filter = nav.screen == VERBS && menu_filter_running && !held_keys;
            continue;
        }
        present();
    }
}
