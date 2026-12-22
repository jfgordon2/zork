// Checks that visual_state_observe, which reads a line only while what it shows can
// still change, finds exactly what reading the line after every character finds.
// Both see the text of every recorded route, that text again as if printed in each
// watched room, and random mixes of the phrases, and must save the same bits after
// every character.
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "route_text.h"
#include "story/chapters.h"
#include "story/sights.h"
#include "visual_state.h"

enum { MAX_EVENTS = 1 << 20, MAX_TEXT = 1 << 22, ROOMS = 256 };

// Text in the pieces it was printed in, each with the room it was printed in.
typedef struct {
    unsigned room, start, size;
} Event;

static const StorySights *const sights[CHAPTERS] = {&zork1_sights, &zork2_sights, &zork3_sights};
static Event events[MAX_EVENTS];
static char text[MAX_TEXT];
static uint32_t expected[MAX_TEXT];
static unsigned event_count, text_size;
static unsigned long characters, changes;

static void record(unsigned room, const char *s, size_t size) {
    assert(event_count < MAX_EVENTS && size <= MAX_TEXT - text_size);
    memcpy(text + text_size, s, size);
    events[event_count++] = (Event){room, text_size, (unsigned)size};
    text_size += (unsigned)size;
}

// The reference: the whole line is read again after every character.
static char line[192];
static unsigned used;

static void reference_observe(unsigned chapter, unsigned room, char ch) {
    const StorySights *story = sights[chapter];
    if (!story->watches(room) || ch == '\n' || ch == '\r') {
        used = 0;
        line[0] = 0;
        return;
    }
    if (used + 1 == sizeof(line)) {
        unsigned keep = used / 2;
        memmove(line, line + used - keep, keep);
        used = keep;
    }
    line[used++] = ch;
    line[used] = 0;
    story->observe(room, line);
}

// Every event's own room, or one room for all of them.
static unsigned event_room(const Event *event, unsigned room) { return room ? room : event->room; }

// The two share the stories' sights, so they run one after the other.
static void compare(unsigned chapter, unsigned room, const char *name) {
    visual_state_reset();
    used = 0;
    line[0] = 0;
    uint32_t before = visual_state_save(chapter);
    for (unsigned e = 0; e < event_count; e++) {
        for (unsigned i = events[e].start; i < events[e].start + events[e].size; i++) {
            reference_observe(chapter, event_room(&events[e], room), text[i]);
            expected[i] = visual_state_save(chapter);
            if (expected[i] != before) changes++;
            before = expected[i];
        }
    }
    characters += text_size;

    for (unsigned whole = 0; whole < 2; whole++) {
        visual_state_reset();
        for (unsigned e = 0; e < event_count; e++) {
            unsigned step = whole ? events[e].size : 1;
            for (unsigned i = events[e].start; i < events[e].start + events[e].size; i += step) {
                visual_state_observe(chapter, event_room(&events[e], room), text + i, step);
                uint32_t bits = visual_state_save(chapter);
                if (bits == expected[i + step - 1]) continue;
                unsigned last = i + step, first = last > 240 ? last - 240 : 0;
                fprintf(stderr, "%s, room %u: sights %x, expected %x, after:\n%.*s\n", name,
                        event_room(&events[e], room), (unsigned)bits, (unsigned)expected[last - 1],
                        (int)(last - first), text + first);
                exit(EXIT_FAILURE);
            }
        }
    }
}

static void check_route(unsigned chapter, const char *kind) {
    event_count = text_size = 0;
    char path[96];
    route_text_play(chapter, kind, record, NULL);
    snprintf(path, sizeof(path), "zork%u-%s-route.tsv", chapter + 1, kind);

    unsigned long changes_before = changes;
    compare(chapter, 0, path);
    printf("%s: %u characters, %lu changes in what they show.\n", path, text_size, changes - changes_before);
    for (unsigned room = 1; room < ROOMS; room++)
        if (sights[chapter]->watches(room)) compare(chapter, room, path);
}

static unsigned random_below(unsigned limit) {
    static uint32_t state = 1;
    state = state * 1664525u + 1013904223u;
    return (state >> 16) % limit;
}

// Phrases whole and cut short, the values that follow them, line breaks, lines past
// the buffer's end, and moves between rooms partway through a line.
static void check_random(unsigned chapter) {
    static const char *const values[] = {
        "north", "northeast", "east", "southeast", "south", "southwest", "west", "northwest", "I", "II", "III", "IV",
        "V", "1", "5", "8", "9", ".", " ", "\"", "x",
    };
    static const char filler[] = "The structure is long and narrow, with panels of wood and glass on every side, "
                                 "and a bar runs along it from one end to the other above your head. ";
    unsigned rooms[ROOMS], room_count = 0;
    for (unsigned room = 0; room < ROOMS; room++)
        if (sights[chapter]->watches(room)) rooms[room_count++] = room;
    assert(room_count);
    unsigned long changes_before = changes;
    for (unsigned round = 0; round < 60; round++) {
        event_count = text_size = 0;
        unsigned room = rooms[random_below(room_count)];
        for (unsigned piece = 0; piece < 2000; piece++) {
            const SightPhrase *phrase = &sights[chapter]->phrases[random_below(sights[chapter]->phrase_count)];
            const char *value = values[random_below(sizeof(values) / sizeof(*values))];
            switch (random_below(12)) {
            case 0: case 1: case 2: case 3:
                record(room, phrase->text, phrase->length);
                break;
            case 4: record(room, phrase->text, random_below(phrase->length) + 1); break;
            case 5: case 6: case 7: record(room, value, strlen(value)); break;
            case 8: case 9: record(room, filler, random_below(sizeof(filler) - 1) + 1); break;
            case 10: record(room, random_below(4) ? "\n" : "\r", 1); break;
            default: room = random_below(8) ? rooms[random_below(room_count)] : 0; break;
            }
        }
        compare(chapter, 0, "random text");
    }
    printf("Zork %u random text: %lu changes in what it shows.\n", chapter + 1, changes - changes_before);
    assert(changes > changes_before);
}

int main(void) {
    for (unsigned chapter = 0; chapter < CHAPTERS; chapter++) {
        unsigned long changes_before = changes;
        for (unsigned k = 0; k < ROUTE_KINDS; k++) check_route(chapter, route_kinds[k]);
        assert(changes > changes_before);
        check_random(chapter);
    }
    printf("The sights matched a full reading after every one of %lu characters.\n", characters);
    return 0;
}
