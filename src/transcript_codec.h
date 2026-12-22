#ifndef ZORK_TRANSCRIPT_CODEC_H
#define ZORK_TRANSCRIPT_CODEC_H

// Bump when the 128-token vocabulary changes; saves carrying another version
// drop the transcript instead of decoding it with the wrong table.
#define TRANSCRIPT_CODEC_VERSION 0

#include <stdbool.h>
#include <stdint.h>

// Optional entry prefixes mark pinned room text. These bytes cannot appear
// in story text or commands.
enum { TRANSCRIPT_ROOM_ENTRY = 1, TRANSCRIPT_ROOM_DESCRIPTION = 2, TRANSCRIPT_ROOM_DARKNESS = 3 };

static inline bool transcript_room_marker(uint8_t byte) {
    return byte >= TRANSCRIPT_ROOM_ENTRY && byte <= TRANSCRIPT_ROOM_DARKNESS;
}

unsigned transcript_codec_encoded_size(const char *text, unsigned length);
// False when the encoding does not fit capacity, leaving part of it in out.
bool transcript_codec_encode(const char *text, unsigned length, uint8_t *out, unsigned capacity,
                             unsigned *encoded_size);
bool transcript_codec_expand(const uint8_t *encoded, unsigned length, char *out, unsigned capacity,
                             unsigned *expanded_size);

#endif
