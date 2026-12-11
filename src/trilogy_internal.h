#ifndef ZORK_TRILOGY_INTERNAL_H
#define ZORK_TRILOGY_INTERNAL_H

// trilogy.c's own constants, state and steps, shared with the button replay
// test.
//
// The cartridge keeps trilogy.c's state and steps private to that file, so the
// ROM build is the same as if this header did not exist. Host builds
// (VISUAL_QA) give the ones marked TRILOGY_INTERNAL external linkage, so the
// test can be built as its own file and still drive and inspect the app.

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "audio.h"
#include "chapter.h"
#include "hints.h"
#include "interaction.h"
#include "save.h"
#include "ui/pickers.h"
#include "ui/ui_state.h"
#include "zmachine.h"

#ifdef VISUAL_QA
#define TRILOGY_INTERNAL
#else
#define TRILOGY_INTERNAL static
#endif

// Save memory: battery-backed SRAM on the cartridge, a plain buffer on the host.
#ifdef VISUAL_QA
extern uint8_t qa_sram[SRAM_SIZE];
#define SRAM qa_sram
#else
#define SRAM ((volatile uint8_t *)0x0E000000)
#endif

enum {
    // List rows shown at once on a menu screen.
    MENU_LINES = 4,
    // Frames before a held D-pad direction repeats, then between repeats.
    DPAD_REPEAT_DELAY = 20, DPAD_REPEAT_INTERVAL = 5
};

// Hint nudges: two bits per room count the attention it has had. Each arrival
// adds one, and so does every HINT_NUDGE_TURNS turns spent there in one visit.
enum { ROOM_ATTENTION_FULL = 3, HINT_NUDGE_TURNS = 5 };

// Room actions: the first row that runs a turn rather than opening a menu.
enum { ROOM_ACTION_FIRST_TURN = 5 };

// The Hints home rows, and the hint topics shown per page of the browser.
enum { ROOM_HINTS, NEXT_STEP_HINTS, ALL_HINTS, HINT_HOME_COUNT };
enum { HINT_BROWSER_ROWS = 4 };

// Next steps rows match Browse all hints: the clue count sits at the right of
// the first line, and the second line runs the full width beneath it.
enum { NEXT_STEP_X = 14, NEXT_STEP_RIGHT = 231, NEXT_STEP_ROW_H = 28 };

// Light sources that burn down show what is left beside their weight: a bar
// for the lantern and candles (gold while lit) and a count for the matches.
enum { LIGHT_METER_RIGHT = 212, LIGHT_METER_SEGMENTS = 5 };
enum { ZORK1_CANDLE_TURNS = 75 };

// Action menu filtering. A batch targets 30 ms; one step can overrun the timer.
// Filtering ahead of a menu (prefill) uses shorter batches, after a pause.
enum { MENU_FILTER_BUDGET_TICKS = 492, MENU_FILTER_MAX_STEPS = 128 };
enum { MENU_PREFILL_BUDGET_TICKS = 131, MENU_PREFILL_DELAY = 8 };

// One remembered action menu for an object, valid until the next turn.
typedef struct {
    bool valid, carried;
    uint8_t chapter, count;
    uint16_t room, object;
    uint32_t generation;
    Action actions[MAX_ACTIONS];
} PrimaryMenuCache;

// The object whose action menu is being filtered.
typedef struct {
    unsigned chapter, id;
    uint16_t room;
    bool carried;
} MenuFilterKey;

typedef enum { AWARD_RESET_NONE, AWARD_RESET_DONE, AWARD_RESET_FAILED } AwardResetStatus;

// A Room actions row: a menu to open, or a command to run.
typedef struct { const char *name; Screen destination; const char *command; } RoomOption;
enum { ROOM_OPTION_COUNT = 14 };
// A Speak row: a word picker to open, or a reply to send.
typedef struct { const char *name; WordMode mode; const char *command; } SpeechOption;
enum { SPEECH_OPTION_COUNT = 5 };

