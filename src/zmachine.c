#include "zmachine.h"
#include "difficulty.h"
#if defined(__aarch64__) || (defined(__x86_64__) && !defined(_WIN32))
#include <setjmp.h>
#endif
#ifdef PROFILE
#include "video.h"
uint16_t z_profile_tokenize_ticks;
uint16_t z_profile_hash_ticks;
uint16_t z_profile_restore_ticks;
// Story execution time in 65.536 kHz ticks and the instructions it ran.
uint32_t z_profile_vm_ticks, z_profile_vm_instructions;
#endif
#ifdef PROFILE_TRACE
uint16_t z_profile_slow_pc, z_profile_slow_ticks;
uint8_t z_profile_slow_opcode;
#endif

// Only the story bytes below high memory (the dynamic area and the static
// tables) are copied to RAM. Routines and strings are read from the original
// image, which on the GBA is the cartridge. Build with Z_STORY_IN_RAM to copy
// the whole story instead, for timing comparisons. z_start rejects a story that
// does not fit, so a new story file fails loudly in the tests.
#ifdef Z_STORY_IN_RAM
enum { Z_RAM_MAX = 92528 };  // Zork II release 63, the largest story, is 92,524 bytes.
#else
enum { Z_RAM_MAX = 19968 };  // Zork III release 25 has the highest high memory, at 19,962.
#endif
enum { MAX_STREAMS = 8 };
static uint8_t memory[Z_RAM_MAX] __attribute__((aligned(4)));
static const uint8_t *original;
static size_t original_size, ram_size;

static size_t story_ram_size(const uint8_t *story, size_t size) {
#ifdef Z_STORY_IN_RAM
    (void)story;
    return size;
#else
    (void)size;
    return (size_t)story[4] << 8 | story[5]; // high memory base
#endif
}
static unsigned story_generation;
static const ZPlatform *platform;
static unsigned objects;
static bool screen_enabled;
static uint16_t streams[MAX_STREAMS];
static unsigned depth;
// Shared scratch for a saved game being restored and for z_probe's rewind point;
// the two never overlap.
static uint8_t scratch_dynamic[Z_DYNAMIC_MAX] __attribute__((aligned(4)));
static uint8_t scratch_stack[Z_STACK_WORDS * 2];
static ZResume probe_batch_state;
static bool probe_batch_active;
static ZResume player_prompt;
static bool player_prompt_saved, player_command_guarded;

typedef struct {
    bool active, answered, action_done, normalize, normalize_done;
    bool effect_ready, working_valid;
    ZResume state, working_state;
    char *reply;
    size_t capacity, captured_size;
    unsigned budget, remaining;
    ZProbeEffect effect;
} ZProbeSession;
static ZProbeSession probe_session;
// While a menu filter runs a batch of steps inside one frame, keep the probe's
// working state live instead of copying it out and restoring the base state
// after every chunk. The batch flushes once before the frame renders.
static bool probe_hot, probe_live;
static char *probe_reply;
static size_t probe_size, probe_capacity;
static bool probe_silent;

// These aligned accesses intentionally read or write objects of other types.
typedef uint32_t AliasWord __attribute__((may_alias));

void *memset(void *dst, int value, size_t count) {
    unsigned char *bytes = dst;
    unsigned char byte = (unsigned char)value;
    uint32_t word = (uint32_t)byte * 0x01010101u;
    if (((size_t)bytes & 3u) == 0) {
        AliasWord *out = (AliasWord *)bytes;
        while (count >= 4) { *out++ = word; count -= 4; }
        bytes = (unsigned char *)out;
    }
    while (count--) *bytes++ = byte;
    return dst;
}

void *memcpy(void *dst, const void *src, size_t count) {
    unsigned char *out = dst;
    const unsigned char *in = src;
    if ((((size_t)out | (size_t)in) & 3u) == 0) {
        AliasWord *fast_out = (AliasWord *)out;
        const AliasWord *fast_in = (const AliasWord *)in;
        while (count >= 4) { *fast_out++ = *fast_in++; count -= 4; }
        out = (unsigned char *)fast_out;
        in = (const unsigned char *)fast_in;
    }
    while (count--) *out++ = *in++;
    return dst;
}

static uint16_t read_word(const uint8_t *p) { return (uint16_t)(p[0] << 8 | p[1]); }
static void write_word(uint8_t *p, unsigned word) { p[0] = word >> 8; p[1] = word; }

static void copy_dynamic_memory(uint8_t *dest, const uint8_t *source, unsigned size) {
#if defined(__arm__) && !defined(VISUAL_QA)
    if (size >= 4 && (((uintptr_t)dest | (uintptr_t)source) & 3u) == 0) {
        // Leave IRQ service points between DMA3 transfers.
        while (size >= 4) {
            unsigned aligned_size = size < 2048 ? size & ~3u : 2048;
            // Rendering also uses DMA3. Both transfers finish before returning,
            // so the interpreter can safely use it between draws.
            volatile uint32_t *dma = (volatile uint32_t *)0x040000D4;
            dma[0] = (uint32_t)(uintptr_t)source;
            dma[1] = (uint32_t)(uintptr_t)dest;
            __asm__ volatile("" ::: "memory");
            dma[2] = 0x84000000u | (aligned_size / 4);
            __asm__ volatile("nop\n\tnop" ::: "memory");
            while (dma[2] & 0x80000000u) {}
            __asm__ volatile("" ::: "memory");
            dest += aligned_size;
            source += aligned_size;
            size -= aligned_size;
        }
    }
#endif
    if (size) memcpy(dest, source, size);
}

/* Z-machine arithmetic is on 16-bit operands. The GBA has no hardware divide. */
static unsigned divide_word(unsigned numerator, unsigned denominator, unsigned *remainder) {
    unsigned quotient = 0;
    for (unsigned bit = 1u << 15; bit; bit >>= 1) {
        unsigned shifted = denominator * bit;
        if (numerator >= shifted) {
            numerator -= shifted;
            quotient |= bit;
        }
    }
    *remainder = numerator;
    return quotient;
}

static unsigned port_unsigned_remainder(unsigned n, unsigned d) {
    unsigned remainder;
    divide_word(n, d, &remainder);
    return remainder;
}

static int port_signed_divide(int16_t n, int16_t d, bool mod) {
    unsigned remainder;
    unsigned result = divide_word(n < 0 ? -n : n, d < 0 ? -d : d, &remainder);
    if (mod) return n < 0 ? -(int)remainder : (int)remainder;
    return (n < 0) != (d < 0) ? -(int)result : (int)result;
}

static void port_print_number(int value);
static bool port_probe_discards_screen_text(void);
static bool port_print_missing_object(unsigned address);
static uint32_t port_entropy(void);
static void port_screen_enabled(bool enabled);
static void port_open_stream(uint16_t address);
static void port_close_stream(void);
static void port_restart(void);
static bool port_save(void);
static bool port_restore(void);

#ifdef Z_MEMORY_AUDIT
// Counts how the interpreter reads story memory, split at the start of static
// memory: everything below it changes during play, everything above never does.
static ZMemoryAudit memory_audit;
static uint16_t audit_static_start, audit_high_start;
#define Z_AUDIT_TABLE(offset) \
    ((offset) < audit_static_start ? memory_audit.table_dynamic++ : \
     (offset) < audit_high_start ? memory_audit.table_static++ : memory_audit.table_high++)
#define Z_AUDIT_TEXT_WORD() (memory_audit.text_words++)
#endif

#include "../vendor/mojozork/mojozork.c"

