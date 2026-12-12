#ifndef ZORK_STORY_SIGHTS_H
#define ZORK_STORY_SIGHTS_H

#include <stdbool.h>
#include <stdint.h>

// What a story's descriptions show that its state does not keep, like the
// look of Zork II's Wizard's quarters or where Zork III's Parapet dial points.
// The pictures draw these, and a save keeps them. visual_state.c gathers each
// line of a watched room's text and hands it to the running story.
typedef struct StorySights {
    void (*reset)(void);
    // A room whose text this story reads.
    bool (*watches)(unsigned room);
    // The current line of a watched room's text, so far.
    void (*observe)(unsigned room, const char *line);
    // The story's sights as saved (see save.c). restore follows a reset.
    uint32_t (*save)(void);
    void (*restore)(uint32_t bits);
} StorySights;

extern const StorySights zork1_sights, zork2_sights, zork3_sights;

#endif
