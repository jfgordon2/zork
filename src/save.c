#include "save.h"
#include "difficulty.h"
#include "transcript_codec.h"
#include "world_graph.h"
#include "zmachine.h"
#include "visual_state.h"

// SRAM holds two banks per story, then the achievements, then a side record
// and an objectives record for each bank, and the preferences in its last bytes. A story bank is a
// 16-byte header (signature, sequence, payload size, chapter, checksum), then
// the payload: META_SIZE bytes of resume state, the rooms seen, and the
// story's memory and stack as XOR runs against the story file. The map graph
// and the transcript follow the payload in the same bank.
enum {
    BANK_SIZE = 5120, HEADER_SIZE = 16, CHAPTER_OFFSET = 10,
    META_PC = 0, META_RANDOM = 4, META_SP = 8, META_BP = 10, META_INPUT = 12, META_PARSE = 14,
    META_WAITING = 16, META_ATTEMPT = 17, META_ROUTE_MARK = 18,
    META_PUZZLE_MAP = 19,   // nine 3-bit tiles, and bit 31 when the map is known
    META_SIGHTS = 23,       // the story's sights (story/sights.h)
    META_NOTES = 27,        // the story's notes (books read, people met)
    META_SIZE = 28, STORY_START = META_SIZE + VISITED_BYTES,
    PUZZLE_MAP_VALID = 1u << 31,
    AUDIO_PREFS_OFFSET = SRAM_SIZE - 1,
    // The difficulty options, then the same byte inverted, so blank SRAM reads as off.
    DIFFICULTY_PREFS_OFFSET = AUDIO_PREFS_OFFSET - 2,
    DIFFICULTY_EXTRA_OFFSET = DIFFICULTY_PREFS_OFFSET - 1,
    GRAPH_HEADER_SIZE = 11, GRAPH_MAGIC = 0x4757,
    TRANSCRIPT_HEADER_SIZE = 10, TRANSCRIPT_MAGIC = 0x4c47, TRANSCRIPT_ESCAPE = 0x1b,
    TRANSCRIPT_TRIMMED = 1, TRANSCRIPT_VERSION_SHIFT = 1
};
_Static_assert(DIFFICULTY_ALL <= 0x1ff, "difficulty options outgrew their record");
_Static_assert(AUDIO_PREFS_OFFSET >= CHAPTERS * 2 * BANK_SIZE,
               "audio preferences overlap story saves");

bool save_read_audio(const volatile uint8_t *sram, AudioLevel *music, AudioLevel *effects) {
    unsigned record = sram[AUDIO_PREFS_OFFSET];
    unsigned levels = record & 15;
    unsigned music_bits = levels & 3, effects_bits = levels >> 2;
    if ((record >> 4) != (levels ^ 15) || music_bits > AUDIO_HIGH || effects_bits > AUDIO_HIGH)
        return false;
    *music = (AudioLevel)music_bits;
    *effects = (AudioLevel)effects_bits;
    return true;
}

void save_write_audio(volatile uint8_t *sram, AudioLevel music, AudioLevel effects) {
    // One SRAM byte holds both levels and their inverted bits for validation.
    unsigned levels = (unsigned)music | ((unsigned)effects << 2);
    sram[AUDIO_PREFS_OFFSET] = ((levels ^ 15) << 4) | levels;
}

unsigned save_read_difficulty(const volatile uint8_t *sram) {
    unsigned options = sram[DIFFICULTY_PREFS_OFFSET];
    if (sram[DIFFICULTY_PREFS_OFFSET + 1] != (options ^ 0xff)) return 0;
    unsigned extra = sram[DIFFICULTY_EXTRA_OFFSET];
    if (extra == 0xe1) options |= DIFFICULTY_FORGIVING_DEATHS;
    return options & DIFFICULTY_ALL;
}

void save_write_difficulty(volatile uint8_t *sram, unsigned options) {
    options &= DIFFICULTY_ALL;
    sram[DIFFICULTY_PREFS_OFFSET] = (uint8_t)options;
    sram[DIFFICULTY_PREFS_OFFSET + 1] = (uint8_t)(options ^ 0xff);
    sram[DIFFICULTY_EXTRA_OFFSET] = options & DIFFICULTY_FORGIVING_DEATHS ? 0xe1 : 0xf0;
}