static ZMachineState vm;

// Incremental action probes need a private copy of the in-flight interpreter
// state. Keep it in IWRAM so each probe chunk can restore the live story before
// the frame is rendered, without consuming more of the nearly full EWRAM.
#if defined(__arm__) && !defined(__aarch64__)
#define Z_PROBE_WORK_SECTION __attribute__((section(".iwram")))
#else
#define Z_PROBE_WORK_SECTION
#endif
typedef struct {
    ZMachineState machine;
    uint16_t streams[MAX_STREAMS];
    unsigned depth;
    bool screen_enabled;
} ZProbeWorkingRuntime;
static ZProbeWorkingRuntime probe_work_runtime Z_PROBE_WORK_SECTION;
static uint8_t probe_work_dynamic[Z_DYNAMIC_MAX] Z_PROBE_WORK_SECTION __attribute__((aligned(4)));

static const char *probe_last_line;
static char probe_line_copy[256];
static void set_probe_line(const char *line) {
    size_t i = 0;
    if (!line) { probe_last_line = NULL; return; }
    while (line[i] && i + 1 < sizeof(probe_line_copy)) {
        probe_line_copy[i] = line[i];
        i++;
    }
    probe_line_copy[i] = 0;
    probe_last_line = probe_line_copy;
}
const char *z_probe_last_line(void) { return probe_last_line; }

// A probe runs story code speculatively, so a story bug triggered by a probe
// must not end the game. While a probe is active, fatal() unwinds back into
// z_probe(), which rewinds the interpreter and reports the probe as unsuccessful.
// The GBA build is freestanding, so save its ARM7 callee-preserved context in
// assembly. Host builds use libc's jump buffer instead of ABI-specific naked
// functions, which GCC does not support consistently across host targets.
#if defined(__arm__) && !defined(__aarch64__)
typedef struct { uint32_t r[10]; } ProbeJump; // r4-r11, sp, lr
static ProbeJump probe_jump;
static bool probe_guarded;

__attribute__((naked, noinline, returns_twice))
static int probe_setjmp(ProbeJump *j __attribute__((unused))) {
    __asm__ volatile(
        "stmia r0, {r4-r11}\n\t"
        "str sp, [r0, #32]\n\t"
        "str lr, [r0, #36]\n\t"
        "mov r0, #0\n\t"
        "bx lr\n\t");
}

__attribute__((naked, noinline, noreturn))
static void probe_longjmp(ProbeJump *j __attribute__((unused))) {
    __asm__ volatile(
        "ldmia r0, {r4-r11}\n\t"
        "ldr sp, [r0, #32]\n\t"
        "ldr lr, [r0, #36]\n\t"
        "mov r0, #1\n\t"
        "bx lr\n\t");
}
#elif defined(__aarch64__) || (defined(__x86_64__) && !defined(_WIN32))
// Keep setjmp at the call site so it saves the correct caller frame.
typedef jmp_buf ProbeJump;
static ProbeJump probe_jump;
static bool probe_guarded;
#define probe_setjmp(j) setjmp(*(j))
#define probe_longjmp(j) longjmp(*(j), 1)
#else
#error "Probe fatal recovery is not implemented for this ABI"
#endif

static void fatal(const char *reason, ...) __attribute__((noreturn));
static void fatal(const char *reason, ...) {
    unsigned pc = GState->logical_pc;
#if defined(__aarch64__) || defined(__arm__) || (defined(__x86_64__) && !defined(_WIN32))
    if (probe_guarded || (player_command_guarded && player_prompt_saved)) {
        probe_guarded = false;
        player_command_guarded = false;
        probe_longjmp(&probe_jump);
    }
#endif
    platform->fatal(reason, pc, pc < original_size ? vm.rom[pc] : 0);
    for (;;) {}
}

static void output(const char *text, size_t size) {
    if (depth) {
        unsigned address = streams[depth - 1];
        unsigned used = read_word(memory + address);
        if (address + 2u + used + size > vm.header.staticmem_addr) fatal("String stream overrun");
        for (size_t i = 0; i < size; i++) memory[address + 2u + used + i] = text[i] == '\n' ? 13 : text[i];
        write_word(memory + address, used + size);
    } else if (screen_enabled && !vm.current_window) {
        if (!probe_reply) platform->text(text, size);
        else for (size_t i = 0; i < size && probe_size < probe_capacity; i++) probe_reply[probe_size++] = text[i];
    }
}

static bool port_probe_discards_screen_text(void) {
    // Stream 3 writes to story memory, even while screen output is suppressed.
    return probe_session.active && !depth &&
           (probe_silent || probe_size >= probe_capacity ||
            !screen_enabled || vm.current_window);
}

static bool port_print_missing_object(unsigned address) {
    // Release 119's bare SWIM can print the absent direct object in its refusal.
    static const char serial[] = "880429";
    if (read_word(original + 2) != 119 || address != 0x8f88) return false;
    for (unsigned i = 0; i < sizeof(serial) - 1; i++)
        if (original[18 + i] != serial[i]) return false;
    output("dungeon", 7);
    return true;
}

static void port_print_number(int value) {
    char digits[7];
    unsigned offset = sizeof(digits), n = value < 0 ? -value : value;
    do {
        unsigned remainder;
        n = divide_word(n, 10, &remainder);
        digits[--offset] = '0' + remainder;
    } while (n);
    if (value < 0) digits[--offset] = '-';
    output(digits + offset, sizeof(digits) - offset);
}

static uint32_t port_entropy(void) { return platform->entropy(); }
static void port_screen_enabled(bool enabled) { screen_enabled = enabled; }
static void port_open_stream(uint16_t address) {
    if (depth == MAX_STREAMS || address + 2u > vm.header.staticmem_addr) fatal("Invalid string stream");
    streams[depth++] = address;
    write_word(memory + address, 0);
}
static void port_close_stream(void) { if (depth) depth--; }
static bool port_save(void) {
    bool saved = platform->save && platform->save();
    if (saved) player_prompt_saved = false;
    return saved;
}
static bool port_restore(void) { return platform->restore && platform->restore(); }

typedef struct {
    uint16_t release, checksum;
    uint16_t take_limit, take_fumble, clock_tick;
    uint16_t lantern_timer, hazard_timer[2];
    uint16_t lantern_clock_entry, air_clock_entry;
    uint32_t combat;
    uint8_t winner_global, player, lamp_table_global;
    uint16_t candle_timer, match_timer;
    uint32_t death_scatter, death_lamp_return;
} StoryDifficulty;

// Addresses in the three bundled story images. The take checks are in ITAKE;
// the tick lookup is in CLOCKER. Timer values are packed routine addresses.
// death_scatter is JIGS-UP's call to the routine that strews your belongings;
// Zork III's JIGS-UP also sends the lamp back to the Endless Stair first.
static const StoryDifficulty story_difficulty[] = {
    // I: lantern, maintenance flood, river current, VILLAIN-BLOW result; I-CANDLES, I-MATCH.
    {119, 0xbf44, 0x9955, 0x9999, 0x567f, 0x7316, {0x6386, 0x789b}, 0x2448, 0, 0x10316, 130, 44, 58,
     0x732b, 0x7307, 0x10fe2, 0},
    // II: lantern, gas cage, ledge collapse, Wizard spell chance; match.
    {63, 0x4492, 0x9b65, 0x9ba7, 0x562b, 0x6d26, {0x6152, 0x5608}, 0x250f, 0, 0x1191f, 134, 40, 60,
     0, 0x6cb4, 0x12433, 0},
    // III: lantern, lake dive, pine wall, shadow's heavy wound chance.
    {25, 0xf645, 0x989a, 0x98de, 0x4ef7, 0x4f77, {0x8a11, 0x5f3d}, 0x221a, 0x2208, 0xfc3f, 167, 35, 72,
     0, 0, 0x0dcc1, 0x0dca0},
};
static const StoryDifficulty *difficulty_story Z_PROBE_WORK_SECTION;
static unsigned difficulty_options Z_PROBE_WORK_SECTION;

