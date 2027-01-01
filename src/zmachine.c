#include "zmachine.h"
#include "difficulty.h"
#include "story/attributes.h"
#include "story/zork1/ids.h"
#include "story/zork2/ids.h"
#include "story/zork3/ids.h"
#if defined(__aarch64__) || (defined(__x86_64__) && !defined(_WIN32))
#include <setjmp.h>
#endif
#include "profile.h"

// Only the story bytes below high memory (the dynamic area and the static
// tables) are copied to RAM. Routines and strings are read from the original
// image, which on the GBA is the cartridge. z_start rejects a story that does
// not fit, so a new story file fails loudly in the tests.
enum { Z_RAM_MAX = 19968 };  // Zork III release 25 has the highest high memory, at 19,962.
enum { MAX_STREAMS = 8 };
static uint8_t memory[Z_RAM_MAX] __attribute__((aligned(4)));
static const uint8_t *original;
static size_t original_size, ram_size;

static size_t story_ram_size(const uint8_t *story) {
    return (size_t)story[4] << 8 | story[5]; // high memory base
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
// state, so each probe chunk can restore the live story before the frame is
// rendered. It is only copied in bulk, so it stays in EWRAM and leaves IWRAM to
// the live state and the hot interpreter code (see src/gba.ld).
typedef struct {
    ZMachineState machine;
    uint16_t streams[MAX_STREAMS];
    unsigned depth;
    bool screen_enabled;
} ZProbeWorkingRuntime;
static ZProbeWorkingRuntime probe_work_runtime;
static uint8_t probe_work_dynamic[Z_DYNAMIC_MAX] __attribute__((aligned(4)));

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
    // A bare SWIM can print the absent direct object in its refusal: Zork I's
    // on the river, and Zork II's at the fords.
    static const struct { uint16_t release, address; char serial[7]; } refusals[] = {
        {119, 0x8f88, "880429"}, {63, 0x911a, "860811"},
    };
    for (unsigned i = 0; i < sizeof refusals / sizeof *refusals; i++) {
        if (read_word(original + 2) != refusals[i].release || address != refusals[i].address) continue;
        for (unsigned c = 0; refusals[i].serial[c]; c++)
            if (original[18 + c] != refusals[i].serial[c]) return false;
        output("dungeon", 7);
        return true;
    }
    return false;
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
    uint16_t lantern_timer, hazard_timer[3];
    uint16_t lantern_clock_entry;
    uint32_t combat;
    uint8_t winner_global, player, lamp_table_global;
    uint16_t candle_timer, match_timer;
    uint32_t death_scatter, death_lamp_return;
    uint32_t death_score;
} StoryDifficulty;

// Addresses in the three bundled story images. The take checks are in ITAKE;
// the tick lookup is in CLOCKER. Timer values are packed routine addresses.
// death_scatter is JIGS-UP's call to the routine that strews your belongings;
// Zork III's JIGS-UP also sends the lamp back to the Endless Stair first.
// death_score is JIGS-UP's call that takes 10 points; Zork III takes none.
static const StoryDifficulty story_difficulty[] = {
    // I: lantern, maintenance flood, river current, VILLAIN-BLOW result; I-CANDLES, I-MATCH.
    {119, 0xbf44, 0x9955, 0x9999, 0x567f, 0x7316, {0x6386, 0x789b, 0}, 0x2448, 0x10316, 130, 44, 58,
     0x732b, 0x7307, 0x10fe2, 0, 0x10df7},
    // II: lantern, gas cage, ledge collapse, Wizard spell chance; match.
    {63, 0x4492, 0x9b65, 0x9ba7, 0x562b, 0x6d26, {0x6152, 0x5608, 0}, 0x250f, 0x1191f, 134, 40, 60,
     0, 0x6cb4, 0x12433, 0, 0x12399},
    // III: lantern, lake dive, pine wall, earthquake; shadow's heavy wound chance.
    {25, 0xf645, 0x989a, 0x98de, 0x4ef7, 0x4f77, {0x8a11, 0x5f3d, 0x6eec}, 0x221a, 0xfc3f, 167, 35, 72,
     0, 0, 0x0dcc1, 0x0dca0, 0},
};
static const StoryDifficulty *difficulty_story;
static unsigned difficulty_options;
static bool death_penalty;

