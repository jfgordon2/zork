#include "transcript_codec.h"

enum { ESCAPE = 0x1b, TOKEN_BASE = 0x80 };

// Shared 128-entry byte-pair vocabulary trained on complete Zork I–III playthroughs.
// Frequent subword fragments are intentional; freeze this mapping once cartridge saves ship.
static const char *const tokens[] = {
    "e ", "th", "s ", "in", " a", "er", " th", "  ", "ou", "st", "d ", " the ",
    "is ", "or", "> ", "en", "ar", "on", "t ", "\nT", "an", "ro", "of", ". ",
    "ea", "ll", " s", "ing", "om", "\nTh", "y ", "to", " b", "ed ", " w", " an",
    "as", "it", " c", "    ", "is a", "lo", " a ", "es", "ch", " h", "at", "all",
    "est", "e.", "ere ", "es ", "id", "\nThe ", "ak", "el", "you", "ed", ", ",
    "ing ", "orth", "outh", "ck", "ow", " and ", "You", "north", "re", "ag", "..",
    ". T", "of the ", "is a ", "li", "south", "\nYou", "re ", "Ro", "east", "ass",
    "Room", "ol", " is ", "ent", " d", "ra", " f", "et", "room", "wa", "gh", "west",
    "la", "\n    ", ". Th", "al", " p", "e p", "ith", "ri", "of ", "\nThere ", "im", "ear",
    "to the ", "bl", "un", "ver", "ere.", "hi", "bo", "op", ".\n", "the ", "ge ",
    " are ", " in", "ha", "ic", "ve ", "ur", "oor", "pp", "ir", "  +", "ta", "rea", "se"
};
#define TOKEN_COUNT (sizeof(tokens) / sizeof(tokens[0]))
_Static_assert(TOKEN_COUNT == 128, "transcript token IDs use all 128 high-byte values");

// The tokens grouped by first character, longest first, so that the first match is the
// best one. Those that start with character c are at token_starts[c] up to
// token_starts[c + 1]. tools/train_transcript_tokens.py writes both tables with the
// vocabulary, and tests/transcript_codec_test.c checks them.
static const uint8_t token_order[TOKEN_COUNT] = {
    101, 53, 93, 75, 29, 19, 11, 64, 115, 39, 82, 6, 35, 42, 116, 124,
    4, 7, 26, 32, 34, 38, 45, 84, 86, 96, 58, 94, 70, 23, 69, 112,
    14, 80, 77, 65, 47, 79, 16, 20, 36, 46, 54, 68, 95, 105, 110, 44,
    62, 10, 50, 78, 108, 33, 48, 51, 83, 97, 103, 0, 5, 15, 24, 43,
    49, 55, 57, 87, 114, 90, 109, 117, 72, 40, 59, 12, 27, 98, 3, 37,
    52, 102, 118, 123, 25, 41, 73, 92, 66, 71, 60, 61, 100, 121, 8, 13,
    17, 22, 28, 63, 81, 111, 122, 88, 76, 126, 21, 67, 85, 99, 74, 2,
    9, 127, 104, 113, 1, 18, 31, 125, 106, 120, 107, 119, 91, 89, 56, 30
};
static const uint8_t token_starts[TOKEN_BASE + 1] = {
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 6, 6, 6, 6, 6,
    6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6,
    6, 26, 26, 26, 26, 26, 26, 26, 26, 26, 26, 26, 26, 27, 27, 32,
    32, 32, 32, 32, 32, 32, 32, 32, 32, 32, 32, 32, 32, 32, 32, 33,
    33, 33, 33, 33, 33, 33, 33, 33, 33, 33, 33, 33, 33, 33, 33, 33,
    33, 33, 33, 35, 35, 35, 35, 35, 35, 35, 36, 36, 36, 36, 36, 36,
    36, 36, 45, 47, 49, 50, 68, 68, 70, 72, 84, 84, 84, 88, 88, 89,
    102, 103, 103, 110, 114, 120, 122, 124, 126, 126, 128, 128, 128, 128, 128, 128,
    128
};

// The longest token at pos that ends by end: its length, or 0 when there is none.
static unsigned token_match(const char *text, unsigned pos, unsigned end, unsigned *token) {
    uint8_t first = (uint8_t)text[pos];
    if (first >= TOKEN_BASE) return 0;
    for (unsigned i = token_starts[first]; i < token_starts[first + 1]; i++) {
        const char *pattern = tokens[token_order[i]];
        unsigned length = 1;
        while (pattern[length] && pos + length < end && text[pos + length] == pattern[length]) length++;
        if (pattern[length]) continue;
        *token = token_order[i];
        return length;
    }
    return 0;
}

unsigned transcript_codec_encoded_size(const char *text, unsigned length) {
    unsigned size = 0;
    for (unsigned pos = 0; pos < length;) {
        unsigned token = 0;
        unsigned match = token_match(text, pos, length, &token);
        if (match) {
            size++;
            pos += match;
        } else {
            uint8_t value = (uint8_t)text[pos++];
            size += value == ESCAPE || value >= TOKEN_BASE ? 2 : 1;
        }
    }
    return size;
}

bool transcript_codec_encode(const char *text, unsigned length, uint8_t *out, unsigned capacity,
                             unsigned *encoded_size) {
    if (!out || !encoded_size) return false;
    unsigned size = 0;
    for (unsigned pos = 0; pos < length;) {
        unsigned token = 0;
        unsigned match = token_match(text, pos, length, &token);
        if (match) {
            if (size == capacity) return false;
            out[size++] = TOKEN_BASE + token;
            pos += match;
        } else {
            uint8_t value = (uint8_t)text[pos++];
            bool escaped = value == ESCAPE || value >= TOKEN_BASE;
            if (capacity - size < 1u + escaped) return false;
            if (escaped) out[size++] = ESCAPE;
            out[size++] = value;
        }
    }
    *encoded_size = size;
    return true;
}

bool transcript_codec_expand(const uint8_t *encoded, unsigned length, char *out, unsigned capacity,
                             unsigned *expanded_size) {
    if (!encoded || !out || !expanded_size) return false;
    unsigned used = 0;
    for (unsigned pos = 0; pos < length;) {
        uint8_t value = encoded[pos++];
        if (value == ESCAPE) {
            if (pos == length || used >= capacity) return false;
            out[used++] = (char)encoded[pos++];
        } else if (value >= TOKEN_BASE) {
            unsigned token = value - TOKEN_BASE;
            if (token >= TOKEN_COUNT) return false;
            const char *pattern = tokens[token];
            for (unsigned i = 0; pattern[i]; i++) {
                if (used >= capacity) return false;
                out[used++] = pattern[i];
            }
        } else {
            if (used >= capacity) return false;
            out[used++] = (char)value;
        }
    }
    if (used >= capacity) return false;
    out[used] = 0;
    *expanded_size = used;
    return true;
}
