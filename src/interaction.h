#ifndef ZORK_INTERACTION_H
#define ZORK_INTERACTION_H

#include "chapter.h"

enum { MAX_ACTIONS = 18, COMMAND_SIZE = 128, WORDS_PER_PHRASE = 3, WORDS_PER_COMMAND = 6 };
enum { STORY_MENU_PROBE_BUDGET = 5000, STORY_MENU_PROBE_CHUNK = 96 };

typedef enum {
    DO_OBJECT, DO_LITERAL, PICK_TARGET, PICK_SELF, PICK_ITEM, PICK_DIRECTION, PICK_DIGIT, PICK_YEAR,
    SHOW_CATEGORIES, SHOW_ORDERS
} ActionKind;

typedef struct {
    const char *name, *verb, *argument;
    ActionKind kind;
} Action;

typedef enum { PRIMARY, INSPECT, HANDLE, USE, COMBINE, TOOLS, MOVE, ORDERS } ActionGroup;

// Whether an object is broad scenery (a house, a forest) that nothing goes in.
bool object_is_landscape(unsigned id);
// Whether things rest on an object, as on a table, rather than in it.
bool object_is_surface(unsigned chapter, unsigned id);
unsigned story_actions(unsigned chapter, unsigned id, bool carried, ActionGroup group, Action list[MAX_ACTIONS]);
unsigned story_actions_fast(unsigned chapter, unsigned id, bool carried, ActionGroup group, Action list[MAX_ACTIONS]);
unsigned story_verified_primary_menu(unsigned chapter, unsigned id, bool carried, Action list[MAX_ACTIONS]);

// Incremental primary-menu filtering: show the static candidates immediately,
// then probe one candidate per call. The caller steps once per frame.
bool story_menu_filter_begin(unsigned chapter, unsigned id, bool carried,
                             Action list[MAX_ACTIONS], unsigned count);
// Whether story_actions would probe the story before returning.
bool story_actions_block(unsigned chapter, unsigned id, bool carried);
bool story_menu_filter_step(void);
void story_menu_filter_batch_begin(void);
void story_menu_filter_batch_end(void);
unsigned story_menu_filter_display(Action list[MAX_ACTIONS], unsigned capacity);
void story_menu_filter_cancel(void);
bool story_menu_filter_active(void);
bool story_menu_filter_previewed(void);
void story_menu_probe_begin(void);
void story_menu_probe_end(void);
void story_menu_probe_set_budget(unsigned budget);
unsigned story_menu_probes_used(void);
unsigned story_menu_effect_probes_used(void);
void action_reply_normalized(const char *reply, char *out, unsigned capacity);
bool action_reply_is_no_effect(const char *reply);
// Context-aware variant for replies that are refusals only for specific
// targets and verbs (the Royal Puzzle walls' Move/Press responses).
bool story_action_reply_is_no_effect(unsigned chapter, unsigned id, const char *verb,
                                     const char *reply);
bool action_command(Action action, unsigned object, const char *value, char line[COMMAND_SIZE]);
// An order that names first something the one ordered holds, then where it
// goes: "robot, put" ... "in". Its menu picks both, in that order.
bool order_names_held_item(Action action);
// The command an action sends with the given noun and value, without asking the
// story which noun form it accepts. For display, such as a menu's title.
bool raw_action_command(Action action, const char *noun, const char *value, char line[COMMAND_SIZE]);
typedef enum { WORDS_SAY, WORDS_ANSWER, WORDS_GREET } WordMode;
bool speech_command(WordMode mode, const char *phrase, char line[COMMAND_SIZE]);
void speech_word(unsigned index, char word[Z_WORD_MAX]);

#endif