// The signature is the format's version: a bank written in any other format
// does not load.
static const uint32_t signature = 0x33524f5a;  /* ZOR3 */
// Saving copies the story payload to SRAM before it encodes the map graph, and
// restoring never encodes one, so the graph's work buffers can share the space.
static union {
    uint8_t payload[BANK_SIZE - HEADER_SIZE];
    struct {
        uint8_t bytes[GRAPH_ENCODED_MAX];
        WorldGraph trim;
    } graph;
} save_work;
_Static_assert(sizeof save_work == BANK_SIZE - HEADER_SIZE, "graph work buffers outgrew the save payload");
#define payload save_work.payload
#define graph_bytes save_work.graph.bytes
#define graph_trim save_work.graph.trim

static uint32_t get(const volatile uint8_t *p, unsigned bytes) {
    uint32_t value = 0;
    for (unsigned i = 0; i < bytes; i++) value |= (uint32_t)p[i] << (8 * i);
    return value;
}

static void put(volatile uint8_t *p, uint32_t value, unsigned bytes) {
    for (unsigned i = 0; i < bytes; i++) p[i] = value >> (8 * i);
}

static uint32_t hash(const volatile uint8_t *data, unsigned size) {
    uint32_t value = 2166136261u;
    for (unsigned i = 0; i < size; i++) value = (value ^ data[i]) * 16777619u;
    return value;
}

enum {
    AWARD_OFFSET = CHAPTERS * 2 * BANK_SIZE,
    AWARD_RECORD_SIZE = 20, AWARD_MAGIC = 0x4341, AWARD_FORMAT = 2,
    AWARD_SEQ = 4, TIP_BITS = 5, AWARD_BITS = 8, AWARD_HASH = 16,
    // Each story bank's side record: where each item was last seen, the objective
    // notes read and the logged trips made in the four spare item slots, and the
    // hint nudges' attention, kept apart so they take no room from the transcript.
    // A save from before notes or trips has zeros there, so it loads with none.
    // Its checksum includes the bank's, so it loads only with that bank.
    SIDE_OFFSET = AWARD_OFFSET + 2 * AWARD_RECORD_SIZE,
    SIDE_HEADER = 4, SIDE_CLUES = SIDE_HEADER + ITEM_OBJECT_LIMIT, SIDE_TRIPS = SIDE_CLUES + 2,
    SIDE_ATTENTION = SIDE_HEADER + ITEM_ROOM_COUNT,
    SIDE_SIZE = SIDE_ATTENTION + ROOM_ATTENTION_BYTES,
    // Then each bank's objectives found and done, after a 16-bit check that
    // also includes the bank's checksum, so they too load only with that bank.
    OBJECTIVE_OFFSET = SIDE_OFFSET + CHAPTERS * 2 * SIDE_SIZE,
    OBJECTIVE_FOUND = 2, OBJECTIVE_DONE = 6, OBJECTIVE_RECORD_SIZE = 10
};
_Static_assert(SIDE_TRIPS + 2 <= SIDE_ATTENTION, "trips made overlap the hint nudges' attention");
_Static_assert(OBJECTIVE_OFFSET + CHAPTERS * 2 * OBJECTIVE_RECORD_SIZE <= DIFFICULTY_EXTRA_OFFSET,
               "side records overlap preferences");
_Static_assert(AWARD_BITS + ACHIEVEMENT_LEDGER_BYTES == AWARD_HASH,
               "achievement ledger overlaps checksum");

static bool award_record_valid(const volatile uint8_t *record) {
    return get(record, 2) == AWARD_MAGIC && (record[2] == 1 || record[2] == AWARD_FORMAT) && record[3] == 0 &&
           hash(record + 2, AWARD_HASH - 2) == get(record + AWARD_HASH, 4);
}

static unsigned award_record_index(const volatile uint8_t *first) {
    const volatile uint8_t *second = first + AWARD_RECORD_SIZE;
    bool a = award_record_valid(first), b = award_record_valid(second);
    if (!a) return b ? 1 : 2;
    // Alternating valid records differ by one, including at wrap. Format 1
    // stored a 32-bit sequence here. Keep its low byte and reclaim the rest.
    return b && (uint8_t)(second[AWARD_SEQ] - first[AWARD_SEQ]) == 1 ? 1 : 0;
}

void save_read_achievements(const volatile uint8_t *sram, uint8_t ledger[ACHIEVEMENT_LEDGER_BYTES]) {
    const volatile uint8_t *first = sram + AWARD_OFFSET;
    unsigned index = award_record_index(first);
    for (unsigned i = 0; i < ACHIEVEMENT_LEDGER_BYTES; i++)
        ledger[i] = index < 2 ? first[index * AWARD_RECORD_SIZE + AWARD_BITS + i] : 0;
}

