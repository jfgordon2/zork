#include "core.h"

const StoryCore story_core[CHAPTERS] = {
    {.scene = zork1_scene, .targets = &zork1_targets, .actions = &zork1_actions},
    {.scene = zork2_scene, .targets = &zork2_targets, .actions = &zork2_actions},
    {.scene = zork3_scene, .targets = &zork3_targets, .actions = &zork3_actions},
};
