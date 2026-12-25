#ifndef ZORK3_ROYAL_PUZZLE_H
#define ZORK3_ROYAL_PUZZLE_H

#include <stdbool.h>
#include <stdint.h>

// Positions of Zork III's Royal Puzzle, shared by the cartridge and by
// tools/royal_puzzle.c, which finds the ones that can still be won.
// Squares are numbered from 0 by rows of six, and a set of them is a bit mask.
// Pushes depend only on where the blocks are, which squares the player can
// walk to, and whether the book has been picked up.
enum { PUZZLE_SIDE = 6, PUZZLE_SQUARES = 36, PUZZLE_OPENING = 0, PUZZLE_LADDER_EXIT = 1, PUZZLE_BOOK_SQUARE = 21 };
#define PUZZLE_BIT(square) (1ull << (square))
#define PUZZLE_FULL ((1ull << PUZZLE_SQUARES) - 1)
#define PUZZLE_WEST_EDGE 0x041041041ull // the first square of each row

typedef struct {
    uint64_t marble, sandstone; // sandstone without the two ladder blocks
    uint8_t ladder;             // the block whose ladder reaches the opening
    uint8_t bad_ladder;         // the one whose ladder is on the wrong side
    uint8_t player;
    bool book;                  // taken from its square
} PuzzlePosition;

static inline uint64_t puzzle_blocked(const PuzzlePosition *at) {
    return at->marble | at->sandstone | PUZZLE_BIT(at->ladder) | PUZZLE_BIT(at->bad_ladder);
}

// The squares the player can walk to. A diagonal step needs a clear square
// beside it, so it never reaches further than the straight ones.
static inline uint64_t puzzle_reach(uint64_t blocked, unsigned player) {
    uint64_t open = PUZZLE_FULL & ~blocked, reach = PUZZLE_BIT(player), before;
    do {
        before = reach;
        reach |= ((reach << 1 & ~PUZZLE_WEST_EDGE) | (reach >> 1 & ~(PUZZLE_WEST_EDGE << 5)) |
                  reach << PUZZLE_SIDE | reach >> PUZZLE_SIDE) & open;
    } while (reach != before);
    return reach;
}

static inline unsigned puzzle_first_square(uint64_t squares) {
    unsigned square = 0;
    while (!(squares >> square & 1)) square++;
    return square;
}

// One number for every position with the same pushes ahead of it.
static inline uint64_t puzzle_key(const PuzzlePosition *at, uint64_t reach) {
    return at->sandstone | (uint64_t)at->ladder << 36 | (uint64_t)at->bad_ladder << 42 |
           (uint64_t)puzzle_first_square(reach) << 48 | (uint64_t)at->book << 54;
}

// The winnable positions are kept as an xor filter: a key's three slots
// combine to its check byte. Every winnable key matches; about one lost key in
// 256 does too, so a wrong answer only ever keeps the alert quiet.
typedef struct { uint32_t slot[3]; uint8_t check; } PuzzleSlots;

static inline uint32_t puzzle_mix(uint32_t n) {
    n = (n ^ n >> 16) * 0x85ebca6bu;
    n = (n ^ n >> 13) * 0xc2b2ae35u;
    return n ^ n >> 16;
}

static inline PuzzleSlots puzzle_slots(uint64_t key, uint32_t seed, uint32_t third) {
    uint32_t a = puzzle_mix((uint32_t)key ^ seed);
    uint32_t b = puzzle_mix((uint32_t)(key >> 32) + a * 5 + 0x9e3779b9u);
    uint32_t c = puzzle_mix(a ^ (b << 7 | b >> 25));
    uint32_t d = puzzle_mix(b + c);
    return (PuzzleSlots){{(uint32_t)((uint64_t)b * third >> 32), third + (uint32_t)((uint64_t)c * third >> 32),
                          2 * third + (uint32_t)((uint64_t)d * third >> 32)}, (uint8_t)(b ^ c ^ d)};
}

// Whether the player can still take the book up the ladder.
bool puzzle_winnable(const PuzzlePosition *at);

#endif
