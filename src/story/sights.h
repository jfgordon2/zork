#ifndef ZORK_STORY_SIGHTS_H
#define ZORK_STORY_SIGHTS_H

#include <stdbool.h>
#include <stdint.h>

// A phrase a story's sights look for in the text.
typedef struct SightPhrase {
    const char *text;
    uint8_t length;
} SightPhrase;
#define SIGHT_PHRASE(words) {(words), sizeof(words) - 1}
// The most text after a phrase that observe reads: a compass direction and the
// character that ends it.
enum { SIGHT_VALUE_SIZE = sizeof("northeast ") - 1 };

// What a story's descriptions show that its state does not keep, like the
// look of Zork II's Wizard's quarters or where Zork III's Parapet dial points.
// The pictures draw these, and a save keeps them. visual_state.c gathers each
// line of a watched room's text and hands it to the running story.
typedef struct StorySights {
    // Every phrase observe looks for, in any room.
    const SightPhrase *phrases;
    unsigned phrase_count;
    void (*reset)(void);
    // A room whose text this story reads.
    bool (*watches)(unsigned room);
    // The current line of a watched room's text, so far. What it finds may depend
    // only on the room, on where phrases appear in the line, and on the
    // SIGHT_VALUE_SIZE characters after each. It is called only when one of those
    // changes, so finding the same things again must change nothing.
    void (*observe)(unsigned room, const char *line);
    // The story's sights as saved (see save.c). restore follows a reset.
    uint32_t (*save)(void);
    void (*restore)(uint32_t bits);
} StorySights;

extern const StorySights zork1_sights, zork2_sights, zork3_sights;

#endif