// A clock entry holds an enabled word, signed tick count, then packed routine.
static bool clock_entry_runs(unsigned entry, unsigned routine) {
    return entry && entry + 2 <= vm.header.staticmem_addr && read_word(memory + entry) == routine;
}

bool z_clock_enabled(unsigned entry, unsigned routine) {
    return clock_entry_runs(entry, routine) && read_word(memory + entry - 4);
}

unsigned z_clock_turns_remaining(unsigned entry, unsigned routine, bool require_enabled) {
    if (!clock_entry_runs(entry, routine) || (require_enabled && !read_word(memory + entry - 4)))
        return 0;
    unsigned ticks = read_word(memory + entry - 2);
    return ticks <= INT16_MAX ? ticks : 0;
}

bool z_lantern_has_fuel(void) {
    // The lantern schedules several warnings before it finally goes out.
    return difficulty_story &&
           z_clock_turns_remaining(difficulty_story->lantern_clock_entry,
                                 difficulty_story->lantern_timer, false) != 0;
}

// A light that burns down in stages: a clock entry counts down to the next
// stage, and a table of {ticks, message} pairs ending at 0 lists the stages
// after it. The table global points at the next pair.
unsigned z_staged_light_turns(unsigned clock_entry, unsigned timer, unsigned table_global) {
    unsigned turns = z_clock_turns_remaining(clock_entry, timer, false);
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

// The story adds a clock entry the first time it schedules a routine, so an
// entry's address depends on the order events first happened. Find the
// routine's entry near the lantern's instead.
unsigned z_clock_turns_for(unsigned routine) {
    if (!difficulty_story || !routine) return 0;
    unsigned anchor = difficulty_story->lantern_clock_entry;
    unsigned low = anchor > 0x200 ? anchor - 0x200 : 4, high = anchor + 0x80;
    if (high + 2 > vm.header.staticmem_addr) high = vm.header.staticmem_addr - 2;
    for (unsigned entry = low; entry < high; entry++) {
        if (read_word(memory + entry) != routine) continue;
        unsigned enabled = read_word(memory + entry - 4);
        if (enabled > 1) continue;
        unsigned ticks = read_word(memory + entry - 2);
        return enabled && ticks <= INT16_MAX ? ticks : 0;
    }
    return 0;
}

unsigned z_lantern_turns_remaining(void) {
    return difficulty_story ? z_staged_light_turns(difficulty_story->lantern_clock_entry,
                                                 difficulty_story->lantern_timer,
                                                 difficulty_story->lamp_table_global) : 0;
}

enum { JG_SMALL_VARIABLE = 0x23, JG_TWO_VARIABLES = 0x63, TEST_ATTR_SMALL_SMALL = 0x0a, TEST_ATTR_VARIABLE_SMALL = 0x4a,
       JE_VARIABLE_SMALL = 0x41,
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
    if (vm.logical_pc != difficulty_story->clock_tick || !(z_global(Z_GLOBAL_MOVES) & 1)) return;
    // A zero tick skips this event for the current turn without mutating its
    // saved countdown. The normal clock and all other events still advance.
    unsigned timer = read_word(memory + vm.operands[0] + 4);
    bool lantern = (difficulty_options & DIFFICULTY_LIGHT) && timer &&
                   (timer == difficulty_story->lantern_timer || timer == difficulty_story->candle_timer ||
                    timer == difficulty_story->match_timer);
    bool hazard = (difficulty_options & DIFFICULTY_HAZARDS) && timer &&
                  (timer == difficulty_story->hazard_timer[0] || timer == difficulty_story->hazard_timer[1] ||
                   timer == difficulty_story->hazard_timer[2]);
    if (lantern || hazard) write_word(varAddress(vm.pc[-1], 0, 1), 0);
}

// Zork I's thief skips anything with SACREDBIT. ROB checks it for each object
// it might move to WHERE, and STEAL-JUNK for each object lying in a room.
static bool zork1_light_source(unsigned object) {
    const uint8_t *attributes = memory + vm.header.objtab_addr + 62 + 9 * (object - 1);
    return object == ZORK1_MATCHBOOK || (attributes[ATTR_LIGHT / 8] & (0x80 >> (ATTR_LIGHT & 7)));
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

// Calling routine 0 is a legal no-op that returns false. Zork I and Zork II
// call their score adjustment in JIGS-UP. Remember penalties across saves
// even if the player later changes the difficulty options.
// Zork II's bank gnome throws away anything that isn't a treasure, which can
// cost the player the lamp. He hands it back instead: replace his refusal and
// skip the call that removes the item.
enum { ZORK2_GNOME_REFUSAL = 0xcb0c, ZORK2_GNOME_DISCARD = 0xcb6e, PRINT_INLINE = 0xb2 };

static void zork2_gnome_print(void) {
    if (vm.logical_pc != ZORK2_GNOME_REFUSAL) {
        opcode_print();
        return;
    }
    unsigned consumed = 0;
    do consumed += 2; while (!(vm.pc[consumed - 2] & 0x80));
    vm.pc += consumed;
    static const char refusal[] = "\"I wouldn't put THAT in a safety deposit box,\" remarks the gnome "
                                  "with disdain, handing it back to you.";
    if (!port_probe_discards_screen_text()) output(refusal, sizeof refusal - 1);
}

static void difficulty_death_call(void) {
    if (difficulty_story->death_score && vm.logical_pc == difficulty_story->death_score) {
        if (difficulty_options & DIFFICULTY_FORGIVING_DEATHS) vm.operands[0] = 0;
        else death_penalty = true;
    }
    if ((difficulty_options & DIFFICULTY_BELONGINGS) && vm.logical_pc == difficulty_story->death_scatter)
        vm.operands[0] = 0;
    if (difficulty_story->release == 63 && vm.logical_pc == ZORK2_GNOME_DISCARD) vm.operands[0] = 0;
    opcode_call();
}

// Zork I lets a player sitting in the magic boat pick it up to wave, eat or read
// it, which puts the boat inside itself. The story would then follow that loop
// forever, so fail the command instead; the player gets the last prompt back.
static void port_insert_obj(void) {
    unsigned object = vm.operands[0], holder = vm.operands[1];
    for (unsigned depth = 0; holder && depth < 256; depth++, holder = z_parent(holder))
        if (holder == object) fatal("An object was put inside itself");
    opcode_insert_obj();
}

static void difficulty_death_insert_obj(void) {
    if (vm.logical_pc != difficulty_story->death_lamp_return) port_insert_obj();
}

// Zork III's pedestal refuses any put or take while the cage is not marked
// invisible, even in 776, when the room is unfinished and the cage stands in
// another year's Jewel Room. The jewels' own routine lets them be taken that
// year and put back, so count the cage only when it shares the pedestal's room.
static void story_repair_pedestal_test_attr(void) {
    if (vm.logical_pc == ZORK3_PEDESTAL_CAGE_TEST &&
        z_parent(ZORK3_STEEL_CAGE) != z_parent(ZORK3_PEDESTAL)) {
        doBranch(1);
        return;
    }
    opcode_test_attr();
}

// The jewels' routine rests one back on the pedestal for PUT IN alone. PUT ON
// reaches the pedestal's capacity instead, which the three jewels overfill, so
// the ring answers "There's no room." Let PUT ON rest a jewel there too.
static void story_repair_jewels_je(void) {
    if (vm.logical_pc == ZORK3_JEWELS_PUT_TEST && vm.operands[0] == ZORK3_VERB_PUT_ON)
        vm.operands[0] = ZORK3_VERB_PUT;
    opcode_je();
}

static void install_difficulty_hooks(void) {
    for (unsigned i = 0; i < sizeof vm.opcodes / sizeof *vm.opcodes; i++)
        if (vm.opcodes[i].fn == opcode_insert_obj) vm.opcodes[i].fn = port_insert_obj;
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
    bool death_score = difficulty_story && difficulty_story->death_score;
    vm.opcodes[CALL_VARIABLE].fn = belongings || death_score || release == 63 ? difficulty_death_call : opcode_call;
    vm.opcodes[PRINT_INLINE].fn = release == 63 ? zork2_gnome_print : opcode_print;
    vm.opcodes[TEST_ATTR_SMALL_SMALL].fn = release == 25 ? story_repair_pedestal_test_attr : opcode_test_attr;
    vm.opcodes[JE_VARIABLE_SMALL].fn = release == 25 ? story_repair_jewels_je : opcode_je;
    vm.opcodes[INSERT_OBJ_VARIABLE_SMALL].fn = belongings && difficulty_story->death_lamp_return ?
                                               difficulty_death_insert_obj : port_insert_obj;
}

void z_set_difficulty(unsigned options) {
    difficulty_options = options & DIFFICULTY_ALL;
    install_difficulty_hooks();
}

bool z_death_penalty(void) { return death_penalty; }

unsigned z_difficulty(void) {
    return difficulty_options;
}

unsigned z_carrying_capacity_bonus(void) {
    return difficulty_story && (difficulty_options & DIFFICULTY_CAPACITY) ? Z_EXTRA_CARRYING_CAPACITY : 0;
}

// Zork III release 25 picks its replies for a refused "take" from a list that
// lacks the counter its routine expects. It prints stray text and writes over
// object data. The story holds the same four replies in a list that has one.
enum { ZORK3_RELEASE = 25, REFUSALS_GLOBAL = 153, BROKEN_REFUSALS = 0x2976, SOUND_REFUSALS = 0x2960 };

static void repair_refusals(void) {
    if (!difficulty_story || difficulty_story->release != ZORK3_RELEASE) return;
    uint8_t *list = memory + vm.header.globals_addr + 2 * REFUSALS_GLOBAL;
    if (read_word(list) == BROKEN_REFUSALS) write_word(list, SOUND_REFUSALS);
}

static void port_restart(void) {
    death_penalty = false;
    ram_size = story_ram_size(original);
    memcpy(memory, original, ram_size);
    random_seed = port_entropy();
    initStory(memory, ram_size, original, original_size);
    repair_refusals();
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
        read_word(story + 14) > read_word(story + 4) || story_ram_size(story) > sizeof(memory))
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
    profile_story_run_start();
    while (executed < budget && !vm.waiting_for_line && !vm.quit) {
        if ((size_t)(vm.pc - vm.rom) >= original_size) fatal("Program counter outside story");
#ifdef PROFILE_TRACE
        uint16_t trace_pc = (uint16_t)(vm.pc - vm.rom);
        profile_token_timer_start();
        runInstruction();
        uint16_t trace_ticks = profile_token_timer_read();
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
    profile_story_run_end(executed);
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
    profile_token_timer_start();
    tokenizeUserInput();
    PROFILE_PEAK(z_profile_tokenize_ticks, profile_token_timer_read());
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

unsigned z_bundled_story(void) {
    return difficulty_story ? (unsigned)(difficulty_story - story_difficulty) : Z_UNKNOWN_STORY;
}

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
    if (answered && room) *room = z_global(Z_GLOBAL_LOCATION);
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
    profile_token_timer_start();
    // A suspended slice already restored the live story state. Only a live
    // slice or an early failure before suspension needs to rewind it here.
    if (probe_live || !probe_session.working_valid)
        z_load(&probe_session.state, scratch_dynamic, scratch_stack);
    PROFILE_PEAK(z_profile_restore_ticks, profile_token_timer_read());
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
    profile_token_timer_start();
    probe_session_activate();
    probe_session.effect = probe_effect_after_run(&probe_session.state);
    probe_session.effect_ready = probe_session.effect.valid;
    // A hot batch can complete the probe immediately after hashing. Let the
    // batch flush handle suspension if the frame instead runs out of time.
    if (!probe_hot) probe_session_suspend();
    PROFILE_PEAK(z_profile_hash_ticks, profile_token_timer_read());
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
                     vm.operands[0], vm.operands[1], vm.waiting_for_line != 0, death_penalty};
}

bool z_valid_resume(const ZResume *s) {
    return s->pc < original_size && s->sp <= Z_STACK_WORDS && s->bp <= s->sp &&
        (!s->waiting || (s->input >= 64 && s->input + 2u < vm.header.staticmem_addr &&
                         s->parse >= 64 && s->parse + 2u < vm.header.staticmem_addr));
}

void z_load(const ZResume *s, const uint8_t *dynamic, const uint8_t *stack) {
    death_penalty = s->death_penalty;
    copy_dynamic_memory(memory, dynamic, vm.header.staticmem_addr);
    repair_refusals(); // A save from before the repair still names the broken list.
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
