#ifndef ZORK_CHAPTER_H
#define ZORK_CHAPTER_H

#include "video.h"
#include "zmachine.h"
#include "text.h"
#include "story/attributes.h"
#include "story/zork1/ids.h"
#include "story/zork2/ids.h"
#include "story/zork3/ids.h"

enum { TARGET_LIMIT = 96 };

typedef struct {
    const char *title, *subtitle;
    const uint8_t *story, *end;
    unsigned player, local_prop;
    const Color *opening;
} Chapter;

typedef struct { uint16_t id[TARGET_LIMIT]; unsigned count; } Targets;

enum {
    TARGET_SELF = 256, TARGET_NORTH_WALL, TARGET_EAST_WALL, TARGET_SOUTH_WALL,
    TARGET_WEST_WALL
};

extern const Chapter chapters[3];
extern const char *const path_names[12];
extern const char *const path_commands[12];
extern const uint8_t path_properties[12];
extern const Color art_west[];

// Attributes Infocom numbered differently in each game.
bool story_touched(unsigned chapter, unsigned object);
bool story_invisible(unsigned chapter, unsigned object);
bool story_transparent(unsigned chapter, unsigned object);
bool story_dark(unsigned chapter);
unsigned story_item_weight(unsigned chapter, unsigned object);
unsigned story_carried_weight(unsigned chapter);
bool story_drafty_squeeze_fits(void);
unsigned story_carrying_capacity(unsigned chapter);
const Color *story_scene(unsigned chapter, const char *room);

// Each story's background for the current room, or NULL for the generic art
// story_scene picks by name, and the story state the scenes and screens read.
// These live in story/zorkN/scene.c.
const Color *zork1_scene(const char *room);
bool zork1_barrow_finished(void);
bool zork1_villain_unconscious(unsigned object);
const Color *zork2_scene(const char *room);
bool zork2_fuse_burning(void);
bool zork2_volcano_escape_open(void);
const Color *zork3_scene(const char *room);
bool zork3_mirror_panel_open(void);
bool zork3_great_door_cleft_open(void);
bool story_figure_defenseless(void);
bool story_cliff_man_visible(void);
bool story_cliff_rope_lowered(void);

// Each story's exceptions to which objects a room offers as targets, in
// story/zorkN/scene.c. A zero room or object means the story has none.
typedef struct {
    // Whether an object the story places here is out of view or not really there.
    bool (*hidden)(unsigned id, unsigned here);
    // Two objects that stand for the same character, so only the first found is offered.
    uint8_t twin[2];
    // The room whose one object still shows in the dark, and that object.
    uint8_t dark_room, dark_glow;
    // The room that offers its four walls to push in place of its wall objects, and those objects.
    uint8_t wall_room, walls[4];
} StoryTargetRules;
extern const StoryTargetRules zork1_targets, zork2_targets, zork3_targets;

void story_targets(unsigned chapter, Targets *room, Targets *bag);
unsigned story_focus_dropped_item(const Targets *previous_bag, unsigned room, const Targets *current_room);
void story_name(unsigned chapter, unsigned object, char buffer[Z_NAME_MAX]);
void story_noun(unsigned object, char buffer[Z_NAME_MAX]);
void story_parser_noun(unsigned object, char buffer[Z_NAME_MAX]);
// True when the story reply is a parser refusal rather than an action result.
bool story_parser_rejected(const char *reply);

#endif
