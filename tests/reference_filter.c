#include "reference_filter.h"
#include "interaction_internal.h"

// The reference menu filter: every probe for one object at once, on the
// reference probe budget. See reference_filter.h.

static bool action_effect_signature(Action action, const char *noun,
                                    ActionReplySignature expected, ZProbeEffect *effect) {
    char line[COMMAND_SIZE], reply[ACTION_REPLY_SIZE];
    if (!expected.valid || !raw_action_command(action,
            action_needs_object_noun(action) ? noun : NULL, NULL, line)) return false;
    if (!action_effect_probe_spend()) return false;
    ZProbeEffect observed_effect = {0, 0, false};
    unsigned budget = action_probe_budget();
    if (!z_probe_with_effect(line, reply, sizeof(reply), budget, &observed_effect)) return false;
    ActionReplySignature observed_reply = {0};
    if (!action_reply_signature(reply, &observed_reply) ||
        !action_reply_signatures_match(expected, observed_reply) || !observed_effect.valid) return false;
    *effect = observed_effect;
    return true;
}

static bool list_has_verb(const Action *list, unsigned count, const char *verb) {
    for (unsigned i = 0; i < count; i++)
        if (list[i].verb && text_equal(list[i].verb, verb)) return true;
    return false;
}

static bool list_has_probe_verb(const Action *list, unsigned count, const char *verb) {
    if (list_has_verb(list, count, verb)) return true;
    if (text_equal(verb, "light")) return list_has_verb(list, count, "turn on");
    if (text_equal(verb, "extinguish")) return list_has_verb(list, count, "turn off");
    return false;
}

static bool resolve_probe_candidate(unsigned chapter, Action action, unsigned id,
                                    const char *noun_hint,
                                    char noun[Z_NAME_MAX], char reply[ACTION_REPLY_SIZE]) {
    noun[0] = 0;
    bool resolved = noun_hint[0] && probe_action_form(action, NULL, noun_hint, reply);
    if (resolved) append_text(noun, Z_NAME_MAX, noun_hint);
    else if (noun_hint[0] && reply_allows_noun_fallback(reply))
        resolved = resolve_action_noun_short_forms(action, NULL, noun_hint, noun, reply);
    else if (!noun_hint[0]) resolved = resolve_action_noun(action, id, NULL, noun, reply);
    if (action.verb && text_equal(action.verb, "climb up") &&
        reply_says_climb_direction_fails(reply, true)) return false;
    if (action.verb && text_equal(action.verb, "climb down") &&
        reply_says_climb_direction_fails(reply, false)) return false;
    if (is_vertical_route_action(action) && reply_blocks_vertical_route(chapter, reply)) return false;
    return resolved && reply[0] && !reply_disallows_action(action, reply) &&
           !story_action_reply_is_no_effect(chapter, id, action.verb, reply);
}

