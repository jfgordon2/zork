#include "chapter.h"
#include "video.h"

// Full-size zeroed backgrounds: scene code samples background pixels (for example the
// jewel cage bars), so a 1-pixel stub would be read out of bounds.
#define STUB_ART (SCREEN_W * SCENE_H)

// Host tests use the story VM and scene identifiers without embedding the GBA artwork ROM.
const uint8_t story_zork1[1], story_zork1_end[1], story_zork2[1], story_zork2_end[1],
              story_zork3[1], story_zork3_end[1];

#define SCENE_ART(name) const Color art_##name[STUB_ART];
#include "scenes.def"
