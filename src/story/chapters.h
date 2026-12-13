#ifndef ZORK_STORY_CHAPTERS_H
#define ZORK_STORY_CHAPTERS_H

#include <stdbool.h>
#include <stdint.h>

enum { CHAPTER_ZORK1, CHAPTER_ZORK2, CHAPTER_ZORK3, CHAPTERS };

// The explored rooms bitmap has one bit per story object below 256.
enum { VISITED_BYTES = 32 };

static inline bool visited_has(const uint8_t visited[VISITED_BYTES], unsigned id) {
    return id && id < VISITED_BYTES * 8 && (visited[id >> 3] & (1u << (id & 7)));
}

#endif