uint32_t save_read_tips(const volatile uint8_t *sram) {
    const volatile uint8_t *first = sram + AWARD_OFFSET;
    unsigned index = award_record_index(first);
    if (index >= 2) return 0;
    const volatile uint8_t *record = first + index * AWARD_RECORD_SIZE;
    return record[2] == AWARD_FORMAT ? get(record + TIP_BITS, 3) : 0;
}

static bool write_ledger(volatile uint8_t *sram, const uint8_t ledger[ACHIEVEMENT_LEDGER_BYTES], uint32_t tips) {
    volatile uint8_t *first = sram + AWARD_OFFSET;
    unsigned current = award_record_index(first);
    uint8_t sequence = current < 2 ? first[current * AWARD_RECORD_SIZE + AWARD_SEQ] + 1 : 1;
    volatile uint8_t *record = first + (current == 0 ? AWARD_RECORD_SIZE : 0);
    put(record, 0, 2);
    record[2] = AWARD_FORMAT;
    record[3] = 0;
    record[AWARD_SEQ] = sequence;
    put(record + TIP_BITS, tips, 3);
    for (unsigned i = 0; i < ACHIEVEMENT_LEDGER_BYTES; i++) record[AWARD_BITS + i] = ledger[i];
    put(record + AWARD_HASH, hash(record + 2, AWARD_HASH - 2), 4);
    put(record, AWARD_MAGIC, 2);
    return award_record_valid(record);
}

bool save_write_achievements(volatile uint8_t *sram, const uint8_t ledger[ACHIEVEMENT_LEDGER_BYTES]) {
    return write_ledger(sram, ledger, save_read_tips(sram));
}

bool save_write_tips(volatile uint8_t *sram, uint32_t tips) {
    uint8_t ledger[ACHIEVEMENT_LEDGER_BYTES];
    save_read_achievements(sram, ledger);
    return write_ledger(sram, ledger, tips);
}

static unsigned previous_transcript_entry(const uint8_t *text, unsigned cursor) {
    unsigned end = cursor;
    if (cursor && text[cursor - 1] == 0) end--;
    unsigned start = end;
    while (start && text[start - 1] != 0) start--;
    return start;
}

// Find a valid encoded boundary near the start of a large entry, preferring a line break.
static unsigned transcript_tail_start(const uint8_t *text, unsigned start, unsigned end, unsigned max_bytes) {
    unsigned target = end > max_bytes ? end - max_bytes : start;
    unsigned pos = start;
    while (pos < target && pos < end) {
        pos += text[pos] == TRANSCRIPT_ESCAPE && pos + 1 < end ? 2 : 1;
    }
    unsigned boundary = pos;
    while (pos < end) {
        unsigned next = pos + (text[pos] == TRANSCRIPT_ESCAPE && pos + 1 < end ? 2 : 1);
        if (text[pos] == '\n' ||
            (text[pos] == TRANSCRIPT_ESCAPE && pos + 1 < end && text[pos + 1] == '\n')) {
            boundary = next;
            break;
        }
        pos = next;
    }
    return boundary;
}

static unsigned encode_graph_for_space(const WorldGraph *graph, unsigned capacity) {
    if (capacity < 2) return 0;
    if (!graph) {
        graph_bytes[0] = graph_bytes[1] = 0;
        return 2;
    }
    unsigned size = world_graph_encode(graph, graph_bytes, sizeof(graph_bytes));
    if (size && size <= capacity) return size;

    graph_trim.count = graph->count;
    graph_trim.last_from = graph->last_from;
    graph_trim.last_dir = graph->last_dir;
    graph_trim.last_to = graph->last_to;
    for (unsigned i = 0; i < graph->count; i++) graph_trim.edges[i] = graph->edges[i];
    while (graph_trim.count) {
        world_graph_evict_one(&graph_trim, z_global(Z_GLOBAL_LOCATION));
        size = world_graph_encode(&graph_trim, graph_bytes, sizeof(graph_bytes));
        if (size && size <= capacity) return size;
    }
    graph_bytes[0] = graph_bytes[1] = 0;
    return 2;
}

