// Finds every Royal Puzzle position (Zork III) the player can reach and still
// win, and writes them as the filter that src/story/zork3/royal_puzzle.c reads.
//
// Usage: royal-puzzle OUTPUT.inc
//
// The search goes forward from the entrance over every push, then backward
// from each position where the player, with the book, stands under the opening
// beside the ladder block.

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "../src/story/zork3/royal_puzzle.h"

enum { TABLE_BITS = 24, TABLE_SIZE = 1 << TABLE_BITS, MAX_POSITIONS = 12000000, MAX_PUSHES = 72000000 };

// The story's own layout: # marble, s sandstone, L and l the ladder blocks.
static const char layout[] =
    ".s..s."
    "s.#.L."
    "....#."
    "l..ss."
    "..s..."
    "##...#";

static uint64_t *position, marble;
static uint32_t *table, *from, *to, positions, pushes;
static uint8_t *winnable;

static void fail(const char *why) {
    fprintf(stderr, "royal-puzzle: %s\n", why);
    exit(1);
}

static void *allocate(size_t count, size_t size) {
    void *memory = calloc(count, size);
    if (!memory) fail("out of memory");
    return memory;
}

static PuzzlePosition unpack(uint64_t key) {
    return (PuzzlePosition){.marble = marble, .sandstone = key & PUZZLE_FULL, .ladder = key >> 36 & 63,
                            .bad_ladder = key >> 42 & 63, .player = key >> 48 & 63, .book = key >> 54 & 1};
}

static uint32_t find_or_add(const PuzzlePosition *at) {
    uint64_t key = puzzle_key(at, puzzle_reach(puzzle_blocked(at), at->player));
    uint32_t place = (uint32_t)(key * 0x9e3779b97f4a7c15ull >> (64 - TABLE_BITS));
    while (table[place]) {
        if (position[table[place] - 1] == key) return table[place] - 1;
        place = (place + 1) % TABLE_SIZE;
    }
    if (positions == MAX_POSITIONS) fail("more positions than expected");
    position[positions] = key;
    table[place] = ++positions;
    return positions - 1;
}

static void add_push(uint32_t index, const PuzzlePosition *next) {
    if (pushes == MAX_PUSHES) fail("more pushes than expected");
    from[pushes] = index;
    to[pushes++] = find_or_add(next);
}

static void push_from(uint32_t index) {
    static const int steps[4][2] = {{-1, 0}, {0, 1}, {1, 0}, {0, -1}};
    PuzzlePosition at = unpack(position[index]);
    uint64_t blocked = puzzle_blocked(&at), reach = puzzle_reach(blocked, at.player);
    for (int square = 0; square < PUZZLE_SQUARES; square++) {
        if (!(reach >> square & 1)) continue;
        for (int way = 0; way < 4; way++) {
            int row = square / PUZZLE_SIDE + 2 * steps[way][0], column = square % PUZZLE_SIDE + 2 * steps[way][1];
            if (row < 0 || row >= PUZZLE_SIDE || column < 0 || column >= PUZZLE_SIDE) continue;
            int landing = row * PUZZLE_SIDE + column, block = (square + landing) / 2;
            if ((marble >> block & 1) || !(blocked >> block & 1) || (blocked >> landing & 1)) continue;
            PuzzlePosition next = at;
            if (block == at.ladder) next.ladder = (uint8_t)landing;
            else if (block == at.bad_ladder) next.bad_ladder = (uint8_t)landing;
            else next.sandstone = (at.sandstone & ~PUZZLE_BIT(block)) | PUZZLE_BIT(landing);
            next.player = (uint8_t)block; // a push takes the player along
            add_push(index, &next);
        }
    }
    // The book may be taken once it is in reach, or left there.
    if (!at.book && (reach >> PUZZLE_BOOK_SQUARE & 1)) {
        PuzzlePosition next = at;
        next.book = true;
        add_push(index, &next);
    }
    // A player killed here (the sword will do it) can climb back in at the
    // opening, among blocks as they were left. It is no push, so it only adds
    // positions to look up and never makes one winnable.
    if (!(blocked >> PUZZLE_OPENING & 1)) {
        at.player = PUZZLE_OPENING;
        find_or_add(&at);
    }
}

static bool at_exit(uint64_t key) {
    PuzzlePosition at = unpack(key);
    return at.book && at.ladder == PUZZLE_LADDER_EXIT && at.player == PUZZLE_OPENING;
}

static uint32_t mark_winnable(void) {
    uint32_t *first = allocate(positions + 2u, sizeof *first), *before = allocate(pushes, sizeof *before);
    uint32_t *queue = allocate(positions, sizeof *queue), queued = 0;
    for (uint32_t i = 0; i < pushes; i++) first[to[i] + 2]++;
    for (uint32_t i = 2; i < positions + 2; i++) first[i] += first[i - 1];
    for (uint32_t i = 0; i < pushes; i++) before[first[to[i] + 1]++] = from[i];
    for (uint32_t i = 0; i < positions; i++)
        if (at_exit(position[i])) winnable[i] = 1, queue[queued++] = i;
    for (uint32_t head = 0; head < queued; head++)
        for (uint32_t i = first[queue[head]]; i < first[queue[head] + 1]; i++)
            if (!winnable[before[i]]) winnable[before[i]] = 1, queue[queued++] = before[i];
    free(first), free(before), free(queue);
    return queued;
}

