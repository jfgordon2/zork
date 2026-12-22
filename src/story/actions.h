#ifndef ZORK_STORY_ACTIONS_H
#define ZORK_STORY_ACTIONS_H

#include "../interaction.h"

// Each story's additions to the shared action menus and reply checks
// (interaction.c), in story/zorkN/actions.c. Like the scenes, these are linked
// wherever interaction.c is, without the rest of the story rules.

#define OBJECT(label, verb) {label, verb, NULL, DO_OBJECT}
#define TARGET(label, verb, prep) {label, verb, prep, PICK_TARGET}
#define SELF(label, verb, prep) {label, verb, prep, PICK_SELF}
#define OFFER(label, verb, prep) {label, verb, prep, PICK_ITEM}
#define SENTENCE(label, verb) {label, verb, NULL, DO_LITERAL}
#define DIRECTION(label, prefix) {label, prefix, NULL, PICK_DIRECTION}
#define MENU(label, kind) {label, NULL, NULL, kind}
#define NUMBER(label, verb, kind) {label, verb, NULL, kind}

// Adds an action to list while leaving room for "More actions...".
#define STORY_ADD(action) do { if (count < MAX_ACTIONS - 1) list[count++] = (Action)action; } while (0)

// Where in an object's menu a story adds its own actions.
typedef enum {
    STORY_ACTIONS_EARLY, // after Examine and the object's routes
    STORY_ACTIONS_DOOR,  // in place of Open and Close; adding any skips those
    STORY_ACTIONS_LATE,  // after the shared verbs for named things
} StoryActionSlot;

// A story's short noun for an object whose full name the player wouldn't type.
typedef struct {
    const char *name, *noun;
} NounAlias;

// An action the story answers with a line of its own though it can't work.
typedef struct {
    uint16_t object;
    const char *verb, *argument; // argument: the second noun's preposition, or NULL
} OwnReply;

// The ways a staircase or ladder leads, as a bit set.
enum { VERTICAL_ROUTE_UP = 1, VERTICAL_ROUTE_DOWN = 2 };

// A way up or down a room's stairs or ladder that leads nowhere, but whose
// refusal is worth reading: a joke, a clue, or a piece of the story.
typedef struct {
    uint8_t room;
    const char *verb; // "up" or "down"
} KeptStairs;

typedef struct {
    // Whether a reply that reads like a result is the story declining the action.
    bool (*refusal)(unsigned id, const char *verb, const char *reply);
    // Adds the story's actions for one slot of the menu and returns the new count.
    unsigned (*actions)(unsigned id, const char *name, StoryActionSlot slot, Action list[MAX_ACTIONS],
                        unsigned count);
    // A character's orders, or 0 for the shared ones.
    unsigned (*orders)(const char *name, Action list[MAX_ACTIONS]);
    // Whether probing this verb on the object would mislead, so the menu skips it.
    bool (*probe_skipped)(unsigned id, unsigned parent, uint32_t attributes, const char *verb);
    // The way a ladder or stair the story maps by hand climbs from room, or an
    // action with no verb to ask the parser instead.
    Action (*climb)(unsigned id, unsigned room);
    // Short nouns for the story's own objects, used in menus and commands.
    const NounAlias *nouns;
    unsigned noun_count;
    // Titles shown in place of a story noun that reads poorly as one.
    const NounAlias *titles;
    unsigned title_count;
    // Replies only this story prints that mean an action changed nothing, and
    // those that mean a climb can't go that way. Both end with NULL.
    const char *const *no_effect;
    const char *const *blocks_climb;
    // Actions More actions lists, last in their group, only to be answered.
    const OwnReply *own_replies;
    unsigned own_reply_count;
    // Whether the story's own state says which ways lead out of room, and those
    // ways. For an exit whose condition the room's profile cannot see.
    bool (*vertical_exits)(unsigned room, uint8_t *directions);
    // Ways Movement lists for the reply, while the main menu leaves them out.
    const KeptStairs *kept_stairs;
    unsigned kept_stair_count;
    // The attribute of a container that is a surface, like a table.
    uint8_t surface_attribute;
} StoryActions;

extern const StoryActions zork1_actions, zork2_actions, zork3_actions;

#endif