static void write_graph(volatile uint8_t *slot, unsigned end, uint32_t sequence,
                        const WorldGraph *graph, const uint8_t *transcript,
                        unsigned transcript_size, bool transcript_trimmed) {
    unsigned remaining = BANK_SIZE - HEADER_SIZE - end;
    if (remaining < GRAPH_HEADER_SIZE + 2) return;

    unsigned graph_size = encode_graph_for_space(graph, remaining - GRAPH_HEADER_SIZE);
    if (!graph_size) return;
    unsigned transcript_space = remaining - GRAPH_HEADER_SIZE - graph_size;
    unsigned transcript_start = 0, transcript_length = 0;
    unsigned room_start = 0, room_length = 0;
    bool write_transcript = false;
    if (transcript && transcript_size && transcript_space > TRANSCRIPT_HEADER_SIZE) {
        unsigned max_text = transcript_space - TRANSCRIPT_HEADER_SIZE;
        unsigned cursor = transcript_size, used = 0;
        while (cursor && max_text) {
            unsigned entry_start = previous_transcript_entry(transcript, cursor);
            unsigned entry_size = cursor - entry_start;
            if (used + entry_size > max_text) break;
            used += entry_size;
            transcript_start = entry_start;
            cursor = entry_start;
        }
        if (!used && max_text > 1 && cursor) {
            unsigned entry_start = previous_transcript_entry(transcript, cursor);
            unsigned content_end = cursor && transcript[cursor - 1] == 0 ? cursor - 1 : cursor;
            unsigned start = transcript_tail_start(transcript, entry_start, content_end, max_text - 1);
            if (start < content_end) {
                transcript_start = start;
                transcript_length = transcript_size - start;
                used = transcript_length;
            }
        }
        if (used) {
            if (!transcript_length) transcript_length = transcript_size - transcript_start;
            write_transcript = transcript_length != 0;
        }
        // If recent responses fill the log budget, keep the current room's
        // pinned description before the newest entries that still fit.
        for (unsigned cursor = transcript_size; cursor;) {
            unsigned start = previous_transcript_entry(transcript, cursor);
            if (transcript_room_marker(transcript[start])) {
                if ((!write_transcript || transcript_start > start) && cursor - start <= max_text) {
                    room_start = start;
                    room_length = cursor - start;
                    transcript_start = transcript_size;
                    while (transcript_start > cursor) {
                        unsigned entry = previous_transcript_entry(transcript, transcript_start);
                        if (transcript_size - entry > max_text - room_length) break;
                        transcript_start = entry;
                    }
                    transcript_length = transcript_size - transcript_start;
                    write_transcript = true;
                }
                break;
            }
            cursor = start;
        }
    }

    volatile uint8_t *header = slot + HEADER_SIZE + end;
    put(header, GRAPH_MAGIC, 2);
    put(header + 2, graph_size, 2);
    put(header + 4, hash(graph_bytes, graph_size) ^ sequence, 4);
    header[8] = graph ? graph->last_from : 0;
    header[9] = graph ? graph->last_dir : 0;
    header[10] = graph ? graph->last_to : 0;
    volatile uint8_t *graph_data = header + GRAPH_HEADER_SIZE;
    for (unsigned i = 0; i < graph_size; i++) graph_data[i] = graph_bytes[i];

    if (write_transcript) {
        volatile uint8_t *log_header = graph_data + graph_size;
        volatile uint8_t *log_data = log_header + TRANSCRIPT_HEADER_SIZE;
        for (unsigned i = 0; i < room_length; i++) log_data[i] = transcript[room_start + i];
        for (unsigned i = 0; i < transcript_length; i++)
            log_data[room_length + i] = transcript[transcript_start + i];
        transcript_length += room_length;
        put(log_header + 2, transcript_length, 2);
        put(log_header + 4, ((transcript_trimmed || transcript_start != 0) ? TRANSCRIPT_TRIMMED : 0) |
                            (TRANSCRIPT_CODEC_VERSION << TRANSCRIPT_VERSION_SHIFT), 2);
        put(log_header + 6, hash(log_data, transcript_length) ^ sequence, 4);
        put(log_header, TRANSCRIPT_MAGIC, 2);
    }
}