// Peels keys off slots only they use, then fills the slots in reverse order.
static bool build_filter(const uint64_t *keys, uint32_t count, uint32_t seed, uint32_t third, uint8_t *filter) {
    uint32_t size = 3 * third, *uses = allocate(size, sizeof *uses), *held = allocate(size, sizeof *held);
    uint32_t *order = allocate(count, sizeof *order), *slot = allocate(count, sizeof *slot), peeled = 0;
    uint32_t *pending = allocate(size + 3 * (size_t)count, sizeof *pending), waiting = 0;
    for (uint32_t i = 0; i < count; i++) {
        PuzzleSlots at = puzzle_slots(keys[i], seed, third);
        for (int s = 0; s < 3; s++) uses[at.slot[s]]++, held[at.slot[s]] ^= i;
    }
    for (uint32_t i = 0; i < size; i++) if (uses[i] == 1) pending[waiting++] = i;
    while (waiting) {
        uint32_t alone = pending[--waiting];
        if (uses[alone] != 1) continue;
        uint32_t key = held[alone];
        order[peeled] = key, slot[peeled++] = alone;
        PuzzleSlots at = puzzle_slots(keys[key], seed, third);
        for (int s = 0; s < 3; s++) {
            held[at.slot[s]] ^= key;
            if (--uses[at.slot[s]] == 1) pending[waiting++] = at.slot[s];
        }
    }
    memset(filter, 0, size);
    for (uint32_t i = peeled; peeled == count && i--;) {
        PuzzleSlots at = puzzle_slots(keys[order[i]], seed, third);
        filter[slot[i]] = at.check ^ filter[at.slot[0]] ^ filter[at.slot[1]] ^ filter[at.slot[2]];
    }
    free(uses), free(held), free(order), free(slot), free(pending);
    return peeled == count;
}

int main(int argc, char **argv) {
    if (argc != 2) fail("usage: royal-puzzle OUTPUT.inc");
    position = allocate(MAX_POSITIONS, sizeof *position);
    winnable = allocate(MAX_POSITIONS, sizeof *winnable);
    table = allocate(TABLE_SIZE, sizeof *table);
    from = allocate(MAX_PUSHES, sizeof *from);
    to = allocate(MAX_PUSHES, sizeof *to);
    PuzzlePosition start = {.player = PUZZLE_OPENING};
    for (unsigned i = 0; i < PUZZLE_SQUARES; i++) {
        if (layout[i] == '#') marble |= PUZZLE_BIT(i);
        if (layout[i] == 's') start.sandstone |= PUZZLE_BIT(i);
        if (layout[i] == 'L') start.ladder = (uint8_t)i;
        if (layout[i] == 'l') start.bad_ladder = (uint8_t)i;
    }
    start.marble = marble;
    find_or_add(&start);
    for (uint32_t i = 0; i < positions; i++) push_from(i);
    uint32_t count = mark_winnable();
    if (!winnable[0]) fail("the starting position can't be won");

    uint64_t *keys = allocate(count, sizeof *keys);
    for (uint32_t i = 0, k = 0; i < positions; i++) if (winnable[i]) keys[k++] = position[i];
    uint32_t third = (uint32_t)((count * 123ull / 100 + 32) / 3 + 1), seed = 1;
    uint8_t *filter = allocate(3 * (size_t)third, 1);
    while (!build_filter(keys, count, seed, third, filter)) if (++seed > 100) fail("no filter seed worked");
    uint32_t unseen = 0;
    for (uint32_t i = 0; i < positions; i++) {
        PuzzleSlots at = puzzle_slots(position[i], seed, third);
        bool match = !(filter[at.slot[0]] ^ filter[at.slot[1]] ^ filter[at.slot[2]] ^ at.check);
        if (winnable[i] && !match) fail("the filter misses a winnable position");
        unseen += match && !winnable[i];
    }

    FILE *out = fopen(argv[1], "w");
    if (!out) fail("can't write the output");
    fprintf(out, "// Written by tools/royal_puzzle.c: %u of %u positions can be won; %u lost ones pass as winnable.\n"
            "enum { PUZZLE_FILTER_SEED = %u, PUZZLE_FILTER_THIRD = %u };\nstatic const uint8_t puzzle_filter[] = {",
            count, positions, unseen, seed, third);
    for (uint32_t i = 0; i < 3 * third; i++) fprintf(out, "%s%u,", i % 24 ? "" : "\n", filter[i]);
    fputs("\n};\n", out);
    if (fclose(out)) fail("can't write the output");
    return 0;
}
