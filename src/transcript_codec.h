#ifndef ZORK_TRANSCRIPT_CODEC_H
#define ZORK_TRANSCRIPT_CODEC_H

// Bump when the 128-token vocabulary changes; saves carrying another version
// drop the transcript instead of decoding it with the wrong table.
#define TRANSCRIPT_CODEC_VERSION 0

// An entry may begin with this byte before its encoded text. Story text and
// commands never contain it.
#define TRANSCRIPT_ROOM_ENTRY 1

#include <stdbool.h>
#include <stdint.h>

unsigned transcript_codec_encoded_size(const char *text, unsigned length);
bool transcript_codec_encode(const char *text, unsigned length, uint8_t *out, unsigned capacity,
                             unsigned *encoded_size);
bool transcript_codec_expand(const uint8_t *encoded, unsigned length, char *out, unsigned capacity,
                             unsigned *expanded_size);

#endif
