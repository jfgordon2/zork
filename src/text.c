#include "text.h"

#include <stddef.h>

const char *text_find(const char *text, const char *part) {
    if (!*part) return text;
    for (; *text; text++) {
        const char *candidate = text;
        const char *needle = part;
        while (*candidate && *needle && *candidate == *needle) {
            candidate++;
            needle++;
        }
        if (!*needle) return text;
    }
    return NULL;
}

bool text_has(const char *text, const char *part) {
    for (; *text; text++) {
        unsigned i = 0;
        while (part[i] && text[i] && text_lower(part[i]) == text_lower(text[i])) i++;
        if (!part[i]) return true;
    }
    return !*part;
}

bool text_equal(const char *a, const char *b) {
    while (*a && text_lower(*a) == text_lower(*b)) { a++; b++; }
    return text_lower(*a) == text_lower(*b);
}

bool command_reads(const char *command) {
    while (*command == ' ') command++;
    static const char verb[] = "read ";
    for (unsigned i = 0; verb[i]; i++)
        if (text_lower(command[i]) != verb[i]) return false;
    return true;
}

bool append_text(char *out, unsigned capacity, const char *text) {
    unsigned i = 0;
    while (i < capacity && out[i]) i++;
    while (i + 1 < capacity && *text) out[i++] = *text++;
    if (i < capacity) out[i] = 0;
    return !*text;
}

bool text_has_word(const char *text, const char *words) {
    while (*words) {
        unsigned length = 0;
        while (words[length] && words[length] != ' ') length++;
        for (const char *at = text; *at;) {
            unsigned i = 0;
            while (i < length && text_lower(at[i]) == words[i]) i++;
            if (i == length && (!at[i] || at[i] == ' ')) return true;
            while (*at && *at != ' ') at++;
            while (*at == ' ') at++;
        }
        words += length;
        while (*words == ' ') words++;
    }
    return false;
}
