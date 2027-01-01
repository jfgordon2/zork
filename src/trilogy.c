#include "achievements.h"
#include "audio.h"
#include "difficulty.h"
#include "hints.h"
#include "interaction.h"
#include "room_visuals.h"
#include "ui/theme.h"
#include "ui/control_tips.h"
#include "ui/achievements_view.h"
#include "ui/hints_view.h"
#include "ui/pause_menu.h"
#include "ui/paths.h"
#include "ui/pickers.h"
#include "ui/room_view.h"
#include "ui/route_warnings.h"
#include "ui/settings.h"
#include "ui/widgets.h"
#include "save.h"
#include "story/chapter_rules.h"
#include "story/sounds.h"
#include "story_pages.h"
#include "iwram.h"
#include "transcript.h"
#include "transcript_codec.h"
#include "travel_rules.h"
#include "trilogy_internal.h"
#include "ui/map_view.h"
#include "route_guidance.h"
#include "ui/ui_state.h"
#include "visual_state.h"
#include "profile.h"
#include "qa_hooks.h"
#include "timers.h"
#include "world_map.h"

TRILOGY_INTERNAL void reset_run_state(bool clear_text);
TRILOGY_INTERNAL AudioTrack current_audio_track(void);
TRILOGY_INTERNAL bool object_is_carried(unsigned object);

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

static MenuCursor pause_origin;
static unsigned dead_end_choice;
static unsigned save_notice_frames;
typedef enum { GAME_SAVED, GAME_RESTORED, SAVE_FAILED } SaveNotice;
static SaveNotice save_notice;

static void show_save_notice(SaveNotice notice) {
    save_notice = notice;
    save_notice_frames = notice == SAVE_FAILED ? 180 : 90;
}

