#ifndef ZORK_CHAPTER_H
#define ZORK_CHAPTER_H

#include "video.h"
#include "zmachine.h"
#include "text.h"
#include "story/attributes.h"
#include "story/chapters.h"

enum { TARGET_LIMIT = 96 };

typedef struct {
    const char *title, *subtitle;
    // The goal the boxed game's manual gave, shown on the How to play screen.
    const char *objective;
    // The story's opening credits, which How to play shows in place of the
    // first reply: its title and genre, then the copyright and release.
    const char *credits, *legal;
    const uint8_t *story, *end;
    uint8_t player, local_prop;
    uint8_t lit_global, load_allowed_global, item_size_property;
    uint8_t worn_attr, touched_attr, invisible_attr, transparent_attr;
    const Color *opening;
} Chapter;

typedef struct { uint16_t id[TARGET_LIMIT]; unsigned count; } Targets;

enum {
    TARGET_SELF = 256, TARGET_NORTH_WALL, TARGET_EAST_WALL, TARGET_SOUTH_WALL,
    TARGET_WEST_WALL
};

extern const Chapter chapters[CHAPTERS];
extern const char *const path_names[12];
extern const char *const path_commands[12];
extern const uint8_t path_properties[12];
extern const Color art_west[];

// Attributes Infocom numbered differently in each game.
bool story_touched(unsigned chapter, unsigned object);
bool story_transparent(unsigned chapter, unsigned object);
bool story_dark(unsigned chapter);
unsigned story_item_weight(unsigned chapter, unsigned object);
unsigned story_carried_weight(unsigned chapter);
unsigned story_carrying_capacity(unsigned chapter);
const Color *story_scene(unsigned chapter, const char *room);

// Each story's background for the current room, or NULL for the generic art
// story_scene picks by name. These live in story/zorkN/scene.c, with the story
// state they read, which each story's rules.h declares.
const Color *zork1_scene(const char *room);
const Color *zork2_scene(const char *room);
const Color *zork3_scene(const char *room);

// Each story's exceptions to which objects a room offers as targets, in
// story/zorkN/scene.c. A zero room or object means the story has none.
typedef struct {
    // Whether an object the story places here is out of view or not really there.
    bool (*hidden)(unsigned id, unsigned here);
    // An object the story still shows here though whatever holds it is out of view, or 0.
    unsigned (*kept)(unsigned here);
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
// The room an object is in, through whatever holds it, or 0.
unsigned object_room(unsigned object);
// Whether object is in a room the story has closed for good.
bool object_buried(unsigned object);
// Whether object is somewhere the player could still reach: its outermost
// container hangs from the object the rooms do, and its room isn't ruined. A
// story removes an object by detaching it, and anything inside goes with it.
bool object_in_play(unsigned object);
// Whether object has left play since it was last seen in it: notes it in seen
// (under bit) while it is in play.
bool lost_since_seen(unsigned object, uint64_t *seen, uint64_t bit);
// "Lost for good: " and the object's name, for a dead-end alert.
const char *lost_for_good(unsigned chapter, unsigned object);
void story_noun(unsigned object, char buffer[Z_NAME_MAX]);
void story_parser_noun(unsigned object, char buffer[Z_NAME_MAX]);
// True when the story reply is a parser refusal rather than an action result.
bool story_parser_rejected(const char *reply);

#endif
