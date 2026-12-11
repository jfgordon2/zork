#include "save.h"
#include "difficulty.h"
#include "transcript_codec.h"
#include "world_graph.h"
#include "zmachine.h"
#include "visual_state.h"

enum {
    BANK_SIZE = 5120, HEADER_SIZE = 16, RESUME_SIZE = 18,
    CHAPTER_OFFSET = 10, ROUTE_MARK_OFFSET = 11,
    AUDIO_PREFS_OFFSET = SRAM_SIZE - 1,
    DIFFICULTY_PREFS_OFFSET = AUDIO_PREFS_OFFSET - 1,
    // Options added after the first five live in their own byte, stored with
    // their inverted bits so blank SRAM reads as off.
    DIFFICULTY_EXTRA_OFFSET = DIFFICULTY_PREFS_OFFSET - 1,
    DIFFICULTY_BYTE_OPTIONS = 0x1f, DIFFICULTY_EXTRA_SHIFT = 5,
    DIFFICULTY_PREFS_MAGIC = 0x80, LEGACY_EXTRA_CAPACITY = 0x69, LEGACY_ROUTE_GUIDANCE = 1 << 5,
    GRAPH_HEADER_SIZE = 11, GRAPH_MAGIC = 0x4757,
    TRANSCRIPT_HEADER_SIZE = 10, TRANSCRIPT_MAGIC = 0x4c47, TRANSCRIPT_ESCAPE = 0x1b
};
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
    unsigned record = sram[DIFFICULTY_PREFS_OFFSET];
    if (record == LEGACY_EXTRA_CAPACITY) return DIFFICULTY_CAPACITY;
    if ((record & ~(DIFFICULTY_BYTE_OPTIONS | LEGACY_ROUTE_GUIDANCE)) != DIFFICULTY_PREFS_MAGIC) return 0;
    unsigned options = record & DIFFICULTY_BYTE_OPTIONS;
    unsigned extra = sram[DIFFICULTY_EXTRA_OFFSET];
    if ((extra >> 4) == ((extra & 15) ^ 15)) options |= (extra & 15) << DIFFICULTY_EXTRA_SHIFT;
    return options & DIFFICULTY_ALL;
}

void save_write_difficulty(volatile uint8_t *sram, unsigned options) {
    unsigned extra = (options & DIFFICULTY_ALL) >> DIFFICULTY_EXTRA_SHIFT;
    sram[DIFFICULTY_EXTRA_OFFSET] = ((extra ^ 15) << 4) | extra;
    sram[DIFFICULTY_PREFS_OFFSET] = DIFFICULTY_PREFS_MAGIC | (options & DIFFICULTY_BYTE_OPTIONS);
}

static const uint32_t signature = 0x31524f5a;  /* ZOR1 */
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
    AWARD_RECORD_SIZE = 20, AWARD_MAGIC = 0x4341, AWARD_FORMAT = 1,
    AWARD_SEQ = 4, AWARD_BITS = 8, AWARD_HASH = 16,
    ITEM_MAP_OFFSET = AWARD_OFFSET + 2 * AWARD_RECORD_SIZE,
    ITEM_MAP_HEADER = 8, ITEM_MAP_SIZE = ITEM_MAP_HEADER + ITEM_ROOM_COUNT,
    ITEM_MAP_MAGIC = 0x4954454d,
    // Hint nudges: two bits of attention per room, paired with each story bank.
    ROOM_ATTENTION_OFFSET = ITEM_MAP_OFFSET + CHAPTERS * 2 * ITEM_MAP_SIZE,
    ROOM_ATTENTION_HEADER = 4, ROOM_ATTENTION_SIZE = ROOM_ATTENTION_HEADER + ROOM_ATTENTION_BYTES,
    ROOM_ATTENTION_MAGIC = 0x41544e52
};
_Static_assert(ROOM_ATTENTION_OFFSET + CHAPTERS * 2 * ROOM_ATTENTION_SIZE <= DIFFICULTY_EXTRA_OFFSET,
               "saved room attention overlaps preferences");
_Static_assert(AWARD_BITS + ACHIEVEMENT_LEDGER_BYTES == AWARD_HASH,
               "achievement ledger overlaps checksum");

