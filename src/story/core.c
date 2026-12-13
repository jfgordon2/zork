#include "core.h"

const StoryCore story_core[CHAPTERS] = {
    [CHAPTER_ZORK1] = {.scene = zork1_scene, .targets = &zork1_targets, .actions = &zork1_actions},
    [CHAPTER_ZORK2] = {.scene = zork2_scene, .targets = &zork2_targets, .actions = &zork2_actions},
    [CHAPTER_ZORK3] = {.scene = zork3_scene, .targets = &zork3_targets, .actions = &zork3_actions},
};
