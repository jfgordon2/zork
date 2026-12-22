#ifndef ZORK_INTERACTION_INTERNAL_H
#define ZORK_INTERACTION_INTERNAL_H

// Shared by interaction.c, which builds each object's candidate actions and
// turns an action into a command, and menu_filter.c, which probes the story to
// decide which of those candidates the primary menu shows. The tests' reference
// filter (tests/reference_filter.c) is the only other file that includes it.

#include "interaction.h"
#include "story/core.h"

enum {
    ACTION_REPLY_SIZE = 512,
    MAX_NOUN_WORDS = 8,
    ACTION_REFERENCE_PROBE_BUDGET = 20000
};
enum { VERTICAL_ROUTE_UP = 1, VERTICAL_ROUTE_DOWN = 2 };
// The verbs in action_probe_verbs.def.
enum { MENU_FILTER_PROBES = 32 };

// A fingerprint of a whole story reply, for merging actions with the same one.
typedef struct {
    uint32_t first, second;
    bool valid;
} ActionReplySignature;

// The object state that decides which probes are worth running.
typedef struct {
    uint32_t attributes;
    unsigned player_parent, object_parent;
    uint8_t vertical_directions;
    bool carried, player_parent_known;
    bool vertical_routes_known, vertical_routes_profiled;
} ActionStateSnapshot;

typedef struct { const char *label, *verb; } ProbeVerb;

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
// The up and down exits the room lists that are open as the story stands.
uint8_t room_vertical_exits(unsigned room);
// The ways that lead nowhere but are kept for their refusal.
uint8_t kept_vertical_exits(unsigned chapter, unsigned room);
// The profiled up and down exits for an object in its current state, if known.
bool find_action_vertical_route_mask(unsigned game, unsigned id, bool carried, uint8_t *directions);

// The cartridge keeps menu_filter.c's own probe helpers private to that file.
// Host builds give them external linkage so the tests' reference filter can run
// the same probes all at once.
#if defined(__arm__) && !defined(__aarch64__)
#define MENU_FILTER_INTERNAL static
#else
#define MENU_FILTER_INTERNAL
extern const ProbeVerb probe_verbs[MENU_FILTER_PROBES];
bool action_reply_signature(const char *reply, ActionReplySignature *signature);
bool action_reply_signatures_match(ActionReplySignature a, ActionReplySignature b);
bool reply_disallows_action(Action action, const char *reply);
bool reply_blocks_vertical_route(unsigned chapter, const char *reply);
bool is_vertical_route_action(Action action);
uint32_t find_action_candidate_mask(unsigned game, unsigned id, bool carried);
ActionStateSnapshot capture_action_state(unsigned game, unsigned id, bool carried);
bool probe_verb_allowed(unsigned game, unsigned id, const ActionStateSnapshot *state, const char *verb);
bool action_state_prevalidated(unsigned game, unsigned id, const ActionStateSnapshot *state, Action action);
#endif

#endif