// A clock entry holds an enabled word, signed tick count, then packed routine.
static unsigned clock_turns_remaining(unsigned entry, unsigned routine, bool require_enabled) {
    if (!entry || entry + 2 > vm.header.staticmem_addr || read_word(memory + entry) != routine ||
        (require_enabled && !read_word(memory + entry - 4)))
        return 0;
    unsigned ticks = read_word(memory + entry - 2);
    return ticks <= INT16_MAX ? ticks : 0;
}

bool z_lantern_has_fuel(void) {
    // The lantern schedules several warnings before it finally goes out.
    return difficulty_story &&
           clock_turns_remaining(difficulty_story->lantern_clock_entry,
                                 difficulty_story->lantern_timer, false) != 0;
}

// A light that burns down in stages: a clock entry counts down to the next
// stage, and a table of {ticks, message} pairs ending at 0 lists the stages
// after it. The table global points at the next pair.
static unsigned staged_light_turns(unsigned clock_entry, unsigned timer, unsigned table_global) {
    unsigned turns = clock_turns_remaining(clock_entry, timer, false);
    if (!turns) return 0;
    // The stage tables are constant, and some sit above high memory, so read
    // them through the interpreter's view of the whole story.
    for (unsigned entry = z_global(table_global);
         entry + 2 <= original_size && read_word(story_read_ptr(entry)) &&
         read_word(story_read_ptr(entry)) <= INT16_MAX;
         entry += 4)
        turns += read_word(story_read_ptr(entry));
    return turns;
}

unsigned z_lantern_turns_remaining(void) {
    return difficulty_story ? staged_light_turns(difficulty_story->lantern_clock_entry,
                                                 difficulty_story->lantern_timer,
                                                 difficulty_story->lamp_table_global) : 0;
}

unsigned z_candle_turns_remaining(void) {
    // Only Zork I has candles: I-CANDLES and CANDLE-TABLE.
    enum { CANDLE_CLOCK = 0x244e, CANDLE_TIMER = 0x732b, CANDLE_TABLE = 106 };
    return difficulty_story == &story_difficulty[0] ? staged_light_turns(CANDLE_CLOCK, CANDLE_TIMER, CANDLE_TABLE) : 0;
}

unsigned z_matches_remaining(void) {
    // MATCH-COUNT refuses to light the last one, so a fresh book of 6 lights 5.
    enum { ZORK1_MATCH_COUNT = 77, ZORK2_MATCH_COUNT = 79 };
    unsigned count = difficulty_story == &story_difficulty[0] ? z_global(ZORK1_MATCH_COUNT) :
                     difficulty_story == &story_difficulty[1] ? z_global(ZORK2_MATCH_COUNT) : 0;
    return count ? count - 1 : 0;
}

bool z_zork1_player_is_ghost(void) {
    enum { DEAD = 96 };
    return difficulty_story == &story_difficulty[0] && z_global(DEAD) != 0;
}

bool z_player_can_see_in_darkness(void) {
    // Zork II's Fluoresce spell sets ALWAYS-LIT for the rest of the game.
    enum { ALWAYS_LIT = 26 };
    return z_zork1_player_is_ghost() ||
           (difficulty_story == &story_difficulty[1] && z_global(ALWAYS_LIT));
}

bool z_treasure_room_thief_attack(void) {
    // Zork I release 119 summons the Thief on entry while I-THIEF is
    // enabled and the player is alive. This clock runs indefinitely.
    enum { THIEF_CLOCK = 0x2454, THIEF_TIMER = 0x8481 };
    return difficulty_story == &story_difficulty[0] && !z_zork1_player_is_ghost() &&
           read_word(memory + THIEF_CLOCK) == THIEF_TIMER &&
           read_word(memory + THIEF_CLOCK - 4) == 1;
}

unsigned z_lake_air_turns_remaining(void) {
    return difficulty_story
        ? clock_turns_remaining(difficulty_story->air_clock_entry, difficulty_story->hazard_timer[0], true)
        : 0;
}

unsigned z_guardian_protection_turns_remaining(void) {
    // Zork III release 25 checks invisibility before ticking the potion clock.
    enum { INVISIBLE = 20, POTION_CLOCK = 0x219c, POTION_TIMER = 0x91d5 };
    return difficulty_story == &story_difficulty[2] && z_global(INVISIBLE)
        ? clock_turns_remaining(POTION_CLOCK, POTION_TIMER, true) : 0;
}

bool z_lake_roc_pending(void) {
    // The attack clock also expires while the player is underwater.
    enum { ROC_CLOCK = 0x21fc, ROC_TIMER = 0x8b26 };
    return difficulty_story == &story_difficulty[2] &&
           clock_turns_remaining(ROC_CLOCK, ROC_TIMER, true) != 0;
}

unsigned z_scenic_vista_turns_remaining(void) {
    enum { VISTA_RETURN_CLOCK = 0x21f6, VISTA_RETURN_TIMER = 0x8bbe };
    return difficulty_story == &story_difficulty[2]
        ? clock_turns_remaining(VISTA_RETURN_CLOCK, VISTA_RETURN_TIMER, true) : 0;
}

unsigned z_dusty_room_collapse_turns_remaining(void) {
    enum { BLAST_ROOM = 50, DUSTY_ROOM = 182, COLLAPSE_CLOCK = 0x24c7, COLLAPSE_TIMER = 0x55c8 };
    return difficulty_story == &story_difficulty[1] && z_global(BLAST_ROOM) == DUSTY_ROOM
        ? clock_turns_remaining(COLLAPSE_CLOCK, COLLAPSE_TIMER, true) : 0;
}

bool z_wide_ledge_collapse_pending(void) {
    enum { LEDGE_CLOCK = 0x24c1 };
    // The Dusty Room collapse starts the ledge's second clock.
    return difficulty_story == &story_difficulty[1] &&
           (z_dusty_room_collapse_turns_remaining() ||
            clock_turns_remaining(LEDGE_CLOCK, difficulty_story->hazard_timer[1], true));
}

enum { JG_SMALL_VARIABLE = 0x23, JG_TWO_VARIABLES = 0x63, TEST_ATTR_VARIABLE_SMALL = 0x4a,
       INSERT_OBJ_VARIABLE_SMALL = 0x4e, LOADW_VARIABLE_SMALL = 0x4f, LOADW_TWO_VARIABLES = 0x6f,
       CALL_VARIABLE = 0xe0 };

static void difficulty_take_jg(void) {
    unsigned pc = vm.logical_pc;
    if ((pc == difficulty_story->take_limit || pc == difficulty_story->take_fumble) &&
        z_global(difficulty_story->winner_global) == difficulty_story->player) {
        if (pc == difficulty_story->take_limit && (difficulty_options & DIFFICULTY_CAPACITY))
            vm.operands[1] += Z_EXTRA_CARRYING_CAPACITY;
        // Preserve the Wizard's FUMBLE spell, which changes the threshold to 3.
        if (pc == difficulty_story->take_fumble && (difficulty_options & DIFFICULTY_PICKUPS) &&
            vm.operands[1] == 7)
            vm.operands[1] = UINT16_MAX >> 1;
    } else if ((difficulty_options & DIFFICULTY_COMBAT) && difficulty_story->release == 63 &&
               pc == difficulty_story->combat) {
        vm.operands[0] >>= 1;
    }
    opcode_jg();
}