static void read_graph(const volatile uint8_t *slot, unsigned end, WorldGraph *graph,
                       uint8_t *transcript, unsigned transcript_capacity,
                       unsigned *transcript_size, bool *transcript_trimmed) {
    if (graph) world_graph_reset(graph);
    if (transcript_size) *transcript_size = 0;
    if (transcript_trimmed) *transcript_trimmed = false;
    unsigned remaining = BANK_SIZE - HEADER_SIZE - end;
    if (remaining < GRAPH_HEADER_SIZE + 2) return;
    const volatile uint8_t *header = slot + HEADER_SIZE + end;
    if (get(header, 2) != GRAPH_MAGIC) return;
    unsigned length = get(header + 2, 2);
    const volatile uint8_t *data = header + GRAPH_HEADER_SIZE;
    if (length < 2 || length > remaining - GRAPH_HEADER_SIZE ||
        (hash(data, length) ^ get(slot + 4, 4)) != get(header + 4, 4)) return;
    WorldGraph decoded;
    if (!world_graph_decode(&decoded, (const uint8_t *)data, length)) return;
    if (graph) {
        graph->count = decoded.count;
        for (unsigned i = 0; i < decoded.count; i++) graph->edges[i] = decoded.edges[i];
        graph->last_from = header[8];
        graph->last_dir = header[9];
        graph->last_to = header[10];
    }

    unsigned used = GRAPH_HEADER_SIZE + length;
    if (!transcript_size || remaining < used + TRANSCRIPT_HEADER_SIZE) return;
    const volatile uint8_t *log_header = header + used;
    if (get(log_header, 2) != TRANSCRIPT_MAGIC) return;
    unsigned transcript_length = get(log_header + 2, 2);
    const volatile uint8_t *log_data = log_header + TRANSCRIPT_HEADER_SIZE;
    if (transcript_length > remaining - used - TRANSCRIPT_HEADER_SIZE ||
        (hash(log_data, transcript_length) ^ get(slot + 4, 4)) != get(log_header + 6, 4)) return;
    unsigned flags = get(log_header + 4, 2);
    if ((flags >> TRANSCRIPT_VERSION_SHIFT) != TRANSCRIPT_CODEC_VERSION) return;
    unsigned copy = transcript ? transcript_length : 0;
    if (transcript) {
        if (copy > transcript_capacity) return;
        for (unsigned i = 0; i < copy; i++) transcript[i] = log_data[i];
        if (copy < transcript_capacity) transcript[copy] = 0;
    }
    *transcript_size = copy;
    if (transcript_trimmed) *transcript_trimmed = (flags & TRANSCRIPT_TRIMMED) != 0;
}

static unsigned bank_number(const volatile uint8_t *sram, unsigned chapter) {
    const volatile uint8_t *first = sram + chapter * 2 * BANK_SIZE;
    bool valid[2];
    for (unsigned i = 0; i < 2; i++) {
        const volatile uint8_t *p = first + i * BANK_SIZE;
        unsigned n = get(p + 8, 2);
        valid[i] = get(p, 4) == signature && p[CHAPTER_OFFSET] == chapter &&
            n >= STORY_START && n <= sizeof(payload) &&
            (hash(p + HEADER_SIZE, n) ^ get(p + 4, 4)) == get(p + 12, 4);
    }
    if (!valid[0]) return valid[1] ? 1 : 2;
    if (!valid[1]) return 0;
    return (int32_t)(get(first + BANK_SIZE + 4, 4) - get(first + 4, 4)) > 0 ? 1 : 0;
}

bool save_exists(const volatile uint8_t *sram, unsigned chapter) {
    return chapter < CHAPTERS && bank_number(sram, chapter) < 2;
}

static uint8_t difference(const uint8_t *a, const uint8_t *base, unsigned i) {
    return base ? a[i] ^ base[i] : a[i];
}

/* A clear high bit skips unchanged bytes. A set bit introduces literal XOR bytes. */
static bool encode(unsigned *pos, const uint8_t *a, const uint8_t *base, unsigned size) {
    for (unsigned i = 0; i < size;) {
        bool literal = difference(a, base, i) != 0;
        unsigned n = 1;
        while (n < 128 && i + n < size && (difference(a, base, i + n) != 0) == literal) n++;
        if (*pos + 1 + (literal ? n : 0) > sizeof(payload)) return false;
        payload[(*pos)++] = (n - 1) | (literal ? 128 : 0);
        if (literal) for (unsigned j = 0; j < n; j++) payload[(*pos)++] = difference(a, base, i + j);
        i += n;
    }
    return true;
}

