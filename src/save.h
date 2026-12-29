#ifndef ZORK_SAVE_H
#define ZORK_SAVE_H

#include <stdbool.h>
#include <stdint.h>
#include "audio.h"
#include "puzzle_map.h"
#include "world_graph.h"
#include "story/chapters.h"

// No story has an object numbered ITEM_OBJECT_LIMIT or more, so the side
// record keeps the clues read and the trips made in the item slots past it.
enum { SRAM_SIZE = 32768, ACHIEVEMENT_LEDGER_BYTES = 8,
       ITEM_ROOM_COUNT = 256, ROOM_ATTENTION_BYTES = ITEM_ROOM_COUNT / 4, ITEM_OBJECT_LIMIT = 252 };

bool save_read_audio(const volatile uint8_t *sram, AudioLevel *music, AudioLevel *effects);
void save_write_audio(volatile uint8_t *sram, AudioLevel music, AudioLevel effects);
unsigned save_read_difficulty(const volatile uint8_t *sram);
void save_write_difficulty(volatile uint8_t *sram, unsigned options);

// Three bytes of control tip preferences share the redundant achievement records.
uint32_t save_read_tips(const volatile uint8_t *sram);
bool save_write_tips(volatile uint8_t *sram, uint32_t tips);

void save_read_achievements(const volatile uint8_t *sram, uint8_t ledger[ACHIEVEMENT_LEDGER_BYTES]);
bool save_write_achievements(volatile uint8_t *sram, const uint8_t ledger[ACHIEVEMENT_LEDGER_BYTES]);

// What a story save keeps beside the story itself. A NULL pointer skips that part:
// it is not written (item_rooms and room_attention write as zeros while the
// other is kept), and on reading it is left alone. The objectives are written
// with item_rooms and room_attention, and read as none when they were not.
typedef struct {
    uint8_t *seen;                  // VISITED_BYTES, one bit per room seen lit
    WorldGraph *graph;
    PuzzleMap *puzzle_map;          // Zork III's Royal Puzzle, when known
    uint8_t *transcript;            // compact token stream with NUL-delimited entries
    unsigned transcript_size;       // bytes used; set on reading
    unsigned transcript_capacity;   // room in transcript when reading
    bool transcript_trimmed;        // older entries were dropped to fit
    uint8_t attempt;                // award_attempt: milestones toward a controller-only run
    uint8_t route_destination;      // the route's final room, or 0
    uint8_t notes;                  // the story's notes (WorldKnowledge.notes)
    uint32_t objectives_found;      // objectives the player has met (WorldKnowledge)
    uint32_t objectives_done;       // and those finished
    uint16_t clues_read;            // the story's objective notes read (WorldKnowledge)
    uint16_t trips_made;            // the story's logged trips made (WorldKnowledge)
    uint8_t *item_rooms;            // ITEM_ROOM_COUNT, where each item was last seen
    uint8_t *room_attention;        // ROOM_ATTENTION_BYTES
} RunState;

bool save_exists(const volatile uint8_t *sram, unsigned chapter);
bool save_write(volatile uint8_t *sram, unsigned chapter, const RunState *run);
bool save_read(const volatile uint8_t *sram, unsigned chapter, RunState *run);

#endif