static void difficulty_shadow_jg(void) {
    if (vm.logical_pc == difficulty_story->combat) vm.operands[0] = 101;
    opcode_jg();
}

static void difficulty_villain_loadw(void) {
    opcode_loadw();
    if (vm.logical_pc == difficulty_story->combat) {
        enum { KILLED = 3, LIGHT_WOUND = 4, SERIOUS_WOUND = 5 };
        uint8_t *result = varAddress(vm.pc[-1], 0, 1);
        unsigned roll = read_word(result);
        if (roll == KILLED) write_word(result, SERIOUS_WOUND);
        else if (roll == SERIOUS_WOUND) write_word(result, LIGHT_WOUND);
    }
}

static void difficulty_clock_loadw(void) {
    opcode_loadw();
    if (vm.logical_pc != difficulty_story->clock_tick || !(z_global(2) & 1)) return;
    // A zero tick skips this event for the current turn without mutating its
    // saved countdown. The normal clock and all other events still advance.
    unsigned timer = read_word(memory + vm.operands[0] + 4);
    bool lantern = (difficulty_options & DIFFICULTY_LIGHT) && timer &&
                   (timer == difficulty_story->lantern_timer || timer == difficulty_story->candle_timer ||
                    timer == difficulty_story->match_timer);
    bool hazard = (difficulty_options & DIFFICULTY_HAZARDS) &&
                  (timer == difficulty_story->hazard_timer[0] || timer == difficulty_story->hazard_timer[1]);
    if (lantern || hazard) write_word(varAddress(vm.pc[-1], 0, 1), 0);
}

// Zork I's thief skips anything with SACREDBIT. ROB checks it for each object
// it might move to WHERE, and STEAL-JUNK for each object lying in a room.
enum { ZORK1_ROB_SACRED = 0x10ae6, ZORK1_STEAL_JUNK_SACRED = 0x10a7b,
       ZORK1_THIEF = 164, ZORK1_MATCHBOOK = 17, ZORK1_LIGHTBIT = 31 };

static bool zork1_light_source(unsigned object) {
    const uint8_t *attributes = memory + vm.header.objtab_addr + 62 + 9 * (object - 1);
    return object == ZORK1_MATCHBOOK || (attributes[ZORK1_LIGHTBIT / 8] & (0x80 >> (ZORK1_LIGHTBIT & 7)));
}

static void difficulty_thief_test_attr(void) {
    unsigned pc = vm.logical_pc;
    unsigned object = vm.operands[0];
    if ((pc == ZORK1_STEAL_JUNK_SACRED ||
         (pc == ZORK1_ROB_SACRED && read_word(varAddress(2, 0, 0)) == ZORK1_THIEF)) &&
        object && object <= objects && zork1_light_source(object)) {
        doBranch(1);
        return;
    }
    opcode_test_attr();
}

// Calling routine 0 is a legal no-op that returns false, so the death
// sequence runs as usual but leaves the player's belongings in place.
static void difficulty_death_call(void) {
    if (vm.logical_pc == difficulty_story->death_scatter) vm.operands[0] = 0;
    opcode_call();
}

static void difficulty_death_insert_obj(void) {
    if (vm.logical_pc != difficulty_story->death_lamp_return) opcode_insert_obj();
}

static void install_difficulty_hooks(void) {
    unsigned options = difficulty_story ? difficulty_options : 0;
    unsigned release = difficulty_story ? difficulty_story->release : 0;
    bool combat = (options & DIFFICULTY_COMBAT) != 0;
    bool take = (options & (DIFFICULTY_CAPACITY | DIFFICULTY_PICKUPS)) != 0;
    vm.opcodes[JG_TWO_VARIABLES].fn = take || (combat && release == 63) ? difficulty_take_jg : opcode_jg;
    vm.opcodes[JG_SMALL_VARIABLE].fn = combat && release == 25 ? difficulty_shadow_jg : opcode_jg;
    vm.opcodes[LOADW_TWO_VARIABLES].fn = combat && release == 119 ? difficulty_villain_loadw : opcode_loadw;
    vm.opcodes[LOADW_VARIABLE_SMALL].fn = options & (DIFFICULTY_LIGHT | DIFFICULTY_HAZARDS) ?
                                         difficulty_clock_loadw : opcode_loadw;
    vm.opcodes[TEST_ATTR_VARIABLE_SMALL].fn = (options & DIFFICULTY_THIEF) && release == 119 ?
                                             difficulty_thief_test_attr : opcode_test_attr;
    bool belongings = (options & DIFFICULTY_BELONGINGS) != 0;
    vm.opcodes[CALL_VARIABLE].fn = belongings ? difficulty_death_call : opcode_call;
    vm.opcodes[INSERT_OBJ_VARIABLE_SMALL].fn = belongings && difficulty_story->death_lamp_return ?
                                               difficulty_death_insert_obj : opcode_insert_obj;
}

void z_set_difficulty(unsigned options) {
    difficulty_options = options & DIFFICULTY_ALL;
    install_difficulty_hooks();
}

unsigned z_difficulty(void) {
    return difficulty_options;
}

unsigned z_carrying_capacity_bonus(void) {
    return difficulty_story && (difficulty_options & DIFFICULTY_CAPACITY) ? Z_EXTRA_CARRYING_CAPACITY : 0;
}

static void port_restart(void) {
    ram_size = story_ram_size(original, original_size);
    memcpy(memory, original, ram_size);
    random_seed = port_entropy();
#ifdef Z_STORY_IN_RAM
    initStory(memory, ram_size, memory, original_size);
#else
    initStory(memory, ram_size, original, original_size);
#endif
    install_difficulty_hooks();
    screen_enabled = true;
    depth = 0;
    // A captured probe can restart its scratch VM without resetting the port.
    if (!probe_reply) {
        player_prompt_saved = false;
        if (platform->restarted) platform->restarted();
    }
}

void z_start(const uint8_t *story, size_t size, const ZPlatform *io) {
    probe_silent = false;
    GState = &vm;
    platform = io;
    original = story;
    original_size = size;
    difficulty_options = 0;
    difficulty_story = NULL;
    story_generation++;
    if (!story_generation) story_generation = 1;
    dictionary_cache_clear();
    vm.writestr = output;
    vm.die = fatal;
    if (size < 64 || story[0] != 3 || read_word(story + 14) > Z_DYNAMIC_MAX ||
        read_word(story + 26) * 2u > size || read_word(story + 4) > size ||
        read_word(story + 14) > read_word(story + 4) || story_ram_size(story, size) > sizeof(memory))
        fatal("Invalid Zork story file");
    for (unsigned i = 0; i < sizeof story_difficulty / sizeof *story_difficulty; i++) {
        const StoryDifficulty *candidate = &story_difficulty[i];
        if (read_word(story + 2) == candidate->release && read_word(story + 28) == candidate->checksum) {
            difficulty_story = candidate;
            break;
        }
    }
    port_restart();
    unsigned first_property = vm.header.staticmem_addr;
    unsigned table = vm.header.objtab_addr + 62;
    objects = 0;
    for (unsigned row = table; row + 9 <= first_property && objects < 255; row += 9) {
        unsigned prop = read_word(memory + row + 7);
        if (prop < row + 9) break;
        if (prop < first_property) first_property = prop;
        objects++;
    }
}