static unsigned story_filter_defaults_internal(unsigned game, unsigned id, bool carried,
                                               Action list[MAX_ACTIONS], unsigned count,
                                               bool use_mask, uint32_t verb_mask,
                                               unsigned probe_budget) {
    ActionStateSnapshot state = capture_action_state(game, id, carried);
    unsigned old_probe_budget = action_probe_swap_budget(probe_budget);
    bool has_menu = count && list[count - 1].kind == SHOW_CATEGORIES;
    if (has_menu) count--;
    Action kept[MAX_ACTIONS];
    char norm[MAX_ACTIONS][48];   // First sentence, for unavailable-here classification.
    char nouns[MAX_ACTIONS][Z_NAME_MAX] = {{0}};
    ActionReplySignature signatures[MAX_ACTIONS] = {{0}};
    ZProbeEffect effects[MAX_ACTIONS] = {{0}};
    bool effect_attempted[MAX_ACTIONS] = {false};
    bool effect_valid[MAX_ACTIONS] = {false};
    char noun_hint[Z_NAME_MAX] = {0};
    unsigned kept_count = 0;
    for (unsigned i = 0; i < count; i++) {
        Action action = list[i];
        bool accepted = true;
        char noun[Z_NAME_MAX], reply[ACTION_REPLY_SIZE];
        ActionReplySignature signature = {0};
        noun[0] = 0;
        reply[0] = 0;
        // Examine is always offered: its reply describes the object and must not
        // be mistaken for a no-effect refusal ("The door is closed."). Its full
        // reply and observed state change participate in duplicate detection.
        if (action.verb && text_equal(action.verb, "examine")) {
            char examine_reply[ACTION_REPLY_SIZE];
            if (resolve_action_noun(action, id, NULL, noun, examine_reply)) {
                append_text(noun_hint, sizeof(noun_hint), noun);
                action_reply_normalized(examine_reply, norm[kept_count], sizeof(norm[0]));
                action_reply_signature(examine_reply, &signature);
            } else norm[kept_count][0] = 0;
            kept[kept_count] = action;
            append_text(nouns[kept_count], sizeof(nouns[0]), noun);
            signatures[kept_count] = signature;
            kept_count++;
            continue;
        }
        if (action.verb && !probe_verb_allowed(game, id, &state, action.verb)) continue;
        if (action_state_prevalidated(game, id, &state, action)) {
            // The menu suggestion is derived from this exact story state, so
            // don't execute a state-changing probe just to rediscover it.
            kept[kept_count] = action;
            norm[kept_count][0] = 0;
            nouns[kept_count][0] = 0;
            signatures[kept_count] = (ActionReplySignature){0};
            kept_count++;
            continue;
        } else if (action.kind == DO_OBJECT) {
            accepted = noun_hint[0] && probe_action_form(action, NULL, noun_hint, reply);
            if (accepted) append_text(noun, sizeof(noun), noun_hint);
            else if (noun_hint[0] && reply_allows_noun_fallback(reply))
                accepted = resolve_action_noun_short_forms(action, NULL, noun_hint, noun, reply);
            else if (!noun_hint[0]) accepted = resolve_action_noun(action, id, NULL, noun, reply);
            if (accepted && (reply_disallows_action(action, reply) ||
                             story_action_reply_is_no_effect(game, id, action.verb, reply)))
                accepted = false;
        } else if (action.kind == DO_LITERAL) {
            accepted = probe_action_form(action, NULL, NULL, reply);
            if (accepted && reply_disallows_action(action, reply)) accepted = false;
            if (accepted && is_vertical_route_action(action) && reply_blocks_vertical_route(game, reply))
                accepted = false;
        }
        if (!accepted) continue;
        kept[kept_count] = action;
        if (action.kind == DO_OBJECT || action.kind == DO_LITERAL) {
            action_reply_normalized(reply, norm[kept_count], sizeof(norm[0]));
            action_reply_signature(reply, &signature);
        } else norm[kept_count][0] = 0;
        append_text(nouns[kept_count], sizeof(nouns[0]), noun);
        signatures[kept_count] = signature;
        kept_count++;
    }
    for (unsigned i = 0; i < sizeof(probe_verbs) / sizeof(probe_verbs[0]); i++) {
        if (use_mask && !(verb_mask & (1u << i))) continue;
        if (kept_count >= MAX_ACTIONS - 2) break; // Reserve the final slot for the menu.
        if (list_has_probe_verb(kept, kept_count, probe_verbs[i].verb)) continue;
        // A directional climb already chosen for this object covers the generic verb.
        if (text_equal(probe_verbs[i].verb, "climb") &&
            (list_has_verb(kept, kept_count, "climb up") || list_has_verb(kept, kept_count, "climb down") ||
             list_has_verb(kept, kept_count, "up") || list_has_verb(kept, kept_count, "down"))) continue;
        if (!probe_verb_allowed(game, id, &state, probe_verbs[i].verb)) continue;
        Action action = {probe_verbs[i].label, probe_verbs[i].verb, NULL, DO_OBJECT};
        char noun[Z_NAME_MAX], reply[ACTION_REPLY_SIZE];
        if (!resolve_probe_candidate(game, action, id, noun_hint, noun, reply)) continue;
        kept[kept_count] = action;
        action_reply_normalized(reply, norm[kept_count], sizeof(norm[0]));
        action_reply_signature(reply, &signatures[kept_count]);
        append_text(nouns[kept_count], sizeof(nouns[0]), noun);
        kept_count++;
    }
    // Collapse actions only when the full captured replies and observed story
    // state changes match, keeping the earliest. Replies that only mean "not
    // available here" are not results.
    unsigned out_count = 0;
    bool output_groupable[MAX_ACTIONS] = {false};
    for (unsigned i = 0; i < kept_count; i++) {
        bool groupable = signatures[i].valid && norm[i][0] &&
            !text_has(norm[i], "you can't see any") && !text_has(norm[i], "you're not at") &&
            !text_has(norm[i], "there is no ");
        bool duplicate = false;
        if (groupable) {
            for (unsigned j = 0; j < out_count; j++) {
                if (!output_groupable[j] || !action_reply_signatures_match(signatures[j], signatures[i])) continue;
                if (!effect_attempted[j]) {
                    effect_attempted[j] = true;
                    effect_valid[j] = action_effect_signature(kept[j], nouns[j], signatures[j], &effects[j]);
                }
                if (!effect_attempted[i]) {
                    effect_attempted[i] = true;
                    effect_valid[i] = action_effect_signature(kept[i], nouns[i], signatures[i], &effects[i]);
                }
                if (effect_valid[j] && effect_valid[i] &&
                    effects[j].first == effects[i].first && effects[j].second == effects[i].second) {
                    duplicate = true;
                    break;
                }
            }
        }
        if (duplicate) continue;
        if (out_count != i) {
            kept[out_count] = kept[i];
            norm[out_count][0] = 0;
            if (groupable) append_text(norm[out_count], sizeof(norm[0]), norm[i]);
            signatures[out_count] = signatures[i];
            nouns[out_count][0] = 0;
            append_text(nouns[out_count], sizeof(nouns[0]), nouns[i]);
            effects[out_count] = effects[i];
            effect_attempted[out_count] = effect_attempted[i];
            effect_valid[out_count] = effect_valid[i];
        }
        output_groupable[out_count] = groupable;
        if (!groupable) {
            norm[out_count][0] = 0;
            signatures[out_count] = (ActionReplySignature){0};
            nouns[out_count][0] = 0;
            effects[out_count] = (ZProbeEffect){0};
            effect_attempted[out_count] = false;
            effect_valid[out_count] = false;
        }
        out_count++;
    }
    // Keep the list within the menu budget; the last slot stays for "More actions...".
    unsigned budget = has_menu ? MAX_ACTIONS - 2 : MAX_ACTIONS - 1;
    while (out_count > budget && out_count > 0) out_count--;
    if (has_menu) kept[out_count++] = (Action)MENU("More actions...", SHOW_CATEGORIES);
    for (unsigned i = 0; i < out_count; i++) list[i] = kept[i];
    action_probe_swap_budget(old_probe_budget);
    return out_count;
}

unsigned story_filter_defaults(unsigned chapter, unsigned id, Action list[MAX_ACTIONS], unsigned count) {
    bool carried = list_has_verb(list, count, "drop");
    return story_filter_defaults_internal(chapter, id, carried, list, count, false, UINT32_MAX,
                                          ACTION_REFERENCE_PROBE_BUDGET);
}

unsigned story_filter_defaults_masked(unsigned game, unsigned id,
                                      bool carried, Action list[MAX_ACTIONS], unsigned count) {
    uint32_t verbs = game < 3 ? find_action_candidate_mask(game, id, carried) : UINT32_MAX;
    return story_filter_defaults_internal(game, id, carried, list, count, true, verbs,
                                          STORY_MENU_PROBE_BUDGET);
}
