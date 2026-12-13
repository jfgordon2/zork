#ifndef ZORK_STORY_CORE_H
#define ZORK_STORY_CORE_H

#include "actions.h"
#include "chapters.h"

// The story pieces that interaction.c, menu_filter.c and chapter.c reach
// without the rest of the story rules (chapter_rules.h), so the story test
// links them alone. One row per story, in story/core.c. Each story's sights
// stay with visual_state.c, which a save reaches without these.
typedef struct {
    const Color *(*scene)(const char *room);    // story/zorkN/scene.c
    const StoryTargetRules *targets;            // story/zorkN/scene.c
    const StoryActions *actions;                // story/zorkN/actions.c
} StoryCore;

extern const StoryCore story_core[CHAPTERS];

#endif