static ZResult z_run_counted(unsigned budget, unsigned *used) {
    unsigned executed = 0;
#if defined(PROFILE) && !defined(PROFILE_TRACE)
    video_profile_vm_start();
#endif
    while (executed < budget && !vm.waiting_for_line && !vm.quit) {
        if ((size_t)(vm.pc - vm.rom) >= original_size) fatal("Program counter outside story");
#ifdef PROFILE_TRACE
        uint16_t trace_pc = (uint16_t)(vm.pc - vm.rom);
        video_profile_trace_start();
        runInstruction();
        uint16_t trace_ticks = video_profile_trace_read();
        if (trace_ticks > z_profile_slow_ticks) {
            z_profile_slow_ticks = trace_ticks;
            z_profile_slow_pc = trace_pc;
            z_profile_slow_opcode = vm.rom[trace_pc];
        }
#elif defined(Z_MEMORY_AUDIT)
        const uint8_t *before = vm.pc;
        audit_static_start = vm.header.staticmem_addr;
        audit_high_start = read_word(memory + 4);
        runInstruction();
        // Straight-line decoding reads the next bytes in order. Anything else
        // is a jump, call, or return, after which the next fetch is random.
        ptrdiff_t step = vm.pc - before;
        memory_audit.instructions++;
        if (*before == 0xb2 || *before == 0xb3) memory_audit.code_bytes++; // print text counted as text
        else if (step > 0 && step <= 8) memory_audit.code_bytes += (unsigned)step;
        else memory_audit.code_jumps++;
#else
        runInstruction();
#endif
        executed++;
    }
#if defined(PROFILE) && !defined(PROFILE_TRACE)
    z_profile_vm_ticks += video_profile_vm_read();
    z_profile_vm_instructions += executed;
#endif
    if (used) *used = executed;
    return vm.waiting_for_line ? Z_PROMPT : vm.quit ? Z_ENDED : Z_BUSY;
}

#ifdef Z_MEMORY_AUDIT
ZMemoryAudit z_memory_audit(void) { return memory_audit; }
#endif

ZResult z_run(unsigned budget) {
    return z_run_counted(budget, NULL);
}

unsigned z_input_limit(void) {
    return vm.waiting_for_line && memory[vm.operands[0]] > 1 ? memory[vm.operands[0]] - 1 : 0;
}

bool z_submit(const char *line) {
    probe_silent = false;
    unsigned max = z_input_limit();
    if (!max || !*line) return false;
    unsigned size = 0;
    while (line[size] && size <= max) size++;
    if (size > max || vm.operands[0] + size + 2u > vm.header.staticmem_addr) return false;
    uint8_t *text = memory + vm.operands[0] + 1;
    for (unsigned i = 0; i < size; i++) text[i] = line[i] >= 'A' && line[i] <= 'Z' ? line[i] + ('a' - 'A') : line[i];
    text[size] = 0;
#ifdef PROFILE
    video_profile_token_timer_start();
#endif
    tokenizeUserInput();
#ifdef PROFILE
    uint16_t token_ticks = video_profile_token_timer_read();
    if (token_ticks > z_profile_tokenize_ticks) z_profile_tokenize_ticks = token_ticks;
#endif
    vm.waiting_for_line = vm.step_completed = 0;
    return true;
}

bool z_submit_player_command(const char *line) {
    if (!vm.waiting_for_line) return false;
    player_prompt = z_resume();
    copy_dynamic_memory(scratch_dynamic, memory, vm.header.staticmem_addr);
    memcpy(scratch_stack, vm.stack, player_prompt.sp * 2u);
    player_prompt_saved = z_submit(line);
    return player_prompt_saved;
}

static unsigned submitted_word_count(void) {
    const uint8_t *input = memory + vm.operands[0];
    const uint8_t *parse = memory + vm.operands[1];
    unsigned words = parse[1];
    if (words > 1) {
        const uint8_t *last = parse + 2 + (words - 1) * 4;
        if (last[2] == 1 && input[last[3]] == '.') words--;
    }
    return words;
}

bool z_submitted_room_look(void) {
    if (!player_prompt_saved || submitted_word_count() != 1) return false;
    unsigned verb = read_word(memory + vm.operands[1] + 2);
    // LOOK, L, STARE and GAZE share this verb in all three bundled stories.
    return verb && memory[verb + 4] == 0x41 && memory[verb + 5] == 0xad;
}

unsigned z_submitted_direction_property(void) {
    if (!player_prompt_saved) return 0;
    const uint8_t *token = memory + vm.operands[1] + 2;
    unsigned words = submitted_word_count();
    if (words == 2) {
        unsigned verb = read_word(token);
        // GO, WALK, RUN, STEP and PROCEED share this verb in all three stories.
        if (!verb || memory[verb + 4] != 0x41 || memory[verb + 5] != 0xf7)
            return 0;
        token += 4;
    } else if (words != 1) {
        return 0;
    }

    unsigned direction = read_word(token);
    // Zork's vocabulary marks directions with bit 4. A word that also has a
    // verb meaning can store its exit property in the second payload byte.
    if (!direction || !(memory[direction + 4] & 0x10)) return 0;
    for (unsigned i = 5; i <= 6; i++) {
        unsigned property = memory[direction + i];
        if (property >= 20 && property <= 31) return property;
    }
    return 0;
}

ZResult z_run_player_command(unsigned budget) {
    if (!player_prompt_saved) return z_run(budget);
    if (probe_setjmp(&probe_jump)) {
        player_prompt_saved = false;
        z_load(&player_prompt, scratch_dynamic, scratch_stack);
        return Z_RECOVERED;
    }
    player_command_guarded = true;
    ZResult result = z_run(budget);
    player_command_guarded = false;
    if (result != Z_BUSY) player_prompt_saved = false;
    return result;
}

uint16_t z_global(unsigned number) { return number < 240 ? read_word(memory + vm.header.globals_addr + 2 * number) : 0; }
unsigned z_object_count(void) { return objects; }
static bool valid_object(unsigned id) { return id && id <= objects; }
uint8_t z_parent(unsigned id) { return valid_object(id) ? getObjectPtr(id)[4] : 0; }
uint8_t z_sibling(unsigned id) { return valid_object(id) ? getObjectPtr(id)[5] : 0; }
uint8_t z_child(unsigned id) { return valid_object(id) ? getObjectPtr(id)[6] : 0; }

bool z_attr(unsigned id, unsigned attr) {
    return valid_object(id) && attr < 32 && (getObjectPtr(id)[attr >> 3] & (0x80 >> (attr & 7)));
}

uint32_t z_attr_mask(unsigned id) {
    if (!valid_object(id)) return 0;
    const uint8_t *row = getObjectPtr(id);
    uint32_t mask = (uint32_t)row[0] | (uint32_t)row[1] << 8 |
                    (uint32_t)row[2] << 16 | (uint32_t)row[3] << 24;
    // Reverse the bits within each byte so attribute n occupies bit n.
    mask = (mask & 0x55555555u) << 1 | (mask >> 1 & 0x55555555u);
    mask = (mask & 0x33333333u) << 2 | (mask >> 2 & 0x33333333u);
    return (mask & 0x0f0f0f0fu) << 4 | (mask >> 4 & 0x0f0f0f0fu);
}

