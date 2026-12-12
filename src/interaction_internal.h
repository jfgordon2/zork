#ifndef ZORK_INTERACTION_INTERNAL_H
#define ZORK_INTERACTION_INTERNAL_H

// Shared by interaction.c, which builds each object's candidate actions and
// turns an action into a command, and menu_filter.c, which probes the story to
// decide which of those candidates the primary menu shows. Nothing else
// includes this header.

#include "interaction.h"
#include "story/core.h"

enum {
    ACTION_REPLY_SIZE = 512,
    MAX_NOUN_WORDS = 8,
    ACTION_REFERENCE_PROBE_BUDGET = 20000
};
enum { VERTICAL_ROUTE_UP = 1, VERTICAL_ROUTE_DOWN = 2 };

static inline const StoryActions *story_rules(unsigned chapter) {
    return story_core[chapter].actions;
}

static inline unsigned copy_actions(Action list[MAX_ACTIONS], const Action *from, unsigned count) {
    for (unsigned i = 0; i < count; i++) list[i] = from[i];
    return count;
}

static inline bool reply_has_any(const char *normalized, const char *const *phrases) {
    for (; phrases && *phrases; phrases++)
        if (text_has(normalized, *phrases)) return true;
    return false;
}

// Probe accounting. Between story_menu_probe_begin and story_menu_probe_end,
// each probe spends from a fixed allowance and runs on the menu budget;
// outside that window probes are free and run on the reference budget.
bool action_probe_spend(void);
bool action_effect_probe_spend(void);
unsigned action_probe_budget(void);
// Sets the menu budget and returns the one it replaces.
unsigned action_probe_swap_budget(unsigned budget);

// Commands and nouns.
bool action_needs_object_noun(Action action);
bool raw_action_command(Action action, const char *noun, const char *value, char line[COMMAND_SIZE]);
bool probe_action_form(Action action, const char *value, const char *noun, char reply[ACTION_REPLY_SIZE]);
void copy_noun_words(const char *noun, unsigned first, unsigned count,
                     const unsigned starts[MAX_NOUN_WORDS], const unsigned lengths[MAX_NOUN_WORDS],
                     char out[Z_NAME_MAX]);
bool resolve_action_noun_short_forms(Action action, const char *value, const char *full,
                                     char chosen[Z_NAME_MAX], char reply[ACTION_REPLY_SIZE]);
bool resolve_action_noun(Action action, unsigned object, const char *value,
                         char chosen[Z_NAME_MAX], char reply[ACTION_REPLY_SIZE]);

// Reading the story's replies.
bool reply_has_no_matching_target(const char *reply);
bool reply_allows_noun_fallback(const char *reply);
bool reply_says_climb_direction_fails(const char *reply, bool upward);

// Climbing.
bool is_stair_or_ladder(unsigned id);
// The profiled up and down exits for an object in its current state, if known.
bool find_action_vertical_route_mask(unsigned game, unsigned id, bool carried, uint8_t *directions);

#endif