static bool award_record_valid(const volatile uint8_t *record) {
    return get(record, 2) == AWARD_MAGIC && record[2] == AWARD_FORMAT && record[3] == 0 &&
           hash(record + 2, AWARD_HASH - 2) == get(record + AWARD_HASH, 4);
}

static unsigned award_record_index(const volatile uint8_t *first) {
    const volatile uint8_t *second = first + AWARD_RECORD_SIZE;
    bool a = award_record_valid(first), b = award_record_valid(second);
    if (!a) return b ? 1 : 2;
    return b && (int32_t)(get(second + AWARD_SEQ, 4) - get(first + AWARD_SEQ, 4)) > 0 ? 1 : 0;
}

void save_read_achievements(const volatile uint8_t *sram, uint8_t ledger[ACHIEVEMENT_LEDGER_BYTES]) {
    const volatile uint8_t *first = sram + AWARD_OFFSET;
    unsigned index = award_record_index(first);
    for (unsigned i = 0; i < ACHIEVEMENT_LEDGER_BYTES; i++)
        ledger[i] = index < 2 ? first[index * AWARD_RECORD_SIZE + AWARD_BITS + i] : 0;
}

bool save_write_achievements(volatile uint8_t *sram, const uint8_t ledger[ACHIEVEMENT_LEDGER_BYTES]) {
    volatile uint8_t *first = sram + AWARD_OFFSET;
    unsigned current = award_record_index(first);
    uint32_t sequence = current < 2 ? get(first + current * AWARD_RECORD_SIZE + AWARD_SEQ, 4) + 1 : 1;
    volatile uint8_t *record = first + (current == 0 ? AWARD_RECORD_SIZE : 0);
    put(record, 0, 2);
    record[2] = AWARD_FORMAT;
    record[3] = 0;
    put(record + AWARD_SEQ, sequence, 4);
    for (unsigned i = 0; i < ACHIEVEMENT_LEDGER_BYTES; i++) record[AWARD_BITS + i] = ledger[i];
    put(record + AWARD_HASH, hash(record + 2, AWARD_HASH - 2), 4);
    put(record, AWARD_MAGIC, 2);
    return award_record_valid(record);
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
        put(log_header + 4, ((transcript_trimmed || transcript_start != 0) ? 1 : 0) | 4 |
                            (TRANSCRIPT_CODEC_VERSION << 3), 2);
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
    if (!(flags & 4)) return;
    if (((flags >> 3) & 0x1f) != TRANSCRIPT_CODEC_VERSION) return;
    unsigned copy = transcript ? transcript_length : 0;
    if (transcript) {
        if (copy > transcript_capacity) return;
        for (unsigned i = 0; i < copy; i++) transcript[i] = log_data[i];
        if (copy < transcript_capacity) transcript[copy] = 0;
    }
    *transcript_size = copy;
    if (transcript_trimmed) *transcript_trimmed = (flags & 1) != 0;
}