size_t z_property(unsigned id, unsigned property, const uint8_t **bytes) {
    uint8_t count = 0;
    *bytes = valid_object(id) ? getObjectProperty(id, property, &count) : NULL;
    return *bytes ? count : 0;
}

void z_name(unsigned id, char *text, size_t capacity) {
    size_t size = capacity ? capacity - 1 : 0;
    if (!capacity) return;
    if (!valid_object(id)) size = 0;
    else {
        const uint8_t *name = getObjectShortName(id);
        if (name[-1]) decode_zscii(name, 0, text, &size);
        else size = 0;
    }
    text[size < capacity ? size : capacity - 1] = 0;
}

static const uint8_t *dictionary(unsigned *stride, unsigned *entries, bool *sorted) {
    const uint8_t *table = memory + vm.header.dict_addr;
    const uint8_t *head = table + 1 + table[0];
    *stride = head[0];
    int count = (int16_t)read_word(head + 1);
    if (sorted) *sorted = count >= 0;
    *entries = count < 0 ? -count : count;
    return head + 3;
}

unsigned z_dictionary_size(void) {
    unsigned stride, entries;
    dictionary(&stride, &entries, NULL);
    return entries;
}

unsigned z_story_generation(void) { return story_generation; }

bool z_dictionary_phrase_known(const char *phrase) {
    unsigned stride, entries;
    bool sorted;
    const uint8_t *words = dictionary(&stride, &entries, &sorted);
    const uint8_t *separators = memory + vm.header.dict_addr;
    unsigned separator_count = *separators++;
    bool any = false;
    while (*phrase) {
        if (*phrase == ' ') {
            phrase++;
            continue;
        }
        const char *start = phrase;
        bool separator = is_dictionary_separator((uint8_t)*phrase, separators, separator_count);
        phrase++;
        if (!separator) {
            while (*phrase && *phrase != ' ' &&
                   !is_dictionary_separator((uint8_t)*phrase, separators, separator_count)) phrase++;
        }
        size_t length = (size_t)(phrase - start);
        if (length >= Z_NAME_MAX) length = Z_NAME_MAX - 1;
        char token[Z_NAME_MAX];
        for (size_t i = 0; i < length; i++) {
            char ch = start[i];
            token[i] = ch >= 'A' && ch <= 'Z' ? ch + ('a' - 'A') : ch;
        }
        token[length] = 0;
        if (!dictionary_word((const uint8_t *)token, (unsigned)length, words, stride,
                             entries, sorted)) return false;
        any = true;
    }
    return any;
}

void z_dictionary_word(unsigned index, char word[Z_WORD_MAX]) {
    unsigned stride, entries;
    const uint8_t *table = dictionary(&stride, &entries, NULL);
    word[0] = 0;
    if (index >= entries || stride < 4) return;
    const uint8_t *entry = table + stride * index;
    if (!(entry[2] & 0x80)) return;
    size_t length = Z_WORD_MAX - 1;
    decode_zscii(entry, 0, word, &length);
    word[length < Z_WORD_MAX ? length : Z_WORD_MAX - 1] = 0;
}

void z_scratch(uint8_t **dynamic, uint8_t **stack) {
    // Restore borrows these buffers and may replace the live story.
    player_prompt_saved = false;
    *dynamic = scratch_dynamic;
    *stack = scratch_stack;
}

void z_probe_batch_begin(void) {
    if (probe_batch_active || !vm.waiting_for_line) return;
    probe_batch_state = z_resume();
    copy_dynamic_memory(scratch_dynamic, memory, vm.header.staticmem_addr);
    memcpy(scratch_stack, vm.stack, probe_batch_state.sp * 2u);
    probe_batch_active = true;
}

void z_probe_batch_end(void) {
    probe_batch_active = false;
}

static void effect_hash_word(ZProbeEffect *effect, uint32_t word) {
    for (unsigned shift = 0; shift < 32; shift += 8) {
        uint8_t byte = (uint8_t)(word >> shift);
        effect->first = (effect->first ^ byte) * 16777619u;
        effect->second ^= byte + 0x9e3779b9u + (effect->second << 6) + (effect->second >> 2);
    }
}

static bool address_in_range(unsigned address, unsigned start, unsigned length) {
    return address >= start && address - start < length;
}

static bool probe_transient_address(unsigned address, const ZResume *state) {
    unsigned dynamic_size = vm.header.staticmem_addr;
    if (state->input < dynamic_size) {
        unsigned input_length = 2u + scratch_dynamic[state->input];
        if (input_length > dynamic_size - state->input) input_length = dynamic_size - state->input;
        if (address_in_range(address, state->input, input_length)) return true;
    }
    if (state->parse < dynamic_size) {
        unsigned parse_length = 2u + (unsigned)scratch_dynamic[state->parse] * 4u;
        if (parse_length > dynamic_size - state->parse) parse_length = dynamic_size - state->parse;
        if (address_in_range(address, state->parse, parse_length)) return true;
    }
    return false;
}

// The stock Zork I release 119 build leaves the parser's current action and
// syntax-table globals in slots 15 and 59. Their values depend on which
// accepted synonym was entered (for example MOVE/PUSH in RUG-FCN), even after
// the follow-up command has refreshed the parser tables. Keep those two
// parser-only words out of the persistent-story fingerprint. Other globals
// remain part of the effect, including all puzzle and clock state.
static bool probe_parser_global(unsigned global) {
    return read_word(memory + 2) == 119 &&
        memory[0x12] == '8' && memory[0x13] == '8' && memory[0x14] == '0' &&
        memory[0x15] == '4' && memory[0x16] == '2' && memory[0x17] == '9' &&
        (global == 15 || global == 59);
}

// The fingerprint only needs bytes that changed from the batch snapshot. Test
// four bytes at a time so the common unchanged word costs no transient-address
// or parser-global work; the changed-byte hash order and values are unchanged.
static void effect_hash_byte(ZProbeEffect *effect, const ZResume *state, unsigned address) {
    if (memory[address] == scratch_dynamic[address]) return;
    if (probe_transient_address(address, state)) return;
    if (address >= vm.header.globals_addr && address - vm.header.globals_addr < 480u &&
        probe_parser_global((address - vm.header.globals_addr) / 2)) return;
    effect_hash_word(effect, address);
    effect_hash_word(effect, memory[address]);
}

static ZProbeEffect probe_effect_after_run(const ZResume *state) {
    ZProbeEffect effect = {2166136261u, 0x9e3779b9u, true};
    unsigned dynamic_size = vm.header.staticmem_addr;
    const AliasWord *live = (const AliasWord *)memory;
    const AliasWord *base = (const AliasWord *)scratch_dynamic;
    unsigned address = 0;
    for (; address + 3 < dynamic_size; address += 4) {
        if (live[address / 4] == base[address / 4]) continue;
        effect_hash_byte(&effect, state, address);
        effect_hash_byte(&effect, state, address + 1);
        effect_hash_byte(&effect, state, address + 2);
        effect_hash_byte(&effect, state, address + 3);
    }
    for (; address < dynamic_size; address++)
        effect_hash_byte(&effect, state, address);
    if (random_seed != state->random) {
        effect_hash_word(&effect, 0xffffffffu);
        effect_hash_word(&effect, random_seed);
    }
    return effect;
}

