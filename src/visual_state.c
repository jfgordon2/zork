#include "visual_state.h"
#include "story/chapters.h"
#include "story/sights.h"
#include "text.h"

// Gathers a watched room's text a line at a time for the running story's
// sights (story/sights.h), and keeps them in a save.

static const StorySights *const sights[CHAPTERS] = {
    [CHAPTER_ZORK1] = &zork1_sights, [CHAPTER_ZORK2] = &zork2_sights, [CHAPTER_ZORK3] = &zork3_sights,
};
static char line[192];
static unsigned used;
// How many more characters could change what the line shows.
static unsigned unsettled;
static unsigned line_chapter, line_room;

static void line_clear(void) {
    used = unsettled = 0;
    line[0] = 0;
}

// Whether one of the story's phrases ends at the line's newest character.
static bool phrase_ends(const StorySights *story) {
    char newest = text_lower(line[used - 1]);
    for (unsigned p = 0; p < story->phrase_count; p++) {
        const char *text = story->phrases[p].text;
        unsigned length = story->phrases[p].length;
        if (length > used || text_lower(text[length - 1]) != newest) continue;
        const char *start = line + used - length;
        unsigned i = 0;
        while (i < length && text_lower(start[i]) == text_lower(text[i])) i++;
        if (i == length) return true;
    }
    return false;
}

void visual_state_reset(void) {
    for (unsigned chapter = 0; chapter < CHAPTERS; chapter++) sights[chapter]->reset();
    line_clear();
}

void visual_state_observe(unsigned chapter, unsigned room, const char *text, size_t size) {
    const StorySights *story = chapter < CHAPTERS ? sights[chapter] : NULL;
    if (!story || !story->watches(room)) {
        line_clear();
        return;
    }
    // The other room may read the same line differently.
    if ((chapter != line_chapter || room != line_room) && !unsettled) unsettled = 1;
    line_chapter = chapter;
    line_room = room;
    // Story output can arrive one character at a time. Match its actual description,
    // rather than consuming another random number or guessing from the next RNG state.
    for (size_t i = 0; i < size; i++) {
        if (text[i] == '\n' || text[i] == '\r') { line_clear(); continue; }
        if (used + 1 == sizeof(line)) {
            unsigned keep = used / 2;
            for (unsigned j = 0; j < keep; j++) line[j] = line[j + used - keep];
            used = keep;
            if (!unsettled) unsettled = 1; // Forgetting a phrase can uncover another.
        }
        line[used++] = text[i];
        line[used] = 0;
        // Reading the whole line for every character would make a long paragraph
        // take seconds, so read it only while what it shows can still change.
        if (phrase_ends(story)) unsettled = 1 + SIGHT_VALUE_SIZE;
        if (unsettled) {
            unsettled--;
            story->observe(room, line);
        }
    }
}

uint32_t visual_state_save(unsigned chapter) {
    return chapter < CHAPTERS ? sights[chapter]->save() : 0;
}

void visual_state_restore(unsigned chapter, uint32_t bits) {
    visual_state_reset();
    if (chapter < CHAPTERS) sights[chapter]->restore(bits);
}