static bool decode(unsigned *pos, unsigned end, uint8_t *a, const uint8_t *base, unsigned size) {
    for (unsigned i = 0; i < size;) {
        if (*pos == end) return false;
        unsigned tag = payload[(*pos)++], n = (tag & 127) + 1;
        bool literal = tag & 128;
        if (i + n > size || *pos + (literal ? n : 0) > end) return false;
        for (unsigned j = 0; j < n; j++, i++) {
            a[i] = (base ? base[i] : 0) ^ (literal ? payload[(*pos)++] : 0);
        }
    }
    return true;
}

static volatile uint8_t *side_record(volatile uint8_t *sram, unsigned chapter, unsigned bank) {
    return sram + SIDE_OFFSET + (chapter * 2 + bank) * SIDE_SIZE;
}

static uint32_t objective_check(const volatile uint8_t *record, uint32_t checksum) {
    return (hash(record + OBJECTIVE_FOUND, OBJECTIVE_RECORD_SIZE - OBJECTIVE_FOUND) ^ checksum) & 0xffff;
}

bool save_write(volatile uint8_t *sram, unsigned chapter, const RunState *run) {
    if (chapter >= CHAPTERS) return false;
    ZResume state = z_resume();
    if (!z_valid_resume(&state)) return false;
    put(payload + META_PC, state.pc, 4);
    put(payload + META_RANDOM, state.random, 4);
    put(payload + META_SP, state.sp, 2);
    put(payload + META_BP, state.bp, 2);
    put(payload + META_INPUT, state.input, 2);
    put(payload + META_PARSE, state.parse, 2);
    payload[META_WAITING] = (uint8_t)(state.waiting | (state.death_penalty << 1));
    payload[META_ATTEMPT] = run->attempt;
    payload[META_ROUTE_MARK] = run->route_destination;
    payload[META_NOTES] = run->notes;
    uint32_t tiles = 0;
    const PuzzleMap *puzzle_map = run->puzzle_map;
    if (puzzle_map && puzzle_map->valid) {
        tiles = PUZZLE_MAP_VALID;
        for (unsigned i = 0; i < 9; i++) tiles |= ((uint32_t)puzzle_map->tiles[i] & 7) << (i * 3);
    }
    put(payload + META_PUZZLE_MAP, tiles, 4);
    put(payload + META_SIGHTS, visual_state_save(chapter), 4);
    for (unsigned i = 0; i < VISITED_BYTES; i++) payload[META_SIZE + i] = run->seen[i];
    unsigned end = STORY_START;
    // Saves are cartridge-local: the Z-machine stack image is stored in the
    // target's native byte order (little-endian on the GBA). Do not exchange a
    // save with a big-endian build; every other field is explicit little-endian.
    if (!encode(&end, z_dynamic(), z_original(), z_dynamic_size()) ||
        !encode(&end, z_stack_bytes(), 0, state.sp * 2u)) return false;

    unsigned current = bank_number(sram, chapter);
    unsigned bank = current == 0;
    volatile uint8_t *slot = sram + (chapter * 2 + bank) * BANK_SIZE;
    uint32_t sequence = current < 2 ? get(sram + (chapter * 2 + current) * BANK_SIZE + 4, 4) + 1 : 1;
    put(slot, 0, 4);
    put(slot + 4, sequence, 4);
    put(slot + 8, end, 2);
    put(slot + CHAPTER_OFFSET, chapter, 2);
    uint32_t checksum = hash(payload, end) ^ sequence;
    put(slot + 12, checksum, 4);
    for (unsigned i = 0; i < end; i++) slot[HEADER_SIZE + i] = payload[i];
    write_graph(slot, end, sequence, run->graph, run->transcript, run->transcript_size, run->transcript_trimmed);
    if (run->item_rooms || run->room_attention) {
        volatile uint8_t *side = side_record(sram, chapter, bank);
        for (unsigned i = 0; i < ITEM_ROOM_COUNT; i++)
            side[SIDE_HEADER + i] = run->item_rooms && i < ITEM_OBJECT_LIMIT ? run->item_rooms[i] : 0;
        put(side + SIDE_CLUES, run->clues_read, 2);
        put(side + SIDE_TRIPS, run->trips_made, 2);
        for (unsigned i = 0; i < ROOM_ATTENTION_BYTES; i++)
            side[SIDE_ATTENTION + i] = run->room_attention ? run->room_attention[i] : 0;
        put(side, hash(side + SIDE_HEADER, SIDE_SIZE - SIDE_HEADER) ^ checksum, 4);
        volatile uint8_t *objectives = sram + OBJECTIVE_OFFSET + (chapter * 2 + bank) * OBJECTIVE_RECORD_SIZE;
        put(objectives + OBJECTIVE_FOUND, run->objectives_found, 4);
        put(objectives + OBJECTIVE_DONE, run->objectives_done, 4);
        put(objectives, objective_check(objectives, checksum), 2);
    }
    put(slot, signature, 4);
    return get(slot, 4) == signature && (hash(slot + HEADER_SIZE, end) ^ sequence) == get(slot + 12, 4);
}