static unsigned bank_number(const volatile uint8_t *sram, unsigned chapter) {
    const volatile uint8_t *first = sram + chapter * 2 * BANK_SIZE;
    bool valid[2];
    for (unsigned i = 0; i < 2; i++) {
        const volatile uint8_t *p = first + i * BANK_SIZE;
        unsigned n = get(p + 8, 2);
        valid[i] = get(p, 4) == signature && p[CHAPTER_OFFSET] == chapter &&
            n >= RESUME_SIZE + VISITED_BYTES && n <= sizeof(payload) &&
            (hash(p + HEADER_SIZE, n) ^ get(p + 4, 4) ^
             ((uint32_t)p[ROUTE_MARK_OFFSET] << 24)) == get(p + 12, 4);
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

bool save_write_run(volatile uint8_t *sram, unsigned chapter, const uint8_t seen[VISITED_BYTES],
                                const WorldGraph *graph, const PuzzleMap *puzzle_map,
                                const uint8_t *transcript, unsigned transcript_size, bool transcript_trimmed,
                    uint8_t attempt, uint8_t route_destination, const uint8_t item_rooms[ITEM_ROOM_COUNT],
                    const uint8_t room_attention[ROOM_ATTENTION_BYTES]) {
    if (chapter >= CHAPTERS) return false;
    ZResume state = z_resume();
    if (!z_valid_resume(&state)) return false;
    put(payload, state.pc, 4);
    put(payload + 4, state.random, 4);
    put(payload + 8, state.sp, 2);
    put(payload + 10, state.bp, 2);
    put(payload + 12, state.input, 2);
    put(payload + 14, state.parse, 2);
    // Bits 1–6 record attempt progress. Bit 7 identifies snapshots that track it.
    payload[16] = (state.waiting ? 1 : 0) | ((attempt & 0x3f) << 1) | 0x80;
    // Previously reserved byte: presentation only, without changing the story snapshot.
    uint8_t presentation = visual_state_save() &
                           (chapter == 0 ? 0x80 : chapter == 1 ? 0x7f : 0x3f);
    // Zork I uses bit 6 for the word-picker clue; Zork II uses it for mist lighting.
    if (chapter == 0 && visual_state_cyclops_clue_read()) presentation |= 0x40;
    uint16_t wizard_spells = chapter == 1 ? visual_state_wizard_spells() : 0;
    if (wizard_spells) presentation |= 0x80;
    bool save_map = chapter == 2 && puzzle_map && puzzle_map->valid;
    bool save_z3_state = chapter == 2;
    if (save_z3_state) {
        presentation = (visual_state_parapet_dial() - 1) & 7;
        presentation |= (visual_state_vista() & 7) << 3;
        if (save_map) presentation |= 0x40;
        presentation |= 0x80;
    }
    put(payload + 17, presentation, 1);
    for (unsigned i = 0; i < VISITED_BYTES; i++) payload[RESUME_SIZE + i] = seen[i];
    unsigned end = RESUME_SIZE + VISITED_BYTES;
    // Saves are cartridge-local: the Z-machine stack image is stored in the
    // target's native byte order (little-endian on the GBA). Do not exchange a
    // save with a big-endian build; every other field is explicit little-endian.
    if (!encode(&end, z_dynamic(), z_original(), z_dynamic_size()) ||
        !encode(&end, z_stack_bytes(), 0, state.sp * 2u)) return false;
    if (wizard_spells) {
        if (end + 2 > sizeof(payload)) return false;
        put(payload + end, wizard_spells, 2);
        end += 2;
    }
    if (save_z3_state) {
        if (end + 4 > sizeof(payload)) return false;
        uint32_t packed = 0;
        if (save_map) {
            for (unsigned i = 0; i < 9; i++) packed |= ((uint32_t)puzzle_map->tiles[i] & 7) << (i * 3);
        }
        packed |= ((uint32_t)visual_state_mirror_arrow() & 7) << 27;
        if (visual_state_mirror_pole_raised()) packed |= 1u << 30;
        if (visual_state_mirror_pine_open()) packed |= 1u << 31;
        for (unsigned i = 0; i < 4; i++) payload[end++] = (uint8_t)(packed >> (i * 8));
    }

    unsigned current = bank_number(sram, chapter);
    volatile uint8_t *slot = sram + chapter * 2 * BANK_SIZE;
    uint32_t sequence = current < 2 ? get(slot + current * BANK_SIZE + 4, 4) + 1 : 1;
    if (current == 0) slot += BANK_SIZE;
    put(slot, 0, 4);
    put(slot + 4, sequence, 4);
    put(slot + 8, end, 2);
    slot[CHAPTER_OFFSET] = (uint8_t)chapter;
    // This was the zero high byte of the chapter field in older saves.
    slot[ROUTE_MARK_OFFSET] = route_destination;
    put(slot + 12, hash(payload, end) ^ sequence ^ ((uint32_t)route_destination << 24), 4);
    for (unsigned i = 0; i < end; i++) slot[HEADER_SIZE + i] = payload[i];
    write_graph(slot, end, sequence, graph, transcript, transcript_size, transcript_trimmed);
    // Pair each item map with its story bank without taking space from the transcript.
    if (item_rooms) {
        volatile uint8_t *item_map = sram + ITEM_MAP_OFFSET + (chapter * 2 + (current == 0)) * ITEM_MAP_SIZE;
        put(item_map, 0, 4);
        for (unsigned i = 0; i < ITEM_ROOM_COUNT; i++) item_map[ITEM_MAP_HEADER + i] = item_rooms[i];
        put(item_map + 4, hash(item_map + ITEM_MAP_HEADER, ITEM_ROOM_COUNT) ^ get(slot + 12, 4), 4);
        put(item_map, ITEM_MAP_MAGIC, 4);
    }
    if (room_attention) {
        volatile uint8_t *record = sram + ROOM_ATTENTION_OFFSET +
                                   (chapter * 2 + (current == 0)) * ROOM_ATTENTION_SIZE;
        for (unsigned i = 0; i < ROOM_ATTENTION_BYTES; i++) record[ROOM_ATTENTION_HEADER + i] = room_attention[i];
        put(record, hash(record + ROOM_ATTENTION_HEADER, ROOM_ATTENTION_BYTES) ^ get(slot + 12, 4) ^
                    ROOM_ATTENTION_MAGIC, 4);
    }
    put(slot, signature, 4);
    return get(slot, 4) == signature &&
        (hash(slot + HEADER_SIZE, end) ^ sequence ^
         ((uint32_t)slot[ROUTE_MARK_OFFSET] << 24)) == get(slot + 12, 4);
}

bool save_write_with_transcript(volatile uint8_t *sram, unsigned chapter, const uint8_t seen[VISITED_BYTES],
                                const WorldGraph *graph, const PuzzleMap *puzzle_map,
                                const uint8_t *transcript, unsigned transcript_size, bool transcript_trimmed) {
    return save_write_run(sram, chapter, seen, graph, puzzle_map, transcript, transcript_size,
                          transcript_trimmed, 1, 0, NULL, NULL); // Caller did not track keyboard use.
}

bool save_write(volatile uint8_t *sram, unsigned chapter, const uint8_t seen[VISITED_BYTES],
                const WorldGraph *graph, const PuzzleMap *puzzle_map) {
    return save_write_with_transcript(sram, chapter, seen, graph, puzzle_map, 0, 0, false);
}

bool save_read_run(const volatile uint8_t *sram, unsigned chapter, uint8_t seen[VISITED_BYTES],
                               WorldGraph *graph, PuzzleMap *puzzle_map, uint8_t *transcript,
                               unsigned transcript_capacity, unsigned *transcript_size, bool *transcript_trimmed,
                   uint8_t *attempt, uint8_t *route_destination, uint8_t item_rooms[ITEM_ROOM_COUNT],
                   uint8_t room_attention[ROOM_ATTENTION_BYTES]) {
    if (chapter >= CHAPTERS) return false;
    unsigned index = bank_number(sram, chapter);
    if (index >= 2) return false;
    const volatile uint8_t *slot = sram + (chapter * 2 + index) * BANK_SIZE;
    unsigned end = get(slot + 8, 2);
    for (unsigned i = 0; i < end; i++) payload[i] = slot[HEADER_SIZE + i];
    bool has_z3_state = chapter == 2 && (payload[17] & 0x80) != 0;
    bool has_wizard_spells = chapter == 1 && (payload[17] & 0x80) != 0;
    unsigned story_end = end;
    if (has_z3_state) {
        if (story_end < RESUME_SIZE + VISITED_BYTES + 4) return false;
        story_end -= 4;
    }
    if (has_wizard_spells) {
        if (story_end < RESUME_SIZE + VISITED_BYTES + 2) return false;
        story_end -= 2;
    }
    ZResume state = {get(payload, 4), get(payload + 4, 4), get(payload + 8, 2), get(payload + 10, 2),
                     get(payload + 12, 2), get(payload + 14, 2), (payload[16] & 1) != 0};
    unsigned pos = RESUME_SIZE + VISITED_BYTES;
    uint8_t *dynamic, *stack;
    z_scratch(&dynamic, &stack);
    if (!z_valid_resume(&state) || !decode(&pos, story_end, dynamic, z_original(), z_dynamic_size()) ||
        !decode(&pos, story_end, stack, 0, state.sp * 2u) || pos != story_end) return false;
    for (unsigned i = 0; i < VISITED_BYTES; i++) seen[i] = payload[RESUME_SIZE + i];
    read_graph(slot, end, graph, transcript, transcript_capacity, transcript_size, transcript_trimmed);
    z_load(&state, dynamic, stack);
    uint8_t presentation = chapter == 2 ? payload[17] & 0x38 :
                           chapter == 1 ? payload[17] & 0x7f : payload[17] & 0x80;
    visual_state_restore(presentation);
    if (chapter == 0 && (payload[17] & 0x40)) visual_state_mark_cyclops_clue_read();
    if (has_wizard_spells) visual_state_restore_wizard_spells(get(payload + story_end, 2));
    uint32_t packed = 0;
    if (has_z3_state) {
        packed = (uint32_t)payload[story_end] |
                 ((uint32_t)payload[story_end + 1] << 8) |
                 ((uint32_t)payload[story_end + 2] << 16) |
                 ((uint32_t)payload[story_end + 3] << 24);
        visual_state_restore_z3((payload[17] & 7) + 1, (packed >> 27) & 7,
                                (packed & (1u << 30)) != 0, (packed & (1u << 31)) != 0);
    }
    if (puzzle_map) {
        puzzle_map->valid = false;
        if (has_z3_state && (payload[17] & 0x40)) {
            for (unsigned i = 0; i < 9; i++) puzzle_map->tiles[i] = (PuzzleTile)((packed >> (i * 3)) & 7);
            puzzle_map->valid = true;
        }
    }
    // A legacy snapshot has no evidence of a controller-only run.
    if (attempt) *attempt = payload[16] & 0x80 ? (payload[16] >> 1) & 0x3f : 1;
    if (route_destination) {
        unsigned mark = slot[ROUTE_MARK_OFFSET];
        // A saved final destination can still be unexplored or temporarily blocked.
        *route_destination = mark != z_global(Z_GLOBAL_LOCATION) ? (uint8_t)mark : 0;
    }
    if (item_rooms) {
        const volatile uint8_t *item_map = sram + ITEM_MAP_OFFSET + (chapter * 2 + index) * ITEM_MAP_SIZE;
        bool valid = get(item_map, 4) == ITEM_MAP_MAGIC && get(item_map + 4, 4) ==
            (hash(item_map + ITEM_MAP_HEADER, ITEM_ROOM_COUNT) ^ get(slot + 12, 4));
        for (unsigned i = 0; i < ITEM_ROOM_COUNT; i++)
            item_rooms[i] = valid ? item_map[ITEM_MAP_HEADER + i] : 0;
    }
    if (room_attention) {
        const volatile uint8_t *record = sram + ROOM_ATTENTION_OFFSET + (chapter * 2 + index) * ROOM_ATTENTION_SIZE;
        bool valid = get(record, 4) == (hash(record + ROOM_ATTENTION_HEADER, ROOM_ATTENTION_BYTES) ^
                                        get(slot + 12, 4) ^ ROOM_ATTENTION_MAGIC);
        for (unsigned i = 0; i < ROOM_ATTENTION_BYTES; i++)
            room_attention[i] = valid ? record[ROOM_ATTENTION_HEADER + i] : 0;
    }
    return true;
}

bool save_read_with_transcript(const volatile uint8_t *sram, unsigned chapter, uint8_t seen[VISITED_BYTES],
                               WorldGraph *graph, PuzzleMap *puzzle_map, uint8_t *transcript,
                               unsigned transcript_capacity, unsigned *transcript_size, bool *transcript_trimmed) {
    return save_read_run(sram, chapter, seen, graph, puzzle_map, transcript, transcript_capacity,
                         transcript_size, transcript_trimmed, 0, 0, NULL, NULL);
}

bool save_read(const volatile uint8_t *sram, unsigned chapter, uint8_t seen[VISITED_BYTES],
               WorldGraph *graph, PuzzleMap *puzzle_map) {
    return save_read_with_transcript(sram, chapter, seen, graph, puzzle_map, 0, 0, 0, 0);
}