static bool z_probe_run(const char *line, char *reply, size_t capacity, unsigned budget,
                        bool normalize, ZProbeEffect *effect, unsigned *room,
                        unsigned parent_object, unsigned *parent) {
    probe_silent = false;
    if (effect) *effect = (ZProbeEffect){0, 0, false};
    if (room) *room = 0;
    if (parent) *parent = 0;
    if (!capacity) return false;
    reply[0] = 0;
    if (!vm.waiting_for_line) return false;
    ZResume state = probe_batch_active ? probe_batch_state : z_resume();
    if (!probe_batch_active) {
        copy_dynamic_memory(scratch_dynamic, memory, vm.header.staticmem_addr);
        memcpy(scratch_stack, vm.stack, state.sp * 2u);
    }
    probe_reply = reply;
    probe_size = 0;
    probe_capacity = capacity - 1;
    set_probe_line(line);
    volatile bool answered = false;
#if defined(__aarch64__) || defined(__arm__) || (defined(__x86_64__) && !defined(_WIN32))
    probe_guarded = true;
    if (probe_setjmp(&probe_jump) == 0) {
        answered = z_submit(line) && z_run(budget) == Z_PROMPT;
    } else {
        // A fatal() during the probe unwinds here; discard any partial output.
        probe_size = 0;
    }
    probe_guarded = false;
#else
    answered = z_submit(line) && z_run(budget) == Z_PROMPT;
#endif
    // Capture the route result before the canonical inventory command and
    // before restoring the snapshot. The stories keep their current room in
    // global 0.
    if (answered && room) *room = z_global(0);
    if (answered && parent) *parent = z_parent(parent_object);
    if (answered && normalize) {
        // Each candidate verb leaves parser work tables set to its own
        // tokenization. Run a canonical command in the scratch branch so those
        // tables settle before fingerprinting persistent story effects. The
        // command is rewound with the probe, and its output is not captured.
        size_t captured_size = probe_size;
        const char *action_line = probe_last_line;
        probe_last_line = "inventory";
        probe_capacity = captured_size;
        bool normalized = z_submit("inventory") && z_run(budget) == Z_PROMPT;
        probe_last_line = action_line;
        probe_size = captured_size;
        if (!normalized) answered = false;
    }
    if (!answered) probe_size = 0;
    if (answered && effect) *effect = probe_effect_after_run(&state);
    probe_last_line = NULL;
    reply[probe_size < probe_capacity ? probe_size : probe_capacity] = 0;
    probe_reply = NULL;
    z_load(&state, scratch_dynamic, scratch_stack);
    return answered;
}

bool z_probe(const char *line, char *reply, size_t capacity, unsigned budget) {
    return z_probe_run(line, reply, capacity, budget, true, NULL, NULL, 0, NULL);
}

bool z_probe_menu(const char *line, char *reply, size_t capacity, unsigned budget) {
    // Availability probes only need the visible reply; skip the inventory
    // normalization used for persistent-effect fingerprints.
    return z_probe_run(line, reply, capacity, budget, false, NULL, NULL, 0, NULL);
}

bool z_probe_with_room(const char *line, char *reply, size_t capacity,
                       unsigned budget, unsigned *room) {
    return z_probe_run(line, reply, capacity, budget, true, NULL, room, 0, NULL);
}

bool z_probe_with_room_and_parent(const char *line, char *reply, size_t capacity,
                                  unsigned budget, unsigned object,
                                  unsigned *room, unsigned *parent) {
    return z_probe_run(line, reply, capacity, budget, true, NULL, room, object, parent);
}

// Tokenization can fail through the same fatal path as story execution. Keep
// it inside the scratch-probe recovery boundary so a bad generated candidate
// cannot terminate the live game before the snapshot is restored.
static bool probe_submit_guarded(const char *line) {
    volatile bool submitted = false;
#if defined(__aarch64__) || defined(__arm__) || (defined(__x86_64__) && !defined(_WIN32))
    probe_guarded = true;
    if (probe_setjmp(&probe_jump) == 0) {
        submitted = z_submit(line);
    } else {
        probe_size = 0;
    }
    probe_guarded = false;
#else
    submitted = z_submit(line);
#endif
    return submitted;
}

static void probe_session_restore(void) {
    probe_silent = false;
#ifdef PROFILE
    video_profile_token_timer_start();
#endif
    // A suspended slice already restored the live story state. Only a live
    // slice or an early failure before suspension needs to rewind it here.
    if (probe_live || !probe_session.working_valid)
        z_load(&probe_session.state, scratch_dynamic, scratch_stack);
#ifdef PROFILE
    uint16_t restore_ticks = video_profile_token_timer_read();
    if (restore_ticks > z_profile_restore_ticks) z_profile_restore_ticks = restore_ticks;
#endif
    probe_session.active = false;
    probe_session.working_valid = false;
    probe_live = false;
    probe_reply = NULL;
    probe_last_line = NULL;
}

static void copy_probe_machine(ZMachineState *dest, const ZMachineState *source,
                               unsigned stack_words) {
    memcpy(dest, source, offsetof(ZMachineState, stack));
    memcpy(dest->stack, source->stack, stack_words * sizeof(*dest->stack));
    // Opcode dispatch and host callbacks are shared by every V3 probe, even
    // when a scratch restart initializes the same story again.
    const size_t offset = offsetof(ZMachineState, operands);
    memcpy((uint8_t *)dest + offset, (const uint8_t *)source + offset,
           offsetof(ZMachineState, opcodes) - offset);
}

// Resume an in-flight probe only while its chunk is running. The game resumes
// from the batch snapshot between chunks, so rendering sees the real story
// state instead of speculative open/closed and room-transition states.
static void probe_session_activate(void) {
    if (!probe_session.working_valid || probe_live) return;
    copy_dynamic_memory(memory, probe_work_dynamic, vm.header.staticmem_addr);
    copy_probe_machine(&vm, &probe_work_runtime.machine, probe_session.working_state.sp);
    memcpy(streams, probe_work_runtime.streams, sizeof(streams));
    depth = probe_work_runtime.depth;
    screen_enabled = probe_work_runtime.screen_enabled;
    random_seed = probe_session.working_state.random;
    probe_session.working_valid = false;
    probe_live = true;
}

static void probe_session_suspend(void) {
    probe_session.working_state = z_resume();
    copy_dynamic_memory(probe_work_dynamic, memory, vm.header.staticmem_addr);
    copy_probe_machine(&probe_work_runtime.machine, &vm, probe_session.working_state.sp);
    memcpy(probe_work_runtime.streams, streams, sizeof(streams));
    probe_work_runtime.depth = depth;
    probe_work_runtime.screen_enabled = screen_enabled;
    probe_session.working_valid = true;
    z_load(&probe_session.state, scratch_dynamic, scratch_stack);
    probe_live = false;
}

static ZProbeStep probe_run_chunk(unsigned chunk) {
    if (!probe_session.active) return Z_PROBE_FAILED;
    unsigned run = chunk < probe_session.remaining ? chunk : probe_session.remaining;
    if (!run) {
        probe_session.answered = false;
        probe_session_restore();
        return Z_PROBE_FAILED;
    }
    volatile bool failed = false;
    unsigned used = 0;
    volatile ZResult result = Z_BUSY;
    // The guarded probe path is integer-only: this setjmp saves the GP
    // callee-saved registers, not d8-d15/s16-s31. No FP value may cross a
    // probe call on the ARM7 target, and the host tests use no FP locals here.
#if defined(__aarch64__) || defined(__arm__) || (defined(__x86_64__) && !defined(_WIN32))
    probe_guarded = true;
    if (probe_setjmp(&probe_jump) == 0) {
        result = z_run_counted(run, &used);
    } else {
        failed = true;
        probe_size = 0;
    }
    probe_guarded = false;
#else
    result = z_run_counted(run, &used);
#endif
    if (used > probe_session.remaining) used = probe_session.remaining;
    probe_session.remaining -= used;
    if (failed || result == Z_ENDED) {
        probe_session.answered = false;
        probe_session_restore();
        return Z_PROBE_FAILED;
    }
    if (result == Z_PROMPT) {
        if (probe_session.normalize) {
            probe_session.normalize_done = true;
        } else {
            probe_session.action_done = true;
            probe_session.answered = true;
            probe_session.reply[probe_size] = 0;
        }
        if (!probe_hot) probe_session_suspend();
        return Z_PROBE_DONE;
    }
    if (!probe_session.remaining) {
        probe_session.answered = false;
        probe_session_restore();
        return Z_PROBE_FAILED;
    }
    if (probe_hot) return Z_PROBE_BUSY;
    probe_session_suspend();
    return Z_PROBE_BUSY;
}