static MenuCursor object_origin, room_menu_origin, category_origin, argument_origin, speech_origin;
static bool verb_is_bag;
TRILOGY_INTERNAL bool has_progress;
static bool restored_snapshot;
// Dead ends: the story's record of the run, the ones already shown, the one
// showing, and the move count when the chapter was last saved or restored.
static uint64_t dead_end_seen, dead_end_alerted;
static const char *dead_end_save_detail(void);
TRILOGY_INTERNAL const char *dead_end_reason;
static unsigned saved_moves;
static bool saved_moves_known;
// Whether this run, and the one last saved or restored, are known to be lost.
static bool run_lost, saved_run_lost;
// Which chapter's achievement list is open, and whether the launcher opened it.
static unsigned entropy_state;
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
TRILOGY_INTERNAL MenuFilterKey menu_filter_key;
static void cancel_menu_filter(void) {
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
static unsigned category_row;
TRILOGY_INTERNAL Keyboard keyboard;
// Enter command and the spoken-line keyboard never overlap, so they share one dictionary index.
static uint16_t dictionary_words[SPEECH_WORDS_MAX];
TRILOGY_INTERNAL Dial dial;

TRILOGY_INTERNAL unsigned page_before_review;
TRILOGY_INTERNAL char pending_command[COMMAND_SIZE];

TRILOGY_INTERNAL const RoomOption room_options[] = {
    {"Paths", PATHS, NULL}, {"Nearby objects", NEARBY, NULL},
    {"Speak...", SPEAK, NULL}, {"Enter command...", COMMAND, NULL},
    {"Score", EXPLORE, "score"},
    {"Wait", EXPLORE, "wait"}, {"Look", EXPLORE, "look"}, {"Check health", EXPLORE, "diagnose"},
    {"Take all", EXPLORE, "take all"}, {"Drop all", EXPLORE, "drop all"},
    {"Pray", EXPLORE, "pray"}, {"Launch", EXPLORE, "launch"}, {"Dive", EXPLORE, "dive"},
    {"Listen", EXPLORE, "listen"}, {"Other actions...", OTHER_ACTIONS, NULL}
};
_Static_assert(sizeof room_options / sizeof room_options[0] == ROOM_OPTION_COUNT, "room_options count");

// Commands that name nothing and mostly earn a joke, but stay within reach of
// the menus. Jump is no joke on a cliff.
TRILOGY_INTERNAL const OtherAction other_actions[] = {
    {"Jump", "jump"}, {"Swim", "swim"}, {"Pray", "pray"}, {"Stay here", "stay"}, {"Yell", "yell"},
    {"Curse", "curse"}, {"Mumble", "mumble"}, {"Chant", "chant"}, {"Make a wish", "wish"}, {"Repent", "repent"},
    {"Say Xyzzy", "xyzzy"}, {"Say Zork", "zork"}, {"Say Frobozz", "frobozz"}, {"Launch", "launch"}
};
_Static_assert(sizeof other_actions / sizeof other_actions[0] == OTHER_ACTION_COUNT, "other_actions count");

// Room actions lists an option only where it can do something. Take all needs
// something in view to take and Drop all something carried. Pray, Launch and Dive
// otherwise only give the story's stock reply, so they appear only where the
// story moves the player: the altar, the river bank in the boat, and Zork III's
// lake. Other actions and command words still offer them anywhere.
static bool room_option_offered(unsigned option) {
    const char *command = room_options[option].command;
    if (!command) return true;
    if (text_equal(command, "drop all")) return carried.count != 0;
    if (text_equal(command, "take all")) {
        for (unsigned i = 0; i < here.nearby.count; i++) {
            unsigned id = here.nearby.id[i];
            if (z_attr(id, ATTR_PORTABLE) && !object_is_carried(id)) return true;
        }
        return false;
    }
    if (text_equal(command, "dive")) return here.room_object && here.room_object == dive_room(here.chapter);
    if (text_equal(command, "pray") || text_equal(command, "launch")) {
        const char *exit_command = NULL;
        if (!command_exit(here.chapter, here.room_object, NULL, &exit_command) ||
            !text_equal(exit_command, command)) return false;
        // The boat launches only with the player aboard.
        return text_equal(command, "pray") || z_parent(chapters[here.chapter].player) != here.room_object;
    }
    return true;
}

// The room_options index shown on a Room actions row, or ROOM_OPTION_COUNT.
TRILOGY_INTERNAL unsigned room_option_at(unsigned row) {
    for (unsigned option = 0; option < ROOM_OPTION_COUNT; option++)
        if (room_option_offered(option) && !row--) return option;
    return ROOM_OPTION_COUNT;
}

static unsigned room_option_count(void) {
    unsigned count = 0;
    for (unsigned option = 0; option < ROOM_OPTION_COUNT; option++) count += room_option_offered(option);
    return count;
}
TRILOGY_INTERNAL const SpeechOption speech_options[] = {
    {"Say...", WORDS_SAY, NULL}, {"Answer...", WORDS_ANSWER, NULL}, {"Greet...", WORDS_GREET, NULL},
    {"Yes", WORDS_SAY, "yes"}, {"No", WORDS_SAY, "no"}
};
_Static_assert(sizeof speech_options / sizeof speech_options[0] == SPEECH_OPTION_COUNT, "speech_options count");
// More actions lists only the groups that have an action for the object.
static const struct { const char *name; ActionGroup group; } all_groups[] = {
    {"Handle", HANDLE}, {"Use", USE}, {"Combine", COMBINE}, {"Use a tool", TOOLS}, {"Inspect", INSPECT},
    {"Movement", MOVE}
};
static const char *category_options[sizeof all_groups / sizeof *all_groups];
TRILOGY_INTERNAL ActionGroup groups[sizeof all_groups / sizeof *all_groups];
static unsigned group_count;

static const char *const slot_options[] = {"Continue saved game", "New game", "How to play"};
enum { SLOT_CONTINUE, SLOT_NEW_GAME, SLOT_HOW_TO_PLAY, SLOT_ROWS = sizeof slot_options / sizeof *slot_options };
// The How to play screen opened from New game, where A starts the story.
static bool how_to_play_begins;
static unsigned how_to_play_page;
enum { HOW_TO_PLAY_PAGES = 3 };
// Set when the story is about to print its opening credits, which How to play
// shows instead: a story starting a new game, or its own restart.
static bool drop_opening_banner;
static const char *const return_options[] = {"Keep playing", "Return to trilogy"};
static const char *const restore_options[] = {"Keep playing", "Restore saved game"};
static const char *const save_options[] = {"Keep earlier save", "Replace with this game"};

TRILOGY_INTERNAL void text_reset(void) {
    show_room_text = false;
    room_text_page = 0;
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
    control_tips_reset();
    save_notice_frames = 0;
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
    world.notes = 0;
    world.objectives_found = world.objectives_done = 0;
    world.clues_read = world.trips_made = 0;
    for (unsigned i = 0; i < ITEM_ROOM_COUNT; i++) world.last_seen_item_room[i] = 0;
    for (unsigned i = 0; i < ROOM_ATTENTION_BYTES; i++) room_attention[i] = 0;
    room_attention_turns = 0;
    status.hint_nudge = false;
    dead_end_seen = dead_end_alerted = 0;
    saved_moves_known = run_lost = saved_run_lost = false;
    visual_state_reset();
}

// Notes every dead end the run is in now, so only new ones are shown.
static void accept_dead_ends(void) {
    const ChapterRules *rules = &chapter_rules[here.chapter];
    if (!rules->dead_end) return;
    uint64_t kind = 0;
    for (unsigned i = 0; i < 64 && rules->dead_end(&dead_end_seen, dead_end_alerted, &kind); i++) {
        dead_end_alerted |= kind;
        run_lost = true;
    }
}

static void open_dead_end(void) {
    nav.screen = DEAD_END;
    nav.selected = save_exists(SRAM, here.chapter) ? DEAD_END_RESTORE : DEAD_END_RESTART;
}

// Shows a dead end the last command made, if there is one.
static bool show_dead_end(void) {
    const ChapterRules *rules = &chapter_rules[here.chapter];
    uint64_t kind = 0;
    const char *reason = rules->dead_end ? rules->dead_end(&dead_end_seen, dead_end_alerted, &kind) : NULL;
    if (!reason) return false;
    // One command can make several; the first one shown covers them all. The
    // rest may be named in the same buffer, so the first is copied.
    static char first[48];
    first[0] = 0;
    append_text(first, sizeof first, reason);
    dead_end_reason = first;
    run_lost = true;
    dead_end_alerted |= kind;
    accept_dead_ends();
    // The alert covers the reply, so a death is read first.
    if (text_has(response, "You have died")) nav.screen = DEATH_REPLY;
    else open_dead_end();
    return true;
}

// The story's own restart opcode has already reset the VM; clear the port's
// map, route, transcript, and visual state without discarding this turn's text.
TRILOGY_INTERNAL void story_restarted(void) {
    audio_clear_effects();
    reset_run_state(false);
    drop_opening_banner = true;
}

static void transcript_load_saved(unsigned size, bool trimmed) {
    transcript_log_load(size, trimmed);
    show_room_text = false;
    pending_command[0] = 0;
}

static void transcript_record_entry(uint8_t room_marker) {
    transcript_log_record(pending_command, response, room_marker);
    reply_command[0] = 0;
    append_text(reply_command, sizeof(reply_command), pending_command);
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
    visual_qa_abort();
#else
    extern void _start(void) __attribute__((noreturn));
    _start();
#endif
}

static uint32_t entropy(void) { return (entropy_state * 747796405u) ^ 29429773u; }
// Everything Save game keeps beside the story itself.
TRILOGY_INTERNAL RunState current_run(void) {
    return (RunState){
        .seen = world.visited, .graph = &graph, .puzzle_map = &world.puzzle_map,
        .transcript = (uint8_t *)transcript, .transcript_size = transcript_used,
        .transcript_trimmed = transcript_trimmed,
        .attempt = award_attempt, .route_destination = route_destination, .notes = world.notes,
        .objectives_found = world.objectives_found, .objectives_done = world.objectives_done,
        .clues_read = world.clues_read, .trips_made = world.trips_made, .item_rooms = world.last_seen_item_room,
        .room_attention = room_attention,
    };
}
TRILOGY_INTERNAL bool write_progress(void) {
    RunState run = current_run();
    bool ok = save_write(SRAM, here.chapter, &run);
    if (ok) {
        has_progress = true;
        saved_moves = z_global(Z_GLOBAL_MOVES);
        saved_moves_known = true;
        saved_run_lost = run_lost;
    }
    return ok;
}

// Whether saving would put a run that can't be won over one not known to be lost.
static bool save_replaces_good_run(void) { return run_lost && saved_moves_known && !saved_run_lost; }

// Whether saving would lose something: the chapter has a save that this run
// neither made nor came from, or this run has since been lost.
static bool save_needs_confirming(void) {
    return save_exists(SRAM, here.chapter) && (!saved_moves_known || save_replaces_good_run());
}

// The story's own SAVE. A bare "save" asks before it gets here; one inside a
// longer command cannot ask, so it fails rather than replace a save unasked.
static bool story_save(void) {
    return !save_needs_confirming() && write_progress();
}

TRILOGY_INTERNAL bool restore_progress(void) {
    RunState run = {
        .seen = world.visited, .graph = &graph, .puzzle_map = &world.puzzle_map,
        .transcript = (uint8_t *)transcript, .transcript_capacity = sizeof(transcript),
        .item_rooms = world.last_seen_item_room, .room_attention = room_attention,
    };
    bool ok = save_read(SRAM, here.chapter, &run);
    if (ok) {
        award_attempt = run.attempt;
        world.notes = run.notes;
        world.objectives_found = run.objectives_found;
        world.objectives_done = run.objectives_done;
        world.clues_read = run.clues_read;
        world.trips_made = run.trips_made;
        transcript_load_saved(run.transcript_size, run.transcript_trimmed);
    }
    room_attention_turns = 0;
    if (ok) {
        award_notice_frames = 0;
        route_destination = run.route_destination;
        world_route_len = 0;
        saved_moves = z_global(Z_GLOBAL_MOVES);
        saved_moves_known = true;
        dead_end_seen = dead_end_alerted = 0;
        run_lost = saved_run_lost;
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
        text_reset();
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

TRILOGY_INTERNAL const ZPlatform io = {story_text, fatal_error, entropy, story_save, restore_progress,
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
    bool can_reveal = !moved && !restored_snapshot && !here.dark;
    here.room_object = room;
    here.dark = story_dark(here.chapter);
    z_name(room, here.room_name, sizeof(here.room_name));
    if (!*here.room_name) append_text(here.room_name, sizeof(here.room_name), chapters[here.chapter].title);
    // A restored snapshot carries its surveyed Royal Puzzle diagram alongside
    // the VM state. Only discard the cache after ordinary travel between rooms.
    if (moved && !restored_snapshot) world.puzzle_map.valid = false;
    restored_snapshot = false;
    if (room && room == chapter_rules[here.chapter].puzzle_room)
        puzzle_map_update(&world.puzzle_map, response, &response_size);
    if (!here.dark && room && room < 256) world.visited[room >> 3] |= 1u << (room & 7);
    update_hint_nudge();
    unsigned old = focus < here.nearby.count ? here.nearby.id[focus] : 0;
    Targets previous_carried = carried, previous_nearby = here.nearby;
    story_targets(here.chapter, &here.nearby, &carried);
    remember_room_items(room, &previous_carried, !moved && text_has(response, "Dropped."));
    unsigned dropped_focus = story_focus_dropped_item(&previous_carried, room, &here.nearby);
    if (!moved && dropped_focus < here.nearby.count) {
        focus = dropped_focus;
        return;
    }
    focus = here.nearby.count;
    if (can_reveal && !here.dark && focus_revealed_objects(&previous_nearby)) return;
    if (!moved && old) {
        for (unsigned i = 0; i < here.nearby.count; i++) if (here.nearby.id[i] == old) focus = i;
        if (focus == here.nearby.count && here.nearby.count) focus = 0;
    }
}

TRILOGY_INTERNAL void start_chapter_story(const uint8_t *story, size_t size, const ZPlatform *platform) {
    z_start(story, size, platform);
    z_set_difficulty(save_read_difficulty(SRAM));
    drop_opening_banner = true;
    dead_end_seen = dead_end_alerted = 0;
    saved_moves_known = run_lost = saved_run_lost = false;
}

static void begin_story(bool restore) {
    audio_clear_effects();
    reset_run_state(true);
    const Chapter *data = &chapters[here.chapter];
    start_chapter_story(data->story, (size_t)(data->end - data->story), &io);
    has_progress = restore && restore_progress();
    if (restore && !has_progress) set_response("Save could not be read. A new game is starting.\n\n");
    // A restored game replaces the opening reply, credits and all.
    drop_opening_banner = !has_progress;
    status.busy = true;
}

static bool progress_before_command;
static uint8_t sound_state_before[32];
static bool latch_command;

static const StorySounds *story_sounds(void) { return chapter_rules[here.chapter].sounds; }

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
    story_sounds()->before_turn(here.room_object);
    for (unsigned i = 0; i < sizeof(sound_state_before); i++) sound_state_before[i] = 0;
    if (latch_command) {
        for (unsigned id = 1, count = z_object_count(); id <= count && id < 256; id++)
            if (z_attr(id, ATTR_OPEN)) sound_state_before[id >> 3] |= 1u << (id & 7);
    } else {
        for (unsigned id = z_child(chapters[here.chapter].player); id; id = z_sibling(id))
            sound_state_before[id >> 3] |= 1u << (id & 7);
    }
}

// The first reading of a story's book; a saved note marks each book read.
static AudioCue first_book_cue(const SoundTurn *turn) {
    unsigned note = 0;
    AudioCue cue = story_sounds()->book(turn, &note);
    if (cue == AUDIO_CUE_NONE || (world.notes & note)) return AUDIO_CUE_NONE;
    world.notes |= note;
    return cue;
}

// The sound effect for a finished command. The story's own cues come first at
// each phase (story/sounds.h); the rest are the same in every story.
// The story's reply to switching its lantern: "The brass lantern is now on." in
// Zork I, "The lamp is now off." in the others.
static bool lantern_switched(const char *reply) {
    if (!text_has(reply, " is now o")) return false;
    char name[Z_NAME_MAX], on[Z_NAME_MAX + 20] = "The ", off[Z_NAME_MAX + 20] = "The ";
    z_name(chapter_rules[here.chapter].lantern, name, sizeof(name));
    append_text(on, sizeof(on), name);
    append_text(off, sizeof(off), name);
    append_text(on, sizeof(on), " is now on.");
    append_text(off, sizeof(off), " is now off.");
    return text_has(reply, on) || text_has(reply, off);
}

static AudioCue committed_story_cue(unsigned after, unsigned events, bool found_cyclops_clue, bool heard_spell) {
    if (!turn_room) return AUDIO_CUE_NONE; // Startup and restore have no submitted turn.
    const StorySounds *sounds = story_sounds();
    SoundTurn turn = {
        .events = events, .before = turn_room, .after = after, .command = pending_command, .response = response,
        .marked_before = sound_state_before, .visited = world.visited, .nearby = &here.nearby,
    };
    AudioCue cue;
    if (sounds->cue(CUE_OPENING, &turn, &cue)) return cue;
    if (events & TURN_DEATH) return AUDIO_CUE_DEATH;
    if (sounds->cue(CUE_EVENTS, &turn, &cue)) return cue;
    if (text_has(response, "One of the matches starts to burn.")) return AUDIO_CUE_MATCH;
    if (lantern_switched(response)) return AUDIO_CUE_LAMP;
    if (sounds->cue(CUE_LATE, &turn, &cue)) return cue;
    if (found_cyclops_clue) return AUDIO_CUE_BOOK;
    if (heard_spell) return AUDIO_CUE_SPELL;
    AudioCue book = first_book_cue(&turn);
    if (book != AUDIO_CUE_NONE) return book;
    if (latch_command) {
        if (after != turn_room) return AUDIO_CUE_NONE;
        if (sounds->cue(CUE_LATCH, &turn, &cue)) return cue;
        for (unsigned id = 1, count = z_object_count(); id <= count && id < 256; id++)
            if (z_attr(id, ATTR_OPEN) != sound_marked(&turn, id)) return AUDIO_CUE_LATCH;
        return AUDIO_CUE_NONE;
    }
    if (sounds->cue(CUE_CARRIED, &turn, &cue)) return cue;
    unsigned player = chapters[here.chapter].player;
    AudioCue pickup = AUDIO_CUE_NONE;
    for (unsigned id = z_child(player); id; id = z_sibling(id)) {
        if (sound_marked(&turn, id)) continue;
        AudioCue special = sounds->pickup(id, &turn);
        if (special != AUDIO_CUE_NONE) return special;
        pickup = AUDIO_CUE_PICKUP;
    }
    if (pickup == AUDIO_CUE_NONE && text_has(response, "Dropped.")) {
        for (unsigned id = 1, count = z_object_count(); id <= count && id < 256; id++)
            if (sound_marked(&turn, id) && z_parent(id) != player) return AUDIO_CUE_DROP;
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
    // The transcript keeps the player's own words; the story gets the ones it takes.
    char alias[COMMAND_SIZE];
    bool (*command_alias)(const char *, char *, unsigned) = chapter_rules[here.chapter].command_alias;
    const char *submitted = command_alias && command_alias(line, alias, sizeof alias) ? alias : line;
    if (!z_submit_player_command(submitted)) {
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
    // Any command sent from Enter command, typed or picked from its word list,
    // costs Controller in Hand. The menus alone can win each chapter.
    if (nav.screen == COMMAND) award_attempt |= ATTEMPT_TYPED_COMMAND;
    unsigned parent = z_parent(chapters[here.chapter].player);
    turn_container = (uint8_t)parent;
    award_before_turn(here.chapter, parent);
    capture_sound_state(submitted);
    unsigned swim = swim_direction(here.chapter, here.room_object);
    if (swim != GRAPH_DIR_OTHER && text_equal(line, swim_command(here.chapter))) {
        travel_room = here.room_object;
        travel_direction = swim;
    }
    unsigned direction_property = z_submitted_direction_property();
    for (unsigned i = 0; !travel_room && i < GRAPH_DIR_OTHER; i++) {
        // The shore's bare compass command gives instructions. Only an
        // explicit swim can establish or block this edge.
        if (i != swim && direction_property == path_properties[i] &&
            !instruction_exit(here.chapter, here.room_object, i)) {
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

static unsigned infer_move_direction(unsigned from, unsigned to) {
    for (unsigned i = 0; i < GRAPH_DIR_OTHER; i++) {
        if (known_travel_destination(here.chapter, from, i) == to) return i;
    }
    return GRAPH_DIR_OTHER;
}

static void record_room_arrival(unsigned after, unsigned events) {
    unsigned direction = travel_room ? travel_direction : infer_move_direction(turn_room, after);
    unsigned expected = direction < GRAPH_DIR_OTHER ? fixed_exit_destination(turn_room, direction) : 0;
    unsigned kind = arrival_kind(here.chapter, turn_room, after, response, events);
    if (kind == ARRIVAL_RETURNED) {
        world_graph_record_transfer(&graph, turn_room, after);
    } else if (kind == ARRIVAL_FORCED || (events & (TURN_BAT_CARRY | TURN_DEATH | TURN_REVIVAL | TURN_WRECK)) ||
               text_has(response, "You can't go that way.")) {
        world_graph_record(&graph, turn_room, GRAPH_DIR_OTHER, after);
    } else if (kind == ARRIVAL_CARRIED || movable_container(here.chapter, turn_container) ||
               movable_container(here.chapter, z_parent(chapters[here.chapter].player))) {
        world_graph_record_transfer(&graph, turn_room, after);
    } else {
        // A room's timed event can fire after a directional command. Keep the
        // arrival, but do not invent a compass exit to the event's destination.
        unsigned hatch = hatch_direction(here.chapter, turn_room, after);
        if (hatch != GRAPH_DIR_OTHER) direction = hatch;
        else if (expected && expected != after && !spinning_room(here.chapter, turn_room) &&
                 !angled_room_number(here.chapter, turn_room))
            direction = GRAPH_DIR_OTHER;
        world_graph_record(&graph, turn_room, canonical_traversal_direction(here.chapter, turn_room, direction, after), after);
    }
    unsigned shut = exit_shut_behind(here.chapter, turn_room, after);
    if (shut != GRAPH_DIR_OTHER) world_graph_blocked(&graph, after, shut);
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
    const ChapterRules *rules = &chapter_rules[here.chapter];
    bool found_cyclops_clue = rules->clue_found && rules->clue_found(response);
    uint16_t known_spells = rules->known_spells ? rules->known_spells() : 0;
    if (rules->learn_spells) rules->learn_spells(response);
    unsigned after = z_global(Z_GLOBAL_LOCATION);
    bool restore_completed = restored_snapshot;
    bool arrived = !restore_completed && after != here.room_object;
    bool looked = result == Z_PROMPT && turn_room && turn_room_look && !restore_completed;
    bool was_dark = here.dark;
    bool restore_failed = !turn_room && text_has(response, "Save could not be read. A new game is starting.");
    unsigned events = rules->turn_events(turn_room, after, response);
    if (text_has(response, "You have died")) events |= TURN_DEATH;
    AudioCue cue = committed_story_cue(after, events, found_cyclops_clue,
                                      rules->known_spells && known_spells != rules->known_spells());
    AwardTurn award_turn = {
        .chapter = here.chapter, .before = turn_room, .after = after, .response = response,
        .previous_spells = known_spells,
        .victory = turn_room && (events & TURN_VICTORY), .restored = restored_snapshot, .latch_command = latch_command,
        .carried_before = sound_state_before,
    };
    if (award_story_turn(&award_turn, world.visited, &world.notes)) save_write_achievements(SRAM, award_ledger);
    if (cue == AUDIO_CUE_NONE && turn_room && rules->glowing_sword &&
        text_has(response, "Your sword has begun to glow very brightly."))
        cue = AUDIO_CUE_SWORD_GLOW;
    // The Royal Puzzle's steps and ladder attempts depend on the grid square.
    // Only an actual arrival can establish an edge into or out of that room.
    if (turn_room && after != turn_room) {
        // The room the player came into this turn's room from, before this move replaces it.
        unsigned entered_from = graph.last_to == turn_room ? graph.last_from : 0;
        if (!restore_completed && !(events & TURN_DEATH))
            trip_log_record(here.chapter, entered_from, turn_room, after, &world.trips_made);
        record_room_arrival(after, events);
    } else if (travel_room && travel_room != rules->puzzle_room &&
               !moving_room(here.chapter, travel_room) && !movable_container(here.chapter, turn_container)) {
        world_graph_blocked(&graph, travel_room, travel_direction);
    }
    unsigned came_from = turn_room;
    travel_room = turn_room = 0;
    if (result == Z_PROMPT && !restore_completed) note_room_attention(after, arrived);
    refresh_scope();
    // Objectives stay marked once found or done; this turn's room counts as seen.
    // A clue read this turn is kept as a note, and may show its objective.
    objective_notes_read(here.chapter, response, &world.clues_read, &world.objectives_found);
    objectives_update(NULL, here.chapter, here.room_object, came_from, world.visited, &world.objectives_found,
                      &world.objectives_done);
    if (route_destination) refresh_route_guidance();
    if (drop_opening_banner) story_pages_drop_banner();
    drop_opening_banner = false;
    response_is_reading = command_reads(pending_command);
    text_pages();
    if (result == Z_ENDED) nav.screen = FINISHED;
    status.finished_prompt = text_has(response, "Would you like to restart the game from the beginning");
    status.successful_ending = status.finished_prompt && (events & TURN_VICTORY);
    if (status.finished_prompt) {
        remove_finished_parser_prompt();
        nav.screen = FINISHED;
    }
    bool dead_end = false;
    if (restore_completed || !came_from) {
        accept_dead_ends();
        if (restore_completed) saved_run_lost = run_lost;
    }
    else if (result == Z_PROMPT && nav.screen != FINISHED) dead_end = show_dead_end();
    uint8_t room_marker = 0;
    if (arrived || (looked && response_size && nav.screen != FINISHED))
        room_marker = TRANSCRIPT_ROOM_ENTRY;
    else if (result == Z_PROMPT && nav.screen != FINISHED && !restore_completed && (!here.dark || !was_dark)) {
        uint8_t automatic = here.dark ? TRANSCRIPT_ROOM_DARKNESS : TRANSCRIPT_ROOM_DESCRIPTION;
        if (transcript_room_heading(response, automatic, here.room_name)) room_marker = automatic;
    }
    transcript_record_entry(room_marker);
    if (restore_completed) {
        // A prompt snapshot emits no new reply. Display the saved one without
        // processing it as a new turn or duplicating it in the story log.
        if (!response_size) {
            transcript_last_command(reply_command, sizeof(reply_command));
            const char *reply = transcript_last_reply();
            if (!*reply || text_equal(reply, "Saved game restored.")) {
                reply = room_entry_text();
                reply_command[0] = 0;
            }
            unsigned length = 0;
            while (reply[length]) length++;
            story_pages_append(reply, length);
            text_pages();
        }
        show_save_notice(GAME_RESTORED);
    }
    if (cue != AUDIO_CUE_NONE) {
        audio_set_track(current_audio_track());
        audio_play_story_cue(cue);
    } else if (dead_end && nav.screen == DEAD_END) {
        audio_set_track(current_audio_track());
        audio_play_ui_cue(AUDIO_CUE_ERROR);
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
    if (nav.screen == PATHS) {
        FootHint paths[] = {
            {KEY_UP | KEY_DOWN, "Choose", DIM_IF(count < 2, KEY_UP | KEY_DOWN)},
            {KEY_A, "Go", DIM_IF(!count, KEY_A)}, {KEY_SELECT, "Map", 0}, {KEY_B, "Back", 0},
            {KEY_L | KEY_R, "Page", 0},
        };
        footer_hints(paths, paged ? 5 : 4);
        return;
    }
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
    const ChapterRules *rules = &chapter_rules[here.chapter];
    uint16_t learned = rules->known_spells ? rules->known_spells() : 0;
    for (unsigned i = 0; i < rules->spell_count; i++) {
        if (!(learned & (1u << i))) continue;
        if (!row) return rules->spell_names[i];
        row--;
    }
    return NULL;
}

TRILOGY_INTERNAL unsigned list_count(void) {
    switch (nav.screen) {
        case SLOT: return SLOT_ROWS;
        case BAG: return carried.count;
        case NEARBY: return here.nearby.count;
        case VERBS:
        case GROUP:
        case ORDERS_MENU: return action_count;
        case CATEGORIES: return group_count;
        case SECOND_OBJECT: return second.count;
        case HEADING: return heading_count;
        case SPEAK: return sizeof(speech_options) / sizeof(speech_options[0]) +
                           (learned_spell_at(0) != NULL);
        case LEARNED_SPELLS: {
            unsigned count = 0;
            while (learned_spell_at(count)) count++;
            return count;
        }
        case ROOM_ACTIONS: return room_option_count();
        case OTHER_ACTIONS: return OTHER_ACTION_COUNT;
        case PATHS: return path_count;
        case PAUSE: return PAUSE_OPTION_COUNT;
        case AUDIO_SETTINGS: return 2;
        case DESCRIPTION_SETTINGS: return DESCRIPTION_COUNT;
        case DIFFICULTY_SETTINGS: return DIFFICULTY_COUNT;
        case HINT_HOME: return HINT_HOME_COUNT;
        case HINT_BROWSER: return hint_browser_count();
        case OBJECTIVES: return story_objectives_list()->count;
        case RETURN_CONFIRM: return 2;
        case DEAD_END_CONFIRM:
        case SAVE_CONFIRM:
        case RESTORE_CONFIRM: return 2;
        default: return 0;
    }
}

// Light sources that burn down show what is left beside their weight: a bar
// for the lantern and candles (gold while lit) and a count for the matches.

// Segments to fill, rounding up so any light left shows at least one.
TRILOGY_INTERNAL unsigned light_meter_segments(unsigned remaining, unsigned full) {
    unsigned filled = 0;
    while (filled < LIGHT_METER_SEGMENTS && remaining * LIGHT_METER_SEGMENTS > filled * full) filled++;
    return filled;
}

static void draw_light_meter(unsigned id, int y) {
    if (!id) return;
    const ChapterRules *rules = &chapter_rules[here.chapter];
    if (id == rules->matchbook) {
        char text[12];
        number(text, matches_remaining(here.chapter));
        append_text(text, sizeof text, " left");
        label(LIGHT_METER_RIGHT - label_width(text), y, text, UI_DIM);
        return;
    }
    unsigned remaining, full;
    if (id == rules->lantern) {
        remaining = z_lantern_turns_remaining();
        full = rules->lantern_turns;
    } else if (id == rules->candles) {
        remaining = candle_turns_remaining(here.chapter);
        full = rules->candle_turns;
    } else return;
    unsigned filled = light_meter_segments(remaining, full);
    Color lit = z_attr(id, ATTR_LIT) ? UI_GOLD : UI_PAPER;
    int x = LIGHT_METER_RIGHT - LIGHT_METER_SEGMENTS * 4 + 1;
    for (unsigned i = 0; i < LIGHT_METER_SEGMENTS; i++)
        fill(x + (int)i * 4, y + 1, 3, 5, i < filled ? lit : UI_LINE);
}

static void copy_without_dots(char out[Z_NAME_MAX], const char *name) {
    out[0] = 0;
    append_text(out, Z_NAME_MAX, name);
    unsigned n = 0;
    while (out[n]) n++;
    while (n && out[n - 1] == '.') out[--n] = 0;
}

// The command the open menu is building, for its title. Words come from the
// highlighted row, so the title follows the cursor. Kept static: it is too
// large for the render path's stack.
static MenuSentence sentence;

static void sentence_part(char out[SENTENCE_PART], const char *text, unsigned length) {
    unsigned i = 0;
    for (; i < length && i + 1 < SENTENCE_PART && text[i]; i++) out[i] = text[i];
    out[i] = 0;
}

static bool finish_sentence(void) {
    char *first = sentence.before[0] ? sentence.before : sentence.live;
    if (*first >= 'a' && *first <= 'z') *first -= 'a' - 'A';
    return true;
}

// The open menu is still being worked out, with rows that may yet come or go.
static bool menu_unsettled(void) { return menu_filter_running && !story_menu_filter_previewed(); }

// The held item an order names before where it goes, once picked.
static unsigned order_item;
static unsigned order_item_row;

static bool build_menu_sentence(void) {
    char noun[Z_NAME_MAX], line[COMMAND_SIZE];
    Action action = pending_action;
    sentence.before[0] = sentence.live[0] = sentence.after[0] = 0;
    sentence.open = false;
    if (menu_unsettled()) return false;
    story_parser_noun(order_item ? order_item : action_object, noun);
    switch (nav.screen) {
        case VERBS:
        case GROUP:
        case ORDERS_MENU:
            action = action_list[nav.selected];
            if (action.kind == SHOW_CATEGORIES) return false;
            if (action.kind == SHOW_ORDERS) {
                // "Robot, ..." before an order is chosen.
                sentence_part(sentence.before, noun, SENTENCE_PART);
                append_text(sentence.before, SENTENCE_PART, ", ");
                sentence.open = true;
                return finish_sentence();
            }
            if (action.kind == DO_OBJECT || action.kind == DO_LITERAL) {
                if (!raw_action_command(action, noun, NULL, line)) return false;
                sentence_part(sentence.live, line, COMMAND_SIZE);
                return finish_sentence();
            }
            // The row opens a picker; its choice is the gap.
            sentence.open = true;
            break;
        case SECOND_OBJECT: story_parser_noun(second.id[nav.selected], sentence.live); break;
        case HEADING:
            sentence_part(sentence.live, path_names[heading_options[nav.selected]], SENTENCE_PART);
            for (char *c = sentence.live; *c; c++) if (*c >= 'A' && *c <= 'Z') *c += 'a' - 'A';
            break;
        case DIAL: number(sentence.live, (int)dial_value(&dial)); break;
        default: return false;
    }
    // Split the command where the chosen value goes, as the story will receive it.
    // An order's held item is chosen first, so it is the gap until then.
    bool item_gap = order_names_held_item(action) && !order_item;
    if (!raw_action_command(action, item_gap ? "\x01" : noun, item_gap ? NULL : "\x01", line)) return false;
    unsigned gap = 0;
    while (line[gap] && line[gap] != 1) gap++;
    if (!line[gap]) return false;
    sentence_part(sentence.before, line, gap);
    sentence_part(sentence.after, line + gap + 1, COMMAND_SIZE);
    return finish_sentence();
}

static void draw_drawer(void) {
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
            if (menu_unsettled()) append_text(object, sizeof(object), " ...");
            title_text = object;
            break;
        case GROUP: story_name(here.chapter, action_object, object); title_text = object; break;
        case CATEGORIES: title_text = "More actions"; break;
        case ORDERS_MENU: title_text = "Give an order"; break;
        case SECOND_OBJECT:
        case HEADING:
            copy_without_dots(object, pending_action.name);
            title_text = object;
            break;
        case SPEAK: title_text = "Speak"; break;
        case LEARNED_SPELLS: title_text = "Learned spells"; break;
        case OTHER_ACTIONS: title_text = "Other actions"; break;
        case ROOM_ACTIONS: title_text = "Room actions"; break;
        case PATHS: title_text = "Paths"; break;
        case RETURN_CONFIRM: title_text = "Leave this game?"; break;
        case DEAD_END_CONFIRM: title_text = dead_end_choice == DEAD_END_RESTART ?
            "Restart and lose unsaved progress?" : "Restore and lose unsaved progress?"; break;
        case SAVE_CONFIRM: title_text = save_replaces_good_run() ?
            "Run can't be won. Replace your save?" : "Replace your earlier save?"; break;
        case RESTORE_CONFIRM: title_text = "Lose unsaved progress?"; break;
        default: break;
    }
    bool spoken = build_menu_sentence() && menu_sentence_width(&sentence) <= 208;
    drawer_frame(spoken ? "" : title_text, count, first);
    if (spoken) draw_menu_sentence(8, TEXT_Y + 3, &sentence);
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
            case HEADING: name = path_names[heading_options[i]]; break;
            case SPEAK: name = i < sizeof(speech_options) / sizeof(speech_options[0])
                               ? speech_options[i].name : "Learned spells..."; break;
            case LEARNED_SPELLS:
                // Spells are said in lowercase but listed in sentence case, like every other row.
                item[0] = 0;
                append_text(item, Z_NAME_MAX, learned_spell_at(i));
                if (item[0] >= 'a' && item[0] <= 'z') item[0] -= 'a' - 'A';
                break;
            case ROOM_ACTIONS: name = room_options[room_option_at(i)].name; break;
            case OTHER_ACTIONS: name = other_actions[i].name; break;
            case PATHS: name = path_name(path_options[i]); break;
            case RETURN_CONFIRM: name = return_options[i]; break;
            case DEAD_END_CONFIRM:
                name = !i ? "Cancel" : dead_end_choice == DEAD_END_RESTART ? "Restart chapter" : "Restore saved game";
                break;
            case SAVE_CONFIRM: name = save_options[i]; break;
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
    if (PROFILING && (nav.screen == VERBS || nav.screen == GROUP)) draw_menu_profile();
}

static void draw_launcher(void) {
    if (nav.screen == SLOT) {
        menu_banner("Play chapter", chapters[here.chapter].title, 79,
                    chapters[here.chapter].opening + 17 * SCREEN_W);
        box(6, 22, 77, 30, UI_INK, UI_LINE);
        title(12, 27, "ZORK", UI_GOLD, 3);
        label(22, 84, chapters[here.chapter].subtitle, UI_GOLD);
        bool saved = save_exists(SRAM, here.chapter);
        for (unsigned i = 0; i < SLOT_ROWS; i++) {
            int y = 98 + i * 15;
            bool active = i == nav.selected;
            if (active) draw_selected_row(8, y, 224, 13);
            label(22, y + 3, slot_options[i],
                  i == SLOT_CONTINUE && !saved ? UI_DIM : active ? UI_FOCUS_TEXT : UI_PAPER);
        }
        FOOTER({KEY_UP | KEY_DOWN, "Choose", 0}, {KEY_A, "Select", 0}, {KEY_B, "Back", 0});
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

// How to play: the chapter's goal, the controls, and the story's own credits,
// under a strip of its opening art. Left and Right turn the pages.
static void draw_how_to_play(void) {
    const Chapter *chapter = &chapters[here.chapter];
    menu_banner("How to play", chapter->title, 45, chapter->opening + 30 * SCREEN_W);
    if (how_to_play_page == 0) {
        label(8, 50, chapter->subtitle, UI_GOLD);
        paragraph(8, 63, 224, 6, chapter->objective, UI_PAPER);
        fill(8, 125, 224, 1, UI_LINE);
        label(8, 131, "Stuck? Start > Story > Hints", UI_DIM);
    } else if (how_to_play_page == 1) {
        static const struct { uint16_t keys; const char *text; } controls[] = {
            {KEY_UP, "Paths: choose where to go"},
            {KEY_L | KEY_R, "Focus on something nearby"},
            {KEY_A, "Act on what's in focus"},
            {KEY_LEFT | KEY_RIGHT, "Turn the story page"},
            {KEY_B, "Clear focus or switch room/reply"},
            {KEY_SELECT, "Open your bag"},
            {KEY_START, "Pause: save, map and hints"},
        };
        label(8, 50, "Controls", UI_GOLD);
        for (unsigned i = 0; i < sizeof controls / sizeof *controls; i++) {
            int y = 61 + (int)i * 12;
            // Badges end at a shared right edge so the descriptions line up.
            int width = key_badges(0, y, controls[i].keys, 0, false);
            key_badges(52 - width, y, controls[i].keys, 0, true);
            label(60, y + 2, controls[i].text, UI_PAPER);
        }
    } else {
        label(8, 50, "About this story", UI_GOLD);
        story_paragraph(8, 63, 224, 2, chapter->credits, chapter->credits, false, UI_PAPER);
        story_paragraph(8, 87, 224, 5, chapter->legal, chapter->legal, false, UI_DIM);
    }
    char counter[16];
    counter_text(counter, how_to_play_page + 1, HOW_TO_PLAY_PAGES);
    int next_x = 223, counter_x = next_x - 4 - label_width(counter), previous_x = counter_x - 13;
    bool last = how_to_play_page + 1 == HOW_TO_PLAY_PAGES;
    dpad_badge(previous_x, 49, 9, KEY_LEFT, UI_PANEL, UI_LINE, how_to_play_page ? UI_GOLD : UI_DIM);
    label(counter_x, 50, counter, UI_PAPER);
    dpad_badge(next_x, 49, 9, KEY_RIGHT, UI_PANEL, UI_LINE, last ? UI_DIM : UI_GOLD);
    if (how_to_play_begins)
        FOOTER({KEY_LEFT | KEY_RIGHT, "Page", 0}, {KEY_A, last ? "Begin" : "Next", 0}, {KEY_B, "Back", 0});
    else
        FOOTER({KEY_LEFT | KEY_RIGHT, "Page", 0}, {KEY_A, "Next", DIM_IF(last, KEY_A)}, {KEY_B, "Back", 0});
}

static void open_how_to_play(bool begins) {
    how_to_play_begins = begins;
    how_to_play_page = 0;
    nav.screen = HOW_TO_PLAY;
    nav.selected = 0;
}

static void how_to_play_press(uint16_t pressed) {
    bool last = how_to_play_page + 1 == HOW_TO_PLAY_PAGES;
    if (pressed & KEY_B) {
        nav.screen = SLOT;
        nav.selected = how_to_play_begins ? SLOT_NEW_GAME : SLOT_HOW_TO_PLAY;
    } else if ((pressed & (KEY_LEFT | KEY_L)) && how_to_play_page) how_to_play_page--;
    else if ((pressed & (KEY_RIGHT | KEY_R)) && !last) how_to_play_page++;
    else if (pressed & KEY_A) {
        if (!last) how_to_play_page++;
        else if (how_to_play_begins) begin_story(false);
    }
}

static void update_hint_nudge(void) {
    status.hint_nudge = false;
    if (room_attention_level(here.room_object) < ROOM_ATTENTION_FULL) return;
    status.hint_nudge = next_steps_nudge(here.chapter, here.room_object, world.visited);
}

TRILOGY_INTERNAL void render(void) {
    // A filter batch must never draw from speculative probe state.
    if (z_probe_menu_is_live()) z_probe_menu_flush();
    if (nav.screen == LAUNCHER || nav.screen == SLOT) draw_launcher();
    else if (nav.screen == HOW_TO_PLAY) draw_how_to_play();
    else if (nav.screen == COMMAND || nav.screen == SPEECH) keyboard_draw(&keyboard);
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
    else if (nav.screen == OBJECTIVES) draw_objectives();
    else if (nav.screen == OBJECTIVE_NOTES) draw_objective_notes();
    else if (nav.screen == MAP) draw_map();
    else if (nav.screen == STORY_LOG) story_log_draw();
    else if (nav.screen == DIAL) {
        char name[Z_NAME_MAX];
        copy_without_dots(name, pending_action.name);
        bool spoken = build_menu_sentence() && menu_sentence_width(&sentence) <= 216;
        dial_draw(&dial, name, spoken ? &sentence : NULL);
    }
    else if (nav.screen == FINISHED_MENU) draw_finished_menu(save_exists(SRAM, here.chapter));
    else if (nav.screen == DEAD_END) draw_dead_end(dead_end_reason, dead_end_save_detail(), nav.selected);
    else {
        draw_explore(nav.screen == TEXT_REVIEW);
        if (nav.screen != EXPLORE && nav.screen != TEXT_REVIEW && nav.screen != FINISHED &&
            nav.screen != DEATH_REPLY) draw_drawer();
    }
    if (nav.screen == EXPLORE && !status.busy && !award_notice_frames && !save_notice_frames)
        draw_control_tip(carried.count != 0);
    if (save_notice_frames) {
        static const char *const messages[] = {
            [GAME_SAVED] = "Game saved.", [GAME_RESTORED] = "Game restored.", [SAVE_FAILED] = "Could not save this game."
        };
        const char *message = messages[save_notice];
        int width = label_width(message) + 20;
        box((SCREEN_W - width) / 2, 53, width, 19, UI_INK, save_notice == SAVE_FAILED ? UI_WARNING : UI_GOLD);
        label((SCREEN_W - width) / 2 + 10, 59, message, UI_FOCUS_TEXT);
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

TRILOGY_INTERNAL bool slot_row_enabled(unsigned row) {
    return row != 0 || save_exists(SRAM, here.chapter);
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
            menu_profile_start(action_count, cached != NULL);
            menu_profile_finish(action_count, cached != NULL);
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
        menu_profile_start(action_count, false);
    } else action_count = story_actions_fast(here.chapter, action_object, verb_is_bag, group, action_list);
}

TRILOGY_INTERNAL void pick_object(unsigned object) {
    action_object = object;
    object_origin = (MenuCursor){nav.screen, nav.selected};
    verb_is_bag = object_is_carried(object);
    choose_action_list(VERBS, PRIMARY);
}

// A story can keep an answer hidden until its clue is read (Zork I's cyclops).
static bool speech_word_allowed(const char *word) {
    const ChapterRules *rules = &chapter_rules[here.chapter];
    return !(rules->word_hidden && rules->word_hidden(word));
}

TRILOGY_INTERNAL void open_command(Screen back) {
    speech_origin = (MenuCursor){back, nav.selected};
    keyboard_open(&keyboard, dictionary_words, speech_word_allowed);
    nav.screen = COMMAND;
}

static void run_action(Action action, const char *value) {
    char line[COMMAND_SIZE];
    unsigned object = order_item ? order_item : action_object;
    order_item = 0;
    if (action_command(action, object, value, line)) send_command(line);
}

static void add_target(unsigned id) {
    if (id == action_object || id == order_item || second.count == TARGET_LIMIT) return;
    for (unsigned i = 0; i < second.count; i++) if (second.id[i] == id) return;
    second.id[second.count++] = id;
}

// How likely an object is to be what an action wants: 0 first, or 3 to leave
// it out. Nothing goes in or on the scenery, but a character or an odd
// target stays listed, since a story may have an answer for it.
static unsigned target_rank(Action action, unsigned id) {
    // A row that names its own object, like a vessel's "pour water in", ends
    // its verb with the preposition.
    if (!action.argument && action.verb) {
        const char *last = action.verb;
        for (const char *c = action.verb; *c; c++) if (*c == ' ') last = c + 1;
        if (last != action.verb && text_has_word(last, "in on to at")) action.argument = last;
    }
    if (!action.argument || id == TARGET_SELF) return 0;
    bool actor = z_attr(id, ATTR_ACTOR), container = z_attr(id, ATTR_CONTAINER);
    bool surface = object_is_surface(here.chapter, id);
    bool portable = z_attr(id, ATTR_PORTABLE);
    bool aimed = text_equal(action.argument, "at") || text_equal(action.argument, "to");
    if (!aimed && object_is_landscape(id)) return 3;
    if (text_equal(action.verb, "tie")) return actor;
    if (aimed) return actor ? 0 : 1;
    if (text_equal(action.argument, "with"))
        return text_equal(action.verb, "attack") ? !z_attr(id, ATTR_WEAPON) : !portable && !object_is_carried(id);
    if (actor) return 2;
    if (text_equal(action.argument, "in")) return container && !surface ? 0 : portable ? 2 : 1;
    if (text_equal(action.argument, "on")) return surface ? 0 : portable ? 2 : 1;
    return portable;
}

// An order to drop something, such as "robot, drop".
static bool order_to_drop(Action action) {
    const char *comma = action.verb ? text_find(action.verb, ", ") : NULL;
    return comma && text_equal(comma + 2, "drop");
}

static void collect_second(Action action) {
    second.count = 0;
    // The one given the order can drop or hand on only what it holds.
    if (order_to_drop(action) || (order_names_held_item(action) && !order_item)) {
        for (unsigned i = 0; i < here.nearby.count; i++)
            if (z_parent(here.nearby.id[i]) == action_object) add_target(here.nearby.id[i]);
        return;
    }
    if (action.kind == PICK_ITEM) {
        for (unsigned i = 0; i < carried.count; i++) add_target(carried.id[i]);
        // A lens reads anything in view as well as what is held.
        if (action.argument && text_equal(action.argument, "through"))
            for (unsigned i = 0; i < here.nearby.count; i++) add_target(here.nearby.id[i]);
        return;
    }
    // Throwing something at yourself is a last resort, so it is listed last.
    bool self_last = action.argument && text_equal(action.argument, "at");
    if (action.kind == PICK_SELF && !self_last) add_target(TARGET_SELF);
    bool tools_first = action.argument && text_equal(action.argument, "with");
    const Targets *first = tools_first ? &carried : &here.nearby;
    const Targets *last = tools_first ? &here.nearby : &carried;
    for (unsigned i = 0; i < first->count; i++) add_target(first->id[i]);
    const ChapterRules *rules = &chapter_rules[here.chapter];
    if (rules->distant_targets) {
        uint16_t distant[4];
        unsigned count = rules->distant_targets(here.room_object, action_object, world.visited, distant);
        for (unsigned i = 0; i < count; i++) add_target(distant[i]);
    }
    for (unsigned i = 0; i < last->count; i++) add_target(last->id[i]);
    // Likeliest first, otherwise in the order collected.
    uint16_t found[TARGET_LIMIT];
    unsigned count = second.count;
    for (unsigned i = 0; i < count; i++) found[i] = second.id[i];
    second.count = 0;
    for (unsigned rank = 0; rank < 3; rank++)
        for (unsigned i = 0; i < count; i++)
            if (target_rank(action, found[i]) == rank) second.id[second.count++] = found[i];
    if (action.kind == PICK_SELF && self_last) add_target(TARGET_SELF);
}

static void open_categories(void) {
    group_count = 0;
    for (unsigned i = 0; i < sizeof all_groups / sizeof *all_groups; i++) {
        Action list[MAX_ACTIONS];
        if (!story_actions_fast(here.chapter, action_object, verb_is_bag, all_groups[i].group, list)) continue;
        category_options[group_count] = all_groups[i].name;
        groups[group_count++] = all_groups[i].group;
    }
    open_menu(CATEGORIES);
}

TRILOGY_INTERNAL void handle_verb(void) {
    Action action = action_list[nav.selected];
    MenuCursor origin = {nav.screen, nav.selected};
    switch (action.kind) {
        case SHOW_CATEGORIES:
        case SHOW_ORDERS:
            category_origin = origin;
            if (action.kind == SHOW_ORDERS) choose_action_list(ORDERS_MENU, ORDERS);
            else open_categories();
            break;
        case DO_OBJECT:
        case DO_LITERAL: run_action(action, NULL); break;
        default:
            argument_origin = origin;
            pending_action = action;
            order_item = 0;
            if (action.kind == PICK_TARGET || action.kind == PICK_SELF || action.kind == PICK_ITEM) {
                collect_second(action);
                open_menu(SECOND_OBJECT);
            } else if (action.kind == PICK_DIRECTION) {
                collect_headings(action_object, action.verb);
                open_menu(HEADING);
            }
            else {
                dial_open(&dial, action.kind == PICK_YEAR);
                open_menu(DIAL);
            }
    }
}

// Say, Answer and Greet use the Enter command keyboard, but on their own
// screen: a spoken line is never a typed command, so it keeps Controller in Hand.
static void open_word_picker(WordMode mode) {
    speech_origin = (MenuCursor){nav.screen, nav.selected};
    keyboard_open_speech(&keyboard, dictionary_words, speech_word_allowed, mode);
    nav.screen = SPEECH;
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

typedef enum {
    INPUT_DEFAULT, INPUT_HANDLED, INPUT_MOVE, INPUT_PAGE, INPUT_HINT, INPUT_BACK, INPUT_ACTION_CUE
} InputFeedback;

static MenuCursor save_confirm_origin;

static InputFeedback save_game(void) {
    bool saved = write_progress();
    show_save_notice(saved ? GAME_SAVED : SAVE_FAILED);
    audio_play_ui_cue(saved ? AUDIO_CUE_SAVED : AUDIO_CUE_ERROR);
    resume_from_pause();
    return INPUT_ACTION_CUE;
}

static void confirm_save(void) {
    save_confirm_origin = (MenuCursor){nav.screen, nav.selected};
    open_menu(SAVE_CONFIRM);
}

static InputFeedback handle_pause(void) {
    switch (nav.selected) {
        case 0: resume_from_pause(); break;
        case 1: transcript_page = 0; nav.screen = STORY_LOG; break;
        case 2:
            if (!save_needs_confirming()) return save_game();
            confirm_save();
            break;
        case 3:
            if (pause_has_save) {
                if (has_progress) {
                    restore_saved_game();
                    return INPUT_ACTION_CUE;
                }
                open_menu(RESTORE_CONFIRM);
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
        case PAUSE_TIPS_ROW:
            if (!control_tips_toggle(SRAM)) {
                audio_play_ui_cue(AUDIO_CUE_ERROR);
                return INPUT_ACTION_CUE;
            }
            break;
        case PAUSE_AUDIO_ROW: open_menu(AUDIO_SETTINGS); break;
        case PAUSE_DESCRIPTION_ROW:
            open_menu(DESCRIPTION_SETTINGS);
            nav.selected = current_description_mode();
            break;
        case PAUSE_DIFFICULTY_ROW: open_menu(DIFFICULTY_SETTINGS); break;
        case PAUSE_AWARDS_ROW: open_achievements(here.chapter, false); break;
        case PAUSE_HINTS_ROW: open_hints(); break;
        case PAUSE_OBJECTIVES_ROW: open_menu(OBJECTIVES); break;
    }
    return INPUT_DEFAULT;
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
    } else if (pressed & KEY_B) {
        if (focus < here.nearby.count) focus = here.nearby.count;
        else if (show_room_text) show_room_text = false;
        else open_room_entry_text();
    } else if ((pressed & KEY_LEFT) && *shown_page) (*shown_page)--;
    else if ((pressed & KEY_RIGHT) && *shown_page + 1 < shown_pages) (*shown_page)++;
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
            if (order_item) {
                order_item = 0;
                collect_second(pending_action);
                nav.selected = order_item_row;
                break;
            }
            return_to(argument_origin);
            break;
        case HEADING: return_to(argument_origin); break;
        case SPEAK:
        case OTHER_ACTIONS:
        case PATHS:
        case NEARBY: return_to(room_menu_origin); break;
        case LEARNED_SPELLS:
            nav.screen = SPEAK;
            nav.selected = sizeof(speech_options) / sizeof(speech_options[0]);
            break;
        case ACHIEVEMENT_DETAIL:
        case ACHIEVEMENTS: achievements_back(SRAM); break;
        case STORY_LOG: nav.screen = PAUSE; nav.selected = 1; break;
        case CONTROLS: nav.screen = PAUSE; nav.selected = 7; break;
        case AUDIO_SETTINGS: nav.screen = PAUSE; nav.selected = PAUSE_AUDIO_ROW; break;
        case DESCRIPTION_SETTINGS: nav.screen = PAUSE; nav.selected = PAUSE_DESCRIPTION_ROW; break;
        case DIFFICULTY_SETTINGS: nav.screen = PAUSE; nav.selected = PAUSE_DIFFICULTY_ROW; break;
        case HINTS:
        case OBJECTIVES:
        case OBJECTIVE_NOTES:
        case HINT_HOME:
        case HINT_BROWSER: hints_back(); break;
        case TEXT_REVIEW: page = page_before_review; nav.screen = PAUSE; nav.selected = 5; break;
        case RETURN_CONFIRM: nav.screen = PAUSE; nav.selected = 8; break;
        case DEAD_END_CONFIRM: nav.screen = DEAD_END; nav.selected = dead_end_choice; break;
        case SAVE_CONFIRM: return_to(save_confirm_origin); break;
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

static void launcher_press(uint16_t pressed) {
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
}

// Presses that come before Start can pause or resume: the title screens, and
// Left and Right changing a volume.
static bool title_press(uint16_t pressed) {
    switch (nav.screen) {
        case LAUNCHER: launcher_press(pressed); return true;
        case TRILOGY_ACHIEVEMENTS: trilogy_achievements_press(pressed); return true;
        case ACHIEVEMENT_RESET_CONFIRM: achievement_reset_press(pressed, SRAM); return true;
        case AUDIO_SETTINGS:
            if (!(pressed & (KEY_LEFT | KEY_RIGHT))) return false;
            audio_settings_press(pressed, SRAM);
            return true;
        default: return false;
    }
}

// Start resumes from any pause screen and pauses from any room screen.
static bool start_press(uint16_t pressed) {
    if (!(pressed & KEY_START)) return false;
    if (pause_subscreen(nav.screen) && !title_achievement_screen(nav.screen)) {
        if (nav.screen == TEXT_REVIEW) page = page_before_review;
        if (nav.screen == ACHIEVEMENTS || nav.screen == ACHIEVEMENT_DETAIL) award_mark_read(SRAM);
        resume_from_pause();
        return true;
    }
    if (!can_pause_from_room(nav.screen)) return false;
    award_notice_frames = 0;
    pause_origin = (MenuCursor){nav.screen, nav.selected};
    pause_has_save = save_exists(SRAM, here.chapter);
    open_menu(PAUSE);
    return true;
}

static void story_log_press(uint16_t pressed) {
    if (pressed & KEY_B) back_out();
    else if ((pressed & (KEY_R | KEY_RIGHT)) && transcript_page + 1 < transcript_page_count()) transcript_page++;
    else if ((pressed & (KEY_L | KEY_LEFT)) && transcript_page) transcript_page--;
}

// How long ago the save Restore saved game would load was made, or NULL.
static const char *dead_end_save_detail(void) {
    if (!save_exists(SRAM, here.chapter)) return NULL;
    unsigned moves = z_global(Z_GLOBAL_MOVES);
    if (!saved_moves_known || moves < saved_moves) return "Saved game";
    static char detail[28];
    char digits[8];
    number(digits, (int)(moves - saved_moves));
    detail[0] = 0;
    append_text(detail, sizeof detail, "Saved ");
    append_text(detail, sizeof detail, digits);
    append_text(detail, sizeof detail, moves - saved_moves == 1 ? " turn ago" : " turns ago");
    return detail;
}

static InputFeedback dead_end_press(uint16_t pressed) {
    bool can_restore = save_exists(SRAM, here.chapter);
    if (pressed & (KEY_UP | KEY_DOWN)) {
        do rotate(&nav.selected, DEAD_END_OPTION_COUNT, (pressed & KEY_DOWN) != 0);
        while (nav.selected == DEAD_END_RESTORE && !can_restore);
        return INPUT_MOVE;
    }
    if (!(pressed & KEY_A)) return INPUT_DEFAULT;
    if (nav.selected == DEAD_END_CONTINUE) nav.screen = EXPLORE;
    else {
        dead_end_choice = nav.selected;
        open_menu(DEAD_END_CONFIRM);
    }
    return INPUT_HANDLED;
}

// Reading how a death happened, before the alert that the run can't be won.
static InputFeedback death_reply_press(uint16_t pressed) {
    unsigned previous = page;
    if (pressed) award_notice_frames = 0;
    if (pressed & (KEY_R | KEY_RIGHT) && page + 1 < page_count) page++;
    else if (pressed & (KEY_L | KEY_LEFT) && page) page--;
    else if (pressed & KEY_A && page + 1 < page_count) page++;
    else if (pressed & KEY_B && page + 1 < page_count) page = page_count - 1;
    else if (pressed & (KEY_A | KEY_B)) {
        open_dead_end();
        audio_play_ui_cue(AUDIO_CUE_ERROR);
        return INPUT_ACTION_CUE;
    }
    return previous != page ? INPUT_PAGE : INPUT_DEFAULT;
}

static InputFeedback finished_menu_press(uint16_t pressed) {
    bool can_restore = save_exists(SRAM, here.chapter);
    if (pressed & (KEY_UP | KEY_DOWN)) {
        do rotate(&nav.selected, FINISHED_OPTION_COUNT, (pressed & KEY_DOWN) != 0);
        while (nav.selected == FINISHED_RESTORE && !can_restore);
    } else if (pressed & KEY_B) back_out();
    else if (pressed & KEY_A) {
        if (nav.selected == FINISHED_RESTART) begin_story(false);
        else if (nav.selected == FINISHED_RESTORE) {
            if (!can_restore) return INPUT_DEFAULT;
            restore_saved_game();
            return INPUT_ACTION_CUE;
        } else {
            nav.selected = here.chapter;
            nav.screen = LAUNCHER;
        }
    }
    return INPUT_DEFAULT;
}

static void finished_press(uint16_t pressed) {
    if (pressed) award_notice_frames = 0;
    if (pressed & (KEY_R | KEY_RIGHT) && page + 1 < page_count) page++;
    else if (pressed & (KEY_L | KEY_LEFT) && page) page--;
    else if (pressed & (KEY_A | KEY_B)) {
        if (page + 1 < page_count) {
            if (pressed & KEY_A) page++;
            else page = page_count - 1;
        } else if (status.finished_prompt) {
            if (pressed & KEY_A) {
                nav.selected = save_exists(SRAM, here.chapter) ? FINISHED_RESTORE : FINISHED_RESTART;
                nav.screen = FINISHED_MENU;
            }
        } else if (pressed & KEY_A) nav.screen = LAUNCHER;
    } else if ((pressed & KEY_SELECT) && !status.finished_prompt) {
        nav.screen = LAUNCHER;
    }
}

static void text_review_press(uint16_t pressed) {
    if (pressed & (KEY_R | KEY_RIGHT | KEY_A) && page + 1 < page_count) page++;
    else if (pressed & (KEY_L | KEY_LEFT) && page) page--;
}

static InputFeedback pause_screen_press(uint16_t pressed) {
    unsigned row = nav.selected;
    PausePress choice = pause_press(pressed);
    if (choice == PAUSE_RESUME) resume_from_pause();
    else if (choice == PAUSE_CHOOSE) return handle_pause();
    return row != nav.selected && (pressed & (KEY_L | KEY_R)) ? INPUT_PAGE : INPUT_DEFAULT;
}

// A on the selected row of a list screen.
static InputFeedback list_choose(void) {
    switch (nav.screen) {
        case DIFFICULTY_SETTINGS: {
            if (!difficulty_row_applies(nav.selected)) break;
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
            if (nav.selected == SLOT_CONTINUE) {
                if (save_exists(SRAM, here.chapter)) begin_story(true);
                return INPUT_ACTION_CUE;
            }
            open_how_to_play(nav.selected == SLOT_NEW_GAME);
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
            // An order's held item comes first, then where it goes.
            if (order_names_held_item(pending_action) && !order_item) {
                order_item_row = nav.selected;
                order_item = second.id[nav.selected];
                collect_second(pending_action);
                open_menu(SECOND_OBJECT);
                break;
            }
            char noun[Z_NAME_MAX];
            story_parser_noun(second.id[nav.selected], noun);
            run_action(pending_action, noun);
            break;
        }
        case HEADING: run_action(pending_action, path_names[heading_options[nav.selected]]); break;
        case ROOM_ACTIONS:
        {
            const RoomOption *option = &room_options[room_option_at(nav.selected)];
            if (option->command) send_command(option->command);
            else if (option->destination == COMMAND) open_command(ROOM_ACTIONS);
            else open_room_menu(option->destination);
        }
            break;
        case OTHER_ACTIONS: send_command(other_actions[nav.selected].command); break;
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
        case DEAD_END_CONFIRM:
            if (!nav.selected) back_out();
            else if (dead_end_choice == DEAD_END_RESTART) begin_story(false);
            else {
                restore_saved_game();
                return INPUT_ACTION_CUE;
            }
            break;
        case SAVE_CONFIRM:
            if (nav.selected) return save_game();
            back_out();
            break;
        case RESTORE_CONFIRM:
            if (nav.selected) {
                restore_saved_game();
                return INPUT_ACTION_CUE;
            }
            back_out();
            break;
        default: break;
    }
    return INPUT_DEFAULT;
}

// Up and Down move through a list screen, L and R page it, and A chooses.
static InputFeedback list_press(uint16_t pressed) {
    unsigned count = list_count();
    if (nav.screen == SLOT && (pressed & (KEY_UP | KEY_DOWN))) {
        rotate_enabled(&nav.selected, count, (pressed & KEY_DOWN) != 0, slot_row_enabled);
        return INPUT_DEFAULT;
    }
    if (nav.screen == DIFFICULTY_SETTINGS && (pressed & (KEY_UP | KEY_DOWN))) {
        rotate_enabled(&nav.selected, count, (pressed & KEY_DOWN) != 0, difficulty_row_applies);
        return INPUT_DEFAULT;
    }
    if (pressed & KEY_UP) { rotate(&nav.selected, count, false); return INPUT_DEFAULT; }
    if (pressed & KEY_DOWN) { rotate(&nav.selected, count, true); return INPUT_DEFAULT; }
    if (nav.screen != DIFFICULTY_SETTINGS && count > MENU_LINES && (pressed & (KEY_L | KEY_R))) {
        page_selection(&nav.selected, count, MENU_LINES, (pressed & KEY_R) != 0);
        return INPUT_DEFAULT;
    }
    return (pressed & KEY_A) && count ? list_choose() : INPUT_DEFAULT;
}

static InputFeedback explore_feedback(uint16_t pressed) {
    unsigned old_focus = focus, old_page = page, old_room_page = room_text_page;
    if (pressed & (KEY_LEFT | KEY_RIGHT)) award_notice_frames = 0;
    explore_pressed(pressed);
    if (old_focus != focus && (pressed & (KEY_L | KEY_R))) return INPUT_MOVE;
    if (pressed == KEY_B) return INPUT_BACK;
    if (old_page != page || (show_room_text && old_room_page != room_text_page)) return INPUT_PAGE;
    return INPUT_DEFAULT;
}

// The command a spoken phrase sends. The Cyclops hears his father's enemy only
// when the name is the whole command. The word lists hide the name until the
// black book gives it away, but a player who already knows it can spell it out.
TRILOGY_INTERNAL bool spoken_command(WordMode mode, const char *phrase, char line[COMMAND_SIZE]) {
    bool enemy = text_equal(phrase, "odysseus") || text_equal(phrase, "ulysses");
    if (enemy && mode != WORDS_GREET) {
        line[0] = 0;
        return append_text(line, COMMAND_SIZE, phrase);
    }
    return speech_command(mode, phrase, line);
}

static InputFeedback keyboard_feedback(uint16_t pressed) {
    switch (keyboard_press(&keyboard, pressed)) {
        case KEYBOARD_BACK: return_to(speech_origin); return INPUT_BACK;
        case KEYBOARD_SEND: {
            char phrase[COMMAND_SIZE], line[COMMAND_SIZE];
            keyboard_phrase(&keyboard, phrase);
            if (keyboard.speaking) {
                if (spoken_command(keyboard.mode, phrase, line)) send_command(line);
            } else if (text_equal(phrase, "save") && save_needs_confirming()) confirm_save();
            else send_command(keyboard.text);
            return INPUT_DEFAULT;
        }
        case KEYBOARD_MOVE: return INPUT_MOVE;
        case KEYBOARD_PAGE: return INPUT_PAGE;
        case KEYBOARD_ACCEPT: return INPUT_DEFAULT;
        case KEYBOARD_FULL:
            audio_play_ui_cue(AUDIO_CUE_ERROR);
            return INPUT_ACTION_CUE;
        default: return INPUT_HANDLED;
    }
}

static InputFeedback handle_input(uint16_t pressed) {
    clamp_action_row();
    if (title_press(pressed) || start_press(pressed)) return INPUT_DEFAULT;
    if (nav.screen == PATHS && (pressed & KEY_SELECT)) {
        pause_origin = (MenuCursor){PATHS, nav.selected};
        open_map();
        return INPUT_DEFAULT;
    }
    switch (nav.screen) {
        case ACHIEVEMENTS:
        case ACHIEVEMENT_DETAIL: {
            unsigned chapter = award_chapter;
            if (pressed & KEY_B) back_out();
            else achievements_press(pressed, SRAM);
            return nav.screen == ACHIEVEMENTS && award_chapter != chapter ? INPUT_PAGE : INPUT_DEFAULT;
        }
        case EXPLORE: return explore_feedback(pressed);
        case MAP: {
            unsigned room = world_selected;
            map_pressed(pressed);
            return room != world_selected && (pressed & (DPAD_KEYS | KEY_L | KEY_R))
                ? INPUT_MOVE : INPUT_DEFAULT;
        }
        case STORY_LOG: {
            unsigned previous = transcript_page;
            story_log_press(pressed);
            return previous != transcript_page ? INPUT_PAGE : INPUT_DEFAULT;
        }
        case COMMAND:
        case SPEECH: return keyboard_feedback(pressed);
        case HOW_TO_PLAY: how_to_play_press(pressed); break;
        case OBJECTIVES: if (pressed & KEY_B) back_out(); else objectives_press(pressed); break;
        case OBJECTIVE_NOTES: if (pressed & KEY_B) back_out(); else objective_notes_press(pressed); break;
        case HINTS: {
            unsigned step = hint_step, offset = hint_offset;
            if (pressed & KEY_B) back_out();
            else hints_press(pressed);
            if (hint_step > step) return INPUT_HINT;
            if (hint_step != step || hint_offset != offset) return INPUT_PAGE;
            return pressed & KEY_A ? INPUT_HANDLED : INPUT_DEFAULT;
        }
        case CONTROLS: {
            unsigned tab = controls_tab;
            if (pressed & KEY_B) back_out();
            else controls_press(pressed);
            return tab != controls_tab ? INPUT_PAGE : INPUT_DEFAULT;
        }
        case HINT_HOME: if (pressed & KEY_B) back_out(); else hint_home_press(pressed); break;
        case HINT_BROWSER: if (pressed & KEY_B) back_out(); else hint_browser_press(pressed); break;
        case DIAL: {
            unsigned cursor = dial.cursor, digit = dial.digits[cursor];
            dial_pressed(pressed);
            return (pressed & DPAD_KEYS) && (cursor != dial.cursor || digit != dial.digits[cursor])
                ? INPUT_MOVE : INPUT_DEFAULT;
        }
        case FINISHED_MENU: return finished_menu_press(pressed);
        case DEAD_END: return dead_end_press(pressed);
        case DEATH_REPLY: return death_reply_press(pressed);
        case FINISHED: {
            unsigned previous = page;
            finished_press(pressed);
            return previous != page ? INPUT_PAGE : INPUT_DEFAULT;
        }
        default:
            if (pressed & KEY_B) back_out();
            else if (nav.screen == TEXT_REVIEW) {
                unsigned previous = page;
                text_review_press(pressed);
                if (previous != page) return INPUT_PAGE;
                if (pressed & KEY_A) return INPUT_HANDLED;
            } else if (nav.screen == PAUSE) return pause_screen_press(pressed);
            else return list_press(pressed);
            break;
    }
    return INPUT_DEFAULT;
}

TRILOGY_INTERNAL bool update(uint16_t pressed) {
    if (pressed) {
        save_notice_frames = 0;
        if (nav.screen == EXPLORE) control_tips_input(SRAM, pressed);
    }
    Screen before = nav.screen;
    InputFeedback feedback = handle_input(pressed);
    if (feedback == INPUT_ACTION_CUE) return true;
    if (!status.busy && before != nav.screen && (pressed & KEY_B)) {
        audio_play_ui_cue(AUDIO_CUE_BACK);
        return true;
    }
    if (status.busy && (pressed & KEY_START) && (before == COMMAND || before == SPEECH)) {
        audio_play_ui_cue(AUDIO_CUE_SEND);
        return true;
    }
    if ((nav.screen == PAUSE && before != PAUSE && (pressed & KEY_START)) ||
        (before == EXPLORE && nav.screen == BAG) || (before == PATHS && nav.screen == MAP) ||
        (before == PAUSE && (nav.screen == MAP || nav.screen == HINT_HOME)) ||
        (before == LAUNCHER && nav.screen == TRILOGY_ACHIEVEMENTS) ||
        (before == ROOM_ACTIONS && (nav.screen == PATHS || nav.screen == NEARBY))) {
        audio_play_ui_cue(AUDIO_CUE_PANEL);
        return true;
    }
    if (status.busy || before != nav.screen) return false;
    static const AudioCue cues[] = {
        [INPUT_MOVE] = AUDIO_CUE_MOVE, [INPUT_PAGE] = AUDIO_CUE_PAGE,
        [INPUT_HINT] = AUDIO_CUE_HINT, [INPUT_BACK] = AUDIO_CUE_BACK
    };
    if (feedback > INPUT_HANDLED) audio_play_ui_cue(cues[feedback]);
    return feedback != INPUT_DEFAULT;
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
    bool paging = (nav.screen == EXPLORE || nav.screen == TEXT_REVIEW || nav.screen == FINISHED ||
                   nav.screen == DEATH_REPLY) && shown_pages > 1 && (direction & (KEY_LEFT | KEY_RIGHT));
    if (nav.screen == STORY_LOG && transcript_page_count() > 1 &&
        (direction & (KEY_LEFT | KEY_RIGHT))) paging = true;
    if (nav.screen == HINTS && (direction & (KEY_LEFT | KEY_RIGHT)) &&
        (hint_offset || next_hint_page(hint_text(), 0) != 0)) paging = true;
    if (nav.screen == ACHIEVEMENTS || nav.screen == OBJECTIVE_NOTES) paging = (direction & (KEY_UP | KEY_DOWN)) != 0;
    if (!paging && !list_count() && nav.screen != LAUNCHER && nav.screen != FINISHED_MENU &&
        nav.screen != MAP && nav.screen != COMMAND && nav.screen != SPEECH &&
        nav.screen != DIAL) return 0;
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
        profile_timer_start();
        done = story_menu_filter_step();
        menu_profile_step(profile_timer_read());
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
        menu_profile_finish(primary_menu_cache[primary_menu_recent].count, false);
    }
    return changed || (done && nav.screen == VERBS);
}

TRILOGY_INTERNAL bool step_primary_menu_filter(void) {
    return run_menu_filter(MENU_FILTER_BUDGET_TICKS);
}

// While the player reads the room or a list of objects, work out the action
// menus they might open next. Batches are short so animation and input keep up,
// and wait for a pause so that moving quickly costs nothing.

static bool menu_prefill_screen(void) {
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
    if (PROFILING) menu_prefill_finished = true; // Time menus worked out on demand.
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

TRILOGY_INTERNAL AudioTrack current_audio_track(void) {
    if (nav.screen == LAUNCHER || nav.screen == SLOT || nav.screen == HOW_TO_PLAY ||
        title_achievement_screen(nav.screen)) return AUDIO_TITLE;
    if (nav.screen == FINISHED || nav.screen == FINISHED_MENU) return AUDIO_SILENCE;
    if (here.chapter >= CHAPTERS) return here.dark ? AUDIO_OMINOUS : AUDIO_SILENCE;
    return chapter_rules[here.chapter].music(here.room_object, here.dark);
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
    control_tips_load(SRAM);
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
            if (save_notice_frames && !--save_notice_frames) notice_expired = true;
            if (control_tips_tick(SRAM)) notice_expired = true;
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
        bool animated = !status.busy && (nav.screen == EXPLORE || nav.screen == FINISHED || nav.screen == DEATH_REPLY) &&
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
