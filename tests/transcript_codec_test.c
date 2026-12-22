// Checks that the transcript encoder's token index finds what trying every token at every
// position finds: the longest token there, or the first of equal ones. Saves hold these
// bytes, so the two must match exactly, over the text of every recorded route and over
// random mixes of tokens and bytes.
#include <assert.h>
#include <stdio.h>
#include <string.h>

#include "route_text.h"
#include "transcript_codec.h"

enum { TOKENS = 128, TOKEN_BASE = 0x80, ESCAPE = 0x1b, TEXT_MAX = 64 * 1024 };

static char tokens[TOKENS][32];
static unsigned token_length[TOKENS];
static char text[TEXT_MAX];
static unsigned text_size;
static unsigned long entries, characters;

// The vocabulary as the decoder has it: each high byte expands to its token.
static void read_tokens(void) {
    for (unsigned i = 0; i < TOKENS; i++) {
        uint8_t code = (uint8_t)(TOKEN_BASE + i);
        assert(transcript_codec_expand(&code, 1, tokens[i], sizeof(tokens[i]), &token_length[i]));
        assert(token_length[i]);
    }
}

static unsigned reference_encode(const char *s, unsigned length, uint8_t *out) {
    unsigned size = 0;
    for (unsigned pos = 0; pos < length;) {
        unsigned best = 0, token = 0;
        for (unsigned i = 0; i < TOKENS; i++) {
            if (token_length[i] <= best || token_length[i] > length - pos) continue;
            if (memcmp(s + pos, tokens[i], token_length[i])) continue;
            best = token_length[i];
            token = i;
        }
        if (best) {
            out[size++] = (uint8_t)(TOKEN_BASE + token);
            pos += best;
            continue;
        }
        uint8_t value = (uint8_t)s[pos++];
        if (value == ESCAPE || value >= TOKEN_BASE) out[size++] = ESCAPE;
        out[size++] = value;
    }
    return size;
}

static void check_encoding(const char *s, unsigned length) {
    static uint8_t expected[2 * TEXT_MAX], encoded[2 * TEXT_MAX + 1];
    unsigned size = reference_encode(s, length, expected), encoded_size = 0;
    assert(transcript_codec_encoded_size(s, length) == size);
    // Just enough room is enough, one byte less is not, and neither writes past it.
    encoded[size] = 0xa5;
    assert(transcript_codec_encode(s, length, encoded, size, &encoded_size));
    assert(encoded_size == size && !memcmp(encoded, expected, size) && encoded[size] == 0xa5);
    if (size) {
        encoded[size - 1] = 0xa5;
        assert(!transcript_codec_encode(s, length, encoded, size - 1, &encoded_size));
        assert(encoded[size - 1] == 0xa5);
    }
    entries++;
    characters += length;
}

static void add_text(unsigned room, const char *s, size_t size) {
    (void)room;
    assert(size <= sizeof(text) - text_size);
    memcpy(text + text_size, s, size);
    text_size += (unsigned)size;
}

static void check_turn(const char *command) {
    char line[1024];
    int length = snprintf(line, sizeof(line), "> %s\n", command);
    assert(length > 0 && (unsigned)length < sizeof(line));
    check_encoding(line, (unsigned)length);
    check_encoding(text, text_size);
    text_size = 0;
}

static unsigned random_below(unsigned limit) {
    static uint32_t state = 1;
    state = state * 1664525u + 1013904223u;
    return (state >> 16) % limit;
}

// Tokens whole and cut short, so that text often ends partway through one, and any byte.
static void check_random(void) {
    for (unsigned round = 0; round < 20000; round++) {
        text_size = 0;
        for (unsigned pieces = random_below(40); pieces; pieces--) {
            unsigned i = random_below(TOKENS), kind = random_below(8);
            char byte = (char)random_below(256);
            if (kind < 4) add_text(0, tokens[i], token_length[i]);
            else if (kind < 7) add_text(0, tokens[i], random_below(token_length[i]) + 1);
            else add_text(0, &byte, 1);
        }
        check_encoding(text, text_size);
    }
    text_size = 0;
}

int main(void) {
    read_tokens();
    for (unsigned i = 0; i < TOKENS; i++) check_encoding(tokens[i], token_length[i]);
    for (unsigned chapter = 0; chapter < 3; chapter++)
        for (unsigned k = 0; k < ROUTE_KINDS; k++) route_text_play(chapter, route_kinds[k], add_text, check_turn);
    check_random();
    printf("The transcript encoder matched a full token search over %lu entries, %lu characters.\n",
           entries, characters);
    return 0;
}
