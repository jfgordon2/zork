#ifndef ZORK_SAVE_H
#define ZORK_SAVE_H

#include <stdbool.h>
#include <stdint.h>
#include "audio.h"
#include "puzzle_map.h"
#include "world_graph.h"

enum { CHAPTERS = 3, VISITED_BYTES = 32, SRAM_SIZE = 32768, ACHIEVEMENT_LEDGER_BYTES = 8,
       ITEM_ROOM_COUNT = 256, ROOM_ATTENTION_BYTES = ITEM_ROOM_COUNT / 4 };

// The saved visited map has one bit per story object below 256. Rooms set
// their bit when seen lit; a few non-room objects are used as extra flags.
static inline bool visited_has(const uint8_t visited[VISITED_BYTES], unsigned id) {
    return id && id < VISITED_BYTES * 8 && (visited[id >> 3] & (1u << (id & 7)));
}

bool save_read_audio(const volatile uint8_t *sram, AudioLevel *music, AudioLevel *effects);
void save_write_audio(volatile uint8_t *sram, AudioLevel music, AudioLevel effects);
unsigned save_read_difficulty(const volatile uint8_t *sram);
void save_write_difficulty(volatile uint8_t *sram, unsigned options);

void save_read_achievements(const volatile uint8_t *sram, uint8_t ledger[ACHIEVEMENT_LEDGER_BYTES]);
bool save_write_achievements(volatile uint8_t *sram, const uint8_t ledger[ACHIEVEMENT_LEDGER_BYTES]);

bool save_write_run(volatile uint8_t *sram, unsigned chapter, const uint8_t seen[VISITED_BYTES],
                    const WorldGraph *graph, const PuzzleMap *puzzle_map,
                    const uint8_t *transcript, unsigned transcript_size, bool transcript_trimmed,
                    uint8_t attempt, uint8_t route_destination, const uint8_t item_rooms[ITEM_ROOM_COUNT],
                    const uint8_t room_attention[ROOM_ATTENTION_BYTES]);
bool save_read_run(const volatile uint8_t *sram, unsigned chapter, uint8_t seen[VISITED_BYTES],
                   WorldGraph *graph, PuzzleMap *puzzle_map, uint8_t *transcript,
                   unsigned transcript_capacity, unsigned *transcript_size, bool *transcript_trimmed,
                   uint8_t *attempt, uint8_t *route_destination, uint8_t item_rooms[ITEM_ROOM_COUNT],
                   uint8_t room_attention[ROOM_ATTENTION_BYTES]);

bool save_exists(const volatile uint8_t *sram, unsigned chapter);
bool save_write(volatile uint8_t *sram, unsigned chapter, const uint8_t seen[VISITED_BYTES],
                const WorldGraph *graph, const PuzzleMap *puzzle_map);
bool save_read(const volatile uint8_t *sram, unsigned chapter, uint8_t seen[VISITED_BYTES],
               WorldGraph *graph, PuzzleMap *puzzle_map);
bool save_write_with_transcript(volatile uint8_t *sram, unsigned chapter, const uint8_t seen[VISITED_BYTES],
                                const WorldGraph *graph, const PuzzleMap *puzzle_map,
                                /* Compact token stream with NUL-delimited entries. */
                                const uint8_t *transcript, unsigned transcript_size, bool transcript_trimmed);
bool save_read_with_transcript(const volatile uint8_t *sram, unsigned chapter, uint8_t seen[VISITED_BYTES],
                               WorldGraph *graph, PuzzleMap *puzzle_map, uint8_t *transcript,
                               /* Receives the compact token stream with NUL-delimited entries. */
                               unsigned transcript_capacity, unsigned *transcript_size, bool *transcript_trimmed);

#endif
