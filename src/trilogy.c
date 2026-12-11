#include "audio.h"
#include "difficulty.h"
#include "interaction.h"
#include "room_visuals.h"
#include "ui/theme.h"
#include "save.h"
#include "transcript_codec.h"
#include "visual_state.h"
#include "world_map.h"

static void reset_run_state(bool clear_text);
static AudioTrack current_audio_track(void);
static bool room_seen(unsigned id);
static void refresh_route_guidance(void);
static unsigned known_travel_destination(unsigned room, unsigned direction);
static unsigned available_travel_destination(unsigned room, unsigned direction);
static unsigned canonical_traversal_direction(unsigned room, unsigned direction, unsigned destination);
static unsigned angled_room_number(unsigned room);
static bool dome_rope_available(void);

enum {
    ART_Y = 15, ART_HEIGHT = 76, TEXT_Y = 91, FOOT_Y = 145,
    STORY_LINES = 4, MENU_LINES = 4, DRAWER_ROW_HEIGHT = 10, LOG_SCREEN_LINES = 11,
    DPAD_REPEAT_DELAY = 20, DPAD_REPEAT_INTERVAL = 5,
    TRANSCRIPT_CAPACITY = 24576, TRANSCRIPT_ENTRY_CAPACITY = 8192,
    TRANSCRIPT_ENTRIES = 1024
};
#ifdef VISUAL_QA
static uint8_t qa_sram[SRAM_SIZE];
#define SRAM qa_sram
#else
#define SRAM ((volatile uint8_t *)0x0E000000)
#endif

typedef enum {
    LAUNCHER, SLOT, EXPLORE, BAG, NEARBY, VERBS, CATEGORIES, GROUP, ORDERS_MENU,
    SECOND_OBJECT, HEADING, DIAL, ROOM_ACTIONS, SPEAK, LETTERS, WORDS,
    PATHS, PAUSE, MAP, TEXT_REVIEW, STORY_LOG, COMMAND, CONTROLS, RETURN_CONFIRM, FINISHED,
    FINISHED_MENU, RESTORE_CONFIRM, LEARNED_SPELLS, HINTS, HINT_BROWSER, NEXT_STEPS, AUDIO_SETTINGS,
    HINT_HOME, ACHIEVEMENTS, ACHIEVEMENT_DETAIL, DESCRIPTION_SETTINGS, DIFFICULTY_SETTINGS,
    TRILOGY_ACHIEVEMENTS, ACHIEVEMENT_RESET_CONFIRM
} Screen;

typedef struct { Screen screen; unsigned row; } MenuCursor;

static void choose_action_list(Screen next, ActionGroup group);

