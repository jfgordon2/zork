#include "visual_state.h"
#include "save.h"
#include "story/sights.h"

// Gathers a watched room's text a line at a time for the running story's
// sights (story/sights.h), and keeps them in a save.

static const StorySights *const sights[CHAPTERS] = {&zork1_sights, &zork2_sights, &zork3_sights};
static char line[192];
static unsigned used;

void visual_state_reset(void) {
    for (unsigned chapter = 0; chapter < CHAPTERS; chapter++) sights[chapter]->reset();
    used = 0;
    line[0] = 0;
}

void visual_state_observe(unsigned chapter, unsigned room, const char *text, size_t size) {
    const StorySights *story = chapter < CHAPTERS ? sights[chapter] : NULL;
    if (!story || !story->watches(room)) {
        used = 0;
        line[0] = 0;
        return;
    }
    // Story output can arrive one character at a time. Match its actual description,
    // rather than consuming another random number or guessing from the next RNG state.
    for (size_t i = 0; i < size; i++) {
        if (text[i] == '\n' || text[i] == '\r') { used = 0; line[0] = 0; continue; }
        if (used + 1 == sizeof(line)) {
            unsigned keep = used / 2;
            for (unsigned j = 0; j < keep; j++) line[j] = line[j + used - keep];
            used = keep;
        }
        line[used++] = text[i];
        line[used] = 0;
        story->observe(room, line);
    }
}

uint8_t visual_state_save(unsigned chapter) {
    return chapter < CHAPTERS ? sights[chapter]->save() : 0;
}

void visual_state_restore(unsigned chapter, uint8_t bits) {
    visual_state_reset();
    if (chapter < CHAPTERS) sights[chapter]->restore(bits);
}

uint32_t visual_state_save_tail(unsigned chapter) {
    return chapter < CHAPTERS && sights[chapter]->save_tail ? sights[chapter]->save_tail() : 0;
}

void visual_state_restore_tail(unsigned chapter, uint32_t tail) {
    if (chapter < CHAPTERS && sights[chapter]->restore_tail) sights[chapter]->restore_tail(tail);
}
