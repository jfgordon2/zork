#include "royal_puzzle.h"
#include "royal_puzzle.inc"

bool puzzle_winnable(const PuzzlePosition *at) {
    uint64_t key = puzzle_key(at, puzzle_reach(puzzle_blocked(at), at->player));
    PuzzleSlots slots = puzzle_slots(key, PUZZLE_FILTER_SEED, PUZZLE_FILTER_THIRD);
    return (puzzle_filter[slots.slot[0]] ^ puzzle_filter[slots.slot[1]] ^ puzzle_filter[slots.slot[2]]) == slots.check;
}