static Screen screen, command_back;
static MenuCursor pause_origin;
static MenuCursor object_origin, room_menu_origin, category_origin, argument_origin, speech_origin;
static unsigned chapter, focus, selected, room_object;
static uint8_t focus_order[TARGET_LIMIT];
static bool focus_order_valid;
static uint8_t path_options[12];
static unsigned path_count;
static bool verb_is_bag, busy, has_progress, dark;
static bool pause_has_save;
static bool restored_snapshot;
static uint8_t award_ledger[ACHIEVEMENT_LEDGER_BYTES], award_attempt;
static unsigned award_notice, award_notice_frames, award_chapter;
static bool award_state_before, award_dam_before, award_troll_down_before;
static bool award_from_launcher;
static enum { AWARD_RESET_NONE, AWARD_RESET_DONE, AWARD_RESET_FAILED } award_reset_status;
enum { ATTEMPT_TYPED_COMMAND = 1 };
static bool finished_prompt, successful_ending;
static unsigned entropy_state;
static uint8_t visited[VISITED_BYTES];
static uint8_t last_seen_item_room[ITEM_ROOM_COUNT];
// Hint nudges: two bits per room count the attention it has had. Each arrival
// adds one, and so does every HINT_NUDGE_TURNS turns spent there in one visit.
enum { ROOM_ATTENTION_FULL = 3, HINT_NUDGE_TURNS = 5 };
static unsigned room_attention_turns;
static bool hint_nudge; // The current room has had full attention and an open, hinted goal.
static void update_hint_nudge(void);
#if defined(__arm__) && !defined(__aarch64__)
#define GRAPH_STATE_SECTION __attribute__((section(".iwram")))
#else
#define GRAPH_STATE_SECTION
#endif
static WorldGraph graph GRAPH_STATE_SECTION;
static uint8_t path_alias[12] GRAPH_STATE_SECTION;
// EWRAM is full; IWRAM had exactly this much room left above the stack reserve.
static uint8_t room_attention[ROOM_ATTENTION_BYTES] GRAPH_STATE_SECTION;
static uint8_t travel_room, travel_direction, turn_room, turn_container;
static bool turn_room_look;
static unsigned map_room;
static WorldNode world_nodes[WORLD_NODE_CAP];
static unsigned world_count;
static int16_t world_cx, world_cy;
static uint8_t world_selected;
static bool world_ready;
static uint8_t map_return_room;
static uint16_t map_return_key;
// The largest bundled story has 111 rooms with exits.
enum { WORLD_ROUTE_CAP = 128 };
static uint8_t world_route_rooms[WORLD_ROUTE_CAP];
static uint8_t world_route_directions[WORLD_ROUTE_CAP] GRAPH_STATE_SECTION;
static unsigned world_route_len;
static uint8_t world_route_direction;
static uint8_t route_destination GRAPH_STATE_SECTION;
static Targets nearby, carried, second;
static Action action_list[MAX_ACTIONS], pending_action;
static unsigned action_count, action_object;
typedef struct {
    bool valid, carried;
    uint8_t chapter, count;
    uint16_t room, object;
    uint32_t generation;
    Action actions[MAX_ACTIONS];
} PrimaryMenuCache;
enum { PRIMARY_MENU_CACHE = 16 };
static PrimaryMenuCache primary_menu_cache[PRIMARY_MENU_CACHE];
static unsigned primary_menu_recent;
static uint32_t primary_menu_generation;
static bool menu_filter_running, menu_filter_armed;
// The running filter was started ahead of its menu, while the player reads.
static bool menu_prefill, menu_prefill_finished;
static unsigned menu_prefill_idle;
static bool primary_menu_refresh_needed;
static uint32_t menu_filter_ticks;
static struct {
    unsigned chapter, id;
    uint16_t room;
    bool carried;
} menu_filter_key;
static void cancel_menu_filter(void) {
    if (story_menu_filter_active()) story_menu_filter_cancel();
    menu_filter_running = false;
    menu_filter_armed = false;
    menu_prefill = false;
}
static void invalidate_primary_menu_cache(void) {
    // A command can change any room/object/action interaction state; one
    // generation bump retires every entry without walking the array.
    primary_menu_generation++;
    primary_menu_refresh_needed = false;
    cancel_menu_filter();
    menu_prefill_finished = false;
    menu_prefill_idle = 0;
}
static PrimaryMenuCache *cached_primary_menu(unsigned object, bool is_carried) {
    for (unsigned i = 0; i < PRIMARY_MENU_CACHE; i++) {
        PrimaryMenuCache *entry = &primary_menu_cache[i];
        if (entry->valid && entry->generation == primary_menu_generation &&
            entry->chapter == chapter && entry->carried == is_carried &&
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
static char room_name[Z_NAME_MAX], command[COMMAND_SIZE];
static unsigned key_cursor, dial_digits, dial_cursor, category_row;
static uint8_t digits[3];
static WordMode word_mode;
static unsigned letter_cursor, word_cursor, word_count, spoken_count;
static bool word_delete_focused;
static uint16_t words[1024], spoken[WORDS_PER_COMMAND];
static void collect_paths(void);
static unsigned hint_browser_count(void);

static char response[7168];
static uint16_t page_offsets[256];
static unsigned response_size, page_count, page, page_before_review;
static bool text_truncated;
static char transcript[TRANSCRIPT_CAPACITY];
static char transcript_expanded[TRANSCRIPT_ENTRY_CAPACITY];
static uint16_t transcript_start[TRANSCRIPT_ENTRIES], transcript_length[TRANSCRIPT_ENTRIES];
// Cache short entries; zero also lets long entries be counted on demand.
static uint8_t transcript_rows[TRANSCRIPT_ENTRIES];
static unsigned transcript_used, transcript_count, transcript_page;
static char pending_command[COMMAND_SIZE];
static bool transcript_trimmed;
// One-based index of the pinned room description, or zero if absent.
static unsigned room_entry GRAPH_STATE_SECTION;
static unsigned room_text_page GRAPH_STATE_SECTION, room_text_pages GRAPH_STATE_SECTION;
static bool show_room_text GRAPH_STATE_SECTION;
static PuzzleMap puzzle_map;
static unsigned scene_animation_stage(void);

static const struct { const char *name; Screen destination; const char *command; } room_options[] = {
    {"Paths", PATHS, NULL}, {"Speak...", SPEAK, NULL}, {"Choose command words...", LETTERS, NULL},
    {"Nearby objects", NEARBY, NULL},
    {"Score", EXPLORE, "score"},
    {"Wait", EXPLORE, "wait"}, {"Look", EXPLORE, "look"}, {"Check health", EXPLORE, "diagnose"},
    {"Take all", EXPLORE, "take all"}, {"Drop all", EXPLORE, "drop all"},
    {"Pray", EXPLORE, "pray"}, {"Launch", EXPLORE, "launch"}, {"Dive", EXPLORE, "dive"},
    {"Listen", EXPLORE, "listen"}
};
enum { ROOM_ACTION_FIRST_TURN = 5 };
static const struct { const char *name; WordMode mode; const char *command; } speech_options[] = {
    {"Say...", WORDS_SAY, NULL}, {"Answer...", WORDS_ANSWER, NULL}, {"Greet...", WORDS_GREET, NULL},
    {"Yes", WORDS_SAY, "yes"}, {"No", WORDS_SAY, "no"}
};
static const char *const wizard_spell_names[] = {
    "fall", "float", "freeze", "fence", "fierce", "ferment", "fear",
    "feeble", "fumble", "filch", "fantasize", "fireproof"
};
static const char *const word_titles[] = {
    [WORDS_SAY] = "Say", [WORDS_ANSWER] = "Answer",
    [WORDS_COMMAND] = "Command words", [WORDS_GREET] = "Greet"
};
static const char *const category_options[] = {"Inspect", "Handle", "Use", "Combine", "Use a tool", "Movement"};
static const ActionGroup groups[] = {INSPECT, HANDLE, USE, COMBINE, TOOLS, MOVE};
static const char *const pause_options[] = {
    "Resume", "Story so far", "Save game", "Restore saved game", "Map", "Last response",
    "Enter command...", "Controls", "Return to trilogy", "Hints", "Audio", "Achievements",
    "Description length", "Adjust difficulty"
};
enum { PAUSE_HINTS_ROW = 9, PAUSE_AUDIO_ROW = 10, PAUSE_AWARDS_ROW = 11,
       PAUSE_DESCRIPTION_ROW = 12, PAUSE_DIFFICULTY_ROW = 13, HINT_STEPS = 3 };
enum { GAME_TAB, STORY_TAB, TOOLS_TAB, PAUSE_TAB_COUNT };
static const char *const pause_tabs[] = {"Game", "Story", "Tools"};
static const unsigned pause_rows[][6] = {
    {0, PAUSE_AWARDS_ROW, 2, PAUSE_DIFFICULTY_ROW, 3, 8}, {4, 1, 9, 5},
    {PAUSE_AUDIO_ROW, 7, 6, PAUSE_DESCRIPTION_ROW}
};
static const unsigned pause_counts[] = {6, 4, 4};
static const struct { const char *name, *summary, *command; } description_modes[] = {
    {"Brief", "Full on your first visit.", "brief"},
    {"Verbose", "Full on every visit.", "verbose"},
    {"Superbrief", "Room name only.", "superbrief"},
};
enum { DESCRIPTION_COUNT = sizeof description_modes / sizeof *description_modes };
static const struct { const char *name, *summary; unsigned option; } difficulty_choices[] = {
    {"Increased carrying capacity", "Carry 25 more units.", DIFFICULTY_CAPACITY},
    {"Predictable pickups", "Skip ordinary pickup fumbles.", DIFFICULTY_PICKUPS},
    {"Longer-lasting light", "Lantern, candles, and matches burn longer.", DIFFICULTY_LIGHT},
    {"Gentler combat", "Softer hits and fewer hostile spells.", DIFFICULTY_COMBAT},
    {"Gentler thief", "The thief leaves your light sources alone.", DIFFICULTY_THIEF},
    {"More time in hazards", "Selected hazards advance more slowly.", DIFFICULTY_HAZARDS},
    {"Keep belongings on death", "Your things stay with you when you die.", DIFFICULTY_BELONGINGS},
    {"Hint nudges", "Flags a room where a hint could help.", DIFFICULTY_HINTS},
};
enum { DIFFICULTY_COUNT = sizeof difficulty_choices / sizeof *difficulty_choices };
static unsigned controls_tab;

enum { ROOM_HINTS, NEXT_STEP_HINTS, ALL_HINTS, HINT_HOME_COUNT };
enum { HINT_BROWSER_ROWS = 4 }; // Hint topics shown per page.
static bool hint_local, hint_from_next_steps;
typedef struct {
    uint8_t chapter, room;
    const char *steps[HINT_STEPS];
} RoomHint;
static const RoomHint room_hints[] = {
    {0, ZORK1_CYCLOPS_ROOM, {"The Cyclops pays attention to what you carry.",
             "Offer him lunch, then think about what he asks for.",
             "Give him lunch and then the open bottle of water. He will fall asleep and leave the stairs unguarded."}},
    {0, ZORK1_ALTAR, {"The book on the altar is worth reading closely.",
              "Pay attention to where the original lines of the commandment begin.",
              "Read the first letters of the commandment's lines. They spell a name that frightens the Cyclops."}},
    {0, ZORK1_LOUD_ROOM, {"Try a harmless command and notice what comes back to you.",
              "The sound in this room is part of the puzzle.",
              "Send ECHO from Choose command words, then take the platinum bar."}},
    {1, ZORK2_RIDDLE_ROOM, {"The door expects a spoken answer.",
              "Think of a place where people draw up water.",
              "Use Speak, then Answer, and select WELL."}},
    {1, ZORK2_CIRCULAR_ROOM, {"Look at the bucket, and consider what you can put in it.",
              "The bucket follows the weight of the water.",
              "Enter the bucket and pour water into it. Recover the water with the teapot to come back down."}},
    {1, ZORK2_MENHIR_ROOM, {"The stone can be moved with help from magic.",
              "The white book explains how to direct the Wizard's wand.",
              "Aim or wave the wand at the menhir. Then use Say to cast FLOAT."}},
    {2, ZORK3_FLATHEAD_OCEAN_181, {"Watch the water for someone who might hear you.",
              "When the ship comes in sight, try getting the sailor's attention.",
              "Use Hail sailor while the ship is visible. Take what the sailor throws you."}},
    {2, ZORK3_BEAM_ROOM, {"The light beam is part of a mechanism.",
                          "Leave something solid in the beam, then try the controls nearby.",
                          "Use the sword to interrupt the beam. Press the red button in the Button Room, then go north into the mirror."}},
    {2, ZORK3_ROYAL_PUZZLE_ROOM, {"Look to survey the square around you.",
                                  "Sandstone walls can slide. Marble walls stay put.",
                                  "At the starting square, push the east wall, then use Paths to move south."}}
};
typedef struct {
    const char *title;
    const char *const *clues;
    uint16_t parent, first, count;
} HintEntry;
typedef struct {
    uint8_t chapter, room;
    uint16_t target, entry;
    const char *label;
} ContextHint;
#include "invisiclues.inc"

static unsigned hint_step, hint_offset, hint_menu;
static const HintEntry *hint_topic;
static const char *hint_context_label;
static const char *const slot_options[] = {"Continue saved game", "New game"};
static const char *const return_options[] = {"Keep playing", "Return to trilogy"};
static const char *const restore_options[] = {"Keep playing", "Restore saved game"};
static const char *const finished_options[] = {"Restart chapter", "Restore saved game", "Return to trilogy"};
static const char keys[] = "abcdefghijklmnopqrstuvwxyz0123456789.,'\"-!?:/()&";
enum { KEYBOARD_DELETE = sizeof keys - 1, KEYBOARD_KEY_COUNT = sizeof keys };

static void number(char *out, int value) {
    char reverse[6];
    unsigned count = 0, n = value < 0 ? -value : value;
    if (value < 0) *out++ = '-';
    do {
        reverse[count++] = '0' + n % 10;
        n /= 10;
    } while (n);
    while (count) *out++ = reverse[--count];
    *out = 0;
}

// Every page or position counter reads "n/total".
static void counter_text(char out[16], unsigned position, unsigned total) {
    char count[8];
    number(out, (int)position);
    append_text(out, 16, "/");
    number(count, (int)total);
    append_text(out, 16, count);
}

static int direction_label_width(unsigned direction, const char *const directions[12]) {
    if (direction >= 4 && direction <= 7) return label_width(directions[0]);
    return label_width(directions[direction]);
}

static void draw_direction_label(int x, int y, unsigned direction, const char *const directions[12], Color color) {
    if (direction < 4 || direction > 7) {
        label(x, y, directions[direction], color);
        return;
    }

    // The right-angle corner marks the exit direction. Bit zero is on the left.
    static const uint8_t diagonal_triangles[4][5] = {
        {31, 30, 28, 24, 16}, // Northeast
        {16, 24, 28, 30, 31}, // Southeast
        {1, 3, 7, 15, 31},    // Southwest
        {31, 15, 7, 3, 1},    // Northwest
    };
    const uint8_t *rows = diagonal_triangles[direction - 4];
    for (int row = 0; row < 5; row++)
        for (int col = 0; col < 5; col++)
            if (rows[row] & (1 << col)) pixel(x + col, y + row + 1, color);
}

static unsigned shore_swim_direction(unsigned room) {
    if (chapter == 2) {
        if (room == ZORK3_SOUTH_SHORE) return 0; // North
        if (room == ZORK3_WEST_SHORE) return 1;  // East
    }
    return GRAPH_DIR_OTHER;
}

// An exit property's size gives its kind: one byte is a plain exit, and the rest are
// these. A routine exit takes three bytes.
enum { EXIT_REFUSED = 2, EXIT_FLAG = 4, EXIT_DOOR = 5 };

// The story only ever answers these with a refusal message. The lake shores in
// Zork III look the same, but Paths swims from them.
static bool always_refused(unsigned room, unsigned direction) {
    const uint8_t *exit;
    return z_property(room, path_properties[direction], &exit) == EXIT_REFUSED &&
           direction != shore_swim_direction(room);
}

// Refusals worth reading: a joke, a clue, or a piece of the story. Paths keeps these.
static bool refusal_worth_reading(unsigned room, unsigned direction) {
    static const struct { uint8_t chapter, room, direction; } kept[] = {
        {0, ZORK1_TORCH_ROOM, 8},          // Torch Room: the rope is out of reach.
        {0, ZORK1_DAMP_CAVE, 2},           // Damp Cave: too narrow for most insects.
        {0, ZORK1_CELLAR, 3},              // Cellar: the ramp.
        {0, ZORK1_FALLS, 9},               // Aragain Falls: a long way down.
        {0, ZORK1_WEST_OF_HOUSE, 1},       // West of House: the boarded door.
        {0, ZORK1_FOREST_87, 3},           // Forest: needs a machete.
        {0, ZORK1_CHASM, 9},               // Chasm: are you out of your mind?
        {0, ZORK1_FRIGID_RIVER_174, 3},    // Frigid River: steering off the rocks.
        {0, ZORK1_SHAFT_ROOM, 9},          // Shaft Room: you wouldn't fit.
        {0, ZORK1_EAST_OF_CHASM, 9},       // East of Chasm: the infernal regions.
        {1, ZORK2_INSIDE_THE_BARROW, 11},  // Inside the Barrow: the door shut behind you.
        {1, ZORK2_NARROW_TUNNEL, 9},       // Narrow Tunnel: nearly a fatal fall.
        {1, ZORK2_TEA_ROOM, 1},            // Tea Room: the mouse hole.
        {1, ZORK2_DEPOSITORY, 0},          // Safety Depository: the curtain of light.
        {1, ZORK2_DEEP_FORD, 1},           // Deep Ford: nearly drowning.
        {1, ZORK2_DEEP_FORD, 3},           // Deep Ford: a drier route.
        {2, ZORK3_MUSEUM_ENTRANCE, 3},     // Museum Entrance, 776: the guards locked the door.
        {2, ZORK3_PARAPET, 0},             // Parapet: the fire pit.
        {2, ZORK3_MUSEUM_ENTRANCE_ALT, 3}, // Museum Entrance, 947: the door is rusted shut.
        {2, ZORK3_FLATHEAD_OCEAN_181, 3},  // Flathead Ocean: you wouldn't last a minute.
        {2, ZORK3_ROOM_8, 1},              // Room 8: a fierce wind.
        {2, ZORK3_AQUEDUCT, 8},            // Aqueduct: no way back up the manhole.
        {2, ZORK3_ENDLESS_STAIR, 8},       // Endless Stair: the stairs are endless.
        {2, ZORK3_CLIFF_LEDGE, 8},         // Cliff Ledge: no climbing back up the rope.
    };
    for (unsigned i = 0; i < sizeof(kept) / sizeof(*kept); i++)
        if (kept[i].chapter == chapter && kept[i].room == room && kept[i].direction == direction) return true;
    return false;
}

static bool stream_boat_instruction(unsigned room, unsigned direction) {
    return chapter == 0 && room == ZORK1_STREAM && direction == 9;
}

static const struct {
    uint16_t year;
    uint8_t entrance, technology, jewel, puzzle_entrance, side_room;
} museum_eras[] = {
    {776, ZORK3_MUSEUM_ENTRANCE, ZORK3_TECHNOLOGY_PAST, ZORK3_JEWEL_PAST, 0, 0},
    {947, ZORK3_MUSEUM_ENTRANCE_ALT, ZORK3_TECHNOLOGY_947, ZORK3_JEWEL_947,
     ZORK3_PUZZLE_ENTRANCE, ZORK3_SIDE_ROOM},
    {948, ZORK3_MUSEUM_ENTRANCE_PRESENT, ZORK3_TECHNOLOGY_PRESENT, ZORK3_JEWEL_PRESENT,
     ZORK3_PUZZLE_ENTRANCE_ALT, ZORK3_SIDE_ROOM_ALT},
};

static bool carousel_room(unsigned room) { return chapter == 1 && room == ZORK2_CAROUSEL; }

static bool carousel_stopped(void) {
    return chapter == 1 && z_global(ZORK2_CAROUSEL_STOPPED); // The Machine Room's field switch.
}

static unsigned fixed_exit_destination(unsigned room, unsigned direction) {
    const uint8_t *exit;
    return z_property(room, path_properties[direction], &exit) == 1 ? exit[0] : 0;
}

static bool bat_protected(void) {
    return z_parent(ZORK1_GARLIC) == chapters[0].player;
}

static bool frigid_river(unsigned room) {
    return room == ZORK1_FRIGID_RIVER_37 || room == ZORK1_FRIGID_RIVER_174 || room == ZORK1_FRIGID_RIVER_45 ||
        room == ZORK1_FRIGID_RIVER_182 || room == ZORK1_FRIGID_RIVER_53;
}

static bool river_drift(unsigned from, unsigned to) {
    return chapter == 0 && frigid_river(from) && frigid_river(to) &&
           fixed_exit_destination(from, 9) == to;
}

static bool requires_boat(unsigned from, unsigned to) {
    return chapter == 0 && to && (frigid_river(from) || frigid_river(to) ||
        (from == ZORK1_RESERVOIR && to == ZORK1_STREAM) ||
        ((from == ZORK1_RESERVOIR || to == ZORK1_RESERVOIR) && !z_global(ZORK1_RESERVOIR_DRAINED)));
}

static bool boat_occupied_at(unsigned room) {
    return z_parent(chapters[0].player) == ZORK1_MAGIC_BOAT && z_parent(ZORK1_MAGIC_BOAT) == room;
}

static unsigned reservoir_shore_destination(unsigned room, unsigned direction) {
    if (room == ZORK1_RESERVOIR_SOUTH && direction == 0) return ZORK1_RESERVOIR;
    if (room == ZORK1_RESERVOIR_NORTH && direction == 2) return ZORK1_RESERVOIR;
    if (room == ZORK1_RESERVOIR) {
        if (direction == 0) return ZORK1_RESERVOIR_NORTH;
        if (direction == 2) return ZORK1_RESERVOIR_SOUTH;
    }
    return 0;
}

static bool trapdoor_open(void) {
    return z_attr(ZORK1_TRAP_DOOR, ATTR_OPEN) && !z_attr(ZORK1_TRAP_DOOR, ZORK1_ATTR_INVISIBLE);
}

static unsigned trapdoor_direction(unsigned from, unsigned to) {
    if (chapter == 0) {
        if (from == ZORK1_LIVING_ROOM && to == ZORK1_CELLAR) return 9;
        if (from == ZORK1_CELLAR && to == ZORK1_LIVING_ROOM) return 8;
    }
    return GRAPH_DIR_OTHER;
}

static unsigned rainbow_exit(unsigned room, unsigned direction) {
    if (room == ZORK1_FALLS && (direction == 3 || direction == 8)) return ZORK1_RAINBOW;
    if (room == ZORK1_RAINBOW_END && (direction == 1 || direction == 4 || direction == 8))
        return ZORK1_RAINBOW;
    if (room == ZORK1_RAINBOW && (direction == 1 || direction == 3))
        return fixed_exit_destination(room, direction);
    return 0;
}

static unsigned guardian_passage_destination(unsigned room, unsigned direction) {
    bool north = direction == 0 || direction == 4 || direction == 7;
    bool south = direction == 2 || direction == 5 || direction == 6;
    if (north && room == ZORK3_GUARDIANS_SOUTH) return ZORK3_GUARDIANS_HALL;
    if (south && room == ZORK3_GUARDIANS_NORTH) return ZORK3_GUARDIANS_HALL;
    if (room == ZORK3_GUARDIANS_HALL) {
        if (north) return ZORK3_GUARDIANS_NORTH;
        if (south) return ZORK3_GUARDIANS_SOUTH;
    }
    if (fixed_exit_destination(room, direction) == ZORK3_GUARDIANS_HALL)
        return ZORK3_GUARDIANS_HALL;
    return 0;
}

static unsigned protected_guardian_destination(unsigned room, unsigned direction) {
    unsigned destination = guardian_passage_destination(room, direction);
    if (!destination) return 0;
    unsigned turns = z_guardian_protection_turns_remaining();
    unsigned current = z_global(Z_GLOBAL_LOCATION);
    if (room == current && turns) return destination;
    // A two-step crossing must enter the middle room immediately. Replan
    // after every turn instead of spending today's protection on a future leg.
    if (turns >= 2 && room == ZORK3_GUARDIANS_HALL &&
        (current == ZORK3_GUARDIANS_SOUTH || current == ZORK3_GUARDIANS_NORTH))
        return destination;
    return 0;
}

static unsigned museum_door_destination(unsigned room, unsigned direction) {
    unsigned active_year = z_global(ZORK3_ACTIVE_MUSEUM_YEAR);
    for (unsigned i = 0; i < sizeof(museum_eras) / sizeof(*museum_eras); i++) {
        if (museum_eras[i].year != active_year) continue;
        unsigned entrance = museum_eras[i].entrance;
        unsigned technology = museum_eras[i].technology;
        unsigned jewel = museum_eras[i].jewel;
        if ((room == entrance && direction == 0) ||
            (room == technology && (direction == 2 || direction == 11)))
            return z_attr(ZORK3_WOODEN_DOOR_82, ATTR_OPEN) ? (room == entrance ? technology : entrance) : 0;
        if ((room == entrance && direction == 1) ||
            (room == jewel && (direction == 3 || direction == 11)))
            return z_attr(ZORK3_STONE_DOOR, ATTR_OPEN) ? (room == entrance ? jewel : entrance) : 0;
        break;
    }
    return 0;
}

static unsigned squeeze_destination(unsigned room, unsigned direction) {
    if (room == ZORK1_DRAFTY_ROOM && (direction == 1 || direction == 11)) return ZORK1_TIMBER_ROOM;
    if (room == ZORK1_TIMBER_ROOM && direction == 3) return ZORK1_DRAFTY_ROOM;
    return 0;
}

static bool player_carries_through_containers(unsigned object) {
    for (unsigned depth = 0, parent = z_parent(object); parent && depth < TARGET_LIMIT;
         depth++, parent = z_parent(parent))
        if (parent == chapters[chapter].player) return true;
    return false;
}

static bool bank_alarm_blocks_exit(void) {
    return player_carries_through_containers(ZORK2_BANK_BILLS) ||
           player_carries_through_containers(ZORK2_BANK_PORTRAIT);
}

static bool bank_teller_connection(unsigned from, unsigned to) {
    if (chapter != 1 || (from != ZORK2_DEPOSITORY && to != ZORK2_DEPOSITORY)) return false;
    unsigned teller = from == ZORK2_DEPOSITORY ? to : from;
    return teller == ZORK2_EAST_TELLER || teller == ZORK2_WEST_TELLER;
}

static unsigned white_cliffs_footpath_destination(unsigned room, unsigned direction) {
    if (room == ZORK1_WHITE_CLIFFS_BEACH) {
        if (direction == 2) return ZORK1_WHITE_CLIFFS_SHORE;
        if (direction == 3) return ZORK1_DAMP_CAVE;
    }
    if (room == ZORK1_WHITE_CLIFFS_SHORE && direction == 0) return ZORK1_WHITE_CLIFFS_BEACH;
    return 0;
}

static const char *white_cliffs_footpath_restriction(unsigned room) {
    if (boat_occupied_at(room)) return "Leave boat";
    // The story checks whether the player is carrying the inflated boat.
    if (z_parent(ZORK1_MAGIC_BOAT) == chapters[0].player) return "Too bulky";
    return NULL;
}

static bool dome_descent(unsigned room, unsigned direction) {
    return chapter == 0 && room == ZORK1_DOME_ROOM && direction == 9;
}

static bool altar_descent(unsigned room, unsigned direction) {
    return chapter == 0 && room == ZORK1_ALTAR && direction == 9;
}

static const char *path_restriction(unsigned room, unsigned direction, unsigned fixed) {
    if (chapter == 0) {
        if (dome_descent(room, direction) && !z_global(ZORK1_DOME_ROPE_TIED))
            return dome_rope_available() ? "Tie rope" : "Need rope";
        if (altar_descent(room, direction) && z_parent(ZORK1_COFFIN) == chapters[0].player)
            return "Drop coffin";
        if (white_cliffs_footpath_destination(room, direction))
            return white_cliffs_footpath_restriction(room);
        if (squeeze_destination(room, direction) && !story_drafty_squeeze_fits()) return "Too bulky";
        if (room == ZORK1_DAM_BASE && fixed == ZORK1_DAM && boat_occupied_at(room))
            return "Leave boat";
        if (room == ZORK1_RESERVOIR && fixed == ZORK1_STREAM) {
            if (!boat_occupied_at(room)) return "Need boat";
            if (direction == 8) return "Use West";
        }
    } else if (chapter == 1) {
        if ((room == ZORK2_WIDE_LEDGE && direction == 2) ||
            (room == ZORK2_DUSTY_ROOM && direction == 0)) {
            if (z_attr(ZORK2_DUSTY_ROOM, ZORK2_ATTR_ROOM_COLLAPSED) ||
                z_attr(ZORK2_WIDE_LEDGE, ZORK2_ATTR_ROOM_COLLAPSED))
                return "Debris";
            if (room == ZORK2_WIDE_LEDGE && z_dusty_room_collapse_turns_remaining() == 1)
                return "Collapse due";
        }
        if (room == ZORK2_DEPOSITORY && (direction == 1 || direction == 3) &&
            bank_alarm_blocks_exit()) return "Bank alarm";
        if (room == ZORK2_STONE_BRIDGE && direction == 0 && z_parent(ZORK2_DRAGON) == room)
            return "Dragon";
        if (room == ZORK2_AQUARIUM_ROOM && direction == 10) return "Dangerous";
    } else if (chapter == 2) {
        if (room == ZORK3_UNDERWATER && direction == 8 && z_lake_roc_pending()) return "Dangerous";
        if ((fixed == ZORK3_GUARDIANS_HALL || room == ZORK3_GUARDIANS_HALL ||
             room == ZORK3_GUARDIANS_SOUTH || room == ZORK3_GUARDIANS_NORTH) &&
            guardian_passage_destination(room, direction) && !protected_guardian_destination(room, direction))
            return "Guardians";
        if (z_parent(ZORK3_HOODED_FIGURE) == room &&
            z_global(ZORK3_HOOD_BLOCKED_PROPERTY) == path_properties[direction])
            return "Blocked";
    }
    return NULL;
}

static unsigned zork1_maze_descent(unsigned room, unsigned direction) {
    if (chapter != 0 || direction != 9) return 0;
    // Release 119's MAZE-DIODES routine has four fixed, one-way descents.
    switch (room) {
        case ZORK1_MAZE_19: return ZORK1_MAZE_193;
        case ZORK1_MAZE_42: return ZORK1_MAZE_218;
        case ZORK1_MAZE_81: return ZORK1_MAZE_152;
        case ZORK1_MAZE_158: return ZORK1_DEAD_END_147;
        default: return 0;
    }
}

static unsigned stateful_passage_destination(unsigned room, unsigned direction) {
    if (direction >= GRAPH_DIR_OTHER) return 0;
    if (chapter == 0) {
        if (dome_descent(room, direction) && z_global(ZORK1_DOME_ROPE_TIED))
            return ZORK1_TORCH_ROOM;
        // The altar routine checks the coffin's parent on every command.
        if (altar_descent(room, direction) && z_parent(ZORK1_COFFIN) != chapters[0].player)
            return ZORK1_CAVE_BELOW_ALTAR;
        unsigned descent = zork1_maze_descent(room, direction);
        if (descent) return descent;
        unsigned cliff = white_cliffs_footpath_destination(room, direction);
        if (cliff) return white_cliffs_footpath_restriction(room) ? 0 : cliff;
        unsigned squeeze = squeeze_destination(room, direction);
        if (squeeze && story_drafty_squeeze_fits()) return squeeze;
        if (((room == ZORK1_GRATING_CLEARING && direction == 9) ||
             (room == ZORK1_GRATING_ROOM && direction == 8)) &&
            !z_attr(ZORK1_GRATING, ZORK1_ATTR_INVISIBLE) && z_attr(ZORK1_GRATING, ATTR_OPEN))
            return room == ZORK1_GRATING_CLEARING ? ZORK1_GRATING_ROOM : ZORK1_GRATING_CLEARING;
        if (room == ZORK1_LIVING_ROOM && direction == 9 && trapdoor_open()) return ZORK1_CELLAR;
        if (room == ZORK1_CELLAR && direction == 8 && trapdoor_open()) return ZORK1_LIVING_ROOM;
        if (room == ZORK1_HADES_GATE && (direction == 2 || direction == 10) &&
            z_global(ZORK1_HADES_CLEARED))
            return ZORK1_LAND_OF_THE_DEAD;
        if (room == ZORK1_TROLL_ROOM && z_global(ZORK1_TROLL_PASSAGE_CLEAR)) {
            if (direction == 1) return ZORK1_EAST_WEST_PASSAGE;
            if (direction == 3) return ZORK1_MAZE_ENTRANCE;
        }
        unsigned shore = reservoir_shore_destination(room, direction);
        if (shore && z_global(ZORK1_RESERVOIR_DRAINED)) return shore;
        unsigned rainbow = rainbow_exit(room, direction);
        if (rainbow && z_global(ZORK1_RAINBOW_SOLID)) return rainbow; // The sceptre can toggle solidity.
        unsigned fixed = fixed_exit_destination(room, direction);
        // The Dome Room pulls ghosts over the railing on entry.
        if (fixed == ZORK1_DOME_ROOM && z_zork1_player_is_ghost()) return ZORK1_TORCH_ROOM;
        if (room == ZORK1_DAM_BASE && fixed == ZORK1_DAM && !boat_occupied_at(room))
            return fixed;
        if (room == ZORK1_RESERVOIR && fixed == ZORK1_STREAM)
            return direction == 3 && boat_occupied_at(room) ? fixed : 0;
        if (requires_boat(room, fixed) && !(direction == 9 && frigid_river(room)) &&
            boat_occupied_at(room))
            return fixed;
        if (room == ZORK1_BEHIND_HOUSE && direction == 10 && z_attr(ZORK1_KITCHEN_WINDOW, ATTR_OPEN))
            return ZORK1_KITCHEN;
        if (room == ZORK1_KITCHEN && direction == 11 && z_attr(ZORK1_KITCHEN_WINDOW, ATTR_OPEN))
            return ZORK1_BEHIND_HOUSE;
        if (room == ZORK1_CYCLOPS_ROOM && direction == 8 && z_global(ZORK1_CYCLOPS_PASSABLE))
            return ZORK1_TREASURE_ROOM;
        if (((room == ZORK1_CYCLOPS_ROOM && direction == 1) ||
             (room == ZORK1_LIVING_ROOM && direction == 3)) && z_global(ZORK1_CYCLOPS_FLED))
            return ZORK1_STRANGE_PASSAGE;
        if (fixed == ZORK1_BAT_ROOM && bat_protected())
            return ZORK1_BAT_ROOM;
    } else if (chapter == 1) {
        if (room == ZORK2_NARROW_LEDGE && direction == 3 && zork2_volcano_escape_open())
            return ZORK2_VOLCANO_BOTTOM;
        if (room == ZORK2_DEPOSITORY && (direction == 1 || direction == 3) &&
            !bank_alarm_blocks_exit())
            return direction == 1 ? ZORK2_EAST_TELLER : ZORK2_WEST_TELLER;
        if ((room == ZORK2_EAST_TELLER && direction == 1) ||
            (room == ZORK2_WEST_TELLER && direction == 3))
            return ZORK2_DEPOSITORY;
        if (room == ZORK2_LOW_ROOM && !carousel_stopped()) {
            if (direction == 1) return ZORK2_MACHINE_ROOM;
            if (direction == 5 || direction == 11) return ZORK2_TEA_ROOM;
        }
        if (room == ZORK2_GUARDED_ROOM && (direction == 2 || direction == 10) &&
            z_attr(ZORK2_COBWEB_DOOR, ATTR_OPEN))
            return ZORK2_WORKSHOP;
        if (room == ZORK2_WORKSHOP && (direction == 0 || direction == 11) &&
            z_attr(ZORK2_COBWEB_DOOR, ATTR_OPEN))
            return ZORK2_GUARDED_ROOM;
        if (room == ZORK2_CERBERUS_ROOM && (direction == 1 || direction == 10) &&
            z_global(ZORK2_CERBERUS_COLLARED))
            return ZORK2_CRYPT_ANTEROOM;
        if (z_global(ZORK2_MENHIR_POSITION)) {
            if (room == ZORK2_MENHIR_ROOM && direction == 6) return ZORK2_KENNEL;
            if (room == ZORK2_KENNEL && (direction == 4 || direction == 11)) return ZORK2_MENHIR_ROOM;
        }
        if (room == ZORK2_ANGLED_ENTRY && direction == 9 && z_global(ZORK2_DIAMOND_SOLVED))
            return ZORK2_CERBERUS_ROOM;
        if (z_global(ZORK2_MARBLE_SHORTCUT_OPEN)) {
            if (room == ZORK2_MARBLE_HALL && direction == 1) return ZORK2_PATH_NEAR_STREAM;
            if (room == ZORK2_PATH_NEAR_STREAM && direction == 3) return ZORK2_MARBLE_HALL;
        }
        if (room == ZORK2_RIDDLE_ROOM && direction == 1 && z_attr(ZORK2_RIDDLE_DOOR, ATTR_OPEN))
            return ZORK2_PEARL_ROOM;
        if (room == ZORK2_ICE_ROOM && direction == 3 && z_global(ZORK2_GLACIER_MELTED))
            return ZORK2_LAVA_ROOM;
        if (z_attr(ZORK2_CRYPT_DOOR, ATTR_OPEN)) {
            if (room == ZORK2_CRYPT_ANTEROOM && (direction == 2 || direction == 10))
                return ZORK2_CRYPT;
            if (room == ZORK2_CRYPT && direction == 0) return ZORK2_CRYPT_ANTEROOM;
        }
        if (room == ZORK2_TINY_ROOM && direction == 10 && z_attr(ZORK2_OAK_DOOR, ATTR_OPEN)) return ZORK2_DREARY_ROOM;
        if (room == ZORK2_DREARY_ROOM && direction == 11 && z_attr(ZORK2_OAK_DOOR, ATTR_OPEN)) return ZORK2_TINY_ROOM;
        if (carousel_room(room) && carousel_stopped() && direction < 8)
            return fixed_exit_destination(room, direction);
    } else if (chapter == 2) {
        unsigned guarded = protected_guardian_destination(room, direction);
        if (guarded) return guarded;
        if (room == ZORK3_DUNGEON_ENTRANCE && direction == 2)
            return ZORK3_GUARDIANS_NORTH;
        if (z_global(ZORK3_AQUEDUCT_LINK_OPEN)) {
            if (room == ZORK3_HIGH_ARCH && direction == 0) return ZORK3_WATER_SLIDE;
            if (room == ZORK3_WATER_SLIDE && direction == 2) return ZORK3_HIGH_ARCH;
        }
        if (z_attr(ZORK3_ENGRAVINGS_SECRET_DOOR, ATTR_OPEN)) {
            if (room == ZORK3_BUTTON_ROOM && (direction == 8 || direction == 2))
                return ZORK3_ENGRAVINGS_ROOM;
            if (room == ZORK3_ENGRAVINGS_ROOM && (direction == 9 || direction == 0))
                return ZORK3_BUTTON_ROOM;
        }
        if (room == ZORK3_CLIFF_TOP && direction == 9 && story_cliff_rope_lowered())
            return ZORK3_CLIFF_LEDGE;
        if (zork3_great_door_cleft_open()) {
            if (room == ZORK3_GREAT_DOOR && direction == 1) return ZORK3_MUSEUM_ENTRANCE_PRESENT;
            if (room == ZORK3_MUSEUM_ENTRANCE_PRESENT && direction == 3) return ZORK3_GREAT_DOOR;
        }
        if (z_attr(ZORK3_CELL_DOOR, ATTR_OPEN)) {
            if (room == ZORK3_NORTH_CORRIDOR && direction == 2) return ZORK3_PRISON_CELL;
            if (room == ZORK3_PRISON_CELL && (direction == 0 || direction == 11))
                return ZORK3_NORTH_CORRIDOR;
        }
        // The story keeps the encounter room after clearing the blocked exit.
        if (room == z_global(ZORK3_HOOD_ENCOUNTER_ROOM) && !z_global(ZORK3_HOOD_BLOCKED_PROPERTY))
            return fixed_exit_destination(room, direction);
        return museum_door_destination(room, direction);
    }
    return 0;
}

static bool movable_container(unsigned container) {
    return (chapter == 1 && (container == ZORK2_BUCKET || container == ZORK2_BALLOON)) ||
           (chapter == 2 && (container == ZORK3_GOLD_MACHINE || container == ZORK3_MACHINE_SEAT));
}

static bool balloon_flight_room(unsigned room) {
    return room == ZORK2_VOLCANO_CORE || room == ZORK2_VOLCANO_BY_VIEWING_LEDGE ||
        room == ZORK2_VOLCANO_NEAR_SMALL_LEDGE || room == ZORK2_VOLCANO_NEAR_WIDE_LEDGE;
}

static bool mirror_interior(unsigned room) { return chapter == 2 && room == ZORK3_MIRROR_INTERIOR; }

static bool zork1_mirror_crossing(unsigned from, unsigned to) {
    return chapter == 0 &&
           ((from == ZORK1_MIRROR_NORTH && to == ZORK1_MIRROR_SOUTH) ||
            (from == ZORK1_MIRROR_SOUTH && to == ZORK1_MIRROR_NORTH));
}

static bool cage_transfer(unsigned from, unsigned to) {
    return chapter == 1 &&
           ((from == ZORK2_DINGY_CLOSET && to == ZORK2_GAS_CAGE) ||
            (from == ZORK2_GAS_CAGE && to == ZORK2_DINGY_CLOSET));
}

static bool volcano_escape(unsigned from, unsigned to) {
    return chapter == 1 && from == ZORK2_NARROW_LEDGE && to == ZORK2_VOLCANO_BOTTOM;
}

static bool bank_portal(unsigned from, unsigned to) {
    if (chapter != 1 || (from != 200 && to != 200)) return false;
    unsigned other = from == 200 ? to : from;
    return other == 2 || other == 64 || other == 102 || other == 204;
}

static bool banker_escort(unsigned from, unsigned to) {
    return chapter == 1 && from == ZORK2_BANK_SMALL_ROOM && to == ZORK2_BANK_ENTRANCE;
}

static unsigned museum_year(unsigned room) {
    for (unsigned i = 0; i < sizeof(museum_eras) / sizeof(*museum_eras); i++) {
        if (room == museum_eras[i].entrance || room == museum_eras[i].technology ||
            room == museum_eras[i].jewel) return museum_eras[i].year;
    }
    return 0;
}

static bool museum_time_jump(unsigned from, unsigned to) {
    if (chapter != 2) return false;
    unsigned start = museum_year(from), end = museum_year(to);
    return start && end && start != end;
}

static bool scenic_vista_return_edge(const GraphEdge *edge) {
    if (chapter != 2 || edge->to != ZORK3_SCENIC_VISTA) return false;
    // Older saves could record a compass command for the timed return.
    unsigned direction = edge->dir_flags & GRAPH_DIRECTION_MASK;
    return (edge->dir_flags & GRAPH_TRANSFER) || direction >= GRAPH_DIR_OTHER ||
           fixed_exit_destination(edge->from, direction) != ZORK3_SCENIC_VISTA;
}

static bool cliff_rope_lift(unsigned from, unsigned to) {
    return chapter == 2 && from == ZORK3_CLIFF_LEDGE && to == ZORK3_CLIFF_TOP;
}

static bool rotating_prison_cell(unsigned room) {
    return room == ZORK3_PRISON_CELL || room == ZORK3_PRISON_CELL_ALT ||
           room == ZORK3_PRISON_CELL_ISOLATED;
}

static bool prison_rotation(unsigned from, unsigned to) {
    return chapter == 2 && from != to && rotating_prison_cell(from) && rotating_prison_cell(to);
}

static bool dungeon_admission(unsigned from, unsigned to) {
    return chapter == 2 && from == ZORK3_DUNGEON_ENTRANCE && to == ZORK3_NARROW_CORRIDOR;
}

static bool observed_transfer(const GraphEdge *edge) {
    if (!edge->to) return false;
    if ((edge->dir_flags & GRAPH_TRANSFER) || river_drift(edge->from, edge->to) ||
        mirror_interior(edge->from) || mirror_interior(edge->to) ||
        bank_portal(edge->from, edge->to) || banker_escort(edge->from, edge->to) ||
        museum_time_jump(edge->from, edge->to) ||
        scenic_vista_return_edge(edge) || cliff_rope_lift(edge->from, edge->to) ||
        zork1_mirror_crossing(edge->from, edge->to) || cage_transfer(edge->from, edge->to) ||
        prison_rotation(edge->from, edge->to) ||
        (dungeon_admission(edge->from, edge->to) &&
         (edge->dir_flags & GRAPH_DIRECTION_MASK) == GRAPH_DIR_OTHER))
        return true;
    // Older saves recorded the well ride without a compass direction.
    return chapter == 1 && ((edge->from == 8 && edge->to == 119) ||
                            (edge->from == 119 && edge->to == 8) ||
                            balloon_flight_room(edge->from) || balloon_flight_room(edge->to));
}

static unsigned direction_to_previous_room(void) {
    if (!graph.last_to || graph.last_to != room_object) return GRAPH_DIR_OTHER;
    if (dark && !z_attr(graph.last_from, ATTR_LIT)) return GRAPH_DIR_OTHER;

    for (unsigned i = 0; i < path_count; i++) {
        unsigned direction = path_options[i];
        if (available_travel_destination(room_object, direction) == graph.last_from)
            return direction;
    }
    return GRAPH_DIR_OTHER;
}

static bool reachable_in_bag(unsigned object) {
    unsigned player = chapters[chapter].player;
    for (unsigned depth = 0, parent = z_parent(object); parent && depth < TARGET_LIMIT;
         depth++, parent = z_parent(parent)) {
        if (parent == player) return true;
        if (!z_attr(parent, ATTR_OPEN)) return false;
    }
    return false;
}

static bool dome_rope_available(void) {
    return z_parent(ZORK1_ROPE) == ZORK1_DOME_ROOM || reachable_in_bag(ZORK1_ROPE);
}

static const char *route_rope_hint(void) {
    if (world_route_len && dome_descent(room_object, world_route_direction) &&
        !z_global(ZORK1_DOME_ROPE_TIED))
        return "Tie rope to railing";
    return NULL;
}

static bool portable_light_in(unsigned owner, unsigned depth) {
    for (unsigned item = z_child(owner), remaining = z_object_count();
         item && remaining; item = z_sibling(item), remaining--) {
        if (z_attr(item, ATTR_LIT)) return true;
        if (depth && (z_attr(item, ATTR_OPEN) || story_transparent(chapter, item)) &&
            portable_light_in(item, depth - 1)) return true;
    }
    return false;
}

static const char *route_light_hint(void) {
    if (!world_route_len || z_attr(world_route_rooms[0], ATTR_LIT) ||
        z_player_can_see_in_darkness()) return NULL;
    // Entering one dark room from light is safe. Ask before a second dark
    // step would be required, unless the player is carrying a light.
    if (!dark && (world_route_len < 2 || z_attr(world_route_rooms[1], ATTR_LIT) ||
                 portable_light_in(chapters[chapter].player, 16))) return NULL;
    static const uint8_t lanterns[] = {146, 149, 126};
    static const uint8_t matchbooks[] = {17, 23};
    static const uint8_t match_counts[] = {77, 79};
    unsigned lantern = lanterns[chapter];
    if (reachable_in_bag(lantern) && z_attr(lantern, ATTR_LIGHT) && z_lantern_has_fuel())
        return "Turn on lantern";
    if (chapter < 2 && reachable_in_bag(matchbooks[chapter]) && z_global(match_counts[chapter]))
        return "Light a match";
    return "No usable light";
}

static const char low_air_warning[] = "Low air - surface";
static const char flood_warning[] = "Flood - go S";
static const char vista_return_warning[] = "Vista return next";
static const char wide_ledge_warning_text[] = "Ledge unstable";

static unsigned scenic_vista_turns_remaining(void) {
    return chapter == 2 && room_object != ZORK3_SCENIC_VISTA
        ? z_scenic_vista_turns_remaining() : 0;
}

static bool low_on_air(void) {
    return chapter == 2 && room_object == ZORK3_UNDERWATER &&
           z_lake_air_turns_remaining() == 1;
}

static const char *room_hazard_warning(unsigned *escape) {
    if (escape) *escape = GRAPH_DIR_OTHER;
    if (scenic_vista_turns_remaining() == 1) return vista_return_warning;
    if (chapter == 1 && room_object == ZORK2_GAS_CAGE) {
        unsigned robot_room = z_parent(ZORK2_ROBOT);
        return robot_room == ZORK2_DINGY_CLOSET || robot_room == ZORK2_GAS_CAGE
            ? "Gas - robot, lift cage" : "Poison gas";
    }
    if (chapter == 0 && room_object == ZORK1_MAINTENANCE_ROOM &&
        z_global(ZORK1_MAINTENANCE_WATER_LEVEL) >= ZORK1_FLOOD_CHEST_HIGH) {
        if (escape) *escape = 2; // South and West reach the same lobby. Paths lists South.
        return flood_warning;
    }
    if (chapter == 2 && room_object == ZORK3_UNDERWATER && z_lake_roc_pending())
        return low_on_air() ? "Low air - roc above" : "Roc above";
    if (low_on_air()) {
        if (escape) *escape = 8;
        return low_air_warning;
    }
    // The burning black string only makes an explosive hazard in the brick.
    enum { BLACK_STRING = 213, BRICK = 225 };
    if (chapter != 1 || room_object != ZORK2_DUSTY_ROOM || z_parent(BLACK_STRING) != BRICK ||
        !zork2_fuse_burning())
        return NULL;
    unsigned player = chapters[chapter].player;
    for (unsigned depth = 0, parent = z_parent(BRICK); parent && depth < TARGET_LIMIT;
         depth++, parent = z_parent(parent)) {
        if (parent == player) return "Fuse burning";
        if (parent == ZORK2_DUSTY_ROOM) {
            if (escape) *escape = 0;
            return "Fuse lit - go N";
        }
    }
    return NULL;
}

static const char *wide_ledge_warning(void) {
    return chapter == 1 && room_object == ZORK2_WIDE_LEDGE && z_wide_ledge_collapse_pending()
        ? wide_ledge_warning_text : NULL;
}

static const char *room_warning(void) {
    const char *warning = room_hazard_warning(NULL);
    return warning ? warning : wide_ledge_warning();
}

static unsigned urgent_route_direction(void) {
    unsigned direction;
    room_hazard_warning(&direction);
    return direction;
}

static unsigned displayed_route_direction(void) {
    unsigned escape;
    if (room_hazard_warning(&escape)) return escape;
    if (!world_route_len || route_light_hint() || route_rope_hint() ||
        world_route_direction >= sizeof(path_alias))
        return GRAPH_DIR_OTHER;
    unsigned direction = path_alias[world_route_direction];
    if (direction == world_route_direction ||
        available_travel_destination(room_object, direction) == world_route_rooms[0])
        return direction;
    return GRAPH_DIR_OTHER;
}

// Score and moves are drawn with small icons so they never read as a page count.
static const char *const score_icon[7] = {"...#...", "..###..", "#######", ".#####.", "..###..", ".##.##.", ".#...#."};
static const char *const moves_icon[7] = {"#####", ".#.#.", ".###.", "..#..", ".#.#.", ".###.", "#####"};

static int draw_icon(int x, int y, const char *const rows[7], Color color, bool draw) {
    int width = 0;
    while (rows[0][width]) width++;
    if (draw)
        for (int row = 0; row < 7; row++)
            for (int col = 0; col < width; col++)
                if (rows[row][col] == '#') pixel(x + col, y + row, color);
    return width;
}

// Measures (or draws, right-aligned to `right`) the score and moves status.
static int score_status(int right, bool draw) {
    char score[8], moves[8];
    number(score, (int16_t)z_global(Z_GLOBAL_SCORE));
    number(moves, z_global(Z_GLOBAL_MOVES));
    int width = draw_icon(0, 0, score_icon, UI_DIM, false) + 2 + label_width(score) + 6 +
                draw_icon(0, 0, moves_icon, UI_DIM, false) + 2 + label_width(moves);
    if (draw) {
        int x = right - width;
        x += draw_icon(x, 4, score_icon, UI_DIM, true) + 2;
        label(x, 4, score, UI_DIM);
        x += label_width(score) + 6;
        x += draw_icon(x, 4, moves_icon, UI_DIM, true) + 2;
        label(x, 4, moves, UI_DIM);
    }
    return width;
}

// Every screen shares this header: a gold tick, the title in cream, and context on
// the right. Room screens put exits and score/moves there; other screens name their
// parent menu (or another short piece of context) in `right`.
static void draw_header(const char *name, const char *right, bool show_exits, bool show_score) {
    fill(0, 0, SCREEN_W, ART_Y, UI_INK);
    fill(0, ART_Y - 1, SCREEN_W, 1, UI_LINE);
    fill(6, 4, 2, 7, UI_GOLD);
    static const char *const directions[12] = {
        "N", "E", "S", "W", "NE", "SE", "SW", "NW", "U", "D", "I", "O"
    };
    int path_width = 0;
    unsigned back_direction = show_exits ? direction_to_previous_room() : GRAPH_DIR_OTHER;
    if (show_exits) {
        for (unsigned i = 0; i < path_count; i++)
            path_width += direction_label_width(path_options[i], directions) + (i ? 4 : 0);
    }

    // A divider separates exits from the score so letters and numbers never run together.
    int divider = show_exits && path_count && show_score ? 11 : 0;
    int status_width = show_score ? score_status(233, false) + divider :
                       right && *right ? label_width(right) : 0;
    int name_width = label_width(name);
    bool show_status = status_width != 0;
    // Reserve the same 6px gap that available_name subtracts below, with or without exits,
    // so a shown status never trims the room name.
    if (show_status && name_width + path_width + 6 + status_width + 8 > 221)
        show_status = false;

    int status_x = show_status ? 233 - status_width : 233;
    if (show_status && show_score) {
        score_status(233, true);
        if (divider) fill(status_x + 5, 3, 1, 9, UI_LINE);
    } else if (show_status) label(status_x, 4, right, UI_DIM);
    int path_right = show_status ? (divider ? status_x : status_x - 6) : 233;
    int path_x = path_right - path_width;
    int available_name = (show_exits && path_count ? path_x - 6 : path_right - 6) - 12;
    if (available_name < 0) available_name = 0;

    if (show_exits && path_count) {
        int x = path_x;
        unsigned route_direction = displayed_route_direction();
        for (unsigned i = 0; i < path_count; i++) {
            unsigned direction = path_options[i];
            int width = direction_label_width(direction, directions);
            bool back = direction == back_direction;
            bool guide = direction == route_direction;
            draw_direction_label(x, 4, direction, directions,
                                 back ? UI_BACK : always_refused(room_object, direction) ? UI_DIM : UI_GOLD);
            if (guide) fill(x, 12, width, 1, UI_BACK);
            x += width + 4;
        }
    }

    paragraph(12, 4, available_name, 1, name, UI_PAPER);
}

static void header(const char *name, const char *right) {
    draw_header(name, right, false, false);
}

static void footer(void) {
    fill(0, FOOT_Y, SCREEN_W, SCREEN_H - FOOT_Y, UI_INK);
    fill(0, FOOT_Y, SCREEN_W, 1, UI_LINE);
}

// Button hints in footers and the Controls reference share one renderer, so
// every screen formats, orders, and spaces them the same way.
#define DPAD_KEYS (KEY_UP | KEY_DOWN | KEY_LEFT | KEY_RIGHT)
#define ARROW_KEYS(keys) ((keys) & DPAD_KEYS)
typedef struct {
    uint16_t keys;      // Buttons the hint describes.
    const char *action;
    uint16_t dim;       // Buttons that do nothing right now; the action dims when all do.
} FootHint;
enum { FOOT_HINTS_MAX = 6, FOOT_LEFT = 4, FOOT_RIGHT = 236, FOOT_GAP_MAX = 16, BADGE_SIZE = 11 };
static bool footer_overflowed; // Set if a footer ever needed more than the screen width; tests check it.
// Where the last footer drew each hint, so tests can find a button's badge.
static struct { uint16_t keys; int x; } footer_drawn[FOOT_HINTS_MAX];
static unsigned footer_drawn_count;

static const char *button_text(uint16_t keys) {
    if ((keys & (KEY_L | KEY_R)) == (KEY_L | KEY_R)) return "L/R";
    if (keys & KEY_L) return "L";
    if (keys & KEY_R) return "R";
    if (keys & KEY_A) return "A";
    if (keys & KEY_B) return "B";
    if (keys & KEY_SELECT) return "SEL";
    if (keys & KEY_START) return "START";
    return "";
}

static void dpad_cross_badge(int x, int y, Color ink) {
    box(x, y, BADGE_SIZE, BADGE_SIZE, UI_PANEL, UI_LINE);
    fill(x + 5, y + 2, 1, 7, ink);
    fill(x + 2, y + 5, 7, 1, ink);
}

// Draws (or, when draw is false, only measures) the badges for one hint. The full
// D-pad is a single cross badge; one or two directions get a chevron badge each.
static int key_badges(int x, int y, uint16_t keys, uint16_t dim, bool draw) {
    int start = x;
    uint16_t arrows = ARROW_KEYS(keys);
    if (arrows == DPAD_KEYS) {
        if (draw) dpad_cross_badge(x, y, ARROW_KEYS(dim) == DPAD_KEYS ? UI_DIM : UI_GOLD);
        x += BADGE_SIZE + 2;
    } else {
        static const uint16_t order[] = {KEY_UP, KEY_DOWN, KEY_LEFT, KEY_RIGHT};
        for (unsigned i = 0; i < 4; i++) {
            if (!(arrows & order[i])) continue;
            if (draw) dpad_badge(x, y, BADGE_SIZE, order[i], UI_PANEL, UI_LINE, dim & order[i] ? UI_DIM : UI_GOLD);
            x += BADGE_SIZE + 2;
        }
    }
    uint16_t others = keys & ~DPAD_KEYS;
    if (others) {
        const char *text = button_text(others);
        int width = label_width(text) + 6;
        if (draw) {
            box(x, y, width, BADGE_SIZE, UI_PANEL, UI_LINE);
            label(x + 3, y + 2, text, (dim & others) == others ? UI_DIM : UI_GOLD);
        }
        x += width + 2;
    }
    return x - start - 2;
}

static unsigned hint_rank(uint16_t keys) {
    if (ARROW_KEYS(keys)) return 0;
    if (keys & (KEY_L | KEY_R)) return 1;
    if (keys & KEY_A) return 2;
    if (keys & KEY_SELECT) return 3;
    if (keys & KEY_START) return 4;
    return 5;
}

static int hint_width(const FootHint *hint, int badge_gap) {
    int width = key_badges(0, 0, hint->keys, hint->dim, false);
    return hint->action && *hint->action ? width + badge_gap + label_width(hint->action) : width;
}

static void draw_hint(int x, const FootHint *hint, int badge_gap) {
    int badges = key_badges(x, 148, hint->keys, hint->dim, true);
    if (hint->action && *hint->action)
        label(x + badges + badge_gap, 150, hint->action,
              (hint->dim & hint->keys) == hint->keys ? UI_DIM : UI_PAPER);
}

// Order is fixed: D-pad, L/R, A, Select, Start, then B in the bottom-right
// corner. Hints before B share the space evenly, up to FOOT_GAP_MAX apart.
static void footer_hints(const FootHint *hints, unsigned count) {
    footer();
    const FootHint *sorted[FOOT_HINTS_MAX];
    if (count > FOOT_HINTS_MAX) count = FOOT_HINTS_MAX;
    for (unsigned i = 0; i < count; i++) {
        unsigned j = i;
        while (j && hint_rank(sorted[j - 1]->keys) > hint_rank(hints[i].keys)) {
            sorted[j] = sorted[j - 1];
            j--;
        }
        sorted[j] = &hints[i];
    }
    bool back = count && hint_rank(sorted[count - 1]->keys) == 5;
    int total = 0, badge_gap = 4;
    for (unsigned i = 0; i < count; i++) total += hint_width(sorted[i], badge_gap);
    // The widest gap up to FOOT_GAP_MAX that fits (the GBA has no divide instruction).
    int gaps = (int)count - 1, gap = FOOT_GAP_MAX;
    if (total + 2 * gaps > FOOT_RIGHT - FOOT_LEFT) {
        badge_gap = 2;
        total = 0;
        for (unsigned i = 0; i < count; i++) total += hint_width(sorted[i], badge_gap);
    }
    while (gap > 2 && total + gap * gaps > FOOT_RIGHT - FOOT_LEFT) gap--;
    if (total + gap * gaps > FOOT_RIGHT - FOOT_LEFT) footer_overflowed = true;
    int x = FOOT_LEFT;
    footer_drawn_count = count;
    for (unsigned i = 0; i < count; i++) {
        bool pinned = back && i == count - 1;
        int width = hint_width(sorted[i], badge_gap);
        int at = pinned ? FOOT_RIGHT - width : x;
        draw_hint(at, sorted[i], badge_gap);
        footer_drawn[i].keys = sorted[i]->keys;
        footer_drawn[i].x = at;
        x += width + gap;
    }
}

#define FOOTER(...) do { \
    const FootHint footer_list_[] = {__VA_ARGS__}; \
    footer_hints(footer_list_, sizeof footer_list_ / sizeof footer_list_[0]); \
} while (0)
#define DIM_IF(condition, keys) ((condition) ? (uint16_t)(keys) : (uint16_t)0)

// Matching chevrons beside a scrolling list's title: gold where more rows exist.
static void scroll_arrows(int x, int y, bool above, bool below) {
    for (int step = 0; step <= 2; step++) {
        fill(x + 2 - step, y + step, 1 + step * 2, 1, above ? UI_GOLD : UI_DIM);
        fill(x + 10 + step, y + step, 5 - step * 2, 1, below ? UI_GOLD : UI_DIM);
    }
}

static void text_reset(void) {
    show_room_text = false;
    response_size = 0;
    response[0] = 0;
    page_count = page = 0;
    text_truncated = false;
}

static void story_text(const char *s, size_t size) {
    // Applying a description mode acknowledges the change in its own menu.
    if (screen == DESCRIPTION_SETTINGS && busy) return;
    visual_state_observe(chapter, z_global(Z_GLOBAL_LOCATION), s, size);
    for (size_t i = 0; i < size; i++) {
        char ch = s[i];
        if (ch == '\r') ch = '\n';
        if (ch != '\n' && (unsigned char)ch < 32) ch = ' ';
        if (ch == '\n' && response_size >= 2 && response[response_size - 1] == '\n' &&
            response[response_size - 2] == '\n') continue;
        if (response_size + 32 >= sizeof(response)) {
            text_truncated = true;
            break;
        }
        response[response_size++] = ch;
    }
    response[response_size] = 0;
}

static void set_response(const char *message) {
    text_reset();
    unsigned n = 0;
    while (message[n]) n++;
    story_text(message, n);
}

static const char *next_story_page(const char *line) {
    for (unsigned row = 0; row < STORY_LINES && *line; row++) {
        const char *end;
        line = wrap_line(line, 224, &end);
    }
    while (*line == '\n') line++;
    return line;
}

static void text_pages(void) {
    // A second pass runs only when the first fills every page slot with text left over: the
    // text is cut at the start of the last page and the "omitted" note takes its place.
    for (unsigned pass = 0; pass < 2; pass++) {
        while (response_size && (response[response_size - 1] == '\n' ||
               response[response_size - 1] == ' ' || response[response_size - 1] == '>')) response_size--;
        response[response_size] = 0;
        if (text_truncated) append_text(response, sizeof(response), "\n[End of response omitted]");
        const char *line = response;
        while (*line == '\n') line++;
        page_count = page = 0;
        do {
            page_offsets[page_count++] = (uint16_t)(line - response);
            line = next_story_page(line);
        } while (*line && page_count < sizeof(page_offsets) / sizeof(page_offsets[0]));
        if (!*line) return;
        response_size = page_offsets[page_count - 1];
        text_truncated = true;
    }
}

static void transcript_clear(void) {
    transcript_used = transcript_count = transcript_page = 0;
    room_entry = 0;
    show_room_text = false;
    transcript_trimmed = false;
    pending_command[0] = 0;
    transcript[0] = 0;
}

static void reset_run_state(bool clear_text) {
    award_attempt = 0;
    award_notice_frames = 0;
    pause_origin = (MenuCursor){EXPLORE, 0};
    invalidate_primary_menu_cache();
    if (clear_text) text_reset();
    screen = EXPLORE;
    nearby.count = carried.count = 0;
    focus_order_valid = false;
    focus = room_object = 0;
    travel_room = travel_direction = turn_room = turn_container = 0;
    route_destination = 0;
    world_route_len = 0;
    world_graph_reset(&graph);
    puzzle_map.valid = false;
    restored_snapshot = false;
    finished_prompt = successful_ending = false;
    transcript_clear();
    for (unsigned i = 0; i < VISITED_BYTES; i++) visited[i] = 0;
    for (unsigned i = 0; i < ITEM_ROOM_COUNT; i++) last_seen_item_room[i] = 0;
    for (unsigned i = 0; i < ROOM_ATTENTION_BYTES; i++) room_attention[i] = 0;
    room_attention_turns = 0;
    hint_nudge = false;
    visual_state_reset();
}

// The story's own restart opcode has already reset the VM; clear the port's
// map, trail, transcript, and visual state without discarding this turn's text.
static void story_restarted(void) {
    audio_clear_effects();
    reset_run_state(false);
}

static void transcript_load_saved(unsigned size, bool trimmed) {
    if (size > sizeof(transcript)) size = sizeof(transcript);
    if (size && transcript[size - 1] != 0) {
        if (size < sizeof(transcript)) transcript[size++] = 0;
        else transcript[size - 1] = 0;
    }
    if (!size) transcript[0] = 0;
    transcript_count = transcript_page = 0;
    room_entry = 0;
    show_room_text = false;
    transcript_trimmed = trimmed;
    pending_command[0] = 0;
    // Keep only the newest TRANSCRIPT_ENTRIES non-empty entries, packed from offset 0, so
    // every byte in transcript_used belongs to an indexed entry (discarding relies on it).
    unsigned entries = 0;
    for (unsigned pos = 0; pos < size; pos++) {
        if (transcript[pos] && (pos == 0 || !transcript[pos - 1])) entries++;
    }
    unsigned skip = entries > TRANSCRIPT_ENTRIES ? entries - TRANSCRIPT_ENTRIES : 0;
    if (skip) transcript_trimmed = true;
    unsigned write = 0;
    for (unsigned pos = 0; pos < size;) {
        unsigned start = pos;
        while (pos < size && transcript[pos]) pos++;
        unsigned length = pos - start;
        pos++;
        if (!length) continue;
        if (skip) { skip--; continue; }
        for (unsigned i = 0; i < length; i++) transcript[write + i] = transcript[start + i];
        transcript_start[transcript_count] = (uint16_t)write;
        transcript_rows[transcript_count] = 0;
        transcript_length[transcript_count++] = (uint16_t)length;
        if (transcript_room_marker(transcript[start])) room_entry = transcript_count;
        write += length;
        transcript[write++] = 0;
    }
    transcript_used = write;
    if (!write) transcript[0] = 0;
}

static void transcript_discard_oldest(void) {
    if (!transcript_count) return;
    // Keep the pinned room description even during an extended stay.
    unsigned entry = room_entry == 1 && transcript_count > 1 ? 1 : 0;
    unsigned removed = transcript_length[entry] + 1;
    for (unsigned i = transcript_start[entry] + removed; i < transcript_used; i++)
        transcript[i - removed] = transcript[i];
    transcript_used -= removed;
    for (unsigned i = entry + 1; i < transcript_count; i++) {
        transcript_start[i - 1] = transcript_start[i] - removed;
        transcript_length[i - 1] = transcript_length[i];
        transcript_rows[i - 1] = transcript_rows[i];
    }
    transcript_count--;
    if (room_entry > entry) room_entry--;
    transcript_trimmed = true;
}

static void transcript_record_entry(uint8_t room_marker) {
    unsigned command_length = 0;
    while (pending_command[command_length]) command_length++;
    unsigned response_length = 0;
    while (response[response_length]) response_length++;
    if (!room_marker && !command_length && !response_length) {
        pending_command[0] = 0;
        return;
    }

    char command_line[COMMAND_SIZE + 4];
    unsigned command_line_length = 0;
    if (command_length) {
        command_line[command_line_length++] = '>';
        command_line[command_line_length++] = ' ';
        for (unsigned i = 0; i < command_length; i++) command_line[command_line_length++] = pending_command[i];
        command_line[command_line_length++] = '\n';
    }
    // Encode once into the expansion scratch buffer, then copy into the log once room is made.
    uint8_t *encoded = (uint8_t *)transcript_expanded;
    unsigned command_size = 0, response_encoded_size = 0;
    if (command_line_length &&
        !transcript_codec_encode(command_line, command_line_length, encoded,
                                 sizeof(transcript_expanded), &command_size)) {
        pending_command[0] = 0;
        return;
    }
    if (!transcript_codec_encode(response, response_length, encoded + command_size,
                                 sizeof(transcript_expanded) - command_size, &response_encoded_size)) {
        pending_command[0] = 0;
        return;
    }
    unsigned encoded_size = command_size + response_encoded_size;
    unsigned entry_size = encoded_size + (room_marker != 0);
    unsigned needed = entry_size + 1;
    if (needed > sizeof(transcript)) {
        pending_command[0] = 0;
        return;
    }
    while (transcript_count == TRANSCRIPT_ENTRIES || transcript_used + needed > sizeof(transcript)) {
        // Every stored byte belongs to an indexed entry; if none remain, start the log afresh
        // instead of looping forever.
        if (!transcript_count) {
            bool trimmed = transcript_used != 0 || transcript_trimmed;
            transcript_used = 0;
            transcript[0] = 0;
            transcript_trimmed = trimmed;
            break;
        }
        transcript_discard_oldest();
    }

    unsigned start = transcript_used;
    if (room_marker) transcript[transcript_used++] = room_marker;
    for (unsigned i = 0; i < encoded_size; i++) transcript[transcript_used + i] = (char)encoded[i];
    transcript_used += encoded_size;
    transcript_length[transcript_count] = (uint16_t)entry_size;
    transcript_rows[transcript_count] = 0;
    transcript_start[transcript_count++] = (uint16_t)start;
    if (room_marker) room_entry = transcript_count;
    transcript[transcript_used++] = 0;
    pending_command[0] = 0;
}

static void transcript_record_current(void) {
    transcript_record_entry(0);
}

static bool transcript_expand_entry(unsigned entry) {
    const uint8_t *encoded = (const uint8_t *)transcript + transcript_start[entry];
    unsigned marker = transcript_room_marker(*encoded);
    unsigned expanded_length;
    return transcript_codec_expand(encoded + marker, transcript_length[entry] - marker,
                                   transcript_expanded, sizeof(transcript_expanded), &expanded_length);
}

static const char *after_text_prefix(const char *line, const char *prefix) {
    while (*prefix && *line == *prefix) { line++; prefix++; }
    return *prefix ? NULL : line;
}

static const char *room_description_start(const char *line, uint8_t marker) {
    while (*line) {
        if (marker == TRANSCRIPT_ROOM_DARKNESS) {
            if (after_text_prefix(line, "It is pitch black.") ||
                after_text_prefix(line, "It is now pitch black."))
                return line;
        } else {
            const char *tail = room_name[0] ? after_text_prefix(line, room_name) : NULL;
            // Brief descriptions may end at the room name. Vehicles add a suffix.
            if (tail && (!*tail || *tail == '\n' || after_text_prefix(tail, ", in the ")))
                return line;
        }
        while (*line && *line != '\n') line++;
        if (*line) line++;
    }
    return NULL;
}

static const char *room_entry_text(void) {
    if (!room_entry || !transcript_expand_entry(room_entry - 1))
        return "Room description unavailable. Choose Look in Room actions for a fresh description.";
    const char *line = transcript_expanded;
    if (line[0] == '>' && line[1] == ' ')
        while (*line && *line != '\n') line++;
    while (*line == '\n') line++;
    uint8_t marker = transcript[transcript_start[room_entry - 1]];
    if (marker == TRANSCRIPT_ROOM_DESCRIPTION || marker == TRANSCRIPT_ROOM_DARKNESS) {
        const char *heading = room_description_start(line, marker);
        if (heading) return heading;
    }
    return line;
}

static unsigned transcript_entry_rows(unsigned entry) {
    if (transcript_rows[entry]) return transcript_rows[entry];
    if (!transcript_expand_entry(entry)) return 1;
    const char *line = transcript_expanded;
    unsigned rows = 0;
    while (*line) {
        const char *end;
        line = wrap_line(line, 224, &end);
        rows++;
    }
    if (!rows) rows = 1;
    if (rows <= UINT8_MAX) transcript_rows[entry] = (uint8_t)rows;
    return rows;
}

static unsigned transcript_page_count(void) {
    unsigned rows = transcript_trimmed ? 1 : 0;
    for (unsigned i = 0; i < transcript_count; i++) {
        rows += transcript_entry_rows(i);
        if (i) rows++;
    }
    if (!rows) rows = 1;
    return (rows + LOG_SCREEN_LINES - 1) / LOG_SCREEN_LINES;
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

static const char *finished_title(void) {
    if (chapter == 0) return "Zork I complete";
    if (chapter == 1) return "Zork II complete";
    return successful_ending ? "Zork III complete" : "Timeline ended";
}

static void fatal_error(const char *message, unsigned pc, unsigned opcode) {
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
static bool write_progress(void) {
    bool ok = save_write_run(SRAM, chapter, visited, &graph, &puzzle_map,
                                         (const uint8_t *)transcript, transcript_used, transcript_trimmed,
                                         award_attempt, route_destination, last_seen_item_room, room_attention);
    if (ok) has_progress = true;
    return ok;
}
static bool restore_progress(void) {
    unsigned saved_transcript_size = 0;
    bool saved_transcript_trimmed = false;
    uint8_t saved_destination;
    bool ok = save_read_run(SRAM, chapter, visited, &graph, &puzzle_map,
                                        (uint8_t *)transcript, sizeof(transcript),
                                        &saved_transcript_size, &saved_transcript_trimmed, &award_attempt,
                                        &saved_destination, last_seen_item_room, room_attention);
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

static void restore_saved_game(void) {
    invalidate_primary_menu_cache();
    if (restore_progress()) {
        audio_clear_effects();
        // save_read restores the cached Royal Puzzle diagram with the story snapshot.
        finished_prompt = successful_ending = false;
        has_progress = true;
        set_response("Saved game restored.");
        busy = true;
        screen = EXPLORE;
    } else {
        set_response("No save could be restored for this chapter.");
        audio_play_ui_cue(AUDIO_CUE_ERROR);
        text_pages();
        transcript_record_current();
        if (finished_prompt) {
            screen = FINISHED;
            page = 0;
        } else {
            screen = EXPLORE;
        }
    }
}

static const ZPlatform io = {story_text, fatal_error, entropy, write_progress, restore_progress,
                             story_restarted};

static bool room_item_is_accessible(unsigned item, unsigned room) {
    if (item >= ITEM_ROOM_COUNT || !z_attr(item, ATTR_PORTABLE) || z_attr(item, ATTR_ACTOR))
        return false;
    for (unsigned depth = 0, parent = z_parent(item); parent && depth < TARGET_LIMIT;
         depth++, parent = z_parent(parent)) {
        if (parent == room) return true;
        if (parent == chapters[chapter].player || z_attr(parent, ATTR_ACTOR) ||
            !z_attr(parent, ATTR_OPEN)) return false;
    }
    return false;
}

static void remember_room_items(unsigned room, const Targets *previous_carried, bool dropped_here) {
    // Only the current room can be checked. Remote movement is discovered on a later visit.
    for (unsigned item = 1; item < ITEM_ROOM_COUNT; item++)
        if (last_seen_item_room[item] &&
            ((!dark && last_seen_item_room[item] == room) || player_carries_through_containers(item)))
            last_seen_item_room[item] = 0;
    if (!room_seen(room)) return;
    if (!dark) {
        for (unsigned i = 0; i < nearby.count; i++) {
            unsigned item = nearby.id[i];
            if (room_item_is_accessible(item, room)) last_seen_item_room[item] = room;
        }
    } else if (dropped_here) {
        // A successful drop identifies the location even if the player cannot see the floor.
        for (unsigned i = 0; i < previous_carried->count; i++) {
            unsigned item = previous_carried->id[i];
            if (item < ITEM_ROOM_COUNT && z_parent(item) == room && z_attr(item, ATTR_PORTABLE))
                last_seen_item_room[item] = room;
        }
    }
}

static void refresh_scope(void) {
    focus_order_valid = false;
    unsigned room = z_global(Z_GLOBAL_LOCATION);
    bool moved = room != room_object;
    room_object = room;
    dark = story_dark(chapter);
    z_name(room, room_name, sizeof(room_name));
    if (!*room_name) append_text(room_name, sizeof(room_name), chapters[chapter].title);
    // A restored snapshot carries its surveyed Royal Puzzle diagram alongside
    // the VM state. Only discard the cache after ordinary travel between rooms.
    if (moved && !restored_snapshot) puzzle_map.valid = false;
    restored_snapshot = false;
    if (chapter == 2 && room == ZORK3_ROYAL_PUZZLE_ROOM) puzzle_map_update(&puzzle_map, response, &response_size);
    if (!dark && room && room < 256) visited[room >> 3] |= 1u << (room & 7);
    update_hint_nudge();
    unsigned old = focus < nearby.count ? nearby.id[focus] : 0;
    Targets previous_carried = carried;
    story_targets(chapter, &nearby, &carried);
    remember_room_items(room, &previous_carried, !moved && text_has(response, "Dropped."));
    unsigned dropped_focus = story_focus_dropped_item(&previous_carried, room, &nearby);
    if (!moved && dropped_focus < nearby.count) {
        focus = dropped_focus;
        return;
    }
    focus = nearby.count;
    if (!moved && old) {
        for (unsigned i = 0; i < nearby.count; i++) if (nearby.id[i] == old) focus = i;
        if (focus == nearby.count && nearby.count) focus = 0;
    }
}

static void start_chapter_story(const uint8_t *story, size_t size, const ZPlatform *platform) {
    z_start(story, size, platform);
    z_set_difficulty(save_read_difficulty(SRAM));
}

static void begin_story(bool restore) {
    audio_clear_effects();
    reset_run_state(true);
    const Chapter *data = &chapters[chapter];
    start_chapter_story(data->story, (size_t)(data->end - data->story), &io);
    has_progress = restore && restore_progress();
    if (has_progress) set_response("Saved game restored.");
    else if (restore) set_response("Save could not be read. A new game is starting.\n\n");
    busy = true;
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
    if (chapter == 0 && room_object == ZORK1_GRATING_ROOM) grate_unlocked_before = z_global(ZORK1_GRATE_UNLOCKED) != 0;
    if (chapter == 2 && room_object == ZORK3_PRISON_CELL) cell_door_open_before = z_attr(ZORK3_CELL_DOOR, ATTR_OPEN);
    if (chapter == 2 && room_object == ZORK3_PARAPET)
        parapet_dial_before = visual_state_parapet_dial();
    if (chapter == 0 && room_object == ZORK1_DOME_ROOM)
        dome_rope_tied_before = z_global(ZORK1_DOME_ROPE_TIED) != 0;
    if (chapter == 1) teapot_full_before = z_parent(ZORK2_WATER_186) == ZORK2_TEAPOT;
    if (chapter == 0 && room_object == ZORK1_LIVING_ROOM) trophy_score_before = z_global(Z_GLOBAL_SCORE);
    if (chapter == 1 && room_object == ZORK2_WORKROOM)
        for (unsigned i = 0; i < sizeof(sphere_ids); i++)
            sphere_parent_before[i] = z_parent(sphere_ids[i]);
    for (unsigned i = 0; i < sizeof(sound_state_before); i++) sound_state_before[i] = 0;
    if (latch_command) {
        for (unsigned id = 1, count = z_object_count(); id <= count && id < 256; id++)
            if (z_attr(id, ATTR_OPEN)) sound_state_before[id >> 3] |= 1u << (id & 7);
    } else {
        for (unsigned id = z_child(chapters[chapter].player); id; id = z_sibling(id))
            sound_state_before[id >> 3] |= 1u << (id & 7);
    }
}

static AudioCue first_book_cue(void) {
    unsigned id;
    AudioCue cue;
    if (chapter == 0 && text_has(response, "You are the privileged owner of ZORK I")) {
        id = 41;
        cue = AUDIO_CUE_MANUAL;
    } else if (chapter == 1 && text_has(response, "details the use of various magical objects")) {
        id = 232;
        cue = AUDIO_CUE_COLORED_BOOK;
    } else if (chapter == 1 && text_has(response, "This book is written in a tongue with which I am unfamiliar")) {
        if (text_has(response, "filled with purple prose")) id = 198;
        else if (text_has(pending_command, "blue")) id = 61;
        else if (text_has(pending_command, "green")) id = 41;
        else {
            bool green = false, blue = false;
            for (unsigned i = 0; i < nearby.count; i++) {
                green |= nearby.id[i] == 41;
                blue |= nearby.id[i] == 61;
            }
            green |= z_parent(ZORK2_GREEN_BOOK) == chapters[1].player;
            blue |= z_parent(ZORK2_BLUE_BOOK) == chapters[1].player;
            if (green == blue) return AUDIO_CUE_NONE;
            id = blue ? 61 : 41;
        }
        cue = AUDIO_CUE_COLORED_BOOK;
    } else if (chapter == 2 && text_has(response, "The words seem to change colour as you read them")) {
        id = 77;
        cue = AUDIO_CUE_ANCIENT_BOOK;
    } else return AUDIO_CUE_NONE;

    // These IDs belong to books and can never be room visits in their chapter.
    // Use their unused bits in the saved room bitmap for first-read markers.
    uint8_t mask = 1u << (id & 7);
    if (visited[id >> 3] & mask) return AUDIO_CUE_NONE;
    visited[id >> 3] |= mask;
    return cue;
}

static AudioCue committed_story_cue(unsigned after, bool found_cyclops_clue, bool heard_spell) {
    if (!turn_room) return AUDIO_CUE_NONE; // Startup and restore have no submitted turn.
    if ((chapter == 0 && zork1_barrow_finished() && text_has(response, "mastered the first part")) ||
        (chapter == 1 && after == ZORK2_LANDING && text_has(response, "conquered the Wizard of Frobozz")) ||
        (chapter == 2 && after == ZORK3_TREASURY && text_has(response, "Your potential is")))
        return AUDIO_CUE_VICTORY;
    if (chapter == 1 &&
        (text_has(response, "the balloon did not survive") ||
         text_has(response, "crash into the jagged cliffs of the Flathead Mountains") ||
         text_has(response, "Sadly, you were still attached to the ledge")))
        return AUDIO_CUE_WRECK;
    if (text_has(response, "You have died")) {
        if (chapter == 2 && after == ZORK3_ENDLESS_STAIR && text_has(response, "awakening"))
            return AUDIO_CUE_REVIVAL;
        return AUDIO_CUE_DEATH;
    }
    if (chapter == 1 && turn_room != after) {
        if (z_parent(chapters[chapter].player) == ZORK2_BALLOON) {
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
    if (chapter == 0 && turn_room == ZORK1_TROLL_ROOM && after == ZORK1_TROLL_ROOM) {
        if (!z_parent(ZORK1_TROLL) && text_has(response, "the troll breathes his last breath"))
            return AUDIO_CUE_TROLL_DEFEAT;
        if (text_has(response, "troll is staggered") || text_has(response, "knocks out the troll"))
            return AUDIO_CUE_TROLL_HIT;
    }
    if (chapter == 0 && turn_room != ZORK1_TROLL_ROOM && after == ZORK1_TROLL_ROOM && !room_seen(ZORK1_TROLL_ROOM) &&
        text_has(response, "brandishing a bloody axe, blocks all passages"))
        return AUDIO_CUE_TROLL_ARRIVAL;
    if (chapter == 0 && turn_room != ZORK1_CYCLOPS_ROOM && after == ZORK1_CYCLOPS_ROOM &&
        !room_seen(ZORK1_CYCLOPS_ROOM) &&
        z_parent(ZORK1_CYCLOPS) == after && text_has(response, "blocks the staircase"))
        return AUDIO_CUE_CYCLOPS_ARRIVAL;
    if (chapter == 1 && turn_room != ZORK2_CERBERUS_ROOM && after == ZORK2_CERBERUS_ROOM &&
        !room_seen(ZORK2_CERBERUS_ROOM) &&
        z_parent(ZORK2_CERBERUS) == after && z_parent(ZORK2_DOG_COLLAR) != ZORK2_CERBERUS &&
        text_has(response, "vicious-looking dog guarding the entrance"))
        return AUDIO_CUE_CERBERUS_ARRIVAL;
    if (chapter == 0 && !z_parent(ZORK1_THIEF) && text_has(response, "the thief breathes his last breath"))
        return AUDIO_CUE_THIEF_DEFEAT;
    if (chapter == 0 && turn_room == after && z_parent(ZORK1_THIEF) == after &&
        (text_has(response, "The thief is staggered") ||
         text_has(response, "The thief is struck on the arm") ||
         text_has(response, "knocks out the thief")))
        return AUDIO_CUE_THIEF_HIT;
    if (chapter == 0 && z_parent(ZORK1_THIEF) == after &&
        (text_has(response, "The thief stabs a deep cut in your upper arm") ||
         text_has(response, "The stiletto touches your forehead, and the blood obscures your vision")))
        return AUDIO_CUE_THIEF_INJURY;
    if (chapter == 0 &&
        (text_has(response, "Someone carrying a large bag is casually leaning") ||
         text_has(response, "quietly abstracted some valuables") ||
         text_has(response, "robbed you blind first") ||
         text_has(response, "appropriated the valuables in the room")))
        return AUDIO_CUE_THIEF_ARRIVAL;
    if (chapter == 1 && turn_room == ZORK2_DRAGON_ROOM && after == ZORK2_STONE_BRIDGE &&
        z_parent(ZORK2_DRAGON) == after && text_has(response, "The dragon follows you"))
        return AUDIO_CUE_DRAGON_PURSUIT;
    if (chapter == 1 && after == ZORK2_ICE_ROOM && text_has(response, "He roars a challenge!") &&
        text_has(response, "melting of the ice has revealed a passage"))
        return AUDIO_CUE_DRAGON;
    if (chapter == 1 && turn_room == ZORK2_RIDDLE_ROOM && after == ZORK2_RIDDLE_ROOM &&
        z_attr(ZORK2_RIDDLE_DOOR, ATTR_OPEN) &&
        text_has(response, "a deafening clap of thunder and the stone door quietly swings open"))
        return AUDIO_CUE_RIDDLE;
    if (chapter == 1 && turn_room == ZORK2_POOL_ROOM && after == ZORK2_POOL_ROOM &&
        z_parent(ZORK2_POOL_OF_TEARS) != ZORK2_POOL_ROOM &&
        text_has(response, "Most of the pool evaporates"))
        return AUDIO_CUE_POOL_HISS;
    if (chapter == 1 && turn_room == ZORK2_MACHINE_ROOM && after == ZORK2_MACHINE_ROOM &&
        (text_has(response, "A dull thump is heard in the distance.") ||
         text_has(response, "The whirring increases in intensity.")))
        return AUDIO_CUE_ROBOT_MACHINE;
    if (chapter == 0 && text_has(response, "the rainbow appears to become solid"))
        return AUDIO_CUE_RAINBOW;
    if (chapter == 0 && turn_room == ZORK1_DOME_ROOM && after == ZORK1_DOME_ROOM &&
        !dome_rope_tied_before && z_global(ZORK1_DOME_ROPE_TIED) &&
        text_has(response, "The rope drops over the side and comes within ten feet of the floor."))
        return AUDIO_CUE_ROPE;
    if (chapter == 2 && turn_room == ZORK3_ENGRAVINGS_ROOM && after == ZORK3_ENGRAVINGS_ROOM &&
        text_has(response, "you now notice the bare outline of a secret door"))
        return AUDIO_CUE_SECRET;
    if (chapter == 2 && turn_room == ZORK3_PARAPET && after == ZORK3_PARAPET) {
        if (parapet_dial_before != visual_state_parapet_dial() && text_has(response, "The dial now points to "))
            return AUDIO_CUE_PARAPET_DIAL;
        if (text_has(response, "The button depresses with a slight click, and pops back."))
            return AUDIO_CUE_PARAPET_BUTTON;
    }
    if (chapter == 2 && turn_room == ZORK3_PRISON_CELL && after == ZORK3_PRISON_CELL &&
        z_attr(ZORK3_CELL_DOOR, ATTR_OPEN) != cell_door_open_before &&
        (text_has(response, "The cell door is now closed.") ||
         text_has(response, "The cell door is now open.")))
        return AUDIO_CUE_CELL_DOOR;
    if (chapter == 0 && turn_room == ZORK1_MACHINE_ROOM && after == ZORK1_MACHINE_ROOM &&
        text_has(response, "The machine comes to life (figuratively)"))
        return AUDIO_CUE_DIAMOND_MACHINE;
    if (chapter == 2 && turn_room == ZORK3_LAKE && after == ZORK3_UNDERWATER)
        return AUDIO_CUE_DIVE;
    if (chapter == 2 && turn_room == ZORK3_UNDERWATER && after == ZORK3_LAKE)
        return AUDIO_CUE_SURFACE;
    if (chapter == 0 && turn_room == ZORK1_SHAFT_ROOM && after == ZORK1_SHAFT_ROOM &&
        (text_has(response, "The basket is lowered to the bottom of the shaft.") ||
         text_has(response, "The basket is raised to the top of the shaft.")))
        return AUDIO_CUE_MINE_BASKET;
    if ((chapter == 1 || chapter == 2) &&
        text_has(response, "The spray smells like a mixture of old socks and burning rubber."))
        return AUDIO_CUE_REPELLENT;
    if (chapter == 2 && turn_room == ZORK3_ROYAL_PUZZLE_ROOM && after == ZORK3_PUZZLE_ENTRANCE_ALT &&
        text_has(response, "With the help of the ladder, you exit the puzzle."))
        return AUDIO_CUE_PUZZLE_LADDER;
    if (chapter == 0 && turn_room == ZORK1_DAM && after == ZORK1_DAM &&
        ((z_global(ZORK1_SLUICES_OPEN) && text_has(response, "sluice gates open and water pours")) ||
         (!z_global(ZORK1_SLUICES_OPEN) && text_has(response, "sluice gates close and water starts to collect"))))
        return AUDIO_CUE_DAM;
    if (chapter == 0 && turn_room == ZORK1_MAINTENANCE_ROOM &&
        text_has(response, "a stream of water appears to burst from the east wall"))
        return AUDIO_CUE_LEAK;
    if (chapter == 1 && turn_room == ZORK2_MENHIR_ROOM && after == ZORK2_MENHIR_ROOM &&
        text_has(response, "The menhir floats majestically into the air"))
        return AUDIO_CUE_SPELL;
    if (chapter == 1 && turn_room == ZORK2_DUSTY_ROOM && after != ZORK2_DUSTY_ROOM &&
        text_has(response, "explosion nearby"))
        return AUDIO_CUE_BLAST;
    if (chapter == 1 && z_parent(chapters[chapter].player) == ZORK2_BUCKET &&
        ((turn_room == ZORK2_CIRCULAR_ROOM && after == ZORK2_TOP_OF_WELL && text_has(response, "bucket rises")) ||
         (turn_room == ZORK2_TOP_OF_WELL && after == ZORK2_CIRCULAR_ROOM && text_has(response, "bucket descends"))))
        return AUDIO_CUE_WELL;
    if (chapter == 1 && !teapot_full_before && z_parent(ZORK2_WATER_186) == ZORK2_TEAPOT &&
        text_has(response, "The teapot is now full of water."))
        return AUDIO_CUE_FILL;
    if (chapter == 2 && !z_parent(ZORK3_INVISIBLE_LIQUID) && text_has(response, "the contents in one gulp"))
        return AUDIO_CUE_DRINK;
    if (chapter == 2 && turn_room == ZORK3_BEAM_ROOM && after == ZORK3_BEAM_ROOM &&
        text_has(response, "The beam is now interrupted"))
        return AUDIO_CUE_BEAM;
    if (chapter == 2 && turn_room == ZORK3_BUTTON_ROOM && after == ZORK3_BUTTON_ROOM &&
        zork3_mirror_panel_open() && text_has(response, "Click. Snap!"))
        return AUDIO_CUE_LATCH;
    if (chapter == 2 && turn_room == ZORK3_MIRROR_INTERIOR && after == ZORK3_MIRROR_INTERIOR &&
        (text_has(response, "The structure rotates clockwise") ||
         text_has(response, "The structure rotates counterclockwise")))
        return AUDIO_CUE_MIRROR;
    if (chapter == 1 && turn_room == ZORK2_PENTAGRAM_ROOM && after == ZORK2_PENTAGRAM_ROOM &&
        text_has(response, "resolves into a large and somewhat formidable looking demon"))
        return AUDIO_CUE_DEMON;
    if (chapter == 1 && turn_room == ZORK2_PENTAGRAM_ROOM && after == ZORK2_PENTAGRAM_ROOM &&
        text_has(pending_command, "menhir") &&
        text_has(response, "My little finger alone was enough") &&
        text_has(response, "his agreement fulfilled"))
        return AUDIO_CUE_MENHIR;
    if (chapter == 1 && (turn_room == ZORK2_NARROW_LEDGE || turn_room == ZORK2_WIDE_LEDGE) &&
        (text_has(response, "balloon is fastened to the hook") ||
         text_has(response, "wire falls off of the hook")))
        return AUDIO_CUE_TETHER;
    if (chapter == 1 && turn_room == ZORK2_CERBERUS_ROOM && z_parent(ZORK2_DOG_COLLAR) == ZORK2_CERBERUS &&
        text_has(response, "The creature whines happily"))
        return AUDIO_CUE_COLLAR;
    if (chapter == 1 && turn_room == ZORK2_WORKROOM &&
        text_has(response, "The three spheres begin to vibrate") &&
        text_has(response, "rests a strange black sphere"))
        return AUDIO_CUE_FUSION;
    if (chapter == 1 && turn_room == ZORK2_WORKROOM && after == ZORK2_WORKROOM) {
        for (unsigned i = 0; i < sizeof(sphere_ids); i++) {
            unsigned parent = z_parent(sphere_ids[i]);
            if (parent != sphere_parent_before[i] && (parent == ZORK2_RUBY_STAND || parent == ZORK2_DIAMOND_STAND ||
                parent == ZORK2_SAPPHIRE_STAND))
                return AUDIO_CUE_STAND;
        }
    }
    if (chapter == 0 && turn_room == ZORK1_DAM_BASE && after == ZORK1_FRIGID_RIVER_37 &&
        z_parent(chapters[0].player) == ZORK1_MAGIC_BOAT)
        return AUDIO_CUE_LAKE;
    if (chapter == 0 && turn_room == ZORK1_HADES_GATE &&
        text_has(response, "the spirits, sensing a greater power, flee through the walls"))
        return AUDIO_CUE_BANISH;
    if (chapter == 0 && turn_room == ZORK1_HADES_GATE && after == ZORK1_HADES_GATE &&
        z_parent(ZORK1_HOT_BELL) == ZORK1_HADES_GATE &&
        text_has(response, "The bell suddenly becomes red hot and falls to the ground"))
        return AUDIO_CUE_HADES_BELL;
    if (chapter == 0 && turn_room == ZORK1_HADES_GATE && text_has(response, "The candles are lit.") &&
        text_has(response, "The spirits cower"))
        return AUDIO_CUE_CANDLES;
    if (cage_transfer(turn_room, after) &&
        (text_has(response, "a solid steel cage falls") || text_has(response, "cage shakes and is hurled")))
        return AUDIO_CUE_CAGE;
    if (chapter == 1 &&
        ((turn_room == ZORK2_NARROW_LEDGE && after == ZORK2_NARROW_LEDGE &&
          text_has(response, "Thank you very much for the priceless zorkmid") &&
          text_has(response, "a door appears on the west end of the ledge")) ||
         (banker_escort(turn_room, after) &&
          text_has(response, "The gnome carefully places") && text_has(response, "in the deposit box"))))
        return AUDIO_CUE_GNOME;
    if (chapter == 0 && turn_room == ZORK1_GRATING_ROOM && after == ZORK1_GRATING_ROOM) {
        // GRUNLOCK is separate from the grating's OPEN attribute.
        bool unlocked = z_global(ZORK1_GRATE_UNLOCKED) != 0;
        if (unlocked != grate_unlocked_before) {
            if (unlocked && text_has(response, "The grate is unlocked.")) return AUDIO_CUE_LATCH;
            if (!unlocked && text_has(response, "The grate is locked.")) return AUDIO_CUE_LOCK;
        }
    }
    if (chapter == 2 && turn_room == ZORK3_PRISON_CELL_ALT &&
        text_has(response, "the massive bolt gives way"))
        return AUDIO_CUE_LATCH;
    if (chapter == 1 && turn_room == ZORK2_DUSTY_ROOM && text_has(response, "The string starts to burn.") &&
        zork2_fuse_burning())
        return AUDIO_CUE_FUSE;
    if (text_has(response, "One of the matches starts to burn.")) return AUDIO_CUE_MATCH;
    if (text_has(response, "The lamp is now on.") || text_has(response, "The lamp is now off.") ||
        text_has(response, "The brass lantern is now on.") ||
        text_has(response, "The brass lantern is now off."))
        return AUDIO_CUE_LAMP;
    if (chapter == 2 && after == ZORK3_LAKE &&
        (turn_room == ZORK3_LAKE_SHORE || turn_room == ZORK3_WEST_SHORE ||
         turn_room == ZORK3_SOUTH_SHORE))
        return AUDIO_CUE_LAKE;
    if (chapter == 2 && turn_room == ZORK3_WATER_SLIDE && after == ZORK3_DAMP_PASSAGE)
        return AUDIO_CUE_SLIDE;
    if (chapter == 2 && zork3_great_door_cleft_open() &&
        text_has(response, "The entire dungeon shakes violently"))
        return AUDIO_CUE_QUAKE;
    if (chapter == 2 && turn_room == ZORK3_CLIFF_LEDGE && after == ZORK3_CLIFF_LEDGE &&
        text_has(response, "the chest is lifted to the top of the cliff"))
        return AUDIO_CUE_CHEST;
    if (chapter == 2 && turn_room == ZORK3_CLIFF_LEDGE && after == ZORK3_CLIFF_LEDGE &&
        text_has(response, "A few small stones fall near your feet"))
        return AUDIO_CUE_ROCKFALL;
    if (chapter == 2 && after != turn_room &&
        text_has(response, "You experience a brief period of disorientation") &&
        text_has(response, "When your vision returns"))
        return AUDIO_CUE_TIME_TRAVEL;
    if (dungeon_admission(turn_room, after) &&
        text_has(response, "The knock reverberates along the hall") &&
        text_has(response, "I am the Master of the Dungeon"))
        return AUDIO_CUE_KNOCK;
    if (chapter == 2 && turn_room == ZORK3_LAND_OF_SHADOW_30 && after == ZORK3_LAND_OF_SHADOW_30) {
        if (text_has(response, "recoil in horror at the sight of your own face"))
            return AUDIO_CUE_HOOD_REVEAL;
        if (text_has(response, "hooded figure is hit with a quick slash") ||
            text_has(response, "hooded figure is badly wounded") ||
            text_has(response, "Blood trickles down the figure's arm") ||
            text_has(response, "hooded figure, fatally wounded, slumps"))
            return AUDIO_CUE_HOOD_HIT;
    }
    if (chapter == 0 && turn_room == ZORK1_LOUD_ROOM && after == ZORK1_LOUD_ROOM &&
        z_global(ZORK1_LOUD_ROOM_QUIET) && text_has(response, "The acoustics of the room change subtly."))
        return AUDIO_CUE_ECHO;
    if (chapter == 1 && text_has(response, "rusty iron key falls from it")) return AUDIO_CUE_MAT;
    if (chapter == 2 && turn_room == ZORK3_ROYAL_PUZZLE_ROOM && text_has(response, "wall slides forward"))
        return AUDIO_CUE_WALL;
    if (chapter == 1 && text_has(response, "cloth bag inflates as it fills with hot air"))
        return AUDIO_CUE_IGNITION;
    if (chapter == 0 && turn_room == ZORK1_CYCLOPS_ROOM) {
        if (z_global(ZORK1_CYCLOPS_FLED) && text_has(response, "flees the room by knocking down the wall"))
            return AUDIO_CUE_CYCLOPS_FLEE;
        if (text_has(response, "falls fast asleep")) return AUDIO_CUE_CYCLOPS_SLEEP;
    }
    if (chapter == 0 && after != turn_room && text_has(response, "bat grabs you by the scruff"))
        return AUDIO_CUE_BAT;
    if (chapter == 1 && turn_room == ZORK2_AQUARIUM_ROOM &&
        z_parent(ZORK2_DEAD_SERPENT) == ZORK2_AQUARIUM_ROOM && text_has(response, "shatters the glass"))
        return AUDIO_CUE_GLASS;
    if (found_cyclops_clue) return AUDIO_CUE_BOOK;
    if (heard_spell) return AUDIO_CUE_SPELL;
    AudioCue book = first_book_cue();
    if (book != AUDIO_CUE_NONE) return book;
    if (latch_command) {
        if (after != turn_room) return AUDIO_CUE_NONE;
        if (chapter == 2 && after == ZORK3_ENGRAVINGS_ROOM &&
            text_has(response, "The massive stone door opens noiselessly"))
            return AUDIO_CUE_NONE;
        if (chapter == 0 && (after == ZORK1_LIVING_ROOM || after == ZORK1_CELLAR) &&
            z_attr(ZORK1_TRAP_DOOR, ATTR_OPEN) !=
                !!(sound_state_before[ZORK1_TRAP_DOOR >> 3] & (1u << (ZORK1_TRAP_DOOR & 7))))
            return AUDIO_CUE_TRAP_DOOR;
        if (chapter == 0 && after == ZORK1_WEST_OF_HOUSE &&
            z_attr(ZORK1_MAILBOX, ATTR_OPEN) !=
                !!(sound_state_before[ZORK1_MAILBOX >> 3] & (1u << (ZORK1_MAILBOX & 7))))
            return AUDIO_CUE_MAILBOX;
        for (unsigned id = 1, count = z_object_count(); id <= count && id < 256; id++)
            if (z_attr(id, ATTR_OPEN) != !!(sound_state_before[id >> 3] & (1u << (id & 7))))
                return AUDIO_CUE_LATCH;
        return AUDIO_CUE_NONE;
    }
    unsigned player = chapters[chapter].player;
    if (chapter == 0 && turn_room == ZORK1_LIVING_ROOM && after == ZORK1_LIVING_ROOM &&
        z_global(Z_GLOBAL_SCORE) > trophy_score_before) {
        for (unsigned id = z_child(ZORK1_TROPHY_CASE); id; id = z_sibling(id)) {
            if (sound_state_before[id >> 3] & (1u << (id & 7))) return AUDIO_CUE_TROPHY;
        }
    }
    AudioCue pickup = AUDIO_CUE_NONE;
    for (unsigned id = z_child(player); id; id = z_sibling(id)) {
        if (sound_state_before[id >> 3] & (1u << (id & 7))) continue;
        if (chapter == 1 && (id == ZORK2_RUBY_SPHERE || id == ZORK2_DIAMOND_SPHERE || id == ZORK2_SAPPHIRE_SPHERE))
            return AUDIO_CUE_GEM;
        if ((chapter == 0 && id == ZORK1_BAG_OF_COINS) || (chapter == 1 && id == ZORK2_ZORKMID_COIN))
            return AUDIO_CUE_COINS;
        if (chapter == 0 && id == ZORK1_EGG) return AUDIO_CUE_EGG;
        if (chapter == 0 && (id == ZORK1_SCREWDRIVER || id == ZORK1_WRENCH)) return AUDIO_CUE_TOOL;
        if (chapter == 1 && id == ZORK2_VIOLIN) return AUDIO_CUE_VIOLIN;
        if ((chapter == 0 && id == ZORK1_BOTTLE) || (chapter == 1 && id == ZORK2_TEAPOT))
            return AUDIO_CUE_CONTAINER;
        if (chapter == 2 && id == ZORK3_VIAL) return AUDIO_CUE_VIAL;
        if (chapter == 2 && id == ZORK3_CLOAK) return AUDIO_CUE_CLOTH;
        if (chapter == 2 && (turn_room == ZORK3_JEWEL_947 || turn_room == ZORK3_JEWEL_PAST ||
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

#include "achievements.inc"

static void send_command(const char *line) {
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
        screen = EXPLORE;
        return;
    }
    travel_room = 0;
    turn_room = room_object;
    turn_room_look = z_submitted_room_look();
    if (screen == COMMAND) award_attempt |= ATTEMPT_TYPED_COMMAND;
    unsigned parent = z_parent(chapters[chapter].player);
    turn_container = (uint8_t)parent;
    if (chapter == 0) {
        award_dam_before = z_global(ZORK1_RESERVOIR_DRAINED) != 0;
        award_state_before = z_attr(ZORK1_GRATING, ATTR_OPEN);
        // The troll can come round during the turn the player walks past him.
        award_troll_down_before = !z_parent(ZORK1_TROLL) || zork1_villain_unconscious(ZORK1_TROLL);
    } else if (chapter == 1) award_state_before = parent == ZORK2_BALLOON;
    else award_state_before = z_parent(ZORK3_GRUE_REPELLENT) == chapters[2].player;
    capture_sound_state(line);
    unsigned swim = shore_swim_direction(room_object);
    if (swim != GRAPH_DIR_OTHER && text_equal(line, "enter lake")) {
        travel_room = room_object;
        travel_direction = swim;
    }
    unsigned direction_property = z_submitted_direction_property();
    for (unsigned i = 0; !travel_room && i < GRAPH_DIR_OTHER; i++) {
        // The shore's bare compass command gives instructions. Only an
        // explicit swim can establish or block this edge.
        if (i != swim && direction_property == path_properties[i] &&
            !stream_boat_instruction(room_object, i)) {
            travel_room = room_object;
            travel_direction = i;
            break;
        }
    }
    text_reset();
    progress_before_command = has_progress;
    has_progress = false;
    finished_prompt = successful_ending = false;
    screen = EXPLORE;
    busy = true;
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
        if (known_travel_destination(from, i) == to) return i;
    }
    return GRAPH_DIR_OTHER;
}

static void record_room_arrival(unsigned after, AudioCue cue) {
    unsigned direction = travel_room ? travel_direction : infer_move_direction(turn_room, after);
    unsigned expected = direction < GRAPH_DIR_OTHER ? fixed_exit_destination(turn_room, direction) : 0;
    bool forced_surface = chapter == 2 && turn_room == ZORK3_UNDERWATER &&
                          after == ZORK3_LAKE && text_has(response, "run out of air");
    if (chapter == 2 && after == ZORK3_SCENIC_VISTA &&
        text_has(response, "suddenly find yourself back in the viewing room")) {
        world_graph_record_transfer(&graph, turn_room, after);
    } else if (forced_surface || cue == AUDIO_CUE_BAT || cue == AUDIO_CUE_DEATH || cue == AUDIO_CUE_REVIVAL ||
        cue == AUDIO_CUE_WRECK || text_has(response, "You can't go that way.")) {
        world_graph_record(&graph, turn_room, GRAPH_DIR_OTHER, after);
    } else if (river_drift(turn_room, after) ||
               (chapter == 0 && boat_occupied_at(after) &&
                text_has(response, "flow of the river carries you downstream")) ||
               movable_container(turn_container) || movable_container(z_parent(chapters[chapter].player)) ||
               mirror_interior(turn_room) || mirror_interior(after) ||
               zork1_mirror_crossing(turn_room, after) || cage_transfer(turn_room, after) ||
               bank_portal(turn_room, after) || banker_escort(turn_room, after) ||
               museum_time_jump(turn_room, after) ||
               cliff_rope_lift(turn_room, after) || prison_rotation(turn_room, after) ||
               (cue == AUDIO_CUE_KNOCK && dungeon_admission(turn_room, after))) {
        world_graph_record_transfer(&graph, turn_room, after);
    } else {
        // A room's timed event can fire after a directional command. Keep the
        // arrival, but do not invent a compass exit to the event's destination.
        unsigned hatch = trapdoor_direction(turn_room, after);
        if (hatch != GRAPH_DIR_OTHER) direction = hatch;
        else if (expected && expected != after && !carousel_room(turn_room) && !angled_room_number(turn_room))
            direction = GRAPH_DIR_OTHER;
        world_graph_record(&graph, turn_room, canonical_traversal_direction(turn_room, direction, after), after);
    }
    if (chapter == 0 && turn_room == ZORK1_LIVING_ROOM && after == ZORK1_CELLAR &&
        !trapdoor_open())
        world_graph_blocked(&graph, ZORK1_CELLAR, 8);
}

static unsigned room_attention_level(unsigned room) {
    return room < ITEM_ROOM_COUNT ? (room_attention[room >> 2] >> ((room & 3) * 2)) & 3 : 0;
}

static void note_room_attention(unsigned room, bool arrived) {
    if (arrived) room_attention_turns = 0;
    else if (++room_attention_turns < HINT_NUDGE_TURNS) return;
    else room_attention_turns = 0;
    if (room && room < ITEM_ROOM_COUNT && room_attention_level(room) < ROOM_ATTENTION_FULL)
        room_attention[room >> 2] += 1u << ((room & 3) * 2);
}

static void complete_turn(void) {
    ZResult result = z_run_player_command(6000);
    if (result == Z_BUSY) return;
    busy = false;
    if (screen == DESCRIPTION_SETTINGS) {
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
    bool found_cyclops_clue = chapter == 0 && !visual_state_cyclops_clue_read() &&
                              text_has(response, "Commandment #12592");
    if (found_cyclops_clue)
        visual_state_mark_cyclops_clue_read();
    uint16_t known_spells = visual_state_wizard_spells();
    if (chapter == 1) learn_wizard_spells();
    unsigned after = z_global(Z_GLOBAL_LOCATION);
    bool restore_completed = restored_snapshot;
    bool arrived = !restore_completed && after != room_object;
    bool looked = result == Z_PROMPT && turn_room && turn_room_look && !restore_completed;
    bool was_dark = dark;
    bool restore_failed = !turn_room && text_has(response, "Save could not be read. A new game is starting.");
    AudioCue cue = committed_story_cue(after, found_cyclops_clue,
                                      known_spells != visual_state_wizard_spells());
    award_story_turn(after, known_spells, cue == AUDIO_CUE_VICTORY);
    if (cue == AUDIO_CUE_NONE && turn_room && chapter < 2 &&
        text_has(response, "Your sword has begun to glow very brightly."))
        cue = AUDIO_CUE_SWORD_GLOW;
    // The Royal Puzzle's steps and ladder attempts depend on the grid square.
    // Only an actual arrival can establish an edge into or out of that room.
    if (turn_room && after != turn_room) {
        record_room_arrival(after, cue);
    } else if (travel_room && !(chapter == 2 && travel_room == ZORK3_ROYAL_PUZZLE_ROOM) &&
               !mirror_interior(travel_room) && !movable_container(turn_container)) {
        world_graph_blocked(&graph, travel_room, travel_direction);
    }
    travel_room = turn_room = 0;
    if (result == Z_PROMPT && !restore_completed) note_room_attention(after, arrived);
    refresh_scope();
    if (route_destination) refresh_route_guidance();
    text_pages();
    if (result == Z_ENDED) screen = FINISHED;
    finished_prompt = text_has(response, "Would you like to restart the game from the beginning");
    successful_ending = chapter == 2 && finished_prompt && text_has(response, "Your potential is");
    if (finished_prompt) {
        remove_finished_parser_prompt();
        screen = FINISHED;
    }
    uint8_t room_marker = 0;
    if (arrived || (looked && response_size && screen != FINISHED))
        room_marker = TRANSCRIPT_ROOM_ENTRY;
    else if (result == Z_PROMPT && screen != FINISHED && !restore_completed && (!dark || !was_dark)) {
        uint8_t automatic = dark ? TRANSCRIPT_ROOM_DARKNESS : TRANSCRIPT_ROOM_DESCRIPTION;
        if (room_description_start(response, automatic)) room_marker = automatic;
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

static bool room_seen(unsigned id) {
    return id && id < VISITED_BYTES * 8 && (visited[id >> 3] & (1u << (id & 7)));
}

// Story object order gives each maze room a stable label across exploration and saves.
static const uint8_t zork1_maze_rooms[] = {
    19, 34, 42, 50, 51, 54, 81, 104, 134, 152, 158, 161, 170, 193, 218
};
static const uint8_t zork2_angled_rooms[] = {ZORK2_ANGLED_ENTRY, 75, 95, 121, 142, 185, 202, 226, 242};

static unsigned room_list_number(const uint8_t *rooms, unsigned count, unsigned room) {
    if (!room) return 0;
    for (unsigned i = 0; i < count; i++)
        if (rooms[i] == room) return i + 1;
    return 0;
}

static unsigned angled_room_number(unsigned room) {
    return chapter == 1 ? room_list_number(zork2_angled_rooms, sizeof(zork2_angled_rooms), room) : 0;
}

static unsigned maze_room_index(unsigned room) {
    return chapter == 0 ? room_list_number(zork1_maze_rooms, sizeof(zork1_maze_rooms), room) : 0;
}

static unsigned carousel_spoke(unsigned destination) {
    for (unsigned direction = 0; direction < 8; direction++) {
        const uint8_t *exit;
        if (z_property(ZORK2_CAROUSEL, path_properties[direction], &exit) == 1 &&
            exit[0] == destination)
            return direction;
    }
    return WORLD_MAP_NO_LINK;
}

static unsigned known_travel_destination(unsigned room, unsigned direction) {
    if (direction >= GRAPH_DIR_OTHER || stream_boat_instruction(room, direction) ||
        (chapter != 0 && room == z_global(Z_GLOBAL_LOCATION) &&
            movable_container(z_parent(chapters[chapter].player))) ||
        mirror_interior(room) || (carousel_room(room) && !carousel_stopped()))
        return 0;
    unsigned destination = fixed_exit_destination(room, direction);
    if (destination == room) return 0;
    if (path_restriction(room, direction, destination)) return 0;
    if (direction == shore_swim_direction(room)) return ZORK3_LAKE;
    unsigned passage = stateful_passage_destination(room, direction);
    if (passage) return passage;
    // Maze observations stay historical. Only the entry's stable stairs are routable.
    if (angled_room_number(room) && !(room == ZORK2_ANGLED_ENTRY && direction == 8)) return 0;
    if (chapter == 0 && (destination == ZORK1_BAT_ROOM || rainbow_exit(room, direction) ||
                         requires_boat(room, destination)))
        return 0;
    return destination;
}

static unsigned available_travel_destination(unsigned room, unsigned direction) {
    unsigned destination = known_travel_destination(room, direction);
    if (destination && (stateful_passage_destination(room, direction) ||
        world_graph_direction_is_consistent(&graph, room, direction, destination)))
        return destination;
    return 0;
}

static unsigned map_passage_direction(unsigned from, unsigned to) {
    static const struct { uint8_t chapter, from, to, direction; } passages[] = {
        {0, ZORK1_KITCHEN, ZORK1_BEHIND_HOUSE, 1},                       // Kitchen to Behind House.
        {0, ZORK1_CYCLOPS_ROOM, ZORK1_STRANGE_PASSAGE, 1},
        {0, ZORK1_RAINBOW_END, ZORK1_RAINBOW, 1},
        {0, ZORK1_FALLS, ZORK1_RAINBOW, 3},
        {1, ZORK2_TINY_ROOM, ZORK2_DREARY_ROOM, 0},                      // Tiny Room to Dreary Room.
        {1, ZORK2_COBWEBBY_CORRIDOR, ZORK2_LAVA_TUBE, 0},                // Cobwebby Corridor to Lava Tube.
        {1, ZORK2_LOW_ROOM, ZORK2_MACHINE_ROOM, 1},
        {1, ZORK2_LOW_ROOM, ZORK2_TEA_ROOM, 5},
        {1, ZORK2_DEPOSITORY, ZORK2_EAST_TELLER, 1},
        {1, ZORK2_DEPOSITORY, ZORK2_WEST_TELLER, 3},
        {2, ZORK3_MUSEUM_ENTRANCE_PRESENT, ZORK3_JEWEL_PRESENT, 1},
        {2, ZORK3_MUSEUM_ENTRANCE_PRESENT, ZORK3_TECHNOLOGY_PRESENT, 0}, // Technology Museum.
        // Both Museum Entrances have a compass alias for the same stairs.
        {2, ZORK3_MUSEUM_ENTRANCE_ALT, ZORK3_PUZZLE_ENTRANCE, 9},
        {2, ZORK3_MUSEUM_ENTRANCE_PRESENT, ZORK3_PUZZLE_ENTRANCE_ALT, 9},
    };
    for (unsigned i = 0; i < sizeof(passages) / sizeof(*passages); i++) {
        if (passages[i].chapter != chapter) continue;
        if (passages[i].from == from && passages[i].to == to) return passages[i].direction;
        if (passages[i].to == from && passages[i].from == to)
            return world_graph_opposite(passages[i].direction);
    }
    return GRAPH_DIR_OTHER;
}

static unsigned map_edge_direction(const GraphEdge *edge) {
    unsigned command_direction = edge->dir_flags & GRAPH_DIRECTION_MASK;
    if (observed_transfer(edge)) return WORLD_MAP_TRANSFER_LINK;
    unsigned hatch = trapdoor_direction(edge->from, edge->to);
    if (hatch != GRAPH_DIR_OTHER) return hatch;
    if (chapter == 0 && edge->to != ZORK1_BAT_ROOM && command_direction < GRAPH_DIR_OTHER &&
        fixed_exit_destination(edge->from, command_direction) == ZORK1_BAT_ROOM)
        return WORLD_MAP_NO_LINK;
    // The recorded command can be random while the endpoints have fixed positions.
    if (carousel_room(edge->from)) return carousel_spoke(edge->to);
    if (carousel_room(edge->to)) {
        unsigned spoke = carousel_spoke(edge->from);
        return spoke == WORLD_MAP_NO_LINK ? spoke : world_graph_opposite(spoke);
    }
    if (angled_room_number(edge->from) && (!edge->to || angled_room_number(edge->to)))
        return WORLD_MAP_HISTORY_LINK;
    unsigned direction = map_passage_direction(edge->from, edge->to);
    // Display direction is independent of the command that connects the rooms.
    if (direction != GRAPH_DIR_OTHER) return direction;
    return command_direction == GRAPH_DIR_OTHER ? WORLD_MAP_NO_LINK :
           canonical_traversal_direction(edge->from, command_direction, edge->to);
}

static unsigned map_connection_style(const GraphEdge *edge) {
    if (observed_transfer(edge)) return MAP_STYLE_TRANSFER;
    if (angled_room_number(edge->from) && angled_room_number(edge->to))
        return MAP_STYLE_CONDITIONAL;
    unsigned direction = edge->dir_flags & GRAPH_DIRECTION_MASK;
    if (chapter == 1 && edge->from == ZORK2_LOW_ROOM)
        direction = canonical_traversal_direction(edge->from, direction, edge->to);
    unsigned known = known_travel_destination(edge->from, direction);
    if (known && known != edge->to)
        return carousel_room(edge->from) ? MAP_STYLE_CONDITIONAL : MAP_STYLE_NONE;
    if (!known || ((edge->dir_flags & GRAPH_CONDITIONAL) &&
                   available_travel_destination(edge->from, direction) != edge->to))
        return MAP_STYLE_CONDITIONAL;
    if (bank_teller_connection(edge->from, edge->to))
        return available_travel_destination(edge->to, direction) == edge->from
            ? MAP_STYLE_TWO_WAY : MAP_STYLE_ONE_WAY;
    if (volcano_escape(edge->from, edge->to) || zork1_maze_descent(edge->from, direction) ||
        dome_descent(edge->from, direction) || altar_descent(edge->from, direction))
        return MAP_STYLE_ONE_WAY;
    if ((edge->dir_flags & GRAPH_ONE_WAY) &&
        available_travel_destination(edge->to, world_graph_opposite(direction)) != edge->from)
        return MAP_STYLE_ONE_WAY;
    return edge->dir_flags & GRAPH_UNRETURNED ? MAP_STYLE_UNRETURNED : MAP_STYLE_TWO_WAY;
}

// The map asks for each connection's display direction and line style many times
// per rebuild (layout, up/down markers, drawing). Both depend only on the story and
// the graph, which cannot change while the map is open, so the map screen remembers
// them per graph edge until the next rebuild.
// Direction (low four bits, at most 15) and style (bits 4-6) share one byte per
// edge to fit in EWRAM; 0xff marks an edge not worked out since the last rebuild.
enum { MAP_EDGE_UNKNOWN = 0xff };
static uint8_t map_edge_memo[GRAPH_EDGE_CAP];
static bool map_edge_memo_ready;

static void map_edge_memo_reset(void) {
    for (unsigned i = 0; i < GRAPH_EDGE_CAP; i++) map_edge_memo[i] = MAP_EDGE_UNKNOWN;
    map_edge_memo_ready = true;
}

// The packed direction and style of a stored graph edge, worked out once per
// rebuild; MAP_EDGE_UNKNOWN for a temporary edge or when the map is not open
// (the story may have moved on), so callers compute those directly.
static unsigned map_edge_memo_entry(const GraphEdge *edge) {
    uintptr_t at = (uintptr_t)edge, first = (uintptr_t)graph.edges;
    if (!map_edge_memo_ready || screen != MAP || at < first ||
        at >= (uintptr_t)(graph.edges + graph.count)) return MAP_EDGE_UNKNOWN;
    uint8_t *entry = &map_edge_memo[edge - graph.edges];
    if (*entry == MAP_EDGE_UNKNOWN)
        *entry = (uint8_t)(map_edge_direction(edge) | map_connection_style(edge) << 4);
    return *entry;
}

static unsigned cached_map_edge_direction(const GraphEdge *edge) {
    unsigned entry = map_edge_memo_entry(edge);
    return entry == MAP_EDGE_UNKNOWN ? map_edge_direction(edge) : entry & 15;
}

static unsigned cached_map_connection_style(const GraphEdge *edge) {
    unsigned entry = map_edge_memo_entry(edge);
    return entry == MAP_EDGE_UNKNOWN ? map_connection_style(edge) : entry >> 4;
}

static unsigned vertical_exit(unsigned focus, unsigned direction);

static bool world_node_present(unsigned room) {
    for (unsigned i = 0; i < world_count; i++) if (world_nodes[i].room == room) return true;
    return false;
}

static unsigned world_node_index(unsigned room) {
    for (unsigned i = 0; i < world_count; i++) if (world_nodes[i].room == room) return i;
    return world_count;
}

static void build_angled_map(unsigned root) {
    // Stable schematic slots hide rooms the player has yet to discover.
    world_count = 0;
    for (unsigned i = 0; i < sizeof(zork2_angled_rooms); i++) {
        unsigned room = zork2_angled_rooms[i];
        bool seen = room_seen(room);
        if (!seen && room != root) continue;
        world_nodes[world_count++] = (WorldNode){
            (int16_t)(i % 3), (int16_t)(i / 3), (uint8_t)room, 0, 0, !seen, 0
        };
    }
}

// Unvisited rooms with a live exit from an explored room. Rebuilt with the map.
static uint8_t map_frontier_exits[VISITED_BYTES];

// Small areas with steady geography, drawn the same way however they are explored.
static WorldPatterns map_patterns(void) {
    static const WorldPatternRoom zork1[] = {
        // The house, with the Kitchen in the middle. West of House takes the spot
        // directly left of it, so the Living Room goes up and left.
        {0, ZORK1_KITCHEN, 0, 0}, {0, ZORK1_WEST_OF_HOUSE, -1, 0}, {0, ZORK1_NORTH_OF_HOUSE, 0, -1},
        {0, ZORK1_BEHIND_HOUSE, 1, 0}, {0, ZORK1_SOUTH_OF_HOUSE, 0, 1},
        {0, ZORK1_LIVING_ROOM, -1, -1},
        // The forest: Forest Path (238) and the grating's clearing to the north, with
        // Forests 2, 1, and 3 beside the path; Clearing 1 (128) to the east, then
        // Canyon View (22) and Forest 4 (221).
        {0, ZORK1_FOREST_PATH, 0, -2}, {0, ZORK1_GRATING_CLEARING, 0, -3}, {0, ZORK1_FOREST_87, -1, -2},
        {0, ZORK1_FOREST_32, 1, -2},
        {0, ZORK1_FOREST_167, 2, -2}, {0, ZORK1_CLEARING_128, 2, 0}, {0, ZORK1_CANYON_VIEW, 3, 1},
        {0, ZORK1_FOREST_221, 2, 2},
    };
    static const WorldPatternRoom zork2[] = {
        // The bank: viewing rooms above the tellers, the Chairman's Office (49) and
        // Bank Entrance (92) below the Safety Depository.
        {0, ZORK2_DEPOSITORY, 0, 0}, {0, ZORK2_WEST_TELLER, -1, 0}, {0, ZORK2_EAST_TELLER, 1, 0},
        {0, ZORK2_WEST_VIEWING_ROOM, -1, -1}, {0, ZORK2_EAST_VIEWING_ROOM, 1, -1}, {0, ZORK2_CHAIRMANS_OFFICE, 0, 1},
        {0, ZORK2_BANK_ENTRANCE, 0, 2},
    };
    static const WorldPatternRoom zork3[] = {
        // The lake. Lake Shore stays with the rooms beyond it.
        {0, ZORK3_LAKE, 0, 0}, {0, ZORK3_WEST_SHORE, -1, 0}, {0, ZORK3_SOUTH_SHORE, 0, 1},
        {0, ZORK3_SCENIC_VISTA, -1, 1},
        // The prison: Parapet (36) down to the Dungeon Entrance, corridors around the cell.
        {1, ZORK3_PRISON_CELL, 0, 0}, {1, ZORK3_NORTH_CORRIDOR, 0, -1}, {1, ZORK3_PARAPET, 0, -2},
        {1, ZORK3_EAST_CORRIDOR, 1, 0}, {1, ZORK3_WEST_CORRIDOR, -1, 0}, {1, ZORK3_SOUTH_CORRIDOR, 0, 1},
        {1, ZORK3_NARROW_CORRIDOR, 0, 2}, {1, ZORK3_DUNGEON_ENTRANCE, 0, 3},
        // The Land of Shadow, all eight rooms of it.
        {2, ZORK3_LAND_OF_SHADOW_170, -1, -1}, {2, ZORK3_LAND_OF_SHADOW_69, 0, -1},
        {2, ZORK3_LAND_OF_SHADOW_123, -1, 0}, {2, ZORK3_LAND_OF_SHADOW_134, 0, 0}, {2, ZORK3_LAND_OF_SHADOW_30, 1, 0},
        {2, ZORK3_LAND_OF_SHADOW_63, -1, 1}, {2, ZORK3_LAND_OF_SHADOW_186, 0, 1}, {2, ZORK3_LAND_OF_SHADOW_23, 0, 2},
        // Around it: Cliff Base (73) and Flathead Ocean (181) to the west, Hairpin Loop
        // (78), the Cliff, and Barren Area (112) above, and Junction (217), Creepy
        // Crawl (55), and the Foggy Room (64) to the east.
        {2, ZORK3_CLIFF_BASE, -2, -1}, {2, ZORK3_FLATHEAD_OCEAN_181, -2, 0}, {2, ZORK3_HAIRPIN_LOOP, 0, -3},
        {2, ZORK3_CLIFF_TOP, 0, -2},
        {2, ZORK3_BARREN_AREA, 1, -2}, {2, ZORK3_JUNCTION, 2, -2}, {2, ZORK3_CREEPY_CRAWL, 2, -1},
        {2, ZORK3_FOGGY_ROOM, 2, 0},
    };
    static const WorldPatterns patterns[CHAPTERS] = {
        {zork1, sizeof zork1 / sizeof *zork1}, {zork2, sizeof zork2 / sizeof *zork2},
        {zork3, sizeof zork3 / sizeof *zork3},
    };
    return patterns[chapter];
}

static void build_standard_map(void) {
    WorldPatterns patterns = map_patterns();
    // Always begin in the same room, whichever one is being viewed, so L and R move
    // the view without rearranging the map. The Carousel goes first once seen, since
    // its spokes have fixed bearings.
    static const uint8_t first_rooms[CHAPTERS] = {64, 51, 211}; // Where each story begins.
    unsigned start = carousel_room(ZORK2_CAROUSEL) && room_seen(ZORK2_CAROUSEL)
        ? ZORK2_CAROUSEL : first_rooms[chapter];
    world_count = world_map_layout(&graph, start, patterns, world_nodes, WORLD_NODE_CAP,
                                   cached_map_edge_direction);
    if (map_room && world_node_index(map_room) == world_count) world_count = 0;
    if (!world_count) {
        unsigned fallback = map_room ? map_room : room_object;
        world_nodes[world_count++] = (WorldNode){0, 0, (uint8_t)fallback, 0, 0,
                                                 (bool)!room_seen(fallback), 0};
    }
    for (unsigned room = 1; room < 256; room++) {
        if (!room_seen(room)) continue;
        unsigned index = world_node_index(room);
        if (index == world_count) continue;
        // Some Up/Down/In/Out exits, like the kitchen window, are drawn sideways.
        for (unsigned direction = 0; direction < GRAPH_DIR_OTHER; direction++) {
            unsigned destination = known_travel_destination(room, direction);
            if (!destination || room_seen(destination)) continue;
            if (available_travel_destination(room, direction) != destination) continue;
            map_frontier_exits[destination >> 3] |= 1u << (destination & 7);
            if (world_node_present(destination)) continue;
            GraphEdge exit = {(uint8_t)room, (uint8_t)direction, (uint8_t)destination};
            unsigned mapped = map_edge_direction(&exit);
            if (mapped >= 8) continue;
            if (world_count == WORLD_NODE_CAP) continue;
            int16_t x, y;
            world_map_free_spot(world_nodes, world_count, patterns, &world_nodes[index], mapped,
                                destination, &x, &y);
            world_nodes[world_count++] = (WorldNode){x, y, (uint8_t)destination, 0, (uint8_t)room, true,
                                                     world_nodes[index].area};
        }
    }
    world_map_separate_areas(world_nodes, world_count);
}

// Live Up/Down/In/Out exits of explored rooms, gathered once per rebuild. A room
// reached by a one-way vertical exit the player has not walked (Zork I's Maze 11
// Up to Maze 5, say) has no recorded link back, so the map points back along
// these. If the list ever fills, the map just misses some of those back-links.
enum { MAP_LIVE_VERTICAL_CAP = 48 };
typedef struct { uint8_t from, to, direction; } LiveVerticalExit;
static LiveVerticalExit map_live_vertical[MAP_LIVE_VERTICAL_CAP];
static unsigned map_live_vertical_count;

static void collect_live_vertical_exits(void) {
    // Every explored room, not just this layout: the room a one-way exit leaves
    // from may not be connected to the room being viewed.
    map_live_vertical_count = 0;
    for (unsigned room = 1; room < 256; room++) {
        if (!room_seen(room)) continue;
        for (unsigned direction = 8; direction < 12; direction++) {
            unsigned destination = available_travel_destination(room, direction);
            if (!destination) continue;
            if (!room_seen(destination))
                map_frontier_exits[destination >> 3] |= 1u << (destination & 7);
            if (map_live_vertical_count == MAP_LIVE_VERTICAL_CAP) continue;
            GraphEdge exit = {(uint8_t)room, (uint8_t)direction, (uint8_t)destination};
            if (map_edge_direction(&exit) != direction) continue;
            map_live_vertical[map_live_vertical_count++] =
                (LiveVerticalExit){(uint8_t)room, (uint8_t)destination, (uint8_t)direction};
        }
    }
}

// Up/down/in/out markers (node flags bits 0-3) are only drawn for rooms on
// screen, so each room's are worked out the first time it is needed.
static uint8_t world_ports_known[(WORLD_NODE_CAP + 7) / 8];

static unsigned world_node_ports(unsigned index) {
    if (index >= world_count) return 0;
    uint8_t bit = (uint8_t)(1u << (index & 7));
    if (!(world_ports_known[index >> 3] & bit)) {
        world_ports_known[index >> 3] |= bit;
        uint8_t ports = 0;
        if (!world_nodes[index].frontier)
            for (unsigned b = 0; b < 4; b++)
                if (vertical_exit(world_nodes[index].room, 8 + b)) ports |= (uint8_t)(1u << b);
        world_nodes[index].flags |= ports;
    }
    return world_nodes[index].flags & 15;
}

static void build_world_view(void) {
    map_edge_memo_reset();
    for (unsigned i = 0; i < sizeof map_frontier_exits; i++) map_frontier_exits[i] = 0;
    unsigned root = map_room ? map_room : room_object;
    if (angled_room_number(root)) build_angled_map(root);
    else build_standard_map();
    uint8_t item_rooms[VISITED_BYTES] = {0};
    for (unsigned item = 1; item < ITEM_ROOM_COUNT; item++) {
        unsigned room = last_seen_item_room[item];
        if (room) item_rooms[room >> 3] |= 1u << (room & 7);
    }
    for (unsigned i = 0; i < world_count; i++) {
        unsigned room = world_nodes[i].room;
        if (!room_seen(room)) world_nodes[i].frontier = true;
        world_nodes[i].flags = !world_nodes[i].frontier &&
            (item_rooms[room >> 3] & (1u << (room & 7))) ? WORLD_NODE_ITEMS : 0;
    }
    for (unsigned i = 0; i < sizeof world_ports_known; i++) world_ports_known[i] = 0;
    collect_live_vertical_exits();
}

static void numbered_room_label(char out[Z_NAME_MAX], const char *prefix, unsigned index) {
    char digits[8];
    number(digits, index);
    out[0] = 0;
    append_text(out, Z_NAME_MAX, prefix);
    append_text(out, Z_NAME_MAX, digits);
}

static bool distinct_room_label(uint8_t room, char out[Z_NAME_MAX]) {
    unsigned index = chapter == 0 ? maze_room_index(room) : angled_room_number(room);
    if (index) {
        numbered_room_label(out, chapter == 0 ? "Maze " : "Angled ", index);
        return true;
    }

    // Use story object order so numbers stay stable regardless of discovery order.
    static const struct {
        uint8_t chapter;
        const char *prefix;
        uint8_t rooms[10];
    } repeated_names[] = {
        {0, "Forest ", {ZORK1_FOREST_32, ZORK1_FOREST_87, ZORK1_FOREST_167, ZORK1_FOREST_221}},
        {0, "Coal Mine ", {ZORK1_COAL_MINE_3, ZORK1_COAL_MINE_90, ZORK1_COAL_MINE_112, ZORK1_COAL_MINE_173}},
        {0, "Frigid River ", {ZORK1_FRIGID_RIVER_37, ZORK1_FRIGID_RIVER_45, ZORK1_FRIGID_RIVER_53,
                              ZORK1_FRIGID_RIVER_174, ZORK1_FRIGID_RIVER_182}},
        {0, "Cave ", {ZORK1_TINY_CAVE, ZORK1_CAVE_BELOW_ALTAR}},
        {0, "Clearing ", {ZORK1_CLEARING_128, ZORK1_GRATING_CLEARING}},
        {0, "Dead End ", {ZORK1_DEAD_END_141, ZORK1_DEAD_END_143, ZORK1_DEAD_END_147, ZORK1_DEAD_END_153,
                          ZORK1_DEAD_END_156}},
        {2, "Hallway ", {ZORK3_GUARDIANS_HALL, ZORK3_GUARDIANS_SOUTH, ZORK3_HALLWAY_113, ZORK3_HALLWAY_169,
                         ZORK3_GUARDIANS_NORTH}},
        {2, "Narrow Room ", {ZORK3_NARROW_ROOM_8, ZORK3_NARROW_GUARDIANS_EAST, ZORK3_NARROW_ROOM_51,
                             ZORK3_NARROW_STATUES_EAST, ZORK3_NARROW_ROOM_100, ZORK3_NARROW_ROOM_119,
                             ZORK3_NARROW_GUARDIANS_WEST, ZORK3_NARROW_STATUES_WEST, ZORK3_NARROW_ROOM_178,
                             ZORK3_NARROW_ROOM_221}},
        {2, "Land of Shadow ", {ZORK3_LAND_OF_SHADOW_23, ZORK3_LAND_OF_SHADOW_30, ZORK3_LAND_OF_SHADOW_63,
                                ZORK3_LAND_OF_SHADOW_69, ZORK3_LAND_OF_SHADOW_123, ZORK3_LAND_OF_SHADOW_134,
                                ZORK3_LAND_OF_SHADOW_170, ZORK3_LAND_OF_SHADOW_186}},
        {2, "Prison Cell ", {ZORK3_PRISON_CELL, ZORK3_PRISON_CELL_ALT, ZORK3_PRISON_CELL_ISOLATED}},
        {2, "Dead End ", {ZORK3_DEAD_END_86, ZORK3_MINE_DEAD_END}},
        {2, "Dark Place ", {ZORK3_DARK_PLACE_155, ZORK3_DARK_PLACE_177}},
    };
    for (unsigned i = 0; i < sizeof(repeated_names) / sizeof(*repeated_names); i++) {
        if (repeated_names[i].chapter != chapter) continue;
        unsigned index = room_list_number(repeated_names[i].rooms, sizeof(repeated_names[i].rooms), room);
        if (index) {
            numbered_room_label(out, repeated_names[i].prefix, index);
            return true;
        }
    }
    if (chapter == 0) {
        const char *name = NULL;
        switch (room) {
            case ZORK1_WHITE_CLIFFS_BEACH: name = "White Cliffs North"; break;
            case ZORK1_WHITE_CLIFFS_SHORE: name = "White Cliffs South"; break;
            case ZORK1_MIRROR_NORTH: name = "Mirror North"; break;
            case ZORK1_MIRROR_SOUTH: name = "Mirror South"; break;
        }
        if (name) {
            out[0] = 0;
            append_text(out, Z_NAME_MAX, name);
            return true;
        }
    } else if (chapter == 2 && room) {
        for (unsigned i = 0; i < sizeof(museum_eras) / sizeof(*museum_eras); i++) {
            const char *site = NULL;
            if (room == museum_eras[i].technology) site = "Museum ";
            else if (room == museum_eras[i].jewel) site = "Jewel ";
            else if (room == museum_eras[i].entrance) site = "Museum Entrance ";
            else if (room == museum_eras[i].puzzle_entrance) site = "Puzzle Entrance ";
            else if (room == museum_eras[i].side_room) site = "Side Room ";
            if (site) {
                numbered_room_label(out, site, museum_eras[i].year);
                return true;
            }
        }
    }
    return false;
}

static void world_label(uint8_t room, char out[Z_NAME_MAX]) {
    if (distinct_room_label(room, out)) return;
    if (chapter == 2 && room == ZORK3_ROYAL_PUZZLE_ROOM) {
        out[0] = 0;
        append_text(out, Z_NAME_MAX, "Royal Puzzle");
    } else {
        story_name(chapter, room, out);
    }
}

static const char *current_room_label(char out[Z_NAME_MAX]) {
    if (dark) return "Darkness";
    return distinct_room_label((uint8_t)room_object, out) ? out : room_name;
}

static unsigned inverse_vertical_exit(unsigned focus, unsigned direction) {
    unsigned opposite = world_graph_opposite(direction);
    for (unsigned i = graph.count; i > 0; i--) {
        const GraphEdge *edge = &graph.edges[i - 1];
        if (edge->to == focus && cached_map_edge_direction(edge) == opposite &&
            cached_map_connection_style(edge) != MAP_STYLE_NONE)
            return edge->from;
    }
    return 0;
}

static unsigned vertical_exit(unsigned focus, unsigned direction) {
    // A room we have never entered has no known exits; only the edge we came
    // through is usable, so a ? room cannot lead to another ? room.
    if (chapter == 0 && focus == ZORK1_CELLAR && direction == 8)
        return stateful_passage_destination(focus, direction);
    if (!room_seen(focus)) return inverse_vertical_exit(focus, direction);
    for (unsigned i = graph.count; i > 0; i--) {
        const GraphEdge *edge = &graph.edges[i - 1];
        if (edge->from == focus && edge->to && cached_map_edge_direction(edge) == direction &&
            cached_map_connection_style(edge) != MAP_STYLE_NONE)
            return edge->to;
    }
    unsigned room = inverse_vertical_exit(focus, direction);
    if (room) return room;
    unsigned destination = available_travel_destination(focus, direction);
    if (destination) {
        GraphEdge exit = {(uint8_t)focus, (uint8_t)direction, (uint8_t)destination};
        if (map_edge_direction(&exit) == direction) return destination;
    }
    // An explored room whose live exit leads here (an unwalked one-way Up or Down).
    unsigned opposite = world_graph_opposite(direction);
    for (unsigned i = 0; i < map_live_vertical_count; i++)
        if (map_live_vertical[i].to == focus && map_live_vertical[i].direction == opposite)
            return map_live_vertical[i].from;
    return 0;
}

static bool map_can_return(uint16_t key) {
    return !room_seen(world_selected) && map_return_room && key == map_return_key;
}

static unsigned map_vertical_destination(uint16_t key) {
    if (map_can_return(key)) return map_return_room;
    unsigned first = key == KEY_L ? 8 : 9;
    unsigned second = key == KEY_L ? 11 : 10;
    unsigned focus = world_selected ? world_selected : map_room;
    if (!focus) return 0;
    unsigned room = vertical_exit(focus, first);
    if (room) return room;
    return vertical_exit(focus, second);
}

static const char *map_above_label(unsigned destination) {
    unsigned focus = world_selected ? world_selected : map_room;
    if ((chapter == 0 && ((focus == ZORK1_TORCH_ROOM && destination == ZORK1_DOME_ROOM) ||
                          (focus == ZORK1_CAVE_BELOW_ALTAR && destination == ZORK1_ALTAR))) ||
        (chapter == 2 && ((focus == ZORK3_AQUEDUCT && destination == ZORK3_KEY_ROOM) ||
                          (focus == ZORK3_CLIFF_LEDGE && destination == ZORK3_CLIFF_TOP))))
        return "Above";
    return "Up";
}

static void map_select_room(unsigned room) {
    map_return_room = 0;
    map_return_key = 0;
    map_room = room;
    world_selected = (uint8_t)room;
    world_ready = false;
}

static void map_select_room_from(unsigned room, unsigned from, uint16_t back) {
    map_select_room(room);
    map_return_room = (uint8_t)from;
    map_return_key = back;
}

static void map_update_focus(void) {
    unsigned best = world_count;
    int best_distance = 0x7fffffff;
    for (unsigned i = 0; i < world_count; i++) {
        int dx = world_nodes[i].x - world_cx;
        int dy = world_nodes[i].y - world_cy;
        int distance = dx * dx + dy * dy;
        if (distance < best_distance ||
            (distance == best_distance && best < world_count &&
             world_nodes[i].room < world_nodes[best].room)) {
            best = i;
            best_distance = distance;
        }
    }
    if (best < world_count) world_selected = world_nodes[best].room;
}

static void map_move_cursor(int dx, int dy) {
    unsigned focus = world_node_index(world_selected);
    if (focus == world_count || !world_map_can_move(world_nodes, world_count, world_nodes[focus].area,
                                                    world_cx, world_cy, dx, dy)) return;
    world_cx = (int16_t)(world_cx + dx);
    world_cy = (int16_t)(world_cy + dy);
    map_update_focus();
}

static uint8_t route_path_destination(unsigned room, unsigned direction) {
    unsigned destination = available_travel_destination(room, direction);
    // An unexplored room can be reached as the final stop via a live exit only.
    return room_seen(destination) || (destination == route_destination && room_seen(room))
        ? destination : 0;
}

static bool verified_route_edge(const GraphEdge *edge) {
    unsigned direction = edge->dir_flags & GRAPH_DIRECTION_MASK;
    if (!edge->to) return !stateful_passage_destination(edge->from, direction);
    if (observed_transfer(edge)) return false;
    // Use live exits for teller returns and known one-way descents.
    if ((edge->dir_flags & GRAPH_ONE_WAY) &&
        (bank_teller_connection(edge->from, edge->to) || volcano_escape(edge->from, edge->to) ||
         dome_descent(edge->from, direction) || altar_descent(edge->from, direction)))
        return false;
    if (!room_seen(edge->to) || known_travel_destination(edge->from, direction) != edge->to)
        return false;
    return !(edge->dir_flags & GRAPH_CONDITIONAL) || available_travel_destination(edge->from, direction);
}

static uint8_t visited_path_with_dome_rope(unsigned room, unsigned direction) {
    if (dome_descent(room, direction))
        return room_seen(ZORK1_TORCH_ROOM) ? ZORK1_TORCH_ROOM : 0;
    return route_path_destination(room, direction);
}

static bool verified_route_edge_with_dome_rope(const GraphEdge *edge) {
    return !dome_descent(edge->from, edge->dir_flags & GRAPH_DIRECTION_MASK) &&
           verified_route_edge(edge);
}

static void refresh_route_guidance(void) {
    world_route_len = 0;
    if (route_destination == room_object) route_destination = 0;
    if (route_destination) {
        world_route_len = world_graph_path(&graph, room_object, route_destination,
                                           world_route_directions, world_route_rooms,
                                           sizeof(world_route_directions), false, 0,
                                           route_path_destination, verified_route_edge);
        if (!world_route_len && chapter == 0 && !z_global(ZORK1_DOME_ROPE_TIED) &&
            room_seen(ZORK1_DOME_ROOM) && room_seen(ZORK1_TORCH_ROOM) && dome_rope_available()) {
            world_route_len = world_graph_path(&graph, room_object, route_destination,
                                               world_route_directions, world_route_rooms,
                                               sizeof(world_route_directions), false, 0,
                                               visited_path_with_dome_rope, verified_route_edge_with_dome_rope);
        }
        unsigned vista_turns = scenic_vista_turns_remaining();
        if (vista_turns && world_route_len >= vista_turns) world_route_len = 0;
        if (world_route_len) world_route_direction = world_route_directions[0];
    }
}

static bool map_can_mark(void) {
    return world_selected && world_selected != room_object &&
           (room_seen(world_selected) || world_selected == route_destination ||
            (world_ready && (map_frontier_exits[world_selected >> 3] & (1u << (world_selected & 7)))));
}

static unsigned map_direction_between(unsigned from, unsigned to) {
    for (unsigned direction = 0; direction < GRAPH_DIR_OTHER; direction++)
        if (available_travel_destination(from, direction) == to &&
            canonical_traversal_direction(from, direction, to) == direction)
            return direction;
    return GRAPH_DIR_OTHER;
}

static bool map_maze_directions(char cue[32]) {
    if (world_selected == room_object || !room_seen(world_selected) ||
        !(maze_room_index(room_object) || maze_room_index(world_selected)))
        return false;
    static const char *const short_names[] = {
        "N", "E", "S", "W", "NE", "SE", "SW", "NW", "Up", "Down", "In", "Out"
    };
    unsigned go = map_direction_between(room_object, world_selected);
    unsigned back = map_direction_between(world_selected, room_object);
    cue[0] = 0;
    if (go != GRAPH_DIR_OTHER) {
        append_text(cue, 32, "Go ");
        append_text(cue, 32, short_names[go]);
    }
    if (back != GRAPH_DIR_OTHER) {
        append_text(cue, 32, *cue ? "  Back " : "Back ");
        append_text(cue, 32, short_names[back]);
    }
    return *cue != 0;
}

static const char *map_transfer_hint(void) {
    if (world_selected == room_object) return NULL;
    for (unsigned i = graph.count; i > 0; i--) {
        const GraphEdge *edge = &graph.edges[i - 1];
        if (!((edge->from == room_object && edge->to == world_selected) ||
              (edge->to == room_object && edge->from == world_selected)) || !observed_transfer(edge))
            continue;
        if (bank_portal(edge->from, edge->to)) return "Past portal";
        if (banker_escort(edge->from, edge->to)) return "Past banker escort";
        if (museum_time_jump(edge->from, edge->to)) return "Past time jump";
        if (scenic_vista_return_edge(edge)) return "Past timed return";
        if (cliff_rope_lift(edge->from, edge->to)) return "Past rope lift";
        if (prison_rotation(edge->from, edge->to)) return "Past cell rotation";
        if (dungeon_admission(edge->from, edge->to)) return "Past admission";
        if (zork1_mirror_crossing(edge->from, edge->to)) return "Past mirror crossing";
        if (cage_transfer(edge->from, edge->to))
            return edge->from == ZORK2_GAS_CAGE ? "Past cage rescue" : "Past cage trap";
        if (river_drift(edge->from, edge->to)) return "Past drift";
        return "Past ride";
    }
    return NULL;
}

static const char *path_entry_warning(unsigned room, unsigned direction) {
    if (chapter == 0 && room == ZORK1_CYCLOPS_ROOM && direction == 8 &&
        z_global(ZORK1_CYCLOPS_PASSABLE) && z_treasure_room_thief_attack())
        return "Danger ahead";
    return NULL;
}

static void draw_map(void) {
    // The layout only changes when the map opens or L/R loads another room; panning
    // just moves the cursor, so reuse the rooms built last time.
    if (!world_ready) {
        build_world_view();
        unsigned index = world_node_index(map_room ? map_room : room_object);
        if (index < world_count) {
            world_cx = world_nodes[index].x;
            world_cy = world_nodes[index].y;
            world_selected = world_nodes[index].room;
        } else {
            world_cx = world_cy = 0;
        }
        map_update_focus();
        world_ready = true;
    }
    for (unsigned i = 0; i < world_count; i++)
        if (world_map_node_visible(&world_nodes[i], (int16_t)(world_cx - 1), (int16_t)(world_cy - 1)))
            world_node_ports(i);
    const char *preparation = route_light_hint();
    if (!preparation) preparation = route_rope_hint();
    unsigned escape;
    const char *warning = room_hazard_warning(&escape);
    draw_world_map(&graph, world_nodes, world_count, (int16_t)(world_cx - 1),
                   (int16_t)(world_cy - 1), world_selected, (uint8_t)room_object,
                   world_label, cached_map_edge_direction, cached_map_connection_style, (uint8_t)room_object,
                   world_route_rooms, world_route_directions,
                   preparation || (warning && escape == GRAPH_DIR_OTHER) ? 0 : world_route_len);
    if (!warning) warning = wide_ledge_warning();
    if (!warning && !preparation && world_route_len)
        warning = path_entry_warning(room_object, world_route_direction);
    draw_header(angled_room_number(map_room) ? "Maze history" : "Explored rooms",
                "Story", false, false);
    char cue[32], destination[Z_NAME_MAX];
    const char *status = warning ? warning : preparation;
    if (!status && (!route_destination || (route_destination == world_selected &&
         world_route_len == 1)) && map_maze_directions(cue)) {
        status = cue;
    } else if (!status && route_destination) {
        status = "No known route";
        if (world_route_len && room_seen(route_destination)) {
            world_label(route_destination, destination);
            status = destination;
        } else if (world_route_len) status = "?";
    } else if (!status) {
        if (chapter == 0 && world_selected == ZORK1_CELLAR && !trapdoor_open() &&
            world_graph_destination(&graph, ZORK1_LIVING_ROOM, 9) == ZORK1_CELLAR)
            status = "Hatch return blocked";
        else status = map_transfer_hint();
    }
    if (status) {
        int divider = 233 - label_width("Story") - 6;
        fill(divider, 3, 1, 9, UI_LINE);
        int width = label_width(status);
        int right = divider - 5;
        Color color = warning ? UI_WARNING : UI_BACK;
        if (width <= right - 86) label(right - width, 4, status, color);
        else paragraph(86, 4, right - 86, 1, status, color);
    }
    unsigned up_room = map_vertical_destination(KEY_L);
    FOOTER(
        {DPAD_KEYS, "Move", 0},
        {KEY_L, map_above_label(up_room), DIM_IF(!up_room, KEY_L)},
        {KEY_R, "Down", DIM_IF(!map_vertical_destination(KEY_R), KEY_R)},
        {KEY_A, route_destination && world_selected == route_destination ? "Clear" : "Mark",
         DIM_IF(!map_can_mark(), KEY_A)},
        {KEY_B, "Back", 0},
        {KEY_SELECT, "Curr", 0}
    );
}

static void open_map(void) {
    map_return_room = 0;
    map_return_key = 0;
    map_room = room_object;
    world_selected = (uint8_t)room_object;
    world_ready = false;
    map_edge_memo_ready = false; // Turns may have changed exits since the map was last open.
    screen = MAP;
}

static void map_pressed(uint16_t pressed) {
    if (pressed & (KEY_B | KEY_START)) { screen = PAUSE; selected = 4; }
    else if (pressed & (KEY_L | KEY_R)) {
        uint16_t key = pressed & KEY_L ? KEY_L : KEY_R;
        unsigned room = map_vertical_destination(key);
        if (map_can_return(key)) map_select_room(room);
        else if (room) {
            unsigned from = world_selected ? world_selected : map_room;
            map_select_room_from(room, from, key == KEY_L ? KEY_R : KEY_L);
        }
    } else if (pressed & KEY_UP) map_move_cursor(0, -1);
    else if (pressed & KEY_DOWN) map_move_cursor(0, 1);
    else if (pressed & KEY_LEFT) map_move_cursor(-1, 0);
    else if (pressed & KEY_RIGHT) map_move_cursor(1, 0);
    else if ((pressed & KEY_A) && map_can_mark()) {
        route_destination = route_destination == world_selected ? 0 : world_selected;
        refresh_route_guidance();
        audio_play_ui_cue(AUDIO_CUE_CONFIRM);
    } else if (pressed & KEY_SELECT) {
        map_select_room(room_object);
    }
}

static void draw_award_star(int x, int y) {
    static const uint8_t rows[] = {0x04, 0x04, 0x1f, 0x0e, 0x0a, 0x11};
    for (unsigned row = 0; row < sizeof rows; row++)
        for (unsigned col = 0; col < 5; col++)
            if (rows[row] & (1u << col)) pixel(x + col, y + row, UI_GOLD);
}

static void draw_explore(bool reviewing) {
    bool room_text = show_room_text && !reviewing && screen != FINISHED;
    unsigned shown_page = room_text ? room_text_page : page;
    unsigned shown_pages = room_text ? room_text_pages : page_count;
    bool barrow_ending = chapter == 0 && zork1_barrow_finished();
    char location[Z_NAME_MAX];
    const char *title = finished_prompt ? finished_title() :
                        (barrow_ending ? "Inside the Barrow" : current_room_label(location));
    bool show_exits = !barrow_ending && screen != FINISHED;
    if (show_exits) collect_paths();
    draw_header(dark ? "Darkness" : title, NULL, show_exits, true);

    unsigned focused = 0;
    if (!reviewing && !barrow_ending) {
        unsigned index = screen == NEARBY ? selected : focus;
        if (index < nearby.count) focused = nearby.id[index];
    }

    if (dark) {
        fill(0, ART_Y, SCREEN_W, ART_HEIGHT, UI_BLACK);
        if (chapter == 1 && room_object == ZORK2_CRYPT)
            draw_room_details(chapter, room_object, story_scene(chapter, room_name), &nearby, focused);
    }
    else if (chapter == 2 && room_object == ZORK3_ROYAL_PUZZLE_ROOM)
        draw_puzzle_map(&puzzle_map, &nearby, focused);
    else {
        const Color *art = story_scene(chapter, room_name);
        scene_rows(ART_Y, art + 10 * SCREEN_W, ART_HEIGHT);
        if (chapter == 2 && room_object == ZORK3_PUZZLE_ENTRANCE_ALT &&
            text_has(response, "With the help of the ladder, you exit the puzzle."))
            draw_puzzle_exit_ladder();
        if (!barrow_ending) draw_room_details(chapter, room_object, art, &nearby, focused);
    }
    if (screen == FINISHED && chapter == 2 && room_object == ZORK3_TREASURY && successful_ending)
        draw_z3_ending_cue(scene_animation_stage());
    if (!reviewing && !busy && award_notice_frames && (screen == EXPLORE || screen == FINISHED)) {
        box(8, 51, 224, 31, UI_INK, UI_GOLD);
        draw_award_star(16, 62);
        label(29, 55, "Achievement Unlocked", UI_GOLD);
        label(29, 68, awards[award_notice].name, UI_FOCUS_TEXT);
    }

    fill(0, TEXT_Y, SCREEN_W, FOOT_Y - TEXT_Y, UI_PANEL);
    fill(0, TEXT_Y, SCREEN_W, 1, UI_LINE);
    bool room_strip = reviewing || (!barrow_ending && screen != FINISHED);
    bool page_control = !busy && shown_pages > 1;
    bool response_strip = room_strip || (screen == FINISHED && page_control);
    if (response_strip) {
        int text_right = 232;
        fill(0, TEXT_Y + 1, SCREEN_W, 11, UI_INK);
        if (page_control) {
            char counter[16];
            counter_text(counter, shown_page + 1, shown_pages);
            int arrow_width = 9;
            int next_x = text_right - arrow_width;
            int counter_x = next_x - 4 - label_width(counter);
            int previous_x = counter_x - 4 - arrow_width;
            Color previous_color = shown_page ? UI_GOLD : UI_DIM;
            Color next_color = shown_page + 1 < shown_pages ? UI_GOLD : UI_DIM;
            dpad_badge(previous_x, TEXT_Y + 2, arrow_width, KEY_LEFT, UI_PANEL, UI_LINE, previous_color);
            label(counter_x, TEXT_Y + 3, counter, UI_PAPER);
            dpad_badge(next_x, TEXT_Y + 2, arrow_width, KEY_RIGHT, UI_PANEL, UI_LINE, next_color);
            text_right = previous_x - 6;
        }
        const char *warning = !busy && (screen == EXPLORE || reviewing) ? room_warning() : NULL;
        if (warning) {
            int warning_x = text_right - label_width(warning);
            label(warning_x, TEXT_Y + 3, warning, UI_WARNING);
            fill(warning_x - 5, TEXT_Y + 3, 1, 7, UI_LINE);
            text_right = warning_x - 8;
        }
        if (!warning && hint_nudge && !busy && !reviewing && screen == EXPLORE &&
            (z_difficulty() & DIFFICULTY_HINTS)) {
            static const char nudge[] = "Hint available";
            int nudge_x = text_right - label_width(nudge);
            label(nudge_x, TEXT_Y + 3, nudge, UI_BACK);
            fill(nudge_x - 5, TEXT_Y + 3, 1, 7, UI_LINE);
            text_right = nudge_x - 8;
        }
        if (room_strip) {
            char item[Z_NAME_MAX] = "Room actions";
            if (!reviewing) draw_target_focus_box(true);
            if (focused) {
                draw_story_icon(chapter, focused, 8, TEXT_Y + 2);
                story_name(chapter, focused, item);
                if (chapter == 2 && room_object == ZORK3_PRISON_CELL && focused == ZORK3_DUNGEON_MASTER_11 &&
                    !z_attr(ZORK3_CELL_DOOR, ATTR_OPEN)) {
                    item[0] = 0;
                    append_text(item, sizeof(item), "Dungeon Master (outside)");
                }
            }
            int text_x = focused ? 22 : 8;
            paragraph(text_x, TEXT_Y + 3, text_right - text_x, 1, reviewing ? "Last response" : item, UI_GOLD);
        }
    }
    int story_y = TEXT_Y + (response_strip ? 15 : 5);
    if (busy) label(8, story_y, "One moment...", UI_DIM);
    else {
        const char *line = response + page_offsets[page];
        if (room_text) {
            line = room_entry_text();
            for (unsigned i = 0; i < shown_page; i++) line = next_story_page(line);
        }
        paragraph(8, story_y, 224, STORY_LINES, line, UI_PAPER);
    }
    if (reviewing) {
        FOOTER({KEY_B, "Back", 0});
    } else if (screen == FINISHED) {
        if (page + 1 < page_count && finished_prompt) {
            FOOTER({KEY_A, "Read more", 0}, {KEY_B, "Skip to end", 0});
        } else if (page + 1 < page_count) {
            FOOTER({KEY_A, "Read more", 0}, {KEY_SELECT, "Quit", 0}, {KEY_B, "Skip to end", 0});
        } else {
            FOOTER({KEY_A, finished_prompt ? "Options" : "Return to trilogy", 0});
        }
    } else {
        FOOTER({KEY_UP, "Paths", 0}, {KEY_L | KEY_R, "Focus", 0}, {KEY_A, "Act", 0},
               {KEY_SELECT, "Bag", 0}, {KEY_B, "Back", 0});
    }
}

static void draw_transcript_row(const char *start, const char *end, int y, Color color) {
    char line[225];
    unsigned length = (unsigned)(end - start);
    if (length > sizeof(line) - 1) length = sizeof(line) - 1;
    for (unsigned i = 0; i < length; i++) line[i] = start[i];
    line[length] = 0;
    label(8, y, line, color);
}

static void draw_story_log(void) {
    unsigned pages = transcript_page_count();
    if (transcript_page >= pages) transcript_page = pages - 1;
    char position[16];
    counter_text(position, transcript_page + 1, pages);
    draw_header("Story so far", "Story", false, false);
    fill(0, ART_Y, SCREEN_W, FOOT_Y - ART_Y, UI_PANEL);
    label(8, 19, "Most recent first", UI_BACK);
    label(232 - label_width(position), 19, position, UI_DIM);

    unsigned skip = transcript_page * LOG_SCREEN_LINES, row = 0;
    int y = 30;
    for (unsigned item = transcript_count; item > 0 && row < LOG_SCREEN_LINES; item--) {
        // Entries wholly before this page are skipped by their cached row count, unexpanded.
        unsigned entry_rows = transcript_entry_rows(item - 1) + (item > 1 ? 1 : 0);
        if (skip >= entry_rows) {
            skip -= entry_rows;
            continue;
        }
        if (!transcript_expand_entry(item - 1)) {
            if (!skip) {
                label(8, y, "[Story text could not be expanded]", UI_PAPER);
                y += 10;
                row++;
            } else skip--;
            continue;
        }
        const char *line = transcript_expanded;
        const char *command_end = line;
        if (line[0] == '>' && line[1] == ' ')
            while (*command_end && *command_end != '\n') command_end++;
        while (*line && row < LOG_SCREEN_LINES) {
            const char *end;
            const char *next = wrap_line(line, 224, &end);
            if (skip) skip--;
            else {
                draw_transcript_row(line, end, y, line < command_end ? UI_GOLD : UI_PAPER);
                y += 10;
                row++;
            }
            line = next;
        }
        if (item > 1 && row < LOG_SCREEN_LINES) {
            if (skip) skip--;
            else {
                y += 10;
                row++;
            }
        }
    }
    if (transcript_trimmed && row < LOG_SCREEN_LINES) {
        if (skip) skip--;
        else label(8, y, "Earlier text trimmed.", UI_DIM);
    }
    if (!transcript_count) label(8, 30, "No story text yet.", UI_DIM);

    FOOTER({KEY_LEFT, "Newer", DIM_IF(transcript_page == 0, KEY_LEFT)},
           {KEY_RIGHT, "Older", DIM_IF(transcript_page + 1 >= pages, KEY_RIGHT)},
           {KEY_B, "Back", 0});
}

static void draw_selected_row(int x, int y, int width, int height) {
    fill(x, y, width, height, UI_CURSOR_FILL);
    fill(x, y + 2, 2, height - 4, UI_GOLD);
}

static void draw_finished_menu(void) {
    draw_header(finished_title(), NULL, false, true);

    if (dark) fill(0, ART_Y, SCREEN_W, ART_HEIGHT, UI_BLACK);
    else {
        const Color *art = story_scene(chapter, room_name);
        scene_rows(ART_Y, art + 10 * SCREEN_W, ART_HEIGHT);
        if (!(chapter == 0 && zork1_barrow_finished()))
            draw_room_details(chapter, room_object, art, &nearby, 0);
    }
    if (chapter == 2 && room_object == ZORK3_TREASURY && successful_ending)
        draw_z3_ending_cue(2);

    fill(0, TEXT_Y, SCREEN_W, FOOT_Y - TEXT_Y, UI_PANEL);
    fill(0, TEXT_Y, SCREEN_W, 1, UI_LINE);
    paragraph(8, TEXT_Y + 3, 224, 1, "Choose what to do next", UI_GOLD);
    fill(8, TEXT_Y + 13, SCREEN_W - 16, 1, UI_LINE);
    for (unsigned i = 0; i < sizeof(finished_options) / sizeof(finished_options[0]); i++) {
        int y = TEXT_Y + 16 + (int)i * 10;
        if (i == selected) draw_selected_row(7, y, 226, 10);
        paragraph(14, y + 1, 216, 1, finished_options[i], i == selected ? UI_FOCUS_TEXT : UI_PAPER);
    }
    FOOTER({KEY_UP | KEY_DOWN, "Choose", 0}, {KEY_A, "Select", 0}, {KEY_B, "Back", 0});
}

static unsigned view_start(unsigned total) {
    if (total <= MENU_LINES || selected < MENU_LINES / 2) return 0;
    unsigned first = selected - MENU_LINES / 2;
    return first + MENU_LINES > total ? total - MENU_LINES : first;
}

static void open_menu(Screen next) {
    screen = next;
    selected = 0;
}

static void return_to(MenuCursor saved) {
    screen = saved.screen;
    selected = saved.row;
    if (saved.screen == VERBS && primary_menu_refresh_needed) {
        // The filter finished while a picker owned the screen; load the cached
        // final list instead of leaving the early progressive rows visible.
        unsigned row = saved.row;
        primary_menu_refresh_needed = false;
        choose_action_list(VERBS, PRIMARY);
        selected = row < action_count ? row : (action_count ? action_count - 1 : 0);
    }
}

static unsigned path_exit_rank(unsigned room, unsigned direction, unsigned destination) {
    if (chapter == 2 && room == ZORK3_WATER_SLIDE && direction == 9) return 0;
    unsigned opposite = world_graph_opposite(direction);
    unsigned axis = direction < opposite ? direction : opposite;
    const uint8_t *exit;
    bool returns = z_property(destination, path_properties[opposite], &exit) == 1 &&
                   exit[0] == room;
    // Prefer reversible directions, then a real Up/Down pair over a compass
    // shortcut. Opposite directions share a rank so both ends of a tie agree.
    if (returns && axis == 8) return 0;
    return axis + (returns ? 1 : 13);
}

static bool fixed_path_alias_allowed(unsigned room, unsigned destination) {
    // These cases shared a listed destination but did not produce successful
    // equivalent moves in the audit. Preserve both story choices.
    return !(chapter == 0 && room == ZORK1_RESERVOIR && destination == ZORK1_STREAM) &&
           !(chapter == 2 && ((room == ZORK3_DARK_PLACE_177 && destination == ZORK3_DARK_PLACE_155) ||
                             (room == ZORK3_DRAFTY_ROOM && destination == ZORK3_TIMBER_ROOM)));
}

static unsigned canonical_fixed_path(unsigned room, unsigned direction, unsigned destination) {
    if (!destination || destination == room || !fixed_path_alias_allowed(room, destination))
        return direction;
    unsigned best = direction, best_rank = path_exit_rank(room, direction, destination);
    for (unsigned candidate = 0; candidate < 12; candidate++) {
        if (candidate == direction || stream_boat_instruction(room, candidate)) continue;
        const uint8_t *exit;
        if (z_property(room, path_properties[candidate], &exit) != 1 || exit[0] != destination)
            continue;
        unsigned rank = path_exit_rank(room, candidate, destination);
        if (rank < best_rank || (rank == best_rank && candidate < best)) {
            best = candidate;
            best_rank = rank;
        }
    }
    return best;
}

static unsigned canonical_routine_path(unsigned room, unsigned direction) {
    static const struct {
        uint8_t chapter, room, primary;
        uint16_t aliases;
    } groups[] = {
        {0, ZORK1_KITCHEN, 11, 1 << 1},               // Kitchen window: Out.
        {0, ZORK1_HADES_GATE, 2, 1 << 10},            // Gate: South.
        {0, ZORK1_FALLS, 8, 1 << 3},                  // Aragain Falls: Up onto the rainbow.
        {0, ZORK1_RAINBOW_END, 8, (1 << 1) | (1 << 4)},
        {0, ZORK1_BEHIND_HOUSE, 10, 1 << 3},          // Behind House window: In.
        {0, ZORK1_DRAFTY_ROOM, 1, 1 << 11},           // Drafty Room: East.
        {1, ZORK2_GUARDED_ROOM, 2, 1 << 10},          // Cobwebbed door: South.
        {1, ZORK2_WORKSHOP, 0, 1 << 11},              // Wizard's Workshop: North.
        {1, ZORK2_TINY_ROOM, 10, 1 << 0},             // Tiny Room door: In.
        {1, ZORK2_DREARY_ROOM, 11, 1 << 2},           // Dreary Room door: Out.
        {1, ZORK2_KENNEL, 4, 1 << 11},                // Kennel: Northeast.
        {1, ZORK2_CRYPT_ANTEROOM, 2, 1 << 10},        // Crypt door: South.
        {1, ZORK2_CERBERUS_ROOM, 1, 1 << 10},         // Crypt Anteroom entrance: East.
        {1, ZORK2_LOW_ROOM, 5, 1 << 11},              // Tea Room exit: Southeast.
        {2, ZORK3_GUARDIANS_SOUTH, 0, (1 << 4) | (1 << 7)},
        {2, ZORK3_GUARDIANS_HALL, 0, (1 << 4) | (1 << 7)},
        {2, ZORK3_GUARDIANS_HALL, 2, (1 << 5) | (1 << 6)},
        {2, ZORK3_GUARDIANS_NORTH, 2, (1 << 5) | (1 << 6)},
        {2, ZORK3_BEAM_ROOM, 0, (1 << 4) | (1 << 7)}, // Beam Room: North.
        {2, ZORK3_PRISON_CELL, 0, 1 << 11},           // Prison Cell: North.
        {2, ZORK3_TECHNOLOGY_PAST, 2, 1 << 11},
        {2, ZORK3_TECHNOLOGY_947, 2, 1 << 11},
        {2, ZORK3_JEWEL_PAST, 3, 1 << 11},
        {2, ZORK3_JEWEL_947, 3, 1 << 11},
        {2, ZORK3_BUTTON_ROOM, 8, 1 << 2},            // Button Room: Up.
        {2, ZORK3_ENGRAVINGS_ROOM, 9, 1 << 0},        // Engravings Room: Down.
        {2, ZORK3_JEWEL_PRESENT, 11, 1 << 3},         // Jewel Room: Out.
        {2, ZORK3_TECHNOLOGY_PRESENT, 11, 1 << 2},    // Technology Museum: Out.
    };
    if (chapter == 2 && room == ZORK3_ENGRAVINGS_ROOM &&
        !z_attr(ZORK3_ENGRAVINGS_SECRET_DOOR, ATTR_OPEN))
        return direction;
    if (chapter == 1 && room == ZORK2_LOW_ROOM && carousel_stopped()) return direction;
    for (unsigned i = 0; i < sizeof(groups) / sizeof(*groups); i++) {
        if (groups[i].chapter != chapter || groups[i].room != room ||
            !(groups[i].aliases & (1u << direction))) continue;
        unsigned primary = groups[i].primary;
        const uint8_t *property, *other;
        size_t size = z_property(room, path_properties[primary], &property);
        if (size < 2 || z_property(room, path_properties[direction], &other) != size) continue;
        size_t equal = 0;
        while (equal < size && property[equal] == other[equal]) equal++;
        if (equal == size) return primary;
    }
    return direction;
}

static unsigned canonical_traversal_direction(unsigned room, unsigned direction, unsigned destination) {
    if (direction >= GRAPH_DIR_OTHER || !destination || angled_room_number(room) ||
        carousel_room(room) || (chapter == 2 && room == ZORK3_ROYAL_PUZZLE_ROOM))
        return direction;
    if (chapter == 1 && room == ZORK2_LOW_ROOM) {
        if (destination == ZORK2_MACHINE_ROOM) return 1;
        if (destination == ZORK2_TEA_ROOM) return 5;
    }
    const uint8_t *exit;
    if (z_property(room, path_properties[direction], &exit) == 1)
        return exit[0] == destination ? canonical_fixed_path(room, direction, destination) : direction;
    unsigned primary = canonical_routine_path(room, direction);
    unsigned known = primary != direction ? known_travel_destination(room, primary) : 0;
    return known && known != destination ? direction : primary;
}

static void collect_paths(void) {
    static const uint8_t clockwise[] = {0, 4, 1, 5, 2, 6, 3, 7, 8, 9, 10, 11};
    path_count = 0;
    const uint8_t *exit;
    for (unsigned i = 0; i < sizeof(path_alias); i++) path_alias[i] = i;

    // The Zork II angular maze accepts every direction and reorients passages.
    if (angled_room_number(room_object)) {
        for (unsigned i = 0; i < sizeof(clockwise); i++)
            path_options[path_count++] = clockwise[i];
        return;
    }

    static const uint8_t puzzle_neighbor[8] = {1, 5, 7, 3, 2, 8, 6, 0};
    bool royal_puzzle = chapter == 2 && room_object == ZORK3_ROYAL_PUZZLE_ROOM;
    unsigned available = 0;
    for (unsigned direction = 0; direction < 12; direction++) {
        if (stream_boat_instruction(room_object, direction)) {
            path_alias[direction] = GRAPH_DIR_OTHER;
            continue;
        }
        if (chapter == 1 && room_object == ZORK2_LOW_ROOM && !carousel_stopped() &&
            direction != 1 && direction != 5 && direction != 11)
            continue;
        if (always_refused(room_object, direction) && !refusal_worth_reading(room_object, direction)) continue;
        size_t size = z_property(room_object, path_properties[direction], &exit);
        // Zork I has passages that lead straight back to the room they start in.
        if (chapter == 0 && size == 1 && exit[0] == room_object) continue;
        // Exit routines can still reject a candidate based on story state.
        if (royal_puzzle && puzzle_map.valid &&
            direction < 8 && puzzle_map.tiles[puzzle_neighbor[direction]] == PUZZLE_UNKNOWN)
            continue;
        if (!royal_puzzle && !carousel_room(room_object))
            path_alias[direction] = size == 1
                ? canonical_fixed_path(room_object, direction, exit[0])
                : canonical_routine_path(room_object, direction);
        if (size) {
            available |= 1u << direction;
        } else if (carousel_room(room_object) &&
                   (direction == 10 || direction == 11)) {
            // The Carousel's In/Out commands choose a random passage in the story.
            available |= 1u << direction;
        }
    }
    for (unsigned i = 0; i < sizeof(clockwise); i++) {
        unsigned direction = clockwise[i];
        if (!(available & (1u << direction))) continue;
        if (path_alias[direction] == direction)
            path_options[path_count++] = direction;
    }
}

static void open_room_menu(Screen next) {
    room_menu_origin = (MenuCursor){screen, selected};
    if (next == PATHS) collect_paths();
    open_menu(next);
    unsigned escape = next == PATHS ? urgent_route_direction() : GRAPH_DIR_OTHER;
    if (escape != GRAPH_DIR_OTHER)
        for (unsigned i = 0; i < path_count; i++)
            if (path_options[i] == escape) {
                selected = i;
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

static void draw_path_destination(void) {
    const char *warning = room_warning();
    const char *hint = warning ? warning : route_light_hint();
    if (!hint) hint = route_rope_hint();
    if (!hint && chapter == 1 && room_object == ZORK2_LOW_ROOM && carousel_stopped())
        hint = "Directions scrambled";
    if (hint) {
        fill(42, TEXT_Y + 3, 1, 7, UI_LINE);
        label(48, TEXT_Y + 3, hint, warning ? UI_WARNING : UI_PAPER);
        return;
    }
    if (selected >= path_count || dark ||
        (carousel_room(room_object) && !carousel_stopped()) ||
        (chapter == 2 && room_object == ZORK3_ROYAL_PUZZLE_ROOM))
        return;

    unsigned direction = path_options[selected];
    unsigned destination = available_travel_destination(room_object, direction);
    if (!destination || destination == room_object) return;
    bool seen = room_seen(destination);
    if (!seen && destination != route_destination) return;

    char name[Z_NAME_MAX] = "?";
    if (seen) world_label(destination, name);
    enum { NAME_X = 48, NAME_WIDTH = 164 };
    if (label_width(name) > NAME_WIDTH) {
        const char *end;
        const char suffix[] = "...";
        wrap_line(name, NAME_WIDTH - label_width(suffix), &end);
        name[end - name] = 0;
        append_text(name, sizeof(name), suffix);
    }
    fill(42, TEXT_Y + 3, 1, 7, UI_LINE);
    label(NAME_X, TEXT_Y + 3, name, UI_PAPER);
}

// What to warn about an exit that might not go where it seems to right now.
static const char *path_uncertainty(unsigned direction) {
    // The spinning Carousel picks a passage, as its In and Out always do.
    if (carousel_room(room_object))
        return carousel_stopped() && direction < 8 ? NULL : "Random";
    // These have no condition to meet, or explain themselves on screen.
    if (angled_room_number(room_object) || (chapter == 1 && room_object == ZORK2_LOW_ROOM) ||
        (chapter == 2 && room_object == ZORK3_ROYAL_PUZZLE_ROOM)) return NULL;
    if (always_refused(room_object, direction)) return "No way";
    const uint8_t *exit;
    size_t size = z_property(room_object, path_properties[direction], &exit);
    if (size <= 1 || known_travel_destination(room_object, direction)) return NULL;
    // Flags are stored as variable numbers, which start at 16 for globals.
    if (size == EXIT_FLAG && z_global(exit[1] - 16)) return NULL;
    if (size == EXIT_DOOR && z_attr(exit[1], ATTR_OPEN)) return NULL;
    return "Conditional";
}

static const char *path_movement_cue(unsigned direction) {
    if (direction == shore_swim_direction(room_object)) return "Enter lake";
    if (chapter == 0 && fixed_exit_destination(room_object, direction) == ZORK1_DOME_ROOM &&
        z_zork1_player_is_ghost()) return "Pulled down";
    if (chapter == 1 &&
        ((room_object == ZORK2_CRYPT && direction == 2 && z_attr(ZORK2_CRYPT_SECRET_DOOR, ATTR_OPEN)) ||
         (room_object == ZORK2_NARROW_LEDGE && direction == 3 && zork2_volcano_escape_open())))
        return "One-way descent";
    if (dark) return 0;
    if (zork1_maze_descent(room_object, direction) || altar_descent(room_object, direction))
        return "One-way descent";

    enum { UP = 1 << 8, DOWN = 1 << 9, IN = 1 << 10, OUT = 1 << 11 };
    static const struct {
        uint8_t chapter, room;
        uint16_t directions;
        const char *cue;
    } cues[] = {
        {0, ZORK1_BEHIND_HOUSE, IN, "Window"},
        {0, ZORK1_KITCHEN, OUT, "Window"},
        {0, ZORK1_LIVING_ROOM, DOWN, "Trap door"},
        {0, ZORK1_CELLAR, UP, "Trap door"},
        {0, ZORK1_GRATING_CLEARING, DOWN, "Grating"},
        {0, ZORK1_GRATING_ROOM, UP, "Grating"},
        {0, ZORK1_DOME_ROOM, DOWN, "Climb rope"},
        {0, ZORK1_LADDER_TOP, DOWN, "Ladder"},
        {0, ZORK1_LADDER_BOTTOM, UP, "Ladder"},
        {0, ZORK1_FOREST_PATH, UP, "Climb tree"},
        {0, ZORK1_UP_A_TREE, DOWN, "Climb down"},
        {1, ZORK2_TINY_ROOM, DOWN, "Climb down"},
        {1, ZORK2_LEDGE_IN_RAVINE, UP, "Climb up"},
        {2, ZORK3_KEY_ROOM, DOWN, "Manhole"},
        {2, ZORK3_WATER_SLIDE, DOWN, "Slide down"},
        {2, ZORK3_LAKE, DOWN, "Dive"},
        {2, ZORK3_UNDERWATER, UP, "Surface"},
    };

    for (unsigned i = 0; i < sizeof(cues) / sizeof(*cues); i++) {
        if (cues[i].chapter != chapter || cues[i].room != room_object ||
            !(cues[i].directions & (1u << direction))) continue;
        // Keep scenery concealed until the story uncovers or sets it up.
        if (chapter == 0 &&
            ((room_object == ZORK1_LIVING_ROOM && z_attr(ZORK1_TRAP_DOOR, ZORK1_ATTR_INVISIBLE)) ||
             (room_object == ZORK1_GRATING_CLEARING && z_attr(ZORK1_GRATING, ZORK1_ATTR_INVISIBLE)))) return 0;
        return cues[i].cue;
    }
    return 0;
}

static void drawer_row(unsigned first, unsigned i, const char *name, unsigned object,
                       const char *weight, bool nested) {
    int y = TEXT_Y + 14 + (i - first) * DRAWER_ROW_HEIGHT;
    if (i == selected) draw_selected_row(7, y, 226, DRAWER_ROW_HEIGHT);
    int text_x = nested ? 22 : 14;
    if (object) {
        draw_story_icon(chapter, object, text_x, y);
        text_x += STORY_ICON_SIZE + 4;
    }
    int text_right = 231;
    if (weight) {
        int weight_x = 229 - label_width(weight);
        label(weight_x, y + 1, weight, i == selected ? UI_GOLD : UI_DIM);
        text_right = weight_x - 8;
    }
    paragraph(text_x, y + 1, text_right - text_x, 1, name, i == selected ? UI_FOCUS_TEXT : UI_PAPER);
}

static const char *learned_spell_at(unsigned row) {
    uint16_t learned = visual_state_wizard_spells();
    for (unsigned i = 0; i < sizeof(wizard_spell_names) / sizeof(wizard_spell_names[0]); i++) {
        if (!(learned & (1u << i))) continue;
        if (!row) return wizard_spell_names[i];
        row--;
    }
    return NULL;
}

static unsigned list_count(void) {
    switch (screen) {
        case SLOT: return 2;
        case BAG: return carried.count;
        case NEARBY: return nearby.count;
        case VERBS:
        case GROUP:
        case ORDERS_MENU: return action_count;
        case CATEGORIES: return sizeof(category_options) / sizeof(category_options[0]);
        case SECOND_OBJECT: return second.count;
        case HEADING: return 12;
        case SPEAK: return sizeof(speech_options) / sizeof(speech_options[0]) +
                           (chapter == 1 && learned_spell_at(0) != NULL);
        case LEARNED_SPELLS: {
            unsigned count = 0;
            while (learned_spell_at(count)) count++;
            return count;
        }
        case ROOM_ACTIONS: return sizeof(room_options) / sizeof(room_options[0]);
        case PATHS: return path_count;
        case PAUSE: return sizeof(pause_options) / sizeof(pause_options[0]);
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

static bool pause_option_enabled(unsigned option) {
    return option != 3 || pause_has_save;
}

static unsigned pause_tab_for(unsigned option) {
    for (unsigned tab = 0; tab < PAUSE_TAB_COUNT; tab++)
        for (unsigned row = 0; row < pause_counts[tab]; row++)
            if (pause_rows[tab][row] == option) return tab;
    return GAME_TAB;
}

static void menu_banner(const char *name, const char *section, int art_end, const Color *art) {
    fill(0, 0, SCREEN_W, FOOT_Y, UI_INK);
    header(name, section);
    if (art) scene_rows(ART_Y, art, art_end - ART_Y);
    else fill(0, ART_Y, SCREEN_W, art_end - ART_Y, UI_BLACK);
    fill(0, art_end, SCREEN_W, 1, UI_LINE);
}

static void settings_banner(const char *name, const char *section, int art_end, int art_top) {
    const Color *art = dark ? NULL : story_scene(chapter, room_name) + art_top * SCREEN_W;
    menu_banner(name, section, art_end, art);
}

// Pause sub-screens use the plain header with no art band; the room art stays
// on the Pause screen itself.
static void settings_header(const char *name, const char *section) {
    fill(0, 0, SCREEN_W, FOOT_Y, UI_INK);
    header(name, section);
}

static void settings_tabs(const char *const names[3], unsigned active, int y) {
    for (unsigned i = 0; i < 3; i++) {
        int x = 8 + i * 75;
        Color face = i == active ? UI_GOLD : UI_PANEL;
        box(x, y, 74, 14, face, i == active ? UI_GOLD : UI_LINE);
        label(x + (74 - label_width(names[i])) / 2, y + 4, names[i], i == active ? UI_INK : UI_PAPER);
    }
}

static void draw_pause(void) {
    enum { TAB_Y = TEXT_Y + 3, TAB_HEIGHT = 13, ROW_Y = TAB_Y + TAB_HEIGHT + 2 };
    static const int tab_x[] = {32, 92, 151};
    static const int tab_width[] = {57, 56, 57};
    unsigned tab = pause_tab_for(selected);
    char room_label[Z_NAME_MAX];
    const char *location = current_room_label(room_label);
    settings_banner("Paused", label_width(location) <= 174 ? location : chapters[chapter].title, TEXT_Y, ART_Y);
    for (unsigned i = 0; i < PAUSE_TAB_COUNT; i++) {
        bool active = i == tab;
        Color face = active ? UI_GOLD : UI_PANEL;
        box(tab_x[i], TAB_Y, tab_width[i], TAB_HEIGHT, face, active ? face : UI_LINE);
        label(tab_x[i] + (tab_width[i] - label_width(pause_tabs[i])) / 2,
              TAB_Y + 3, pause_tabs[i], active ? UI_INK : UI_PAPER);
    }
    // Gold triangles matching the scroll arrows mark that L/R switch tabs.
    for (int step = 0; step <= 2; step++) {
        fill(15 + step, TAB_Y + 6 - step, 1, 1 + step * 2, UI_GOLD);
        fill(224 - step, TAB_Y + 6 - step, 1, 1 + step * 2, UI_GOLD);
    }
    for (unsigned row = 0; row < pause_counts[tab]; row++) {
        unsigned option = pause_rows[tab][row];
        int x = row % 2 ? 122 : 9;
        int y = ROW_Y + (row / 2) * DRAWER_ROW_HEIGHT;
        bool active = option == selected;
        if (active) draw_selected_row(x, y, 109, DRAWER_ROW_HEIGHT);
        label(x + 14, y + 1, pause_options[option],
              !pause_option_enabled(option) ? UI_DIM : active ? UI_FOCUS_TEXT : UI_PAPER);
    }
    FOOTER({DPAD_KEYS, "Move", 0}, {KEY_L | KEY_R, "Tabs", 0}, {KEY_A, "Select", 0},
           {KEY_B, "Resume", 0});
}

static unsigned current_description_mode(void) {
    // VERBOSE and SUPER-BRIEF are the original story flags in the bundled releases.
    static const uint8_t verbose[] = {8, 9, 11}, superbrief[] = {5, 4, 4};
    if (z_global(superbrief[chapter])) return 2;
    return z_global(verbose[chapter]) ? 1 : 0;
}

// A round marker for a one-of-several choice, so it never reads as Difficulty's
// checkboxes: a ring, filled gold for the setting in use.
static void draw_radio(int x, int y, bool on) {
    static const char *const ring[7] = {"..###..", ".#...#.", "#.....#", "#.....#", "#.....#", ".#...#.", "..###.."};
    static const char *const dot[7] = {".......", "..###..", ".#####.", ".#####.", ".#####.", "..###..", "......."};
    for (int row = 0; row < 7; row++)
        for (int col = 0; col < 7; col++) {
            if (ring[row][col] == '#') pixel(x + col, y + row, on ? UI_GOLD : UI_LINE);
            else if (on && dot[row][col] == '#') pixel(x + col, y + row, UI_GOLD);
        }
}

static void draw_setting_choice(int y, const char *name, const char *summary, bool active, bool applied) {
    if (active) draw_selected_row(8, y, 224, 24);
    draw_radio(16, y + 4, applied);
    label(30, y + 4, name, active ? UI_FOCUS_TEXT : UI_PAPER);
    label(30, y + 14, summary, active ? UI_PAPER : UI_DIM);
}

static void draw_description_settings(void) {
    unsigned current = current_description_mode();
    menu_banner("Description length", "Tools", 35, NULL);
    label(8, 22, "Room descriptions when you enter", UI_GOLD);
    for (unsigned i = 0; i < DESCRIPTION_COUNT; i++) {
        draw_setting_choice(43 + i * 28, description_modes[i].name, description_modes[i].summary,
                            i == selected, i == current);
    }
    label(8, 131, "You can still use Look for a full description.", UI_DIM);
    FOOTER({KEY_UP | KEY_DOWN, "Move", 0}, {KEY_A, "Apply", DIM_IF(selected == current, KEY_A)},
           {KEY_B, "Back", 0});
}

static void draw_difficulty_settings(void) {
    unsigned options = z_difficulty();
    menu_banner("Adjust difficulty", "Game", ART_Y, NULL);
    enum { ROW_TOP = 20, ROW_HEIGHT = 20, ROWS_ON_SCREEN = (FOOT_Y - ROW_TOP) / ROW_HEIGHT };
    unsigned first = selected < ROWS_ON_SCREEN ? 0 : selected - ROWS_ON_SCREEN + 1;
    // The chevrons sit in the header, just left of the section name.
    if ((unsigned)DIFFICULTY_COUNT > ROWS_ON_SCREEN)
        scroll_arrows(233 - label_width("Game") - 21, 6, first != 0, first + ROWS_ON_SCREEN < DIFFICULTY_COUNT);
    for (unsigned i = first; i < DIFFICULTY_COUNT && i < first + ROWS_ON_SCREEN; i++) {
        int y = ROW_TOP + (int)(i - first) * ROW_HEIGHT;
        bool active = i == selected;
        bool checked = (options & difficulty_choices[i].option) != 0;
        if (active) draw_selected_row(8, y, 224, ROW_HEIGHT - 1);
        box(16, y + 3, 8, 8, checked ? UI_GOLD : UI_INK, checked ? UI_GOLD : UI_LINE);
        if (checked) {
            pixel(18, y + 6, UI_INK);
            pixel(19, y + 7, UI_INK);
            pixel(20, y + 6, UI_INK);
            pixel(21, y + 5, UI_INK);
        }
        label(30, y + 2, difficulty_choices[i].name, active ? UI_FOCUS_TEXT : UI_PAPER);
        label(30, y + 11, difficulty_choices[i].summary, active ? UI_PAPER : UI_DIM);
    }
    FOOTER({KEY_UP | KEY_DOWN, "Move", 0}, {KEY_A, "Toggle", 0}, {KEY_B, "Back", 0});
}

static void draw_audio_settings(void) {
    static const char *const levels[] = {"Off", "Low", "High"};
    settings_header("Audio", "Tools");
    for (unsigned row = 0; row < 2; row++) {
        int y = 24 + row * 32;
        bool active = selected == row;
        AudioLevel level = row ? audio_effect_level() : audio_music_level();
        if (active) draw_selected_row(8, y, 224, 26);
        label(24, y + 9, row ? "Sound effects" : "Music", active ? UI_FOCUS_TEXT : UI_PAPER);
        for (unsigned i = 0; i < 3; i++) {
            int x = 106 + i * 39;
            // Solid gold marks the chosen level on the focused row; an idle row outlines it.
            bool chosen = i == level;
            box(x, y + 5, 36, 16, chosen && active ? UI_GOLD : UI_INK, chosen ? UI_GOLD : UI_LINE);
            label(x + (36 - label_width(levels[i])) / 2, y + 9, levels[i],
                  chosen ? (active ? UI_INK : UI_GOLD) : UI_DIM);
        }
    }
    AudioLevel level = selected ? audio_effect_level() : audio_music_level();
    FOOTER({KEY_UP | KEY_DOWN, "Row", 0},
           {KEY_LEFT | KEY_RIGHT, "Level",
            (uint16_t)(DIM_IF(level == AUDIO_OFF, KEY_LEFT) | DIM_IF(level == AUDIO_HIGH, KEY_RIGHT))},
           {KEY_B, "Back", 0});
}

static bool title_achievement_screen(Screen s) {
    return s == TRILOGY_ACHIEVEMENTS || s == ACHIEVEMENT_RESET_CONFIRM ||
           (award_from_launcher && (s == ACHIEVEMENTS || s == ACHIEVEMENT_DETAIL));
}

static unsigned award_unlocked_count(unsigned game) {
    unsigned first = game * AWARDS_PER_CHAPTER, count = 0;
    for (unsigned i = first; i < first + AWARDS_PER_CHAPTER; i++) count += award_earned(i);
    return count;
}

static unsigned award_total_unlocked(void) {
    unsigned total = 0;
    for (unsigned game = 0; game < CHAPTERS; game++) total += award_unlocked_count(game);
    return total;
}

static bool award_revealed(unsigned id) {
    if (award_earned(id) || awards[id].visible) return true;
    if (award_from_launcher || award_chapter != chapter) return false;
    switch (id) {
        case Z1_THE_RAINBOW_ROAD: return room_seen(ZORK1_FALLS) || room_seen(ZORK1_RAINBOW_END);
        case Z1_SOUND_INVESTMENT: return room_seen(ZORK1_LOUD_ROOM);
        case Z1_BELL_BOOK_AND_CANDLE: return room_seen(ZORK1_HADES_GATE);
        case Z1_THE_FULL_COLLECTION: return award_case_treasures() >= ZORK1_FULL_COLLECTION_HINT;
        case Z1_CANARY_IN_A_COAL_MINE: return (award_attempt & Z1_SAW_CANARY) != 0;
        case Z1_A_SHINY_DISTRACTION: case Z1_THE_THIEF_S_CACHE: return room_seen(ZORK1_TREASURE_ROOM);
        case Z1_BACK_FROM_THE_UNDERWORLD: return room_seen(ZORK1_LAND_OF_THE_DEAD);
        case Z1_THE_ALTARS_LESSON: return visual_state_cyclops_clue_read();
        case Z2_SPELL_LEARNER: return visual_state_wizard_spells() != 0;
        case Z2_SPELLBOOK_IN_PRACTICE: return visual_state_wizard_spells() != 0 || room_seen(ZORK2_WHITE_BOOK);
        case Z2_SWEET_TALK: return room_seen(ZORK2_GUARDED_ROOM);
        case Z2_ROBOT_WRANGLER: return room_seen(ZORK2_LOW_ROOM);
        case Z2_A_MATTER_OF_SCALE: return room_seen(ZORK2_POSTS_ROOM) || room_seen(ZORK2_POOL_ROOM);
        case Z2_THE_RIGHT_ANSWER: return room_seen(ZORK2_RIDDLE_ROOM);
        case Z2_WELL_TRAVELED: return room_seen(ZORK2_CIRCULAR_ROOM);
        case Z2_THE_BANK_JOB: return room_seen(ZORK2_BANK_ENTRANCE);
        case Z2_SAFE_DEPOSIT: return award_earned(Z2_THE_BANK_JOB);
        case Z2_HOT_AIR: return room_seen(ZORK2_VOLCANO_BOTTOM);
        case Z2_A_SAFE_LANDING: return award_earned(Z2_HOT_AIR);
        case Z2_THE_DRAGON_OUTWITTED: return room_seen(ZORK2_DRAGON_ROOM);
        case Z2_A_ROYAL_AUDIENCE: return room_seen(ZORK2_DRAGONS_LAIR);
        case Z2_FRIEND_OF_THE_WATCHDOG: return room_seen(ZORK2_CERBERUS_ROOM);
        case Z2_THE_SECRET_DOOR: return room_seen(ZORK2_CRYPT) || room_seen(ZORK2_MARBLE_HALL);
        case Z2_A_DEMON_S_BARGAIN: return (award_attempt & Z2_MET_DEMON) != 0;
        case Z3_A_HELPING_HAND:
            return room_seen(ZORK3_OLD_MAN) ||
                   (room_object == ZORK3_ENGRAVINGS_ROOM && z_parent(ZORK3_OLD_MAN) == room_object);
        case Z3_LAKE_DIVER: return room_seen(ZORK3_LAKE);
        case Z3_A_CAN_DO_ATTITUDE:
            return room_seen(ZORK3_UNDERWATER) && z_parent(ZORK3_GRUE_REPELLENT) == ZORK3_UNDERWATER;
        case Z3_TIME_TRAVELER: case Z3_THREE_TIMES_THE_VIEW: return award_earned(Z3_MUSEUM_MEMBER);
        case Z3_MUSEUM_S_MESSAGE: case Z3_A_RING_THROUGH_TIME: return award_earned(Z3_MUSEUM_MEMBER);
        case Z3_A_ROYAL_MOVE: return room_seen(ZORK3_ROYAL_PUZZLE_ROOM);
        case Z3_SIDE_ROOM_TOURIST: return room_seen(ZORK3_PUZZLE_ENTRANCE) || room_seen(ZORK3_PUZZLE_ENTRANCE_ALT);
        case Z3_THROUGH_THE_LOOKING_GLASS: case Z3_SHORT_POLE_LONG_WAY: case Z3_A_NARROW_ESCAPE:
            return room_seen(ZORK3_MIRROR_INTERIOR);
        case Z3_THE_GUARDIANS_SECRET:
            return room_seen(ZORK3_GUARDIANS_SOUTH) || room_seen(ZORK3_GUARDIANS_NORTH);
        case Z3_THE_HIDDEN_WAY: return award_earned(Z3_A_HELPING_HAND);
        case Z3_PRISON_BREAK: return room_seen(ZORK3_PRISON_CELL) || room_seen(ZORK3_PRISON_CELL_ALT);
        case Z3_THE_FINAL_DOOR: return room_seen(ZORK3_PRISON_CELL_ALT);
        default: return false;
    }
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
    unsigned id = award_new();
    if (id == AWARD_COUNT || id / AWARDS_PER_CHAPTER != award_chapter) return;
    award_ledger[7] &= 127;
    save_write_achievements(SRAM, award_ledger);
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
    bool detail = screen == ACHIEVEMENT_DETAIL;
    fill(0, 0, SCREEN_W, FOOT_Y, UI_INK);
    header(detail ? "Achievement" : "Achievements", chapters[award_chapter].title);
    if (detail) {
        unsigned id = rows[selected];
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
    unsigned first = selected < ROWS_ON_SCREEN ? 0 : selected - ROWS_ON_SCREEN + 1;
    unsigned fresh = award_new();
    if (count > ROWS_ON_SCREEN) scroll_arrows(212, 22, first != 0, first + ROWS_ON_SCREEN < count);
    for (unsigned i = first; i < count && i < first + ROWS_ON_SCREEN; i++) {
        unsigned id = rows[i];
        int y = 50 + (int)(i - first) * 13;
        if (i == selected) draw_selected_row(7, y, 226, 11);
        if (id == AWARD_COUNT) {
            label(13, y + 2, "?", UI_DIM);
            label(24, y + 2, "Undiscovered", UI_DIM);
            continue;
        }
        draw_award_check(12, y + 2, award_earned(id), id == fresh);
        label(24, y + 2, awards[id].name, i == selected ? UI_FOCUS_TEXT : award_earned(id) ? UI_PAPER : UI_DIM);
        if (id == fresh) label(202, y + 2, "New", UI_GOLD);
    }
    FootHint move = {KEY_UP | KEY_DOWN, "Choose",
                     DIM_IF(!selected, KEY_UP) | DIM_IF(selected + 1 == count, KEY_DOWN)};
    FootHint details = {KEY_A, "Select", DIM_IF(rows[selected] == AWARD_COUNT, KEY_A)};
    if (award_from_launcher)
        FOOTER(move, details, {KEY_B, "Back", 0});
    else
        FOOTER(move, {KEY_L | KEY_R, "Chapter",
                      (uint16_t)(DIM_IF(!award_chapter, KEY_L) | DIM_IF(award_chapter + 1 == CHAPTERS, KEY_R))},
               details, {KEY_B, "Back", 0});
}

static void draw_trilogy_achievements(void) {
    bool confirming = screen == ACHIEVEMENT_RESET_CONFIRM;
    unsigned total = award_total_unlocked();
    unsigned row = confirming ? CHAPTERS : selected;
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
        draw_selected_row(12, selected ? 103 : 88, 216, 13);
        label(20, 91, "Cancel", selected ? UI_PAPER : UI_FOCUS_TEXT);
        label(20, 106, "Reset achievements", UI_WARNING);
    }
    unsigned last_row = confirming ? 1 : total ? CHAPTERS : CHAPTERS - 1;
    FOOTER({KEY_UP | KEY_DOWN, "Choose", DIM_IF(!selected, KEY_UP) | DIM_IF(selected == last_row, KEY_DOWN)},
           {KEY_A, "Select", 0}, {KEY_B, "Back", 0});
}

// Light sources that burn down show what is left beside their weight: a bar
// for the lantern and candles (gold while lit) and a count for the matches.
enum { LIGHT_METER_RIGHT = 212, LIGHT_METER_SEGMENTS = 5 };
static const uint8_t lantern_ids[] = {146, 149, 126};
static const uint16_t lantern_full_turns[] = {385, 650, 650};
enum { ZORK1_CANDLE_TURNS = 75 };
static const uint8_t matchbook_ids[] = {17, 23, 0};

// Segments to fill, rounding up so any light left shows at least one.
static unsigned light_meter_segments(unsigned remaining, unsigned full) {
    unsigned filled = 0;
    while (filled < LIGHT_METER_SEGMENTS && remaining * LIGHT_METER_SEGMENTS > filled * full) filled++;
    return filled;
}

static void draw_light_meter(unsigned id, int y) {
    if (!id) return;
    if (id == matchbook_ids[chapter]) {
        char text[12];
        number(text, z_matches_remaining());
        append_text(text, sizeof text, " left");
        label(LIGHT_METER_RIGHT - label_width(text), y, text, UI_DIM);
        return;
    }
    unsigned remaining, full;
    if (id == lantern_ids[chapter]) {
        remaining = z_lantern_turns_remaining();
        full = lantern_full_turns[chapter];
    } else if (chapter == 0 && id == ZORK1_CANDLES) {
        remaining = z_candle_turns_remaining();
        full = ZORK1_CANDLE_TURNS;
    } else return;
    unsigned filled = light_meter_segments(remaining, full);
    Color lit = z_attr(id, ATTR_LIT) ? UI_GOLD : UI_PAPER;
    int x = LIGHT_METER_RIGHT - LIGHT_METER_SEGMENTS * 4 + 1;
    for (unsigned i = 0; i < LIGHT_METER_SEGMENTS; i++)
        fill(x + (int)i * 4, y + 1, 3, 5, i < filled ? lit : UI_LINE);
}

static void draw_drawer(void) {
    char object[Z_NAME_MAX], item[Z_NAME_MAX];
    const char *title_text = "";
    unsigned count = list_count(), first = view_start(count);
    unsigned back_direction = screen == PATHS ? direction_to_previous_room() : GRAPH_DIR_OTHER;
    unsigned route_direction = screen == PATHS ? displayed_route_direction() : GRAPH_DIR_OTHER;
    unsigned urgent_direction = screen == PATHS ? urgent_route_direction() : GRAPH_DIR_OTHER;
    switch (screen) {
        case BAG: title_text = "Carried items"; break;
        case NEARBY: title_text = "Nearby objects"; break;
        case VERBS:
            story_name(chapter, action_object, object);
            if (menu_filter_running) append_text(object, sizeof(object), " ...");
            title_text = object;
            break;
        case GROUP: story_name(chapter, action_object, object); title_text = object; break;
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
    if (screen == PATHS) draw_path_destination();
    if (screen == BAG) {
        unsigned weight = story_carried_weight(chapter), capacity = story_carrying_capacity(chapter);
        char counter[16], load[24] = "Load ";
        counter_text(counter, weight, capacity);
        append_text(load, sizeof(load), counter);
        Color color = weight == capacity ? UI_GOLD : UI_PAPER;
        if (weight > capacity) color = UI_WARNING;
        label(209 - label_width(load), TEXT_Y + 3, load, color);
    }
    if (!count) {
        const char *empty = "Nothing nearby.";
        if (screen == BAG) empty = "Nothing carried.";
        if (screen == PATHS) empty = "No paths from here.";
        label(14, TEXT_Y + 16, empty, UI_DIM);
    }
    for (unsigned i = first; i < count && i < first + MENU_LINES; i++) {
        const char *name = item;
        unsigned id = 0;
        switch (screen) {
            case BAG: id = carried.id[i]; break;
            case NEARBY: id = nearby.id[i]; break;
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
        if (id) story_name(chapter, id, item);
        if (screen == ROOM_ACTIONS && i == ROOM_ACTION_FIRST_TURN && i != first)
            fill(14, TEXT_Y + 13 + (i - first) * DRAWER_ROW_HEIGHT, 212, 1, UI_LINE);
        char weight[8];
        bool bag = screen == BAG;
        if (bag) number(weight, story_item_weight(chapter, id));
        drawer_row(first, i, name, id, bag ? weight : NULL,
                   bag && z_parent(id) != chapters[chapter].player);
        if (bag) draw_light_meter(id, TEXT_Y + 15 + (int)(i - first) * DRAWER_ROW_HEIGHT);
        if (screen == PATHS) {
            unsigned direction = path_options[i];
            int y = TEXT_Y + 15 + (i - first) * DRAWER_ROW_HEIGHT;
            if (direction == route_direction)
                label(110, y, direction == urgent_direction ? "Now" : "Route", UI_BACK);
            else if (direction == back_direction) label(110, y, "Way back", UI_BACK);
            const char *restriction = path_restriction(room_object, direction,
                                                       fixed_exit_destination(room_object, direction));
            const char *warning = path_entry_warning(room_object, direction);
            const char *movement = path_movement_cue(direction);
            if (restriction) label(165, y, restriction, UI_WARNING);
            else if (warning) label(165, y, warning, UI_WARNING);
            else if (movement) label(165, y, movement, UI_DIM);
            else {
                const char *uncertainty = path_uncertainty(direction);
                if (uncertainty) label(165, y, uncertainty, UI_DIM);
            }
        }
    }
#ifdef PROFILE
    if (screen == VERBS || screen == GROUP) draw_menu_profile();
#endif
}

static void draw_launcher(void) {
    if (screen == SLOT) {
        menu_banner("Play chapter", chapters[chapter].title, 79,
                    chapters[chapter].opening + 17 * SCREEN_W);
        box(6, 22, 77, 30, UI_INK, UI_LINE);
        title(12, 27, "ZORK", UI_GOLD, 3);
        label(22, 86, chapters[chapter].subtitle, UI_GOLD);
        bool saved = save_exists(SRAM, chapter);
        for (unsigned i = 0; i < sizeof(slot_options) / sizeof(slot_options[0]); i++) {
            int y = 102 + i * 18;
            bool active = i == selected;
            if (active) draw_selected_row(8, y, 224, 13);
            label(22, y + 3, slot_options[i], i == 0 && !saved ? UI_DIM : active ? UI_FOCUS_TEXT : UI_PAPER);
        }
        FOOTER({KEY_UP | KEY_DOWN, "Choose", DIM_IF(!saved, KEY_UP | KEY_DOWN)},
               {KEY_A, "Select", 0}, {KEY_B, "Back", 0});
        return;
    }

    header("Infocom Zork Trilogy", NULL);
    scene_rows(ART_Y, chapters[chapter].opening + 17 * SCREEN_W, 64);
    box(6, 22, 77, 30, UI_INK, UI_LINE);
    title(12, 27, "ZORK", UI_GOLD, 3);
    fill(0, 79, SCREEN_W, FOOT_Y - 79, UI_INK);
    for (unsigned i = 0; i < CHAPTERS; i++) {
        int y = 81 + i * 21;
        bool active = i == chapter;
        if (active) draw_selected_row(8, y, 224, 19);
        label(15, y + 3, chapters[i].title, active ? UI_FOCUS_TEXT : UI_PAPER);
        label(75, y + 3, chapters[i].subtitle, active ? UI_PAPER : UI_DIM);
        if (save_exists(SRAM, i)) label(75, y + 11, "Saved game", UI_BACK);
    }
    FOOTER({KEY_UP | KEY_DOWN, "Chapter", 0}, {KEY_A, "Select", 0},
           {KEY_SELECT, "Achievements", 0});
}

static void draw_controls(void) {
    static const char *const tabs[] = {"Explore", "Paths", "Commands"};
    // Button rows use the footer's badges; legend rows name a color or symbol instead.
    static const struct {
        uint16_t keys;
        const char *legend, *action;
    } rows[][7] = {
        {
            {KEY_UP, NULL, "Open Paths"},
            {KEY_LEFT | KEY_RIGHT, NULL, "Page through room text"},
            {KEY_L | KEY_R, NULL, "Cycle object and room focus"},
            {KEY_A, NULL, "Open actions for current focus"},
            {KEY_B, NULL, "Reread the room description"},
            {KEY_SELECT, NULL, "Open your bag"},
            {KEY_START, NULL, "Pause the game"},
        }, {
            {DPAD_KEYS, NULL, "Choose a direction"},
            {KEY_A, NULL, "Travel"},
            {KEY_B, NULL, "Return to the room"},
            {0, "Diagonals", "Triangles on the right"},
            {0, "Teal", "Known way back"},
            {0, "Dim", "May need a condition"},
        }, {
            {DPAD_KEYS, NULL, "Move between letters or words"},
            {KEY_A, NULL, "Choose a letter or add a word"},
            {KEY_L | KEY_R, NULL, "Page through the word list"},
            {KEY_B, NULL, "Go back"},
            {KEY_SELECT, NULL, "Delete the last word or letter"},
            {KEY_START, NULL, "Send the command"},
        }
    };
    settings_header("Controls", "Tools");
    settings_tabs(tabs, controls_tab, 19);
    for (unsigned i = 0; i < 7 && rows[controls_tab][i].action; i++) {
        int y = 35 + i * 12;
        const char *legend = rows[controls_tab][i].legend;
        if (legend) {
            int w = label_width(legend) + 6;
            Color color = controls_tab == 1 && i == 4 ? UI_BACK :
                          controls_tab == 1 && i == 5 ? UI_DIM : UI_GOLD;
            box(10, y, w, BADGE_SIZE, UI_PANEL, UI_LINE);
            label(13, y + 2, legend, color);
        } else {
            key_badges(10, y, rows[controls_tab][i].keys, 0, true);
        }
        label(70, y + 2, rows[controls_tab][i].action, UI_PAPER);
        fill(8, y + 11, 224, 1, UI_PANEL);
    }
    if (controls_tab == 1) label(10, 112, "Room actions: objects and speech", UI_BACK);
    if (controls_tab == 2) label(10, 112, "Choose command words and Enter command", UI_BACK);
    FOOTER({KEY_L | KEY_R, "Tabs", 0}, {KEY_B, "Back", 0});
}

static const RoomHint *current_room_hint(void) {
    if (dark) return NULL;
    for (unsigned i = 0; i < sizeof(room_hints) / sizeof(room_hints[0]); i++)
        if (room_hints[i].chapter == chapter && room_hints[i].room == room_object) return &room_hints[i];
    return NULL;
}

static unsigned room_hint_rows(void) {
    return hint_local && current_room_hint() != NULL;
}

static bool hint_target_nearby(unsigned target) {
    if (!target) return true;
    for (unsigned i = 0; i < nearby.count; i++)
        if (nearby.id[i] == target) return true;
    return false;
}

static const ContextHint *room_context_hint_at(unsigned row);

static const ContextHint *context_hint_at(unsigned row) {
    return hint_local ? room_context_hint_at(row) : NULL;
}

static bool room_has_hints(void) {
    return current_room_hint() != NULL || room_context_hint_at(0) != NULL;
}

static const ContextHint *room_context_hint_at(unsigned row) {
    if (dark) return NULL;
    for (unsigned i = 0; i < sizeof(contextual_hints) / sizeof(contextual_hints[0]); i++) {
        const ContextHint *hint = &contextual_hints[i];
        if (hint->chapter != chapter || hint->room != room_object || !hint_target_nearby(hint->target)) continue;
        if (!row) return hint;
        row--;
    }
    return NULL;
}

static unsigned local_hint_rows(void) {
    unsigned contextual = 0;
    while (context_hint_at(contextual)) contextual++;
    return room_hint_rows() + contextual;
}

static unsigned hint_browser_count(void) {
    return hint_local ? local_hint_rows() : invisiclues[chapter][hint_menu].count;
}

static const HintEntry *hint_browser_entry(unsigned row) {
    const HintEntry *guide = invisiclues[chapter];
    if (!hint_local) return &guide[guide[hint_menu].first + row];
    unsigned room_rows = room_hint_rows();
    if (row < room_rows) return NULL;
    const ContextHint *context = context_hint_at(row - room_rows);
    return context ? &guide[context->entry] : NULL;
}

static const ContextHint *hint_browser_context(unsigned row) {
    unsigned room_rows = room_hint_rows();
    return row < room_rows ? NULL : context_hint_at(row - room_rows);
}

static void hints_header(void) {
    settings_header("Hints", "Story");
    char location[Z_NAME_MAX];
    paragraph(9, 22, 222, 1, current_room_label(location), UI_BACK);
}

static bool hint_home_enabled(unsigned row);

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
        bool active = row == selected;
        bool enabled = hint_home_enabled(row);
        enabled_rows += enabled;
        if (active) draw_selected_row(8, y, 224, 24);
        label(25, y + 4, names[row], !enabled ? UI_DIM : active ? UI_FOCUS_TEXT : UI_PAPER);
        label(25, y + 13, enabled ? details[row] : empty_details[row], UI_DIM);
    }
    FOOTER({KEY_UP | KEY_DOWN, "Choose", DIM_IF(enabled_rows < 2, KEY_UP | KEY_DOWN)},
           {KEY_A, "Select", 0}, {KEY_B, "Back", 0});
}

// "1 hint", "3 hints", "16 topics".
static void quantity_text(char out[16], unsigned count, const char *noun) {
    number(out, (int)count);
    append_text(out, 16, " ");
    append_text(out, 16, noun);
    if (count != 1) append_text(out, 16, "s");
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
    unsigned first = selected / HINT_BROWSER_ROWS * HINT_BROWSER_ROWS;
    char position[16];
    counter_text(position, selected + 1, count);
    bool paged = count > HINT_BROWSER_ROWS;
    char location[Z_NAME_MAX];
    hint_section_line(hint_local ? current_room_label(location) : invisiclues[chapter][hint_menu].title,
                      count ? position : NULL, paged && first != 0,
                      paged && first + HINT_BROWSER_ROWS < count);
    header(hint_local ? "Hints for this room" : "Browse all hints", "Hints");
    if (!count) label(9, 36, "No hints for this room yet.", UI_DIM);
    for (unsigned i = first; i < count && i < first + HINT_BROWSER_ROWS; i++) {
        const HintEntry *entry = hint_browser_entry(i);
        const ContextHint *context = hint_browser_context(i);
        int y = 33 + (int)(i - first) * 28;
        if (i == selected) draw_selected_row(7, y, 226, 26);
        const char *title = context ? context->label : entry ? entry->title :
                            "Hints for this room";
        paragraph(14, y + 3, 170, 2, title, i == selected ? UI_FOCUS_TEXT : UI_PAPER);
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

enum { NEXT_STEP_LIMIT = 4, NEXT_STEP_CANDIDATES = 24 };

// A suggestion appears once the player has found the puzzle it is about and
// disappears when the story state shows it solved. `room` is where it happens,
// so suggestions for the current room are listed first; 0 means anywhere.
// `topic` is the title of the InvisiClues question that answers it, if any.
typedef struct { uint8_t room; const char *text, *topic; } NextStep;
typedef struct { NextStep items[NEXT_STEP_CANDIDATES]; unsigned count; } NextStepList;

static void suggest(NextStepList *list, bool when, unsigned room, const char *text, const char *topic) {
    if (when && list->count < NEXT_STEP_CANDIDATES)
        list->items[list->count++] = (NextStep){(uint8_t)room, text, topic};
}

static bool carried_by(unsigned object, unsigned player) {
    unsigned holder = z_parent(object);
    return holder && (holder == player || z_parent(holder) == player);
}

static const uint8_t zork1_treasures[] = {
    105, 115, 80, 149, 133, 97, 229, 23, 242, 92, 201, 154, 179, 204, 140, 12, 10, 214, 192, 119, 126
};

static void zork1_next_steps(NextStepList *list, unsigned player) {
    // A spirit can do nothing else until it returns to life.
    if (z_zork1_player_is_ghost()) {
        suggest(list, true, ZORK1_ALTAR, "Find a way to resurrect yourself.", "What happens when you die in Zork I?");
        return;
    }
    bool carrying_treasure = false;
    for (unsigned i = 0; i < sizeof zork1_treasures; i++)
        if (carried_by(zork1_treasures[i], player)) carrying_treasure = true;
    unsigned book = z_parent(ZORK1_BLACK_BOOK);
    bool book_unread = room_seen(ZORK1_ALTAR) && !visual_state_cyclops_clue_read();

    suggest(list, !room_seen(ZORK1_KITCHEN) && !room_seen(ZORK1_LIVING_ROOM), 0,
            "Find a way into the white house.", "How do I get into the house?");
    suggest(list, room_seen(ZORK1_LIVING_ROOM) && !room_seen(ZORK1_CELLAR), ZORK1_LIVING_ROOM,
            "Search the Living Room for a way down.", "How do I get into the dungeons?");
    suggest(list, carrying_treasure && room_seen(ZORK1_LIVING_ROOM), ZORK1_LIVING_ROOM,
            "Bring your treasures to the trophy case in the Living Room.", NULL);
    suggest(list, room_seen(ZORK1_TROLL_ROOM) && z_parent(ZORK1_TROLL) == ZORK1_TROLL_ROOM, ZORK1_TROLL_ROOM,
            "Get past the troll in the Troll Room.", "How do I negotiate with the Troll?");
    suggest(list, room_seen(ZORK1_DOME_ROOM) && !z_global(ZORK1_DOME_ROPE_TIED) &&
        !room_seen(ZORK1_TORCH_ROOM), ZORK1_DOME_ROOM,
            "Find a way down from the Dome Room.", "Can I get anywhere from the Dome Room?");
    suggest(list, book_unread && book == player, 0,
            "Read the black book in your bag.", "How do I get past the Cyclops?");
    suggest(list, book_unread && (book == ZORK1_ALTAR || (book == ZORK1_TEMPLE_ALTAR &&
        z_parent(ZORK1_TEMPLE_ALTAR) == ZORK1_ALTAR)), ZORK1_ALTAR,
            "Read the black book at the Altar.", "How do I get past the Cyclops?");
    suggest(list, room_seen(ZORK1_CYCLOPS_ROOM) && z_parent(ZORK1_CYCLOPS) == ZORK1_CYCLOPS_ROOM &&
        !room_seen(ZORK1_TREASURE_ROOM) && !room_seen(ZORK1_STRANGE_PASSAGE), ZORK1_CYCLOPS_ROOM,
            "Get past the cyclops in the Cyclops Room.", "How do I get past the Cyclops?");
    suggest(list, z_parent(ZORK1_EGG) == player && !z_attr(ZORK1_EGG, ATTR_OPEN) && z_parent(ZORK1_THIEF), 0,
            "Find someone skilled enough to open the jeweled egg.", "How do I open the egg without damaging it?");
    suggest(list, room_seen(ZORK1_TREASURE_ROOM) && z_parent(ZORK1_THIEF), ZORK1_TREASURE_ROOM,
            "Defeat the thief in the Treasure Room when you're ready.", "How do I kill the Thief?");
    suggest(list, room_seen(ZORK1_GRATING_ROOM) && z_parent(ZORK1_SKELETON_KEY) == player &&
        !z_attr(ZORK1_GRATING, ATTR_OPEN), ZORK1_GRATING_ROOM,
            "Revisit the Grating Room with the skeleton key.", "How do I open the grating?");
    suggest(list, room_seen(ZORK1_DAM) && !z_global(ZORK1_SLUICES_OPEN), ZORK1_DAM,
            "Find a way to open the gates of the dam.", "How is the control panel operated?");
    suggest(list, room_seen(ZORK1_LOUD_ROOM) && z_parent(ZORK1_PLATINUM_BAR) == ZORK1_LOUD_ROOM &&
        !z_global(ZORK1_LOUD_ROOM_QUIET), ZORK1_LOUD_ROOM,
            "Quiet the Loud Room to claim the platinum bar.", "How do I get the platinum bar?");
    suggest(list, z_parent(ZORK1_CANARY) == player && !z_parent(ZORK1_BAUBLE), 0,
            "Wind the golden canary somewhere in the forest.",
            "Once I have the canary in an undamaged state, what do I do with it?");
    suggest(list, room_seen(ZORK1_HADES_GATE) && !z_global(ZORK1_HADES_CLEARED), ZORK1_HADES_GATE,
            "Find a way past the spirits at the Entrance to Hades.", "How do I enter Hades?");
    suggest(list, (room_seen(ZORK1_RAINBOW_END) || room_seen(ZORK1_FALLS)) &&
        !z_global(ZORK1_RAINBOW_SOLID), ZORK1_RAINBOW_END,
            "Find a way to make the rainbow solid.", "What is the significance of the rainbow?");
    suggest(list, room_seen(ZORK1_TIMBER_ROOM) && !room_seen(ZORK1_DRAFTY_ROOM), ZORK1_TIMBER_ROOM,
            "Find a way through the narrow passage in the Timber Room.",
            "How do I get through the narrow passage from the Timber Room?");
    suggest(list, room_seen(ZORK1_MACHINE_ROOM) && !z_parent(ZORK1_DIAMOND), ZORK1_MACHINE_ROOM,
            "Figure out the machine in the Machine Room.", "How do I use the machine?");
    suggest(list, room_seen(ZORK1_DAM_BASE) && z_parent(ZORK1_PILE_OF_PLASTIC) == ZORK1_DAM_BASE, ZORK1_DAM_BASE,
            "Find a way to inflate the pile of plastic at Dam Base.", "What is the pile of plastic good for?");
    suggest(list, room_seen(ZORK1_DAM_BASE) && z_parent(ZORK1_MAGIC_BOAT) == ZORK1_DAM_BASE &&
        z_parent(player) != ZORK1_MAGIC_BOAT, ZORK1_DAM_BASE,
            "Board the boat at Dam Base.", "How do I control the boat?");
    suggest(list, z_parent(ZORK1_RED_BUOY) == player &&
        !z_attr(ZORK1_RED_BUOY, ATTR_OPEN), 0, "Open the red buoy.", NULL);
    suggest(list, room_seen(ZORK1_SANDY_CAVE) && z_attr(ZORK1_SCARAB, ZORK1_ATTR_INVISIBLE), ZORK1_SANDY_CAVE,
            "Search the sand in the Sandy Cave.", "Where can I use the shovel?");
    suggest(list, z_global(ZORK1_ALL_TREASURES_IN_CASE) &&
        z_parent(ZORK1_ANCIENT_MAP) == ZORK1_TROPHY_CASE, ZORK1_LIVING_ROOM,
            "Take the ancient map from the trophy case.", "How do I get into the Stone Barrow?");
    suggest(list, z_global(ZORK1_ALL_TREASURES_IN_CASE) && z_parent(ZORK1_ANCIENT_MAP) == player &&
        !room_seen(ZORK1_STONE_BARROW_244), 0,
            "Follow the ancient map.", "How do I get into the Stone Barrow?");
}

static void zork2_next_steps(NextStepList *list, unsigned player) {
    bool full_teapot = z_parent(ZORK2_WATER_186) == ZORK2_TEAPOT && z_parent(ZORK2_TEAPOT) == player;
    bool holding_sphere = z_parent(ZORK2_RUBY_SPHERE) == player || z_parent(ZORK2_DIAMOND_SPHERE) == player ||
        z_parent(ZORK2_SAPPHIRE_SPHERE) == player;

    suggest(list, room_seen(ZORK2_RIDDLE_ROOM) && !z_attr(ZORK2_RIDDLE_DOOR, ATTR_OPEN), ZORK2_RIDDLE_ROOM,
            "Try an answer to the riddle in the Riddle Room.", "What is the solution to the riddle?");
    suggest(list, room_seen(ZORK2_CIRCULAR_ROOM) && z_parent(ZORK2_BUCKET) == ZORK2_CIRCULAR_ROOM &&
        full_teapot, ZORK2_CIRCULAR_ROOM,
            "Return to the Circular Room with the full teapot.", "Can I get up the well, and if so, how?");
    suggest(list, room_seen(ZORK2_CIRCULAR_ROOM) && !room_seen(ZORK2_TOP_OF_WELL) && !full_teapot, ZORK2_CIRCULAR_ROOM,
            "Find a way up the well in the Circular Room.", "Can I get up the well, and if so, how?");
    suggest(list, room_seen(ZORK2_TEA_ROOM) && !room_seen(ZORK2_POSTS_ROOM), ZORK2_TEA_ROOM,
            "Sample the cakes in the Tea Room.", "What do the cakes do?");
    suggest(list, room_seen(ZORK2_POOL_ROOM) && z_parent(ZORK2_POOL_OF_TEARS) == ZORK2_POOL_ROOM, ZORK2_POOL_ROOM,
            "Find a way to deal with the pool in the Pool Room.", "How can I get the object under the water?");
    suggest(list, room_object == ZORK2_GAS_CAGE, ZORK2_GAS_CAGE, "Get someone to lift the cage.",
        "How can I take the red sphere?");
    suggest(list, room_seen(ZORK2_DINGY_CLOSET) && z_parent(ZORK2_RUBY_SPHERE) == ZORK2_DINGY_CLOSET &&
        room_object != ZORK2_GAS_CAGE, ZORK2_DINGY_CLOSET,
            "Find a safe way to take the red sphere in the Dingy Closet.", "How can I take the red sphere?");
    suggest(list, room_seen(ZORK2_CAROUSEL) && !z_global(ZORK2_CAROUSEL_STOPPED), ZORK2_CAROUSEL,
            "Find a way to stop the Carousel Room from spinning.",
            "I'm getting tired of the carousel; can it be stopped?");
    suggest(list, z_global(ZORK2_CAROUSEL_STOPPED) &&
        z_parent(ZORK2_VIOLIN) == ZORK2_STEEL_BOX, ZORK2_CAROUSEL, "Open the steel box in the Carousel Room.", NULL);
    suggest(list, room_seen(ZORK2_TINY_ROOM) && !z_global(ZORK2_OAK_DOOR_UNLOCKED), ZORK2_TINY_ROOM,
            "Find a way through the locked door in the Tiny Room.", "How do I open the door in the Tiny Room?");
    suggest(list, room_seen(ZORK2_DRAGON_ROOM) && !z_global(ZORK2_GLACIER_MELTED), ZORK2_DRAGON_ROOM,
            "Find a way past the dragon in the Dragon Room.", "How do I kill the dragon?");
    suggest(list, room_seen(ZORK2_DRAGONS_LAIR) && z_parent(ZORK2_PRINCESS) == ZORK2_DRAGONS_LAIR &&
        !z_global(ZORK2_PRINCESS_AWAKE), ZORK2_DRAGONS_LAIR,
            "Help the princess in the Dragon's Lair.", "Can I kiss the Princess?");
    suggest(list, z_global(ZORK2_PRINCESS_AWAKE) && z_parent(ZORK2_PRINCESS), 0,
            "Follow the princess.", "How do I catch the unicorn and get the golden key?");
    suggest(list, room_seen(ZORK2_DRAGONS_LAIR) &&
        z_parent(ZORK2_DRAGON_STATUETTE) == ZORK2_WOODEN_CHEST, ZORK2_DRAGONS_LAIR, "Search the Dragon's Lair.", NULL);
    suggest(list, room_seen(ZORK2_GUARDED_ROOM) && !z_global(ZORK2_LIZARD_ASLEEP) &&
        !z_attr(ZORK2_COBWEB_DOOR, ATTR_OPEN), ZORK2_GUARDED_ROOM,
            "Get past the lizard in the Guarded Room.", "What do I do about the lizard doorkeeper?");
    suggest(list, room_seen(ZORK2_GUARDED_ROOM) && z_parent(ZORK2_GOLD_KEY) == player &&
        !z_attr(ZORK2_COBWEB_DOOR, ATTR_OPEN), ZORK2_GUARDED_ROOM,
            "Try the delicate gold key on the door in the Guarded Room.",
            "How do I open the door in the Guarded Room?");
    if (room_seen(ZORK2_AQUARIUM_ROOM)) {
        suggest(list, z_parent(ZORK2_SERPENT) == ZORK2_AQUARIUM && z_parent(ZORK2_SWORD) == player, ZORK2_AQUARIUM_ROOM,
                "Bring the sword to the Aquarium Room.", "How do I kill the serpent?");
        suggest(list, z_parent(ZORK2_DIAMOND_SPHERE) == ZORK2_AQUARIUM_ROOM, ZORK2_AQUARIUM_ROOM,
                "Collect the exposed sphere in the Aquarium Room.", NULL);
    }
    suggest(list, room_seen(ZORK2_WORKROOM) && !z_parent(ZORK2_OBSIDIAN_STAND) && holding_sphere, ZORK2_WORKROOM,
            "Set the crystal spheres on the stands in the Wizard's Workroom.", "What are the stands for?");
    suggest(list, z_parent(ZORK2_OBSIDIAN_SPHERE) == player && !z_parent(ZORK2_DEMON) &&
        room_seen(ZORK2_PENTAGRAM_ROOM), ZORK2_PENTAGRAM_ROOM,
            "Try the black sphere in the Pentagram Room.", "What do I do with the black sphere?");
    suggest(list, z_parent(ZORK2_DEMON) == ZORK2_PENTAGRAM_ROOM &&
        z_parent(ZORK2_WAND) == ZORK2_WIZARD, ZORK2_PENTAGRAM_ROOM,
            "Win the demon's help in the Pentagram Room.", "How do I satisfy the demon?");
    suggest(list, z_parent(ZORK2_WAND) == player && room_seen(ZORK2_MENHIR_ROOM) &&
        !room_seen(ZORK2_KENNEL), ZORK2_MENHIR_ROOM,
            "Use the wand on the menhir in the Menhir Room.", "How do I move the menhir?");
    suggest(list, room_seen(ZORK2_CERBERUS_ROOM) && z_parent(ZORK2_DOG_COLLAR) != ZORK2_CERBERUS, ZORK2_CERBERUS_ROOM,
            "Calm the three-headed dog in the Cerberus Room.", "How do I get past Cerberus?");
    suggest(list, room_seen(ZORK2_CRYPT) && !z_attr(ZORK2_CRYPT_SECRET_DOOR, ATTR_OPEN), ZORK2_CRYPT,
            "Search the Crypt for a way onward.",
            "I have all the points but somehow don't feel finished.  What do I do?");
    suggest(list, room_seen(ZORK2_VOLCANO_BOTTOM) && !room_seen(ZORK2_NARROW_LEDGE) &&
        !room_seen(ZORK2_WIDE_LEDGE), ZORK2_VOLCANO_BOTTOM,
            "Find a way up the volcano.", "What are the basket and canvas for?");
    suggest(list, room_seen(ZORK2_DUSTY_ROOM) && z_parent(ZORK2_GAUDY_CROWN) == ZORK2_BOX, ZORK2_DUSTY_ROOM,
            "Find a way to open the box in the Dusty Room.", "How can I open or remove the rusty old box?");
    suggest(list, (room_seen(ZORK2_DEPOSITORY) || room_seen(ZORK2_BANK_SMALL_ROOM)) &&
        z_parent(ZORK2_BANK_BILLS) == ZORK2_VAULT, 0,
            "Find a way into the bank's vault.", "How do I get into the vault?");
}

static void zork3_next_steps(NextStepList *list, unsigned player) {
    bool mirror_reached = room_seen(ZORK3_MIRROR_INTERIOR);
    suggest(list, room_seen(ZORK3_LAKE_SHORE) && !z_parent(ZORK3_GOLDEN_AMULET), ZORK3_LAKE_SHORE,
            "Search beneath the surface of the lake.", "How can I get the shiny object?");
    suggest(list, room_seen(ZORK3_CLIFF_LEDGE) && z_parent(ZORK3_CHEST) == ZORK3_CLIFF_LEDGE, ZORK3_CLIFF_LEDGE,
            "Find a way to get the chest off the Cliff Ledge.", "How do I open the chest?");
    suggest(list, room_seen(ZORK3_JEWEL_PRESENT) && z_parent(ZORK3_GOLDEN_RING) == ZORK3_PEDESTAL, ZORK3_JEWEL_PRESENT,
            "Recover the treasure stolen from the Jewel Room.", "How do I take the royal jewels?");
    suggest(list, z_parent(ZORK3_GOLDEN_RING) == player && z_global(ZORK3_ACTIVE_MUSEUM_YEAR) == 776, 0,
            "Bring the golden ring back to your own time.", "How do I take the royal jewels?");
    suggest(list, !z_parent(ZORK3_GOLDEN_RING) && z_global(ZORK3_RING_HIDDEN) &&
        z_global(ZORK3_ACTIVE_MUSEUM_YEAR) == 948, ZORK3_TECHNOLOGY_PRESENT,
            "Retrieve the golden ring from where you hid it.", "How do I take the royal jewels?");
    suggest(list, room_seen(ZORK3_ROYAL_PUZZLE_ROOM) && (!z_parent(ZORK3_ANCIENT_BOOK) ||
        z_parent(ZORK3_ANCIENT_BOOK) == ZORK3_ROYAL_PUZZLE_ROOM),
            ZORK3_ROYAL_PUZZLE_ROOM, "Find the book hidden in the Royal Puzzle.",
            "Is there anything I can do when I'm trapped in the small square room with marble and sandstone walls?");
    suggest(list, z_parent(ZORK3_ANCIENT_BOOK) == player &&
        room_object == ZORK3_ROYAL_PUZZLE_ROOM, ZORK3_ROYAL_PUZZLE_ROOM,
            "Find your way out of the Royal Puzzle.", "I'm lost in the puzzle. How do I get out?");
    suggest(list, room_seen(ZORK3_LAND_OF_SHADOW_30) &&
        z_parent(ZORK3_CLOAK) == ZORK3_HOODED_FIGURE, ZORK3_LAND_OF_SHADOW_30,
            "Unmask the hooded figure in the Land of Shadow.", "What do I do about the hooded figure?");
    suggest(list, z_parent(ZORK3_CLOAK) == ZORK3_LAND_OF_SHADOW_30, ZORK3_LAND_OF_SHADOW_30,
        "Take the cloak in the Land of Shadow.", NULL);
    suggest(list, room_seen(ZORK3_ENGRAVINGS_ROOM) &&
        !z_attr(ZORK3_ENGRAVINGS_SECRET_DOOR, ATTR_OPEN), ZORK3_ENGRAVINGS_ROOM,
            "Uncover the secret of the Engravings Room.", "What do I do about the old and wizened man?");
    suggest(list, !mirror_reached && room_seen(ZORK3_BEAM_ROOM) && z_parent(ZORK3_SWORD) == player, ZORK3_BEAM_ROOM,
            "Bring the sword to the Beam Room.", "What do I do about the red beam of light?");
    suggest(list, !mirror_reached && room_seen(ZORK3_BUTTON_ROOM) && z_parent(ZORK3_SWORD) == ZORK3_BEAM_ROOM &&
            !zork3_mirror_panel_open(), ZORK3_BUTTON_ROOM,
            "Check the controls in the Button Room.", "What does the red button do?");
    suggest(list, mirror_reached && !room_seen(ZORK3_DUNGEON_ENTRANCE), ZORK3_MIRROR_INTERIOR,
            "Work the controls to move the mirror.", "What is the significance of the different colored walls?");
    suggest(list, room_seen(ZORK3_DUNGEON_ENTRANCE) && !room_seen(ZORK3_NARROW_CORRIDOR), ZORK3_DUNGEON_ENTRANCE,
            "Find a way through the door at the Dungeon Entrance.",
            "How do I open the large wooden door with the barred panel?");
    suggest(list, room_seen(ZORK3_PARAPET) && !room_seen(ZORK3_PRISON_CELL), ZORK3_PARAPET,
            "Work out the dial and button on the Parapet.", "What are the sundial and button for?");
    suggest(list, room_seen(ZORK3_PRISON_CELL) && !room_seen(ZORK3_PRISON_CELL_ALT), ZORK3_PRISON_CELL,
            "Find a way out of the Prison Cell.", "How do I get out of the cell?");
    suggest(list, room_seen(ZORK3_PRISON_CELL_ALT) && z_parent(ZORK3_STRANGE_KEY) == player &&
        !z_attr(ZORK3_BRONZE_DOOR, ATTR_OPEN),
            ZORK3_PRISON_CELL_ALT,
            "Revisit the bronze door in the Prison Cell with the strange key.", "How do I unlock the bronze door?");
}

// Fills `steps` with up to NEXT_STEP_LIMIT suggestions, those for the current
// room first and the rest in story order.
static void collect_next_steps(NextStepList *list) {
    list->count = 0;
    unsigned player = chapters[chapter].player;
    if (chapter == 0) zork1_next_steps(list, player);
    else if (chapter == 1) zork2_next_steps(list, player);
    else zork3_next_steps(list, player);
}

static unsigned story_next_steps(NextStep steps[NEXT_STEP_LIMIT]) {
    NextStepList list;
    collect_next_steps(&list);
    unsigned count = 0;
    for (unsigned pass = 0; pass < 2; pass++)
        for (unsigned i = 0; i < list.count && count < NEXT_STEP_LIMIT; i++)
            if ((list.items[i].room == room_object) == (pass == 0)) steps[count++] = list.items[i];
    return count;
}

static const HintEntry *find_hint_topic_in(const HintEntry *guide, unsigned menu, const char *title) {
    for (unsigned i = guide[menu].first; i < guide[menu].first + guide[menu].count; i++) {
        const HintEntry *found = guide[i].clues ? (text_equal(guide[i].title, title) ? &guide[i] : NULL) :
                                 find_hint_topic_in(guide, i, title);
        if (found) return found;
    }
    return NULL;
}

// The guide question a suggestion links to, or NULL when it has none.
static const HintEntry *next_step_topic(const NextStep *step);

static void update_hint_nudge(void) {
    hint_nudge = false;
    if (room_attention_level(room_object) < ROOM_ATTENTION_FULL) return;
    NextStepList list;
    collect_next_steps(&list);
    for (unsigned i = 0; i < list.count && !hint_nudge; i++)
        hint_nudge = list.items[i].room == room_object && next_step_topic(&list.items[i]);
}

static const HintEntry *next_step_topic(const NextStep *step) {
    return step->topic ? find_hint_topic_in(invisiclues[chapter], 0, step->topic) : NULL;
}

// Suggestion rows match Browse all hints: the clue count sits at the right of
// the first line, and the second line runs the full width beneath it.
enum { NEXT_STEP_X = 14, NEXT_STEP_RIGHT = 231, NEXT_STEP_ROW_H = 28 };

static int next_step_first_width(const char *amount) {
    return NEXT_STEP_RIGHT - NEXT_STEP_X - (amount[0] ? label_width(amount) + 6 : 0);
}

static void next_step_amount(const NextStep *step, char amount[16]) {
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
        bool active = i == selected;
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

static bool hint_home_enabled(unsigned row) {
    if (row == ROOM_HINTS) return room_has_hints();
    if (row == NEXT_STEP_HINTS) {
        NextStep steps[NEXT_STEP_LIMIT];
        return story_next_steps(steps) != 0;
    }
    return true;
}

static const char *hint_text(void) {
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

static unsigned next_hint_page(const char *text, unsigned offset) {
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
                          invisiclues[chapter][hint_topic->parent].title;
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

static void draw_keyboard(void) {
    header("Enter command", NULL);
    fill(0, ART_Y, SCREEN_W, FOOT_Y - ART_Y, UI_PANEL);
    box(5, 22, 230, 32, UI_INK, UI_LINE);
    paragraph(10, 27, 218, 2, *command ? command : "Choose letters. Press Start to send.", *command ? UI_PAPER : UI_DIM);
    for (unsigned i = 0; i < KEYBOARD_KEY_COUNT; i++) {
        int x = 7 + (i % 10) * 23, y = 60 + (i / 10) * 16;
        bool active = i == key_cursor;
        bool erase = i == KEYBOARD_DELETE;
        int width = erase ? 41 : 18;
        box(x, y, width, 13, active ? UI_CURSOR_FILL : UI_INK, active ? UI_GOLD : UI_LINE);
        char key[2] = {keys[i], 0};
        const char *caption = erase ? "Delete" : key;
        label(x + (width - label_width(caption)) / 2, y + 3, caption,
              erase && !*command ? UI_DIM : active ? UI_FOCUS_TEXT : UI_PAPER);
    }
    FOOTER({KEY_R, "Space", 0}, {KEY_SELECT, "Delete", DIM_IF(!*command, KEY_SELECT)},
           {KEY_START, "Send", DIM_IF(!*command, KEY_START)}, {KEY_B, "Back", 0});
}

static unsigned speech_word_limit(void) {
    return word_mode == WORDS_COMMAND ? WORDS_PER_COMMAND : WORDS_PER_PHRASE;
}

static void phrase_text(char phrase[WORDS_PER_COMMAND * Z_WORD_MAX]) {
    phrase[0] = 0;
    for (unsigned i = 0; i < spoken_count; i++) {
        char word[Z_WORD_MAX];
        speech_word(spoken[i], word);
        if (i) append_text(phrase, WORDS_PER_COMMAND * Z_WORD_MAX, " ");
        append_text(phrase, WORDS_PER_COMMAND * Z_WORD_MAX, word);
    }
}

enum { LETTER_COLUMNS = 9, WORD_ROWS = 6, WORD_PAGE = WORD_ROWS * 2 };

static void draw_speech(void) {
    char phrase[WORDS_PER_COMMAND * Z_WORD_MAX];
    phrase_text(phrase);
    header(word_titles[word_mode], NULL);
    fill(0, ART_Y, SCREEN_W, FOOT_Y - ART_Y, UI_PANEL);
    box(6, 22, 228, 23, UI_INK, UI_LINE);
    paragraph(12, 26, 216, 2, *phrase ? phrase : "Choose words, then press Start.", *phrase ? UI_PAPER : UI_DIM);
    box(181, 47, 47, 13, word_delete_focused ? UI_CURSOR_FILL : UI_INK, word_delete_focused ? UI_GOLD : UI_LINE);
    label(181 + (47 - label_width("Delete")) / 2, 50, "Delete",
          !spoken_count ? UI_DIM : word_delete_focused ? UI_FOCUS_TEXT : UI_PAPER);
    if (screen == LETTERS) {
        label(8, 54, spoken_count == speech_word_limit() ? "Phrase full. Send or erase a word." : "First letter", UI_DIM);
        for (unsigned i = 0; i < 26; i++) {
            int x = 8 + (i % LETTER_COLUMNS) * 25, y = 68 + (i / LETTER_COLUMNS) * 23;
            bool active = !word_delete_focused && letter_cursor == i;
            box(x, y, 20, 17, active ? UI_CURSOR_FILL : UI_INK, active ? UI_GOLD : UI_LINE);
            char letter[] = {(char)('A' + i), 0};
            label(x + 8, y + 5, letter, active ? UI_FOCUS_TEXT : UI_PAPER);
        }
    } else {
        unsigned first = word_cursor - word_cursor % WORD_PAGE;
        char letter[] = {(char)('A' + letter_cursor), 0};
        label(8, 50, letter, UI_GOLD);
        for (unsigned i = first; i < word_count && i < first + WORD_PAGE; i++) {
            int x = 8 + ((i - first) / WORD_ROWS) * 113, y = 62 + ((i - first) % WORD_ROWS) * 13;
            char word[Z_WORD_MAX];
            speech_word(words[i], word);
            bool active = !word_delete_focused && i == word_cursor;
            if (active) draw_selected_row(x, y, 107, 12);
            label(x + 5, y + 2, word, active ? UI_FOCUS_TEXT : UI_PAPER);
        }
        if (!word_count) label(8, 70, "No words under this letter.", UI_DIM);
    }
    bool full = spoken_count >= speech_word_limit();
    FootHint hints[5] = {
        {KEY_A, word_delete_focused ? "Delete" : screen == LETTERS ? "Choose" : "Add",
         DIM_IF(word_delete_focused ? !spoken_count : full || (screen == WORDS && !word_count), KEY_A)},
        {KEY_SELECT, "Delete", DIM_IF(!spoken_count, KEY_SELECT)},
        {KEY_START, "Send", DIM_IF(!spoken_count, KEY_START)},
        {KEY_B, "Back", 0},
        {KEY_L | KEY_R, "Page", 0},
    };
    footer_hints(hints, screen == WORDS && word_count > WORD_PAGE ? 5 : 4);
}

static void draw_dial(void) {
    header(pending_action.name, NULL);
    fill(0, ART_Y, SCREEN_W, FOOT_Y - ART_Y, UI_PANEL);
    bool year = dial_digits > 1;
    label(12, 33, year ? "Choose a year" : "Choose a dial position", UI_PAPER);
    label(12, 119, year ? "Up/down changes a digit. Left/right moves." : "Up/down changes the position.", UI_DIM);
    for (unsigned i = 0; i < dial_digits; i++) {
        bool active = i == dial_cursor;
        int x = 106 - (year ? 36 : 0) + i * 36;
        box(x, 62, 28, 40, active ? UI_CURSOR_FILL : UI_INK, active ? UI_GOLD : UI_LINE);
        char digit[] = {(char)('0' + digits[i]), 0};
        title(x + 10, 75, digit, active ? UI_FOCUS_TEXT : UI_PAPER, 2);
    }
    FOOTER({year ? DPAD_KEYS : KEY_UP | KEY_DOWN, "Adjust", 0}, {KEY_A, "Confirm", 0},
           {KEY_B, "Back", 0});
}

static void render(void) {
    // A filter batch must never draw from speculative probe state.
    if (z_probe_menu_is_live()) z_probe_menu_flush();
    if (screen == LAUNCHER || screen == SLOT) draw_launcher();
    else if (screen == COMMAND) draw_keyboard();
    else if (screen == PAUSE) draw_pause();
    else if (screen == AUDIO_SETTINGS) draw_audio_settings();
    else if (screen == DESCRIPTION_SETTINGS) draw_description_settings();
    else if (screen == DIFFICULTY_SETTINGS) draw_difficulty_settings();
    else if (screen == ACHIEVEMENTS || screen == ACHIEVEMENT_DETAIL) draw_achievements();
    else if (screen == TRILOGY_ACHIEVEMENTS || screen == ACHIEVEMENT_RESET_CONFIRM) draw_trilogy_achievements();
    else if (screen == CONTROLS) draw_controls();
    else if (screen == HINT_HOME) draw_hint_home();
    else if (screen == HINTS) draw_hints();
    else if (screen == HINT_BROWSER) draw_hint_browser();
    else if (screen == NEXT_STEPS) draw_next_steps();
    else if (screen == MAP) draw_map();
    else if (screen == STORY_LOG) draw_story_log();
    else if (screen == LETTERS || screen == WORDS) draw_speech();
    else if (screen == DIAL) draw_dial();
    else if (screen == FINISHED_MENU) draw_finished_menu();
    else {
        draw_explore(screen == TEXT_REVIEW);
        if (screen != EXPLORE && screen != TEXT_REVIEW && screen != FINISHED) draw_drawer();
    }
}

#ifdef VISUAL_QA
// Host replay hook: exercise the real render() -> draw_explore() path for one
// currently available target, including the target name row and its focus box.
bool visual_qa_render_focus_frame(unsigned chapter_id, unsigned room, unsigned object) {
    if (chapter_id >= sizeof(chapters) / sizeof(chapters[0]) || z_global(Z_GLOBAL_LOCATION) != room) return false;
    chapter = chapter_id;
    screen = EXPLORE;
    room_object = room;
    dark = story_dark(chapter);
    finished_prompt = successful_ending = false;
    busy = false;
    show_room_text = false;
    page = 0;
    page_count = 1;
    page_offsets[0] = 0;
    response[0] = 0;
    response_size = 0;
    z_name(room, room_name, sizeof(room_name));
    story_targets(chapter, &nearby, &carried);
    focus = nearby.count;
    for (unsigned i = 0; i < nearby.count; i++) {
        if (nearby.id[i] == object) {
            focus = i;
            break;
        }
    }
    if (focus == nearby.count) return false;
    render();
    return true;
}
#endif

static void rotate(unsigned *index, unsigned count, bool forward) {
    if (!count) return;
    if (forward) *index = *index + 1 == count ? 0 : *index + 1;
    else *index = *index ? *index - 1 : count - 1;
}

// Like rotate, but steps over rows that are shown dimmed and cannot be chosen.
static void rotate_enabled(unsigned *index, unsigned count, bool forward, bool (*enabled)(unsigned)) {
    unsigned next = *index;
    for (unsigned tries = 0; tries < count; tries++) {
        rotate(&next, count, forward);
        if (enabled(next)) {
            *index = next;
            return;
        }
    }
}

static unsigned first_enabled(unsigned count, bool (*enabled)(unsigned)) {
    for (unsigned row = 0; row < count; row++)
        if (enabled(row)) return row;
    return 0;
}

static bool slot_row_enabled(unsigned row) {
    return row != 0 || save_exists(SRAM, chapter);
}

// L/R move a long list by one page, stopping at either end.
static void page_selection(unsigned count, unsigned page_rows, bool forward) {
    if (forward) selected = selected + page_rows < count ? selected + page_rows : count - 1;
    else selected = selected >= page_rows ? selected - page_rows : 0;
}

// Screens opened from the pause menu, where Start resumes the game.
static bool pause_subscreen(Screen s) {
    switch (s) {
        case STORY_LOG: case MAP: case CONTROLS: case AUDIO_SETTINGS: case DESCRIPTION_SETTINGS:
        case DIFFICULTY_SETTINGS: case HINT_HOME:
        case HINT_BROWSER: case HINTS: case NEXT_STEPS: case TEXT_REVIEW:
        case RETURN_CONFIRM: case RESTORE_CONFIRM: case ACHIEVEMENTS: case ACHIEVEMENT_DETAIL:
            return true;
        default:
            return false;
    }
}

static bool can_pause_from_room(Screen s) {
    switch (s) {
        case EXPLORE: case BAG: case NEARBY: case VERBS: case CATEGORIES: case GROUP:
        case ORDERS_MENU: case SECOND_OBJECT: case HEADING: case DIAL: case ROOM_ACTIONS:
        case SPEAK: case PATHS: case LEARNED_SPELLS:
            return true;
        default:
            return false;
    }
}

static void resume_from_pause(void) {
    return_to(pause_origin);
    pause_origin = (MenuCursor){EXPLORE, 0};
}

static bool action_equal(Action a, Action b) {
    if (a.kind != b.kind) return false;
    if ((!a.name) != (!b.name) || (a.name && !text_equal(a.name, b.name))) return false;
    if ((!a.verb) != (!b.verb) || (a.verb && !text_equal(a.verb, b.verb))) return false;
    if ((!a.argument) != (!b.argument) || (a.argument && !text_equal(a.argument, b.argument))) return false;
    return true;
}

static bool refresh_filter_menu(void) {
    Action previous = selected < action_count ? action_list[selected] : (Action){0};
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
            found = selected < action_count ? selected : action_count - 1;
    } else found = 0;
    changed |= found != selected;
    selected = found;
    return changed;
}

// Show state-compatible candidates immediately; the main loop advances the
// remaining filter one candidate (or effect probe) at a time.
static unsigned begin_menu_filter(unsigned object, bool is_carried, Action list[MAX_ACTIONS]) {
    unsigned count = story_actions(chapter, object, is_carried, PRIMARY, list);
    story_menu_filter_begin(chapter, object, is_carried, list, count);
    menu_filter_key.chapter = chapter;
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
        unsigned verified = cached ? 0 : story_verified_primary_menu(chapter, action_object,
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
        if (story_menu_filter_active() && menu_filter_key.chapter == chapter &&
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
    } else action_count = story_actions_fast(chapter, action_object, verb_is_bag, group, action_list);
}

static void pick_object(unsigned object) {
    action_object = object;
    object_origin = (MenuCursor){screen, selected};
    verb_is_bag = z_parent(object) == chapters[chapter].player;
    choose_action_list(VERBS, PRIMARY);
}

static void open_command(Screen back) {
    command_back = back;
    command[0] = 0;
    key_cursor = 0;
    screen = COMMAND;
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
    const Targets *first = tools_first ? &carried : &nearby;
    const Targets *last = tools_first ? &nearby : &carried;
    for (unsigned i = 0; i < first->count; i++) add_target(first->id[i]);
    if (chapter == 1 && room_object == ZORK2_PENTAGRAM_ROOM && action_object == ZORK2_DEMON) {
        // The saved exploration map records rooms the player has seen in light.
        if (room_seen(ZORK2_MENHIR_ROOM)) add_target(ZORK2_MENHIR_166); // Menhir Room
        if (room_seen(ZORK2_CERBERUS_ROOM)) add_target(ZORK2_CERBERUS_208); // Cerberus Room
        if (room_seen(ZORK2_TROPHY_ROOM)) add_target(ZORK2_TROPHY_CABINET_222);  // Trophy Room
    }
    for (unsigned i = 0; i < last->count; i++) add_target(last->id[i]);
}

static void handle_verb(void) {
    Action action = action_list[selected];
    MenuCursor origin = {screen, selected};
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
                dial_digits = action.kind == PICK_YEAR ? sizeof(digits) : 1;
                for (unsigned i = 0; i < sizeof(digits); i++) digits[i] = 0;
                digits[0] = dial_digits == 1 ? 1 : 0;
                dial_cursor = 0;
                open_menu(DIAL);
            }
    }
}

static void open_word_picker(WordMode mode) {
    word_mode = mode;
    speech_origin = (MenuCursor){screen, selected};
    letter_cursor = spoken_count = 0;
    word_delete_focused = false;
    screen = LETTERS;
}

static void collect_words(void) {
    word_cursor = word_count = 0;
    unsigned size = z_dictionary_size();
    for (unsigned i = 0; i < size && word_count < sizeof(words) / sizeof(words[0]); i++) {
        char word[Z_WORD_MAX];
        speech_word(i, word);
        if (word[0] != 'a' + (int)letter_cursor) continue;
        if (chapter == 0 && !visual_state_cyclops_clue_read() &&
            (text_equal(word, "odysseus") || text_equal(word, "ulysses"))) continue;
        words[word_count++] = i;
    }
    screen = WORDS;
}

static void speech_pressed(uint16_t pressed) {
    if (pressed & KEY_START) {
        char phrase[WORDS_PER_COMMAND * Z_WORD_MAX], line[COMMAND_SIZE];
        phrase_text(phrase);
        if (speech_command(word_mode, phrase, line)) send_command(line);
    } else if (pressed & KEY_B) {
        word_delete_focused = false;
        if (screen == WORDS) screen = LETTERS;
        else return_to(speech_origin);
    } else if (pressed & KEY_SELECT) {
        if (spoken_count) spoken_count--;
    } else if (word_delete_focused) {
        if (pressed & (KEY_DOWN | KEY_LEFT)) word_delete_focused = false;
        else if ((pressed & KEY_A) && spoken_count) spoken_count--;
    } else if (screen == LETTERS) {
        if (pressed & KEY_LEFT) rotate(&letter_cursor, 26, false);
        else if (pressed & KEY_RIGHT) rotate(&letter_cursor, 26, true);
        else if (pressed & KEY_UP) {
            if (letter_cursor >= LETTER_COLUMNS) letter_cursor -= LETTER_COLUMNS;
            else word_delete_focused = true;
        } else if ((pressed & KEY_DOWN) && letter_cursor + LETTER_COLUMNS < 26) letter_cursor += LETTER_COLUMNS;
        else if ((pressed & KEY_A) && spoken_count < speech_word_limit()) collect_words();
    } else if (word_count) {
        if (pressed & KEY_UP) rotate(&word_cursor, word_count, false);
        else if (pressed & KEY_DOWN) rotate(&word_cursor, word_count, true);
        else if ((pressed & KEY_LEFT) && word_cursor >= WORD_ROWS) word_cursor -= WORD_ROWS;
        else if (pressed & KEY_RIGHT) {
            if (word_cursor + WORD_ROWS < word_count && (word_cursor / WORD_ROWS & 1u) == 0)
                word_cursor += WORD_ROWS;
            else word_delete_focused = true;
        } else if (pressed & (KEY_L | KEY_R)) {
            unsigned pages = (word_count + WORD_PAGE - 1) / WORD_PAGE;
            unsigned current = word_cursor / WORD_PAGE;
            rotate(&current, pages, pressed & KEY_R);
            word_cursor = current * WORD_PAGE;
        } else if (pressed & KEY_A) {
            spoken[spoken_count++] = words[word_cursor];
            screen = LETTERS;
        }
    } else if (pressed & KEY_RIGHT) word_delete_focused = true;
}

static void dial_pressed(uint16_t pressed) {
    bool year = dial_digits > 1;
    if (pressed & KEY_B) return_to(argument_origin);
    else if (pressed & KEY_LEFT) rotate(&dial_cursor, dial_digits, false);
    else if (pressed & KEY_RIGHT) rotate(&dial_cursor, dial_digits, true);
    else if (pressed & (KEY_UP | KEY_DOWN)) {
        unsigned minimum = year ? 0 : 1, count = year ? 10 : 8;
        unsigned value = digits[dial_cursor] - minimum;
        rotate(&value, count, pressed & KEY_UP);
        digits[dial_cursor] = value + minimum;
    } else if (pressed & KEY_A) {
        unsigned value = 0;
        for (unsigned i = 0; i < dial_digits; i++) value = value * 10 + digits[i];
        char out[8];
        number(out, value);
        run_action(pending_action, out);
    }
}

static void handle_pause(void) {
    switch (selected) {
        case 0: resume_from_pause(); break;
        case 1: transcript_page = 0; screen = STORY_LOG; break;
        case 2: {
            bool saved = write_progress();
            set_response(saved ? "Game saved." : "Could not save this game.");
            audio_play_ui_cue(saved ? AUDIO_CUE_SAVED : AUDIO_CUE_ERROR);
            text_pages();
            transcript_record_current();
            screen = EXPLORE;
            break;
        }
        case 3:
            if (pause_has_save) {
                if (has_progress) restore_saved_game();
                else open_menu(RESTORE_CONFIRM);
            }
            break;
        case 4: open_map(); break;
        case 5: page_before_review = page; page = 0; screen = TEXT_REVIEW; break;
        case 6: open_command(PAUSE); break;
        case 7: controls_tab = 0; screen = CONTROLS; break;
        case 8:
            if (has_progress) screen = LAUNCHER;
            else { screen = RETURN_CONFIRM; selected = 0; }
            break;
        case PAUSE_AUDIO_ROW: open_menu(AUDIO_SETTINGS); break;
        case PAUSE_DESCRIPTION_ROW:
            open_menu(DESCRIPTION_SETTINGS);
            selected = current_description_mode();
            break;
        case PAUSE_DIFFICULTY_ROW: open_menu(DIFFICULTY_SETTINGS); break;
        case PAUSE_AWARDS_ROW:
            award_chapter = chapter;
            award_from_launcher = false;
            open_menu(ACHIEVEMENTS);
            break;
        case PAUSE_HINTS_ROW:
            hint_local = hint_from_next_steps = false;
            hint_menu = 0;
            open_menu(HINT_HOME);
            selected = first_enabled(HINT_HOME_COUNT, hint_home_enabled);
            break;
    }
}

static void cycle_room_focus(bool forward) {
    if (!nearby.count) {
        focus = 0;
        return;
    }
    if (!focus_order_valid) {
        const PuzzleMap *map = !dark && chapter == 2 && room_object == ZORK3_ROYAL_PUZZLE_ROOM
            ? &puzzle_map : NULL;
        const Color *art = !map && (!dark || (chapter == 1 && room_object == ZORK2_CRYPT))
            ? story_scene(chapter, room_name) : NULL;
        room_focus_order(chapter, room_object, art, map, &nearby, focus_order);
        focus_order_valid = true;
    }

    // Room Actions follows the rightmost target in the circular focus order.
    // B remains a direct shortcut back to Room focus.
    if (focus == nearby.count) {
        focus = focus_order[forward ? 0 : nearby.count - 1];
        return;
    }

    unsigned row = 0;
    while (row < nearby.count && focus_order[row] != focus) row++;
    if (row == nearby.count) {
        focus = focus_order[forward ? 0 : nearby.count - 1];
    } else if (forward) {
        focus = row + 1 < nearby.count ? focus_order[row + 1] : nearby.count;
    } else {
        focus = row ? focus_order[row - 1] : nearby.count;
    }
}

static void explore_pressed(uint16_t pressed) {
    unsigned *shown_page = show_room_text ? &room_text_page : &page;
    unsigned shown_pages = show_room_text ? room_text_pages : page_count;
    if (pressed & KEY_SELECT) {
        selected = 0;
        screen = BAG;
    } else if (pressed & KEY_UP) {
        open_room_menu(PATHS);
    } else if (pressed & KEY_R) cycle_room_focus(true);
    else if (pressed & KEY_L) cycle_room_focus(false);
    else if (pressed & KEY_A) {
        if (focus < nearby.count) pick_object(nearby.id[focus]);
        else { screen = ROOM_ACTIONS; selected = 0; }
    } else if (pressed & KEY_B) {
        focus = nearby.count;
        show_room_text = true;
        room_text_page = room_text_pages = 0;
        const char *line = room_entry_text();
        do {
            room_text_pages++;
            line = next_story_page(line);
        } while (*line);
    } else if ((pressed & KEY_LEFT) && *shown_page) (*shown_page)--;
    else if ((pressed & KEY_RIGHT) && *shown_page + 1 < shown_pages) (*shown_page)++;
}

static void keyboard_pressed(uint16_t pressed) {
    // B goes back. Select and the Delete key both erase the last character.
    if (pressed & KEY_B) screen = command_back;
    else if (pressed & KEY_START) send_command(command);
    else if (pressed & KEY_LEFT) rotate(&key_cursor, KEYBOARD_KEY_COUNT, false);
    else if (pressed & KEY_RIGHT) rotate(&key_cursor, KEYBOARD_KEY_COUNT, true);
    else if (pressed & KEY_UP) key_cursor = key_cursor >= 10 ? key_cursor - 10 : key_cursor;
    else if (pressed & KEY_DOWN) {
        unsigned below = key_cursor + 10;
        if (below < KEYBOARD_KEY_COUNT) key_cursor = below;
        else if (below == KEYBOARD_KEY_COUNT) key_cursor = KEYBOARD_DELETE;
    } else if ((pressed & KEY_SELECT) ||
               ((pressed & (KEY_A | KEY_R)) == KEY_A && key_cursor == KEYBOARD_DELETE)) {
        unsigned p = 0;
        while (command[p]) p++;
        if (p) command[p - 1] = 0;
    } else if (pressed & (KEY_A | KEY_R)) {
        char key[2] = {pressed & KEY_R ? ' ' : keys[key_cursor], 0};
        unsigned capacity = z_input_limit() + 1;
        if (capacity > sizeof(command)) capacity = sizeof(command);
        append_text(command, capacity, key);
    }
}

static void clamp_action_row(void) {
    if (screen != VERBS && screen != GROUP && screen != ORDERS_MENU) return;
    if (!action_count) selected = 0;
    else if (selected >= action_count) selected = action_count - 1;
}

static void back_out(void) {
    switch (screen) {
        case SLOT: screen = LAUNCHER; break;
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
        case GROUP: screen = CATEGORIES; selected = category_row; break;
        case SECOND_OBJECT:
        case HEADING: return_to(argument_origin); break;
        case SPEAK:
        case PATHS:
        case NEARBY: return_to(room_menu_origin); break;
        case LEARNED_SPELLS:
            screen = SPEAK;
            selected = sizeof(speech_options) / sizeof(speech_options[0]);
            break;
        case ACHIEVEMENT_DETAIL: screen = ACHIEVEMENTS; break;
        case ACHIEVEMENTS:
            award_mark_read();
            if (award_from_launcher) {
                screen = TRILOGY_ACHIEVEMENTS;
                selected = award_chapter;
            } else {
                screen = PAUSE;
                selected = PAUSE_AWARDS_ROW;
            }
            break;
        case STORY_LOG: screen = PAUSE; selected = 1; break;
        case CONTROLS: screen = PAUSE; selected = 7; break;
        case AUDIO_SETTINGS: screen = PAUSE; selected = PAUSE_AUDIO_ROW; break;
        case DESCRIPTION_SETTINGS: screen = PAUSE; selected = PAUSE_DESCRIPTION_ROW; break;
        case DIFFICULTY_SETTINGS: screen = PAUSE; selected = PAUSE_DIFFICULTY_ROW; break;
        case HINTS: screen = hint_from_next_steps ? NEXT_STEPS : HINT_BROWSER; break;
        case NEXT_STEPS: screen = HINT_HOME; selected = NEXT_STEP_HINTS; hint_from_next_steps = false; break;
        case HINT_HOME: screen = PAUSE; selected = PAUSE_HINTS_ROW; break;
        case HINT_BROWSER:
            if (hint_menu) {
                const HintEntry *guide = invisiclues[chapter];
                unsigned child = hint_menu;
                hint_menu = guide[child].parent;
                selected = child - guide[hint_menu].first;
            } else {
                screen = HINT_HOME;
                selected = hint_local ? ROOM_HINTS : ALL_HINTS;
            }
            break;
        case TEXT_REVIEW: page = page_before_review; screen = PAUSE; selected = 5; break;
        case RETURN_CONFIRM: screen = PAUSE; selected = 8; break;
        case RESTORE_CONFIRM: screen = PAUSE; selected = 3; break;
        case FINISHED_MENU:
            screen = FINISHED;
            page = page_count ? page_count - 1 : 0;
            break;
        default:
            if (story_menu_filter_active()) cancel_menu_filter();
            screen = EXPLORE;
            break;
    }
    clamp_action_row();
}

static void handle_input(uint16_t pressed) {
    clamp_action_row();
    if (screen == LAUNCHER) {
        if (pressed & (KEY_UP | KEY_LEFT)) rotate(&chapter, CHAPTERS, false);
        else if (pressed & (KEY_DOWN | KEY_RIGHT)) rotate(&chapter, CHAPTERS, true);
        else if (pressed & KEY_SELECT) {
            award_reset_status = AWARD_RESET_NONE;
            screen = TRILOGY_ACHIEVEMENTS;
            selected = chapter;
        } else if (pressed & (KEY_A | KEY_START)) {
            selected = save_exists(SRAM, chapter) ? 0 : 1;
            screen = SLOT;
        }
        return;
    }
    if (screen == TRILOGY_ACHIEVEMENTS) {
        unsigned last_row = award_total_unlocked() ? CHAPTERS : CHAPTERS - 1;
        if (pressed & KEY_B) screen = LAUNCHER;
        else if ((pressed & KEY_UP) && selected) selected--;
        else if ((pressed & KEY_DOWN) && selected < last_row) selected++;
        else if (pressed & KEY_A) {
            if (selected < CHAPTERS) {
                award_chapter = selected;
                award_from_launcher = true;
                open_menu(ACHIEVEMENTS);
            } else if (last_row == CHAPTERS) open_menu(ACHIEVEMENT_RESET_CONFIRM);
        }
        return;
    }
    if (screen == ACHIEVEMENT_RESET_CONFIRM) {
        if (pressed & KEY_B) {
            screen = TRILOGY_ACHIEVEMENTS;
            selected = CHAPTERS;
        } else if (pressed & KEY_UP) selected = 0;
        else if (pressed & KEY_DOWN) selected = 1;
        else if (pressed & KEY_A) {
            screen = TRILOGY_ACHIEVEMENTS;
            if (selected) {
                const uint8_t empty[ACHIEVEMENT_LEDGER_BYTES] = {0};
                if (save_write_achievements(SRAM, empty)) {
                    for (unsigned i = 0; i < sizeof award_ledger; i++) award_ledger[i] = 0;
                    award_notice_frames = 0;
                    award_reset_status = AWARD_RESET_DONE;
                    selected = chapter;
                    return;
                }
                award_reset_status = AWARD_RESET_FAILED;
            }
            selected = CHAPTERS;
        }
        return;
    }
    if (screen == AUDIO_SETTINGS && (pressed & (KEY_LEFT | KEY_RIGHT))) {
        AudioLevel music = audio_music_level(), effects = audio_effect_level();
        AudioLevel *level = selected ? &effects : &music;
        AudioLevel previous_level = *level;
        if ((pressed & KEY_RIGHT) && *level < AUDIO_HIGH) (*level)++;
        else if ((pressed & KEY_LEFT) && *level > AUDIO_OFF) (*level)--;
        if (*level != previous_level) {
            audio_set_levels(music, effects);
            save_write_audio(SRAM, music, effects);
            if (selected && effects != AUDIO_OFF) audio_play_ui_cue(AUDIO_CUE_CONFIRM);
            if (!selected && effects != AUDIO_OFF) audio_play_ui_cue(AUDIO_CUE_MOVE);
        }
        return;
    }
    if ((pressed & KEY_START) && pause_subscreen(screen) && !title_achievement_screen(screen)) {
        if (screen == TEXT_REVIEW) page = page_before_review;
        if (screen == ACHIEVEMENTS || screen == ACHIEVEMENT_DETAIL) award_mark_read();
        resume_from_pause();
        return;
    }
    if ((pressed & KEY_START) && can_pause_from_room(screen)) {
        award_notice_frames = 0;
        pause_origin = (MenuCursor){screen, selected};
        pause_has_save = save_exists(SRAM, chapter);
        open_menu(PAUSE);
        return;
    }
    if (screen == ACHIEVEMENTS || screen == ACHIEVEMENT_DETAIL) {
        if (pressed & KEY_B) back_out();
        else if (screen == ACHIEVEMENTS) {
            unsigned count = award_rows(0);
            if (!award_from_launcher && (pressed & KEY_L) && award_chapter) {
                award_mark_read();
                award_chapter--;
                selected = 0;
            } else if (!award_from_launcher && (pressed & KEY_R) && award_chapter + 1 < CHAPTERS) {
                award_mark_read();
                award_chapter++;
                selected = 0;
            } else if ((pressed & KEY_UP) && selected) selected--;
            else if ((pressed & KEY_DOWN) && selected + 1 < count) selected++;
            else if (pressed & KEY_A) {
                unsigned rows[AWARDS_PER_CHAPTER];
                award_rows(rows);
                if (rows[selected] != AWARD_COUNT) screen = ACHIEVEMENT_DETAIL;
            }
        }
        return;
    }
    if (screen == EXPLORE) {
        if (pressed & (KEY_LEFT | KEY_RIGHT)) award_notice_frames = 0;
        explore_pressed(pressed);
        return;
    }
    if (screen == MAP) { map_pressed(pressed); return; }
    if (screen == STORY_LOG) {
        if (pressed & KEY_B) back_out();
        else if ((pressed & (KEY_R | KEY_RIGHT)) && transcript_page + 1 < transcript_page_count()) transcript_page++;
        else if ((pressed & (KEY_L | KEY_LEFT)) && transcript_page) transcript_page--;
        return;
    }
    if (screen == COMMAND) { keyboard_pressed(pressed); return; }
    if (screen == NEXT_STEPS) {
        NextStep steps[NEXT_STEP_LIMIT];
        unsigned count = story_next_steps(steps);
        if (pressed & KEY_B) back_out();
        else if ((pressed & KEY_UP) && count > 1) rotate(&selected, count, false);
        else if ((pressed & KEY_DOWN) && count > 1) rotate(&selected, count, true);
        else if ((pressed & KEY_A) && selected < count && next_step_topic(&steps[selected])) {
            hint_topic = next_step_topic(&steps[selected]);
            hint_context_label = NULL;
            hint_step = hint_offset = 0;
            hint_from_next_steps = true;
            screen = HINTS;
        }
        return;
    }
    if (screen == HINTS) {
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
    if (screen == CONTROLS) {
        if (pressed & KEY_B) back_out();
        else if (pressed & KEY_L) rotate(&controls_tab, 3, false);
        else if (pressed & KEY_R) rotate(&controls_tab, 3, true);
        return;
    }
    if (screen == HINT_HOME) {
        if (pressed & KEY_B) back_out();
        else if (pressed & KEY_UP) rotate_enabled(&selected, HINT_HOME_COUNT, false, hint_home_enabled);
        else if (pressed & KEY_DOWN) rotate_enabled(&selected, HINT_HOME_COUNT, true, hint_home_enabled);
        else if ((pressed & KEY_A) && hint_home_enabled(selected)) {
            if (selected == NEXT_STEP_HINTS) {
                screen = NEXT_STEPS;
                selected = 0;
            } else {
                hint_local = selected == ROOM_HINTS;
                hint_from_next_steps = false;
                hint_menu = 0;
                open_menu(HINT_BROWSER);
            }
        }
        return;
    }
    if (screen == HINT_BROWSER) {
        if (pressed & KEY_B) back_out();
        else if (pressed & KEY_UP) rotate(&selected, hint_browser_count(), false);
        else if (pressed & KEY_DOWN) rotate(&selected, hint_browser_count(), true);
        else if ((pressed & (KEY_L | KEY_R)) && hint_browser_count() > HINT_BROWSER_ROWS)
            page_selection(hint_browser_count(), HINT_BROWSER_ROWS, (pressed & KEY_R) != 0);
        else if ((pressed & KEY_A) && hint_browser_count()) {
            const HintEntry *entry = hint_browser_entry(selected);
            if (entry && !entry->clues) {
                hint_menu = (unsigned)(entry - invisiclues[chapter]);
                selected = 0;
            } else {
                hint_topic = entry;
                const ContextHint *context = hint_browser_context(selected);
                hint_context_label = context ? context->label : NULL;
                hint_step = hint_offset = 0;
                screen = HINTS;
            }
        }
        return;
    }
    if (screen == LETTERS || screen == WORDS) { speech_pressed(pressed); return; }
    if (screen == DIAL) { dial_pressed(pressed); return; }
    if (screen == FINISHED_MENU) {
        if (pressed & KEY_UP) rotate(&selected, sizeof(finished_options) / sizeof(finished_options[0]), false);
        else if (pressed & KEY_DOWN) rotate(&selected, sizeof(finished_options) / sizeof(finished_options[0]), true);
        else if (pressed & KEY_B) back_out();
        else if (pressed & KEY_A) {
            if (selected == 0) begin_story(false);
            else if (selected == 1) restore_saved_game();
            else {
                selected = chapter;
                screen = LAUNCHER;
            }
        }
        return;
    }
    if (screen == FINISHED) {
        if (pressed) award_notice_frames = 0;
        if (pressed & (KEY_R | KEY_RIGHT) && page + 1 < page_count) page++;
        else if (pressed & (KEY_L | KEY_LEFT) && page) page--;
        else if (pressed & (KEY_A | KEY_B)) {
            if (page + 1 < page_count) {
                if (pressed & KEY_A) page++;
                else page = page_count - 1;
            } else if (finished_prompt) {
                if (pressed & KEY_A) {
                    selected = 0;
                    screen = FINISHED_MENU;
                }
            } else if (pressed & KEY_A) screen = LAUNCHER;
        } else if ((pressed & KEY_SELECT) && !finished_prompt) {
            screen = LAUNCHER;
        }
        return;
    }
    if (pressed & KEY_B) { back_out(); return; }
    if (screen == TEXT_REVIEW) {
        if (pressed & (KEY_R | KEY_RIGHT | KEY_A) && page + 1 < page_count) page++;
        else if (pressed & (KEY_L | KEY_LEFT) && page) page--;
        return;
    }
    if (screen == PAUSE) {
        unsigned tab = pause_tab_for(selected);
        unsigned row = 0;
        while (pause_rows[tab][row] != selected) row++;
        if (pressed & KEY_START) resume_from_pause();
        else if (pressed & (KEY_L | KEY_R)) {
            rotate(&tab, PAUSE_TAB_COUNT, (pressed & KEY_R) != 0);
            selected = pause_rows[tab][0];
        } else if (pressed & (KEY_UP | KEY_DOWN | KEY_LEFT | KEY_RIGHT)) {
            unsigned target = row ^ ((pressed & (KEY_UP | KEY_DOWN)) ? 2u : 1u);
            if (pause_counts[tab] > 4 && (pressed & (KEY_UP | KEY_DOWN))) {
                // Taller tabs stop at the column ends and step over disabled rows.
                bool down = (pressed & KEY_DOWN) != 0;
                for (target = row;;) {
                    if (down ? target + 2 >= pause_counts[tab] : target < 2) { target = row; break; }
                    target = down ? target + 2 : target - 2;
                    if (pause_option_enabled(pause_rows[tab][target])) break;
                }
            }
            // Disabled options stay visible but the cursor never lands on them.
            if (target < pause_counts[tab] && pause_option_enabled(pause_rows[tab][target]))
                selected = pause_rows[tab][target];
        } else if ((pressed & KEY_A) && pause_option_enabled(selected)) handle_pause();
        return;
    }
    unsigned count = list_count();
    if (screen == SLOT && (pressed & (KEY_UP | KEY_DOWN))) {
        rotate_enabled(&selected, count, (pressed & KEY_DOWN) != 0, slot_row_enabled);
        return;
    }
    if (pressed & KEY_UP) { rotate(&selected, count, false); return; }
    if (pressed & KEY_DOWN) { rotate(&selected, count, true); return; }
    if (screen != DIFFICULTY_SETTINGS && count > MENU_LINES && (pressed & (KEY_L | KEY_R))) {
        page_selection(count, MENU_LINES, (pressed & KEY_R) != 0);
        return;
    }
    if (!(pressed & KEY_A) || !count) return;
    switch (screen) {
        case DIFFICULTY_SETTINGS: {
            unsigned options = z_difficulty() ^ difficulty_choices[selected].option;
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
            if (selected != current_description_mode()) {
                invalidate_primary_menu_cache();
                pause_origin = (MenuCursor){EXPLORE, 0};
                if (z_submit_player_command(description_modes[selected].command)) {
                    busy = true;
                    audio_play_ui_cue(AUDIO_CUE_CONFIRM);
                } else audio_play_ui_cue(AUDIO_CUE_ERROR);
            }
            break;
        case SLOT:
            if (selected == 1 || save_exists(SRAM, chapter)) begin_story(selected == 0);
            break;
        case BAG: pick_object(carried.id[selected]); break;
        case NEARBY: focus = selected; pick_object(nearby.id[selected]); break;
        case VERBS:
        case GROUP:
        case ORDERS_MENU: handle_verb(); break;
        case CATEGORIES:
            category_row = selected;
            choose_action_list(GROUP, groups[selected]);
            break;
        case SECOND_OBJECT: {
            char noun[Z_NAME_MAX];
            story_parser_noun(second.id[selected], noun);
            run_action(pending_action, noun);
            break;
        }
        case HEADING: run_action(pending_action, path_names[selected]); break;
        case ROOM_ACTIONS:
            if (room_options[selected].command) send_command(room_options[selected].command);
            else if (room_options[selected].destination == LETTERS) open_word_picker(WORDS_COMMAND);
            else open_room_menu(room_options[selected].destination);
            break;
        case SPEAK:
            if (selected == sizeof(speech_options) / sizeof(speech_options[0])) open_menu(LEARNED_SPELLS);
            else if (speech_options[selected].command) send_command(speech_options[selected].command);
            else open_word_picker(speech_options[selected].mode);
            break;
        case LEARNED_SPELLS: {
            char line[COMMAND_SIZE];
            const char *spell = learned_spell_at(selected);
            if (spell && speech_command(WORDS_SAY, spell, line)) send_command(line);
            break;
        }
        case PATHS: {
            unsigned direction = path_options[selected];
            send_command(direction == shore_swim_direction(room_object) ? "enter lake" : path_commands[direction]);
            break;
        }
        case RETURN_CONFIRM:
            if (selected) screen = LAUNCHER;
            else back_out();
            break;
        case RESTORE_CONFIRM:
            if (selected) restore_saved_game();
            else back_out();
            break;
        default: break;
    }
}

static bool update(uint16_t pressed) {
    Screen before = screen;
    unsigned old_controls_tab = controls_tab, old_award_chapter = award_chapter;
    unsigned row = selected, old_page = page, old_log_page = transcript_page;
    unsigned old_room_text_page = room_text_page;
    unsigned old_hint_step = hint_step, old_hint_offset = hint_offset;
    unsigned old_key = key_cursor, old_letter = letter_cursor, old_word = word_cursor;
    unsigned old_spoken_count = spoken_count;
    bool old_word_delete = word_delete_focused;
    unsigned old_focus = focus, old_map_node = world_selected;
    unsigned old_dial_cursor = dial_cursor;
    unsigned old_dial_digit = before == DIAL ? digits[dial_cursor] : 0;
    bool command_had_text = before == COMMAND && command[0];
    bool save_or_restore = (pressed & KEY_A) &&
        ((before == PAUSE && (row == 2 || (row == 3 && pause_has_save && has_progress))) ||
         (before == RESTORE_CONFIRM && row == 1) ||
         (before == FINISHED_MENU && row == 1) || (before == SLOT && row == 0));

    handle_input(pressed);
    if (save_or_restore) return true;
    if (!busy && before != screen && (pressed & KEY_B)) {
        audio_play_ui_cue(AUDIO_CUE_BACK);
        return true;
    }
    if (busy && (pressed & KEY_START) && (before == COMMAND || before == LETTERS || before == WORDS)) {
        audio_play_ui_cue(AUDIO_CUE_SEND);
        return true;
    }
    if ((screen == PAUSE && before != PAUSE && (pressed & KEY_START)) ||
        (before == EXPLORE && screen == BAG) ||
        (before == PAUSE && (screen == MAP || screen == HINT_HOME)) ||
        (before == LAUNCHER && screen == TRILOGY_ACHIEVEMENTS) ||
        (before == ROOM_ACTIONS && (screen == PATHS || screen == NEARBY))) {
        audio_play_ui_cue(AUDIO_CUE_PANEL);
        return true;
    }
    if (busy || before != screen) return false;
    if ((screen == PAUSE && row != selected && (pressed & (KEY_L | KEY_R))) ||
        (screen == CONTROLS && old_controls_tab != controls_tab) ||
        (screen == ACHIEVEMENTS && award_chapter != old_award_chapter)) {
        audio_play_ui_cue(AUDIO_CUE_PAGE);
        return true;
    }
    if ((screen == EXPLORE && old_focus != focus && (pressed & (KEY_L | KEY_R))) ||
        (screen == MAP && old_map_node != world_selected &&
         (pressed & (KEY_UP | KEY_DOWN | KEY_LEFT | KEY_RIGHT | KEY_L | KEY_R)))) {
        audio_play_ui_cue(AUDIO_CUE_MOVE);
        return true;
    }
    if (screen == WORDS && (pressed & (KEY_L | KEY_R)) && old_word / WORD_PAGE != word_cursor / WORD_PAGE) {
        audio_play_ui_cue(AUDIO_CUE_PAGE);
        return true;
    }
    bool picker_moved = (pressed & (KEY_UP | KEY_DOWN | KEY_LEFT | KEY_RIGHT)) &&
        ((screen == COMMAND && key_cursor != old_key) ||
         (screen == LETTERS && (letter_cursor != old_letter || old_word_delete != word_delete_focused)) ||
         (screen == WORDS && (word_cursor != old_word || old_word_delete != word_delete_focused)) ||
         (screen == DIAL && (dial_cursor != old_dial_cursor || digits[dial_cursor] != old_dial_digit)));
    bool word_erased = (screen == LETTERS || screen == WORDS) && spoken_count < old_spoken_count;
    bool word_delete_pressed = (screen == LETTERS || screen == WORDS) && old_word_delete && (pressed & KEY_A);
    bool keyboard_erase = screen == COMMAND &&
        !(pressed & (KEY_START | KEY_B | DPAD_KEYS)) &&
        ((pressed & KEY_SELECT) || ((pressed & (KEY_A | KEY_R)) == KEY_A && old_key == KEYBOARD_DELETE));
    if (picker_moved || word_erased || (keyboard_erase && command_had_text))
        audio_play_ui_cue(AUDIO_CUE_MOVE);
    if (picker_moved || word_erased || word_delete_pressed || keyboard_erase) return true;
    if (screen == HINTS && hint_step > old_hint_step) {
        audio_play_ui_cue(AUDIO_CUE_HINT);
        return true;
    }
    if (screen == EXPLORE && show_room_text && pressed == KEY_B) {
        audio_play_ui_cue(AUDIO_CUE_BACK);
        return true;
    }
    if (((screen == EXPLORE || screen == TEXT_REVIEW || screen == FINISHED) && page != old_page) ||
        (screen == EXPLORE && show_room_text && room_text_page != old_room_text_page) ||
        (screen == STORY_LOG && transcript_page != old_log_page) ||
        (screen == HINTS && (hint_step != old_hint_step || hint_offset != old_hint_offset))) {
        audio_play_ui_cue(AUDIO_CUE_PAGE);
        return true;
    }
    return (pressed & KEY_A) && (screen == HINTS || screen == TEXT_REVIEW);
}

static unsigned scene_animation_stage(void) {
    if (chapter == 2 && room_object == ZORK3_TREASURY && successful_ending) {
        const char *twins = text_find(response, "two identical mages");
        const char *dissolve = text_find(response, "your counterpart dissolves into a mist and disappears");
        unsigned first = page_offsets[page];
        unsigned end = page + 1 < page_count ? page_offsets[page + 1] : response_size;
        unsigned twin_at = twins ? (unsigned)(twins - response) : response_size;
        unsigned dissolve_at = dissolve ? (unsigned)(dissolve - response) : response_size;
        if (twins && twin_at >= first && twin_at < end) return 1;
        if (dissolve && dissolve_at < first) return 2;
        if (twins && twin_at < first && (!dissolve || dissolve_at >= end)) return 1;
        if (dissolve && dissolve_at < end) return 2;
        return 0;
    }
    if (chapter != 1 || room_object != ZORK2_LANDING) return 0;
    const char *cue = "flare and disappear";
    unsigned end = page + 1 < page_count ? page_offsets[page + 1] : response_size;
    for (unsigned i = 0; i < response_size; i++) {
        unsigned j = 0;
        while (cue[j] && i + j < response_size && response[i + j] == cue[j]) j++;
        if (!cue[j]) return i >= end ? 0 : i >= page_offsets[page] ? 1 : 2;
    }
    // A restored final snapshot has no narrated transition left to replay.
    return 2;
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
    entry->chapter = (uint8_t)chapter;
    entry->carried = menu_filter_key.carried;
    entry->room = menu_filter_key.room;
    entry->object = (uint16_t)menu_filter_key.id;
    entry->count = (uint8_t)count;
    for (unsigned i = 0; i < count; i++) entry->actions[i] = filtered[i];
    primary_menu_recent = slot;
}

static uint16_t repeat_dpad(uint16_t held) {
    static uint16_t direction;
    static Screen origin;
    static unsigned countdown;
    uint16_t next = held & (KEY_UP | KEY_DOWN | KEY_LEFT | KEY_RIGHT);
    if (next != direction) {
        direction = next;
        origin = screen;
        countdown = DPAD_REPEAT_DELAY;
        return 0;
    }
    if (screen != origin) {
        origin = screen;
        countdown = DPAD_REPEAT_DELAY;
    }
    if (!countdown || !direction || (direction & (direction - 1))) return 0;
    unsigned shown_pages = screen == EXPLORE && show_room_text ? room_text_pages : page_count;
    bool paging = (screen == EXPLORE || screen == TEXT_REVIEW || screen == FINISHED) &&
                  shown_pages > 1 && (direction & (KEY_LEFT | KEY_RIGHT));
    if (screen == STORY_LOG && transcript_page_count() > 1 &&
        (direction & (KEY_LEFT | KEY_RIGHT))) paging = true;
    if (screen == HINTS && (direction & (KEY_LEFT | KEY_RIGHT)) &&
        (hint_offset || next_hint_page(hint_text(), 0) != 0)) paging = true;
    if (screen == ACHIEVEMENTS) paging = (direction & (KEY_UP | KEY_DOWN)) != 0;
    if (!paging && !list_count() && screen != LAUNCHER && screen != FINISHED_MENU &&
        screen != MAP && screen != COMMAND && screen != LETTERS &&
        screen != WORDS && screen != DIAL) return 0;
    if (--countdown) return 0;
    countdown = DPAD_REPEAT_INTERVAL;
    return direction;
}

// Target 30 ms per batch. An individual step can overrun the timer.
enum { MENU_FILTER_BUDGET_TICKS = 492, MENU_FILTER_MAX_STEPS = 128 };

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

    bool changed = screen == VERBS && refresh_filter_menu();
    if (done) {
        menu_filter_running = false;
        menu_filter_armed = false;
        if (screen != VERBS && !menu_prefill) primary_menu_refresh_needed = true;
        menu_prefill = false;
        remember_primary_menu();
        if (screen == VERBS)
            selected = selected < action_count ? selected :
                       (action_count ? action_count - 1 : 0);
#ifdef PROFILE
        menu_profile.offers = primary_menu_cache[primary_menu_recent].count;
        menu_profile.cache_hit = 0;
        menu_profile.builds++;
#endif
    }
    return changed || (done && screen == VERBS);
}

static bool step_primary_menu_filter(void) {
    return run_menu_filter(MENU_FILTER_BUDGET_TICKS);
}

// While the player reads the room or a list of objects, work out the action
// menus they might open next. Batches are short so animation and input keep up,
// and wait for a pause so that moving quickly costs nothing.
enum { MENU_PREFILL_BUDGET_TICKS = 131, MENU_PREFILL_DELAY = 8 };

static bool menu_prefill_screen(void) {
    return screen == EXPLORE || screen == NEARBY || screen == BAG;
}

// The object whose menu A would open now, or 0.
static unsigned highlighted_object(void) {
    if (screen == EXPLORE) return focus < nearby.count ? nearby.id[focus] : 0;
    if (screen == NEARBY) return selected < nearby.count ? nearby.id[selected] : 0;
    if (screen == BAG) return selected < carried.count ? carried.id[selected] : 0;
    return 0;
}

static bool object_is_carried(unsigned object) {
    return z_parent(object) == chapters[chapter].player;
}

// Ready, or better left until the player asks for it.
static bool skip_menu_prefill(unsigned object) {
    Action list[MAX_ACTIONS];
    bool is_carried = object_is_carried(object);
    return cached_primary_menu(object, is_carried) || story_actions_block(chapter, object, is_carried) ||
           story_verified_primary_menu(chapter, object, is_carried, list);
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
    for (unsigned i = 0; i < nearby.count; i++)
        if (!skip_menu_prefill(nearby.id[i])) return nearby.id[i];
    for (unsigned i = 0; i < carried.count; i++)
        if (!skip_menu_prefill(carried.id[i])) return carried.id[i];
    return 0;
}

// Returns whether it did any work. Call once per idle frame.
static bool prefill_menus(void) {
#ifdef PROFILE
    menu_prefill_finished = true; // Time menus worked out on demand.
#endif
    if (busy || !menu_prefill_screen() || menu_prefill_finished) return false;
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
static void menu_prefill_before_input(uint16_t pressed) {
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

static AudioTrack current_audio_track(void) {
    if (screen == LAUNCHER || screen == SLOT || title_achievement_screen(screen)) return AUDIO_TITLE;
    if (screen == FINISHED || screen == FINISHED_MENU) return AUDIO_SILENCE;
    if (chapter == 0 && zork1_barrow_finished()) return AUDIO_SILENCE;
    if (chapter == 0 && room_object == ZORK1_LOUD_ROOM) {
        // Zork I LOUD-FLAG, GATES-OPEN, and LOW-TIDE match LOUD-ROOM-FCN.
        bool quiet = z_global(ZORK1_LOUD_ROOM_QUIET) || (!z_global(ZORK1_SLUICES_OPEN) &&
            z_global(ZORK1_RESERVOIR_DRAINED));
        return quiet ? AUDIO_SILENCE : AUDIO_LOUD_ROOM_ROAR;
    }
    if (dark) return AUDIO_OMINOUS;
    if (chapter == 0 && (room_object == ZORK1_RESERVOIR || room_object == ZORK1_RESERVOIR_SOUTH ||
        room_object == ZORK1_RESERVOIR_NORTH) &&
        z_global(ZORK1_RESERVOIR_DRAINED)) return AUDIO_CAVE; // The reservoir is drained.
    if (chapter >= CHAPTERS || !room_object || room_object >= 256) return AUDIO_SILENCE;
    if (chapter == 0 && zork1_encounter_active(room_object)) return AUDIO_ENCOUNTER;
    if (chapter == 1 && ((room_object == ZORK2_POOL_ROOM && z_parent(ZORK2_POOL_OF_TEARS) != ZORK2_POOL_ROOM) ||
        (room_object == ZORK2_AQUARIUM_ROOM && z_parent(ZORK2_SERPENT) != ZORK2_AQUARIUM)))
        return AUDIO_CAVE; // Both rooms can lose their visible water.
    // The balloon can share a room with the player while grounded or moored.
    if (chapter == 1 && z_parent(chapters[chapter].player) == ZORK2_BALLOON &&
        balloon_flight_room(room_object))
        return AUDIO_BALLOON;
    uint8_t track = room_music[chapter][room_object];
    return track ? (AudioTrack)track : AUDIO_CAVE;
}

static void init_audio(void) {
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
        in_turn = busy;
        bool fresh_input = pressed != 0;
        previous = held_keys;
        uint16_t repeated = repeat_dpad(held_keys);
        if (!pressed) pressed = repeated;
        bool animated = !busy && (screen == EXPLORE || screen == FINISHED) &&
                        room_visuals_animate(chapter, room_object, scene_animation_stage());
        bool filtering = story_menu_filter_active() && !menu_prefill;
        if (!busy && !pressed && !animated && !filtering && !notice_expired) {
            if (!held_keys) prefill_menus();
            continue;
        }
        if (pressed) menu_prefill_before_input(pressed);
        bool redraw = busy || pressed || animated || notice_expired;
        Screen before = screen;
        unsigned previous_selection = selected;
        unsigned previous_chapter = chapter;
        bool accepted_input = !busy && fresh_input;
        bool feedback = false;
        if (!busy) {
            if (!fresh_input && repeated) handle_input(repeated);
            else feedback = update(pressed);
        }
        if (busy) {
            in_turn = true;
            complete_turn();
        }
        if (!busy) {
            audio_set_track(current_audio_track());
            bool menu_moved = before == screen &&
                ((screen == LAUNCHER && chapter != previous_chapter) ||
                 (screen != EXPLORE && selected != previous_selection));
            if (accepted_input && !feedback && (pressed & (KEY_A | KEY_B))) audio_confirm();
            else if (accepted_input && !feedback && (pressed & (KEY_UP | KEY_DOWN | KEY_LEFT | KEY_RIGHT)) &&
                     (before != screen || menu_moved)) audio_move();
        }
        // A press that did not open the prepared menu leaves nothing behind.
        if (menu_prefill && !menu_prefill_screen()) cancel_menu_filter();
        bool drawer_changed = !menu_prefill && step_primary_menu_filter();
        if (redraw) render();
        else if (drawer_changed) draw_drawer();
        else {
            // The display is unchanged. Let the next batch start after the
            // next input poll without waiting for another VBlank.
            continue_filter = screen == VERBS && menu_filter_running && !held_keys;
            continue;
        }
        present();
    }
}