#ifdef VISUAL_QA

// State.
extern bool has_progress;
extern unsigned award_chapter;
extern bool award_from_launcher;
extern AwardResetStatus award_reset_status;
extern unsigned entropy_state;
extern uint8_t room_attention[ROOM_ATTENTION_BYTES];
extern uint8_t travel_room, travel_direction;
extern Targets carried, second;
extern Action action_list[MAX_ACTIONS];
extern unsigned action_count, action_object;
extern bool menu_filter_running, menu_filter_armed;
extern bool menu_prefill, menu_prefill_finished;
extern bool primary_menu_refresh_needed;
extern MenuFilterKey menu_filter_key;
extern Keyboard keyboard;
extern SpeechPicker speech;
extern unsigned page_before_review;
extern char pending_command[COMMAND_SIZE];
extern const RoomOption room_options[ROOM_OPTION_COUNT];
extern const SpeechOption speech_options[SPEECH_OPTION_COUNT];
extern const ActionGroup groups[];
extern unsigned hint_step, hint_offset;
extern const HintEntry *hint_topic;
extern const char *hint_context_label;
extern const ZPlatform io;
extern const uint8_t lantern_ids[3];
extern const uint16_t lantern_full_turns[3];
extern const uint8_t matchbook_ids[3];

// The story and saves.
void start_chapter_story(const uint8_t *story, size_t size, const ZPlatform *platform);
void story_text(const char *s, size_t size);
void story_restarted(void);
void fatal_error(const char *message, unsigned pc, unsigned opcode);
bool write_progress(void);
bool restore_progress(void);
void restore_saved_game(void);
void reset_run_state(bool clear_text);
void text_reset(void);
void set_response(const char *message);
void transcript_clear(void);
void transcript_record_current(void);

// Turns.
void send_command(const char *line);
void complete_turn(void);
unsigned room_attention_level(unsigned room);

// Action menus and their filtering.
bool action_equal(Action a, Action b);
PrimaryMenuCache *cached_primary_menu(unsigned object, bool is_carried);
void cancel_menu_filter(void);
void invalidate_primary_menu_cache(void);
bool step_primary_menu_filter(void);
bool menu_prefill_screen(void);
bool skip_menu_prefill(unsigned object);
bool prefill_menus(void);
void menu_prefill_before_input(uint16_t pressed);
bool object_is_carried(unsigned object);
void pick_object(unsigned object);
void handle_verb(void);
void open_command(Screen back);

// Lists and the drawer.
unsigned view_start(unsigned total);
unsigned list_count(void);
const char *learned_spell_at(unsigned row);
unsigned first_enabled(unsigned count, bool (*enabled)(unsigned));
bool slot_row_enabled(unsigned row);
unsigned light_meter_segments(unsigned remaining, unsigned full);
void draw_drawer(void);
bool award_revealed(unsigned id);

// Hints and next steps.
const RoomHint *current_room_hint(void);
unsigned room_hint_rows(void);
const ContextHint *context_hint_at(unsigned row);
unsigned local_hint_rows(void);
unsigned hint_browser_count(void);
const HintEntry *hint_browser_entry(unsigned row);
const ContextHint *hint_browser_context(unsigned row);
bool hint_home_enabled(unsigned row);
const char *hint_text(void);
unsigned next_hint_page(const char *text, unsigned offset);
unsigned story_next_steps(NextStep steps[NEXT_STEP_LIMIT]);
const HintEntry *next_step_topic(const NextStep *step);
int next_step_first_width(const char *amount);
void next_step_amount(const NextStep *step, char amount[16]);

// Frames: input, update and drawing.
uint16_t repeat_dpad(uint16_t held);
void explore_pressed(uint16_t pressed);
void back_out(void);
void handle_input(uint16_t pressed);
bool update(uint16_t pressed);
void render(void);

// Sound.
AudioTrack current_audio_track(void);
void init_audio(void);

#endif

#endif