bool save_read(const volatile uint8_t *sram, unsigned chapter, RunState *run) {
    if (chapter >= CHAPTERS) return false;
    unsigned index = bank_number(sram, chapter);
    if (index >= 2) return false;
    const volatile uint8_t *slot = sram + (chapter * 2 + index) * BANK_SIZE;
    unsigned end = get(slot + 8, 2);
    for (unsigned i = 0; i < end; i++) payload[i] = slot[HEADER_SIZE + i];
    ZResume state = {get(payload + META_PC, 4), get(payload + META_RANDOM, 4), get(payload + META_SP, 2),
                     get(payload + META_BP, 2), get(payload + META_INPUT, 2), get(payload + META_PARSE, 2),
                     (payload[META_WAITING] & 1) != 0, (payload[META_WAITING] & 2) != 0};
    unsigned pos = STORY_START;
    uint8_t *dynamic, *stack;
    z_scratch(&dynamic, &stack);
    if (!z_valid_resume(&state) || !decode(&pos, end, dynamic, z_original(), z_dynamic_size()) ||
        !decode(&pos, end, stack, 0, state.sp * 2u) || pos != end) return false;
    for (unsigned i = 0; i < VISITED_BYTES; i++) run->seen[i] = payload[META_SIZE + i];
    read_graph(slot, end, run->graph, run->transcript, run->transcript_capacity, &run->transcript_size,
               &run->transcript_trimmed);
    z_load(&state, dynamic, stack);
    visual_state_restore(chapter, get(payload + META_SIGHTS, 4));
    PuzzleMap *puzzle_map = run->puzzle_map;
    if (puzzle_map) {
        uint32_t tiles = get(payload + META_PUZZLE_MAP, 4);
        puzzle_map->valid = (tiles & PUZZLE_MAP_VALID) != 0;
        for (unsigned i = 0; puzzle_map->valid && i < 9; i++)
            puzzle_map->tiles[i] = (PuzzleTile)((tiles >> (i * 3)) & 7);
    }
    run->attempt = payload[META_ATTEMPT];
    run->notes = payload[META_NOTES];
    unsigned mark = payload[META_ROUTE_MARK];
    // A saved final destination can still be unexplored or temporarily blocked.
    run->route_destination = mark != z_global(Z_GLOBAL_LOCATION) ? (uint8_t)mark : 0;
    const volatile uint8_t *objectives = sram + OBJECTIVE_OFFSET + (chapter * 2 + index) * OBJECTIVE_RECORD_SIZE;
    bool objectives_valid = get(objectives, 2) == objective_check(objectives, get(slot + 12, 4));
    run->objectives_found = objectives_valid ? get(objectives + OBJECTIVE_FOUND, 4) : 0;
    run->objectives_done = objectives_valid ? get(objectives + OBJECTIVE_DONE, 4) : 0;
    if (run->item_rooms || run->room_attention) {
        const volatile uint8_t *side = sram + SIDE_OFFSET + (chapter * 2 + index) * SIDE_SIZE;
        bool valid = get(side, 4) == (hash(side + SIDE_HEADER, SIDE_SIZE - SIDE_HEADER) ^ get(slot + 12, 4));
        if (run->item_rooms)
            for (unsigned i = 0; i < ITEM_ROOM_COUNT; i++)
                run->item_rooms[i] = valid && i < ITEM_OBJECT_LIMIT ? side[SIDE_HEADER + i] : 0;
        run->clues_read = valid ? (uint16_t)get(side + SIDE_CLUES, 2) : 0;
        run->trips_made = valid ? (uint16_t)get(side + SIDE_TRIPS, 2) : 0;
        if (run->room_attention)
            for (unsigned i = 0; i < ROOM_ATTENTION_BYTES; i++)
                run->room_attention[i] = valid ? side[SIDE_ATTENTION + i] : 0;
    }
    return true;
}