void z_probe_menu_set_hot(bool hot) {
    probe_hot = hot;
}

static bool probe_memory_differs(void) {
    unsigned size = vm.header.staticmem_addr;
    unsigned words = size / 4;
    const AliasWord *live = (const AliasWord *)memory;
    const AliasWord *base = (const AliasWord *)scratch_dynamic;
    for (unsigned i = 0; i < words; i++) if (live[i] != base[i]) return true;
    for (unsigned i = words * 4; i < size; i++)
        if (memory[i] != scratch_dynamic[i]) return true;
    return false;
}

void z_probe_menu_flush(void) {
    if (!probe_batch_active && !probe_session.active && !probe_live) return;
    // A slice can advance the PC or stack without changing dynamic memory.
    if (probe_live) {
        probe_session_suspend();
        return;
    }
    if (!probe_memory_differs()) {
        return;
    }
    if (probe_session.active) probe_session_suspend();
    else if (probe_batch_active) z_load(&probe_batch_state, scratch_dynamic, scratch_stack);
}

bool z_probe_menu_is_live(void) { return probe_live; }

bool z_probe_menu_state_is_base(void) {
    if (probe_live) return false;
    if (!probe_batch_active && !probe_session.active) return true;
    return !probe_memory_differs();
}

ZProbeStep z_probe_menu_begin(const char *line, char *reply, size_t capacity,
                              unsigned budget, unsigned chunk) {
    if (!probe_batch_active || !capacity || !vm.waiting_for_line) return Z_PROBE_FAILED;
    if (probe_live) probe_session_suspend();
    probe_session = (ZProbeSession){0};
    probe_session.active = true;
    probe_session.state = probe_batch_state;
    probe_session.reply = reply;
    probe_session.capacity = capacity - 1;
    probe_session.budget = budget;
    probe_session.remaining = budget;
    reply[0] = 0;
    probe_reply = reply;
    probe_size = 0;
    probe_capacity = capacity - 1;
    set_probe_line(line);
    z_load(&probe_session.state, scratch_dynamic, scratch_stack);
    if (!probe_submit_guarded(line)) {
        probe_session.answered = false;
        probe_session_restore();
        return Z_PROBE_FAILED;
    }
    probe_live = true;
    return probe_run_chunk(chunk);
}

ZProbeStep z_probe_menu_continue(unsigned chunk) {
    probe_session_activate();
    return probe_run_chunk(chunk);
}

ZProbeStep z_probe_menu_normalize(unsigned chunk) {
    if (!probe_session.active || !probe_session.action_done) return Z_PROBE_FAILED;
    probe_session.normalize = true;
    probe_session.captured_size = probe_size;
    probe_last_line = "inventory";
    probe_capacity = probe_session.captured_size;
    probe_session.remaining = probe_session.budget;
    probe_session_activate();
    if (!probe_submit_guarded("inventory")) {
        probe_session.answered = false;
        probe_session_restore();
        return Z_PROBE_FAILED;
    }
    probe_silent = true;
    probe_session.working_valid = false;
    return probe_run_chunk(chunk);
}

ZProbeStep z_probe_menu_hash(ZProbeEffect *effect) {
    if (effect) *effect = (ZProbeEffect){0, 0, false};
    if (!probe_session.active || !probe_session.answered || !probe_session.normalize_done) {
        if (probe_session.active) probe_session_restore();
        return Z_PROBE_FAILED;
    }
#ifdef PROFILE
    video_profile_token_timer_start();
#endif
    probe_session_activate();
    probe_session.effect = probe_effect_after_run(&probe_session.state);
    probe_session.effect_ready = probe_session.effect.valid;
    // A hot batch can complete the probe immediately after hashing. Let the
    // batch flush handle suspension if the frame instead runs out of time.
    if (!probe_hot) probe_session_suspend();
#ifdef PROFILE
    uint16_t hash_ticks = video_profile_token_timer_read();
    if (hash_ticks > z_profile_hash_ticks) z_profile_hash_ticks = hash_ticks;
#endif
    if (effect) *effect = probe_session.effect;
    return probe_session.effect_ready ? Z_PROBE_DONE : Z_PROBE_FAILED;
}

bool z_probe_menu_complete(ZProbeEffect *effect) {
    if (!probe_session.active) return false;
    bool answered = probe_session.answered;
    if (effect) *effect = (ZProbeEffect){0, 0, false};
    if (answered && effect && probe_session.normalize_done && probe_session.effect_ready)
        *effect = probe_session.effect;
    size_t size = probe_session.normalize ? probe_session.captured_size : probe_size;
    if (!answered) size = 0;
    probe_session.reply[size < probe_session.capacity ? size : probe_session.capacity] = 0;
    probe_session_restore();
    return answered;
}

void z_probe_menu_abort(void) {
    if (probe_session.active) probe_session_restore();
}

bool z_probe_with_effect(const char *line, char *reply, size_t capacity,
                         unsigned budget, ZProbeEffect *effect) {
    return z_probe_run(line, reply, capacity, budget, true, effect, NULL, 0, NULL);
}

const uint8_t *z_dynamic(void) { return memory; }
const uint8_t *z_original(void) { return original; }
unsigned z_dynamic_size(void) { return vm.header.staticmem_addr; }
const uint8_t *z_stack_bytes(void) { return (const uint8_t *)vm.stack; }

ZResume z_resume(void) {
    return (ZResume){vm.pc - vm.rom, random_seed, vm.sp - vm.stack, vm.bp,
                     vm.operands[0], vm.operands[1], vm.waiting_for_line != 0};
}

bool z_valid_resume(const ZResume *s) {
    return s->pc < original_size && s->sp <= Z_STACK_WORDS && s->bp <= s->sp &&
        (!s->waiting || (s->input >= 64 && s->input + 2u < vm.header.staticmem_addr &&
                         s->parse >= 64 && s->parse + 2u < vm.header.staticmem_addr));
}

void z_load(const ZResume *s, const uint8_t *dynamic, const uint8_t *stack) {
    copy_dynamic_memory(memory, dynamic, vm.header.staticmem_addr);
    memcpy(vm.stack, stack, s->sp * 2u);
    vm.pc = vm.rom + s->pc;
    vm.logical_pc = s->pc;
    vm.sp = vm.stack + s->sp;
    vm.bp = s->bp;
    vm.operands[0] = s->input;
    vm.operands[1] = s->parse;
    vm.waiting_for_line = vm.step_completed = s->waiting;
    vm.current_window = vm.upper_window_line_count = 0;
    vm.quit = 0;
    random_seed = s->random;
    screen_enabled = true;
    depth = 0;
    if (!s->waiting) doBranch(1);
}
