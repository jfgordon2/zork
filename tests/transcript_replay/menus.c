#include "transcript_replay.h"
#include "interaction_internal.h"
#include "story/zork3/ids.h"

static bool action_reply_rejects(Action action, unsigned object);
static bool action_list_has(const Action *actions, unsigned count, const char *name);

bool qa_action_menu_checked[QA_CHAPTERS][256][512];
bool qa_carried_action_menu_checked[QA_CHAPTERS][256][512];
static unsigned qa_action_menu_checks, qa_filtered_default_actions, qa_action_command_checks;
static unsigned qa_max_action_menu_effect_probes;
static unsigned qa_total_masked_probes, qa_max_masked_probes, qa_masked_menu_checks;
static unsigned qa_incremental_checks, qa_total_incremental_probes, qa_max_incremental_probes;
static unsigned qa_max_incremental_effects;
static unsigned qa_total_reference_probes, qa_max_reference_probes;
static unsigned qa_fast_proposed_actions, qa_fast_rejected_actions, qa_fast_discovered_actions;
typedef struct {
    uint16_t room, object, parent;
    uint8_t game, carried;
    uint32_t attributes, actions;
} QAActionProfile;
static QAActionProfile qa_action_profiles[8192];
static unsigned qa_action_profile_count, qa_action_profile_conflicts;
FILE *qa_action_profile_output;
bool qa_profile_vertical_routes = true;
static bool qa_enter_exit_states[QA_CHAPTERS][QA_VEHICLE_TYPES][2];
static unsigned qa_enter_exit_menu_checks;
typedef struct {
    uint16_t room, object, player_parent, object_parent;
    uint32_t attributes;
} QAInOutKey;
typedef struct {
    uint16_t room, destination, old_parent, new_parent;
    uint8_t game, direction;
} QAInOutRouteKey;
typedef struct {
    QAInOutKey source;
    uint16_t destination, new_parent;
} QAInOutFindingKey;
static QAInOutKey qa_inout_keys[4096];
static unsigned qa_inout_key_count, qa_inout_candidate_hits, qa_inout_menu_gaps;
static unsigned qa_room_inout_routes, qa_room_inout_path_matches;
static unsigned qa_room_inout_action_matches, qa_room_inout_menu_gaps;
static QAInOutRouteKey qa_room_inout_route_keys[2048];
static unsigned qa_room_inout_route_key_count;
static QAInOutFindingKey qa_inout_finding_keys[2048];
static unsigned qa_inout_finding_key_count;
static unsigned qa_inout_reported, qa_room_inout_reported;
static bool qa_opening_family_checked[QA_CHAPTERS][256][512][2];
static bool qa_climb_family_checked[QA_CHAPTERS][256][512][2];
static unsigned qa_opening_family_checks, qa_climb_family_checks;

static uint32_t qa_profile_actions_hash(const Action *actions, unsigned count) {
    uint32_t hash = 2166136261u;
    for (unsigned i = 0; i < count; i++) {
        const char *parts[] = {actions[i].name, actions[i].verb, actions[i].argument};
        for (unsigned part = 0; part < sizeof(parts) / sizeof(parts[0]); part++) {
            const char *p = parts[part];
            while (p && *p) hash = (hash ^ (uint8_t)*p++) * 16777619u;
            hash = (hash ^ 0xffu) * 16777619u;
        }
        hash = (hash ^ actions[i].kind) * 16777619u;
    }
    return hash;
}

static bool qa_action_equal(Action left, Action right) {
    const char *a[] = {left.name, left.verb, left.argument};
    const char *b[] = {right.name, right.verb, right.argument};
    for (unsigned i = 0; i < sizeof(a) / sizeof(a[0]); i++) {
        if ((!a[i]) != (!b[i])) return false;
        if (a[i] && strcmp(a[i], b[i])) return false;
    }
    return left.kind == right.kind;
}

static bool qa_is_vertical_target(unsigned object) {
    char name[Z_NAME_MAX];
    story_noun(object, name);
    return text_has(name, "stair") || text_has(name, "ladder") || text_has(name, "step");
}

static unsigned qa_vertical_route_mask(unsigned object, bool carried) {
    if (carried || !qa_is_vertical_target(object)) return 0;
    unsigned current_room = z_global(0), destination = 0, mask = 0;
    char reply[REPLAY_REPLY_SIZE] = {0};
    if (z_probe_with_room("up", reply, sizeof(reply), 20000, &destination) &&
        destination != current_room && !action_reply_is_no_effect(reply)) mask |= 1;
    reply[0] = 0;
    if (z_probe_with_room("down", reply, sizeof(reply), 20000, &destination) &&
        destination != current_room && !action_reply_is_no_effect(reply)) mask |= 2;
    return mask;
}

static void qa_check_vertical_route_actions(unsigned object, bool carried,
                                            const Action *actions, unsigned count) {
    if (carried || !qa_is_vertical_target(object)) return;
    unsigned routes = qa_vertical_route_mask(object, carried);
    bool has_up = action_list_has(actions, count, "Go up");
    bool has_down = action_list_has(actions, count, "Go down");
    if (has_up != ((routes & 1u) != 0) || has_down != ((routes & 2u) != 0)) {
        fprintf(stderr, "vertical menu mismatch Z%u room %u object %u: menu up/down %u/%u, route %u/%u\n",
                chapter + 1, z_global(0), object, has_up, has_down,
                (routes & 1u) != 0, (routes & 2u) != 0);
        char reply[REPLAY_REPLY_SIZE] = {0};
        unsigned destination = 0;
        z_probe_with_room("up", reply, sizeof(reply), 20000, &destination);
        fprintf(stderr, "  up -> room %u: %s\n", destination, reply);
        reply[0] = 0;
        z_probe_with_room("down", reply, sizeof(reply), 20000, &destination);
        fprintf(stderr, "  down -> room %u: %s\n", destination, reply);
        for (unsigned i = 0; i < count; i++)
            fprintf(stderr, "  %s / %s\n", actions[i].name,
                    actions[i].verb ? actions[i].verb : "-");
    }
    assert(has_up == ((routes & 1u) != 0));
    assert(has_down == ((routes & 2u) != 0));

    // Movement asks the story nothing, so its rows must be right as they stand:
    // the ways that lead somewhere, and those kept for a refusal worth reading.
    Action movement[MAX_ACTIONS];
    unsigned movement_count = story_actions_fast(chapter, object, carried, MOVE, movement);
    bool moves_up = action_list_has(movement, movement_count, "Go up");
    bool moves_down = action_list_has(movement, movement_count, "Go down");
    unsigned expected = routes | kept_vertical_exits(chapter, z_global(0));
    if (moves_up != ((expected & 1u) != 0) || moves_down != ((expected & 2u) != 0))
        fprintf(stderr, "Movement mismatch Z%u room %u object %u: up/down %u/%u, expected %u\n",
                chapter + 1, z_global(0), object, moves_up, moves_down, expected);
    assert(moves_up == ((expected & 1u) != 0) && moves_down == ((expected & 2u) != 0));

    Action enter = {"Enter", "enter", NULL, DO_OBJECT};
    char line[COMMAND_SIZE], reply[REPLAY_REPLY_SIZE] = {0};
    if (action_command(enter, object, NULL, line) &&
        z_probe(line, reply, sizeof(reply), 20000) &&
        text_has(reply, "You should say whether you want to go up or down"))
        assert(!action_list_has(actions, count, "Enter"));
}

static void qa_dump_action_profile(unsigned room_id, unsigned object, bool carried,
                                   const Action *actions, unsigned count) {
    if (!qa_action_profile_output) return;
    uint32_t attributes = 0;
    for (unsigned i = 0; i < 32; i++) if (z_attr(object, i)) attributes |= 1u << i;
    fprintf(qa_action_profile_output, "%u\t%u\t%u\t%u\t%u\t%08x\t%u",
            chapter, room_id, object, z_parent(object), carried, attributes, count);
    for (unsigned i = 0; i < count; i++)
        fprintf(qa_action_profile_output, "\t%s\t%s\t%s\t%u",
                actions[i].name ? actions[i].name : "-",
                actions[i].verb ? actions[i].verb : "-",
                actions[i].argument ? actions[i].argument : "-",
                (unsigned)actions[i].kind);
    if (qa_profile_vertical_routes && !carried && qa_is_vertical_target(object))
        fprintf(qa_action_profile_output, "\tVROUTE\t%u", qa_vertical_route_mask(object, carried));
    fputc('\n', qa_action_profile_output);
}

static void qa_check_masked_menu(unsigned room_id, unsigned object, bool carried,
                                 const Action *reference, unsigned reference_count) {
    Action masked[MAX_ACTIONS];
    unsigned verified_count = story_verified_primary_menu(chapter, object, carried, masked);
    if (verified_count) {
        assert(verified_count == reference_count);
        for (unsigned i = 0; i < verified_count; i++)
            assert(qa_action_equal(reference[i], masked[i]));
    }
    story_menu_probe_begin();
    story_menu_probe_set_budget(STORY_MENU_PROBE_BUDGET);
    unsigned candidate_count = story_actions(chapter, object, carried, PRIMARY, masked);
    unsigned count = story_filter_defaults_masked(chapter, object, carried,
                                                  masked, candidate_count);
    unsigned probes = story_menu_probes_used();
    unsigned effects = story_menu_effect_probes_used();
    story_menu_probe_end();
    qa_total_masked_probes += probes;
    qa_masked_menu_checks++;
    if (probes > qa_max_masked_probes) qa_max_masked_probes = probes;
    if (effects > qa_max_action_menu_effect_probes) qa_max_action_menu_effect_probes = effects;

    // The shipping path renders the static list first and then finishes the same
    // filter over several frames. It must settle on the masked reference list.
    Action incremental[MAX_ACTIONS];
    unsigned static_count = story_actions(chapter, object, carried, PRIMARY, incremental);
    story_menu_filter_begin(chapter, object, carried, incremental, static_count);
    ZResume base = z_resume();
    bool done;
    do {
        story_menu_filter_batch_begin();
        for (unsigned step = 0; step < 7; step++) {
            done = story_menu_filter_step();
            if (done) break;
        }
        story_menu_filter_batch_end();
        ZResume restored = z_resume();
        assert(z_probe_menu_state_is_base() && restored.pc == base.pc &&
               restored.waiting == base.waiting && restored.random == base.random &&
               restored.sp == base.sp && restored.bp == base.bp);
    } while (!done);
    unsigned incremental_count = story_menu_filter_display(incremental, MAX_ACTIONS);
    unsigned incremental_probes = story_menu_probes_used();
    unsigned incremental_effects = story_menu_effect_probes_used();
    qa_incremental_checks++;
    qa_total_incremental_probes += incremental_probes;
    if (incremental_probes > qa_max_incremental_probes) qa_max_incremental_probes = incremental_probes;
    if (incremental_effects > qa_max_incremental_effects) qa_max_incremental_effects = incremental_effects;
    bool incremental_equal = incremental_count == count;
    for (unsigned i = 0; incremental_equal && i < count; i++)
        incremental_equal = qa_action_equal(masked[i], incremental[i]);
    if (!incremental_equal) {
        fprintf(stderr, "incremental menu mismatch game %u room %u object %u: %u vs %u\n",
                chapter, room_id, object, count, incremental_count);
        for (unsigned i = 0; i < count; i++)
            fprintf(stderr, " masked %u %s / %s\n", i, masked[i].name,
                    masked[i].verb ? masked[i].verb : "-");
        for (unsigned i = 0; i < incremental_count; i++)
            fprintf(stderr, " increm %u %s / %s\n", i, incremental[i].name,
                    incremental[i].verb ? incremental[i].verb : "-");
    }
    // A dump rewrites the profiles the shipping filter starts from, so a menu
    // whose candidates changed can only match once they are written.
    if (!qa_action_profile_output) assert(incremental_equal);

    if (count != reference_count) {
        fprintf(stderr, "masked menu count mismatch game %u room %u object %u: %u vs %u\n",
                chapter, room_id, object, reference_count, count);
    }
    bool equal = count == reference_count;
    for (unsigned i = 0; equal && i < count; i++) equal = qa_action_equal(reference[i], masked[i]);
    if (!equal) {
        for (unsigned i = 0; i < reference_count; i++)
            fprintf(stderr, " ref %u %s / %s\n", i, reference[i].name,
                    reference[i].verb ? reference[i].verb : "-");
        for (unsigned i = 0; i < count; i++)
            fprintf(stderr, " got %u %s / %s\n", i, masked[i].name,
                    masked[i].verb ? masked[i].verb : "-");
        if (!qa_action_profile_output) assert(false);
    }
}

static void normalize_full_action_reply(const char *reply, char *out, unsigned capacity) {
    unsigned used = 0;
    const char *p = reply;
    while (*p == ' ' || *p == '\n' || *p == '\r' || *p == '\t') p++;
    if (*p == '(') {
        while (*p && *p != ')') p++;
        if (*p == ')') p++;
        while (*p == ' ' || *p == '\n' || *p == '\r' || *p == '\t') p++;
    }
    bool pending_space = false;
    while (*p) {
        char ch = *p++;
        if (ch == ' ' || ch == '\n' || ch == '\r' || ch == '\t') {
            pending_space = used != 0;
            continue;
        }
        if (pending_space && used + 1 < capacity) out[used++] = ' ';
        pending_space = false;
        if (ch >= 'A' && ch <= 'Z') ch = (char)(ch - 'A' + 'a');
        if (used + 1 < capacity) out[used++] = ch;
    }
    out[used] = 0;
}

static bool qa_record_new_menus_only;

static uint32_t qa_attributes(unsigned object) {
    uint32_t attributes = 0;
    for (unsigned i = 0; i < 32; i++) if (z_attr(object, i)) attributes |= 1u << i;
    return attributes;
}

// A recording of the object as it stands: any one, or the one with these actions.
static QAActionProfile *qa_recorded_profile(unsigned room_id, unsigned object, bool carried,
                                            const uint32_t *actions) {
    uint32_t attributes = qa_attributes(object);
    for (unsigned i = 0; i < qa_action_profile_count; i++) {
        QAActionProfile *old = &qa_action_profiles[i];
        if (old->game == chapter && old->room == room_id && old->object == object &&
            old->parent == z_parent(object) && old->carried == carried &&
            old->attributes == attributes && (!actions || old->actions == *actions)) return old;
    }
    return NULL;
}

// Once for each room an object is met in, and again in each new state there:
// a door that is now open, or a lamp that is now lit.
void audit_default_action_menu(unsigned room_id, unsigned object, bool carried) {
    bool *checked = carried ? &qa_carried_action_menu_checked[chapter][room_id][object]
                            : &qa_action_menu_checked[chapter][room_id][object];
    bool recorded = qa_recorded_profile(room_id, object, carried, NULL);
    if (*checked && recorded) return;
    *checked = true;

    Action actions[MAX_ACTIONS], proposed[MAX_ACTIONS];
    story_menu_probe_begin();
    unsigned before = story_actions(chapter, object, carried, PRIMARY, actions);
    memcpy(proposed, actions, before * sizeof(*actions));
    unsigned count = story_filter_defaults(chapter, object, actions, before);
    unsigned effect_probes = story_menu_effect_probes_used();
    unsigned reference_probes = story_menu_probes_used();
    qa_total_reference_probes += reference_probes;
    if (reference_probes > qa_max_reference_probes) qa_max_reference_probes = reference_probes;
    if (effect_probes > qa_max_action_menu_effect_probes)
        qa_max_action_menu_effect_probes = effect_probes;
    story_menu_probe_end();
    assert(effect_probes <= 24);
    assert(count > 0);
    assert(count <= MAX_ACTIONS - 1);
    qa_check_masked_menu(room_id, object, carried, actions, count);
    if (!qa_action_profile_output)
        qa_check_vertical_route_actions(object, carried, actions, count);
    assert(reference_probes <= 256);
    qa_action_menu_checks++;
    if (before > count) qa_filtered_default_actions += before - count;

    for (unsigned i = 0; i < before; i++) {
        if (proposed[i].kind != DO_OBJECT && proposed[i].kind != DO_LITERAL) continue;
        qa_fast_proposed_actions++;
        if (action_reply_rejects(proposed[i], object)) qa_fast_rejected_actions++;
    }
    for (unsigned i = 0; i < count; i++) {
        if (actions[i].kind != DO_OBJECT && actions[i].kind != DO_LITERAL) continue;
        if (!action_list_has(proposed, before, actions[i].name)) qa_fast_discovered_actions++;
    }

    QAActionProfile profile = {
        (uint16_t)room_id, (uint16_t)object, z_parent(object), (uint8_t)chapter,
        (uint8_t)carried, qa_attributes(object), qa_profile_actions_hash(actions, count)
    };
    bool repeated = qa_recorded_profile(room_id, object, carried, &profile.actions);
    if (!repeated) {
        if (recorded) qa_action_profile_conflicts++;
        assert(qa_action_profile_count < sizeof(qa_action_profiles) / sizeof(qa_action_profiles[0]));
        qa_action_profiles[qa_action_profile_count++] = profile;
    }
    if (!repeated || !qa_record_new_menus_only) qa_dump_action_profile(room_id, object, carried, actions, count);

    bool has_menu = count && actions[count - 1].kind == SHOW_CATEGORIES;
    if (has_menu)
        for (unsigned i = 0; i + 1 < count; i++) assert(actions[i].kind != SHOW_CATEGORIES);

    char seen[MAX_ACTIONS][REPLAY_REPLY_SIZE];
    ZProbeEffect seen_effects[MAX_ACTIONS];
    const char *seen_names[MAX_ACTIONS];
    unsigned seen_count = 0;
    bool has_examine = false;
    for (unsigned i = 0; i < count; i++) {
        if (actions[i].verb && text_equal(actions[i].verb, "examine")) has_examine = true;
        if (actions[i].kind != DO_OBJECT && actions[i].kind != DO_LITERAL) continue;
        char line[COMMAND_SIZE], reply[REPLAY_REPLY_SIZE] = {0};
        ZProbeEffect effect = {0, 0, false};
        assert(action_command(actions[i], object, NULL, line));
        assert(z_probe_with_effect(line, reply, sizeof(reply), 20000, &effect));
        assert(effect.valid);
        if (text_has(reply, "I don't know the word") ||
            text_has(reply, "I don't understand that sentence") ||
            text_has(reply, "That sentence isn't one I recognize") ||
            text_has(reply, "That sentence is not one I recognize")) {
            char name[Z_NAME_MAX], noun[Z_NAME_MAX];
            story_name(chapter, object, name);
            story_parser_noun(object, noun);
            fprintf(stderr, "Parser rejected default in Z%u room %u object %u (%s, parent %u, noun '%s'): %s (%s) -> %s\n",
                    chapter + 1, room_id, object, name, z_parent(object), noun, actions[i].name, line, reply);
        }
        assert(!text_has(reply, "I don't know the word"));
        assert(!text_has(reply, "I don't understand that sentence"));
        assert(!text_has(reply, "That sentence isn't one I recognize"));
        assert(!text_has(reply, "That sentence is not one I recognize"));
        char norm[48] = {0}, full_reply[REPLAY_REPLY_SIZE] = {0};
        action_reply_normalized(reply, norm, sizeof(norm));
        normalize_full_action_reply(reply, full_reply, sizeof(full_reply));
        // Deduplication uses the full reply and VM effect. A repeated first
        // sentence can still lead to different details or a distinct result.
        // "Not available here" replies are not results and may repeat.
        if (norm[0] && !text_has(norm, "you can't see any") && !text_has(norm, "you're not at")) {
            for (unsigned j = 0; j < seen_count; j++) {
                if (!strcmp(seen[j], full_reply) &&
                    seen_effects[j].first == effect.first && seen_effects[j].second == effect.second) {
                    fprintf(stderr, "duplicate full result in room %u from %s object %u (already offered as %s): %s\n",
                            room_id, actions[i].name, object, seen_names[j], full_reply);
                    assert(false);
                }
            }
            unsigned k = 0;
            do { seen[seen_count][k] = full_reply[k]; } while (full_reply[k++]);
            seen_effects[seen_count] = effect;
            seen_names[seen_count] = actions[i].name;
            seen_count++;
        }
        qa_action_command_checks++;
    }
    assert(has_examine);
}

// Audits the menu even in a state already recorded, since a hidden story flag can
// change it, but records it only if it is new. Stairs are left to the routes:
// the way they lead can change with the same hidden flags.
void audit_saved_action_menu(unsigned room_id, unsigned object, bool carried) {
    if (qa_is_vertical_target(object)) return;
    if (carried) qa_carried_action_menu_checked[chapter][room_id][object] = false;
    else qa_action_menu_checked[chapter][room_id][object] = false;
    qa_record_new_menus_only = true;
    audit_default_action_menu(room_id, object, carried);
    qa_record_new_menus_only = false;
}

void audit_enter_exit_menu(unsigned object) {
    char name[Z_NAME_MAX];
    story_noun(object, name);
    unsigned type;
    if (chapter == 2 && object == 122) type = QA_SPECIAL_VEHICLE;
    else if (text_has(name, "boat")) type = QA_BOAT;
    else if (text_has(name, "bucket")) type = QA_BUCKET;
    else if (text_has(name, "basket")) type = QA_BASKET;
    else return;

    bool inside = z_parent(chapters[chapter].player) == object;
    const char *expected = inside ?
        ((type == QA_BUCKET || type == QA_BASKET) ? "Stand up" : "Get out") : "Enter";
    const char *opposite = inside ? "Enter" :
        ((type == QA_BUCKET || type == QA_BASKET) ? "Stand up" : "Get out");
    Action candidates[MAX_ACTIONS];
    unsigned candidate_count = story_actions(chapter, object, false, PRIMARY, candidates);
    Action actions[MAX_ACTIONS];
    unsigned count = story_actions(chapter, object, false, PRIMARY, actions);
    count = story_filter_defaults(chapter, object, actions, count);
    bool found_expected = false, found_opposite = false;
    for (unsigned i = 0; i < count; i++) {
        if (strcmp(actions[i].name, expected) == 0) found_expected = true;
        if (strcmp(actions[i].name, opposite) == 0) found_opposite = true;
    }
    // The filter drops actions the story refuses or answers with no effect
    // (a closed basket cannot be entered), so judge against viability.
    bool expected_viable = false, opposite_viable = false;
    for (unsigned i = 0; i < candidate_count; i++) {
        if (strcmp(candidates[i].name, expected) == 0)
            expected_viable = !action_reply_rejects(candidates[i], object);
        if (strcmp(candidates[i].name, opposite) == 0)
            opposite_viable = !action_reply_rejects(candidates[i], object);
    }
    // The expected action may be legitimately absent when its result duplicates
    // another offered action (dedup keeps the earlier one).
    bool expected_ok = found_expected == expected_viable;
    if (!expected_ok && !found_expected && expected_viable) {
        char expected_norm[48] = {0};
        for (unsigned i = 0; i < candidate_count; i++) {
            if (strcmp(candidates[i].name, expected) != 0) continue;
            char line[COMMAND_SIZE], reply[REPLAY_REPLY_SIZE] = {0};
            if (action_command(candidates[i], object, NULL, line) &&
                z_probe(line, reply, sizeof(reply), 20000))
                action_reply_normalized(reply, expected_norm, sizeof(expected_norm));
            break;
        }
        if (expected_norm[0]) {
            for (unsigned i = 0; i < count && !expected_ok; i++) {
                char line[COMMAND_SIZE], reply[REPLAY_REPLY_SIZE] = {0}, norm[48] = {0};
                if (actions[i].kind == DO_OBJECT && action_command(actions[i], object, NULL, line) &&
                    z_probe(line, reply, sizeof(reply), 20000)) {
                    action_reply_normalized(reply, norm, sizeof(norm));
                    if (norm[0] && !strcmp(norm, expected_norm)) expected_ok = true;
                }
            }
        }
    }
    if (!expected_ok || (found_opposite && !opposite_viable)) {
        fprintf(stderr, "enter/exit audit: chapter %u object %u inside %d expected %s viable %d found %d opposite %s viable %d found %d\n",
                chapter, object, inside, expected, expected_viable, found_expected, opposite, opposite_viable, found_opposite);
        for (unsigned i = 0; i < count; i++) {
            char line[COMMAND_SIZE], reply[REPLAY_REPLY_SIZE] = {0}, norm[48] = {0};
            fprintf(stderr, "  [%s]", actions[i].name);
            if (actions[i].kind == DO_OBJECT && action_command(actions[i], object, NULL, line) &&
                z_probe(line, reply, sizeof(reply), 20000)) {
                action_reply_normalized(reply, norm, sizeof(norm));
                fprintf(stderr, "='%s'", norm);
            }
        }
        fprintf(stderr, "\n");
    }
    assert(expected_ok && !(found_opposite && !opposite_viable));
    qa_enter_exit_states[chapter][type][inside ? 1 : 0] = true;
    qa_enter_exit_menu_checks++;
}

static bool action_list_has(const Action *actions, unsigned count, const char *name) {
    for (unsigned i = 0; i < count; i++)
        if (strcmp(actions[i].name, name) == 0) return true;
    return false;
}

static bool action_reply_rejects(Action action, unsigned object) {
    char line[COMMAND_SIZE], reply[192] = {0};
    assert(action_command(action, object, NULL, line));
    // A candidate that ends the turn or the story has no normal prompt reply;
    // it cannot remain in the filtered primary menu.
    if (!z_probe(line, reply, sizeof(reply), 20000)) return true;
    bool parser_rejected = text_has(reply, "I don't know the word") ||
                           text_has(reply, "I don't understand that sentence") ||
                           text_has(reply, "That sentence isn't one I recognize") ||
                           text_has(reply, "That sentence is not one I recognize");
    char cannot[COMMAND_SIZE] = "cannot ";
    char cant[COMMAND_SIZE] = "can't ";
    bool explicitly_impossible = action.verb &&
        append_text(cannot, COMMAND_SIZE, action.verb) &&
        append_text(cant, COMMAND_SIZE, action.verb) &&
        (text_has(reply, cannot) || text_has(reply, cant));
    return parser_rejected || explicitly_impossible ||
           story_action_reply_is_no_effect(chapter, object, action.verb, reply);
}

static uint32_t qa_object_attribute_mask(unsigned object) {
    uint32_t attributes = 0;
    for (unsigned i = 0; i < 32; i++) if (z_attr(object, i)) attributes |= 1u << i;
    return attributes;
}

static bool qa_inout_name_relevant(unsigned object) {
    static const char *const words[] = {
        "boat", "bucket", "basket", "ship", "raft", "door", "window",
        "hole", "opening", "entrance", "passage", "tunnel", "slide",
        "chute", "stair", "ladder", "well", "cage", "box", "room",
        "cellar", "house", "coffin", "sarcophagus", "pit", "machine",
        "hatch", "archway", "gate", "portal"
    };
    if (z_attr(object, ATTR_DOOR) || z_attr(object, ATTR_CONTAINER) ||
        z_attr(object, ATTR_CLIMBABLE)) return true;
    char noun[Z_NAME_MAX];
    story_noun(object, noun);
    for (unsigned i = 0; i < sizeof(words) / sizeof(words[0]); i++)
        if (text_has(noun, words[i])) return true;
    return false;
}

static bool qa_try_inout(const char *line, unsigned room_id, unsigned player_parent,
                         unsigned *destination, unsigned *new_parent, char *reply,
                         size_t reply_size) {
    (void)room_id;
    if (!z_probe_with_room_and_parent(line, reply, reply_size, 20000,
                                      chapters[chapter].player, destination, new_parent)) return false;
    if (action_reply_is_no_effect(reply) ||
        text_has(reply, "i don't know the word") ||
        text_has(reply, "i don't understand that sentence") ||
        text_has(reply, "that sentence isn't one i recognize") ||
        text_has(reply, "that sentence is not one i recognize") ||
        text_has(reply, "you hit your head against") ||
        text_has(reply, "you have died") || text_has(reply, "you are dead") ||
        text_has(reply, "last blow was too much") ||
        text_has(reply, "the thief comes in") ||
        text_has(reply, "can't climb onto") ||
        text_has(reply, "cannot climb onto") ||
        text_has(reply, "theory on how to board")) return false;
    // An actual enter/leave changes the player's containment. Room-only
    // changes can be unrelated timed events (for example, the balloon moving).
    return *new_parent != player_parent;
}

static bool qa_menu_covers_inout_transition(const Action *actions, unsigned count,
                                            unsigned object, const char *label,
                                            unsigned room_id, unsigned player_parent,
                                            unsigned destination, unsigned new_parent) {
    (void)label;
    for (unsigned i = 0; i < count; i++) {
        if (actions[i].kind != DO_OBJECT && actions[i].kind != DO_LITERAL) continue;
        char line[COMMAND_SIZE], reply[REPLAY_REPLY_SIZE] = {0};
        unsigned observed_room = 0, observed_parent = 0;
        if (action_command(actions[i], object, NULL, line) &&
            qa_try_inout(line, room_id, player_parent, &observed_room, &observed_parent,
                         reply, sizeof(reply)) &&
            observed_room == destination && observed_parent == new_parent) return true;
    }
    return false;
}

void audit_inout_object(unsigned room_id, unsigned object) {
    char noun[Z_NAME_MAX];
    story_parser_noun(object, noun);
    if (!noun[0] || !qa_inout_name_relevant(object)) return;

    unsigned player = chapters[chapter].player;
    unsigned player_parent = z_parent(player);
    uint32_t attributes = qa_object_attribute_mask(object);
    QAInOutKey key = {(uint16_t)room_id, (uint16_t)object, (uint16_t)player_parent,
                      (uint16_t)z_parent(object), attributes};
    for (unsigned i = 0; i < qa_inout_key_count; i++) {
        QAInOutKey *old = &qa_inout_keys[i];
        if (old->room == key.room && old->object == key.object &&
            old->player_parent == key.player_parent && old->object_parent == key.object_parent &&
            old->attributes == key.attributes) return;
    }
    assert(qa_inout_key_count < sizeof(qa_inout_keys) / sizeof(qa_inout_keys[0]));
    qa_inout_keys[qa_inout_key_count++] = key;

    Action actions[MAX_ACTIONS];
    story_menu_probe_begin();
    unsigned count = story_actions(chapter, object, false, PRIMARY, actions);
    count = story_filter_defaults(chapter, object, actions, count);
    story_menu_probe_end();

    bool inside = player_parent == object ||
                  (chapter == 2 && text_equal(noun, "seat") && z_parent(object) == 122 &&
                   player_parent == 122);
    static const char *const entry_forms[] = {
        "enter %s", "get in %s", "get into %s", "get on %s",
        "climb in %s", "climb into %s", "walk through %s"
    };
    static const char *const exit_forms[] = {
        "get out of %s", "climb out of %s", "climb out %s",
        "get off %s", "leave %s", "exit %s"
    };
    const char *const *forms = inside ? exit_forms : entry_forms;
    const unsigned form_count = inside ? sizeof(exit_forms) / sizeof(exit_forms[0])
                                       : sizeof(entry_forms) / sizeof(entry_forms[0]);
    for (unsigned i = 0; i < form_count; i++) {
        char line[COMMAND_SIZE], reply[REPLAY_REPLY_SIZE] = {0};
        int written = snprintf(line, sizeof(line), forms[i], noun);
        if (written < 0 || (size_t)written >= sizeof(line)) continue;
        unsigned destination = 0, new_parent = 0;
        if (!qa_try_inout(line, room_id, player_parent, &destination, &new_parent,
                          reply, sizeof(reply))) continue;
        qa_inout_candidate_hits++;
        bool covered = qa_menu_covers_inout_transition(actions, count, object, NULL,
                                                      room_id, player_parent,
                                                      destination, new_parent);
        if (!covered) {
            QAInOutFindingKey finding = {key, (uint16_t)destination, (uint16_t)new_parent};
            bool already_reported = false;
            for (unsigned j = 0; j < qa_inout_finding_key_count; j++) {
                QAInOutFindingKey *old = &qa_inout_finding_keys[j];
                if (old->source.room == finding.source.room &&
                    old->source.object == finding.source.object &&
                    old->source.player_parent == finding.source.player_parent &&
                    old->source.object_parent == finding.source.object_parent &&
                    old->source.attributes == finding.source.attributes &&
                    old->destination == finding.destination && old->new_parent == finding.new_parent) {
                    already_reported = true;
                    break;
                }
            }
            if (!already_reported) {
                assert(qa_inout_finding_key_count <
                       sizeof(qa_inout_finding_keys) / sizeof(qa_inout_finding_keys[0]));
                qa_inout_finding_keys[qa_inout_finding_key_count++] = finding;
                qa_inout_menu_gaps++;
            }
            if (!already_reported && qa_inout_reported++ < 80) {
                fprintf(stderr, "In/out menu gap: Z%u room %u target %u (%s), player parent %u; '%s' -> room %u parent %u; no visible primary action reaches the same state. Reply: %s\n",
                        chapter + 1, room_id, object, noun, player_parent, line,
                        destination, new_parent, reply);
            }
        }
    }
}

static bool qa_room_transition_has_target_action(unsigned room_id, unsigned player_parent,
                                                 const Targets *targets, unsigned destination,
                                                 unsigned new_parent) {
    for (unsigned i = 0; i < targets->count; i++) {
        unsigned object = targets->id[i];
        Action actions[MAX_ACTIONS];
        unsigned count = story_actions(chapter, object, false, PRIMARY, actions);
        for (unsigned j = 0; j < count; j++) {
            if (!actions[j].name) continue;
            if (actions[j].kind != DO_OBJECT && actions[j].kind != DO_LITERAL) continue;
            char line[COMMAND_SIZE], reply[REPLAY_REPLY_SIZE] = {0};
            unsigned observed_room = 0, observed_parent = 0;
            if (action_command(actions[j], object, NULL, line) &&
                qa_try_inout(line, room_id, player_parent, &observed_room, &observed_parent,
                             reply, sizeof(reply)) &&
                observed_room == destination && observed_parent == new_parent) return true;
        }
    }
    return false;
}

static bool qa_room_path_shows_inout(unsigned room_id, unsigned direction) {
    if (chapter == 1) {
        char name[Z_NAME_MAX];
        z_name(room_id, name, sizeof(name));
        if (text_equal(name, "Oddly-angled Room")) return true;
        if (text_equal(name, "Carousel Room")) return direction == 10 || direction == 11;
    }
    const uint8_t *exit = NULL;
    return z_property(room_id, path_properties[direction], &exit) != 0;
}

void audit_room_inout(unsigned room_id, const Targets *targets) {
    unsigned player_parent = z_parent(chapters[chapter].player);
    static const char *const commands[] = {"in", "out", "go in", "go out"};
    for (unsigned i = 0; i < sizeof(commands) / sizeof(commands[0]); i++) {
        char reply[REPLAY_REPLY_SIZE] = {0};
        unsigned destination = 0, new_parent = 0;
        if (!qa_try_inout(commands[i], room_id, player_parent, &destination, &new_parent,
                          reply, sizeof(reply))) continue;
        QAInOutRouteKey route_key = {(uint16_t)room_id, (uint16_t)destination,
                                     (uint16_t)player_parent, (uint16_t)new_parent,
                                     (uint8_t)chapter, (uint8_t)(i & 1u)};
        bool route_seen = false;
        for (unsigned j = 0; j < qa_room_inout_route_key_count; j++) {
            QAInOutRouteKey *old = &qa_room_inout_route_keys[j];
            if (old->room == route_key.room && old->destination == route_key.destination &&
                old->old_parent == route_key.old_parent && old->new_parent == route_key.new_parent &&
                old->game == route_key.game && old->direction == route_key.direction) {
                route_seen = true;
                break;
            }
        }
        if (route_seen) continue;
        assert(qa_room_inout_route_key_count <
               sizeof(qa_room_inout_route_keys) / sizeof(qa_room_inout_route_keys[0]));
        qa_room_inout_route_keys[qa_room_inout_route_key_count++] = route_key;
        qa_room_inout_routes++;
        unsigned direction = (i & 1u) ? 11u : 10u;
        bool has_path_option = qa_room_path_shows_inout(room_id, direction);
        if (has_path_option) {
            qa_room_inout_path_matches++;
        } else {
            bool has_target_action = qa_room_transition_has_target_action(room_id, player_parent,
                                                                          targets, destination,
                                                                          new_parent);
            if (has_target_action) {
                qa_room_inout_action_matches++;
            } else {
                qa_room_inout_menu_gaps++;
                if (qa_room_inout_reported++ < 80)
                    fprintf(stderr, "Room in/out menu gap: Z%u room %u command '%s' -> room %u parent %u; no path or target action reaches the same state. Reply: %s\n",
                            chapter + 1, room_id, commands[i], destination, new_parent, reply);
            }
        }
    }
}

static void assert_candidate_filter(Action *candidates, unsigned candidate_count,
                                    Action *visible, unsigned visible_count,
                                    const char *name, unsigned object) {
    for (unsigned i = 0; i < candidate_count; i++) {
        if (strcmp(candidates[i].name, name) != 0) continue;
        bool should_be_visible = !action_reply_rejects(candidates[i], object);
        bool found = action_list_has(visible, visible_count, name);
        // A viable action may still be collapsed by de-duplication when another
        // visible action produced the same reply.
        if (should_be_visible && !found) {
            char line[COMMAND_SIZE], reply[192] = {0}, expected[48] = {0};
            if (action_command(candidates[i], object, NULL, line) &&
                z_probe(line, reply, sizeof(reply), 20000))
                action_reply_normalized(reply, expected, sizeof(expected));
            for (unsigned j = 0; expected[0] && j < visible_count && !found; j++) {
                char vline[COMMAND_SIZE], vreply[192] = {0}, vnorm[48] = {0};
                if (visible[j].kind != DO_OBJECT && visible[j].kind != DO_LITERAL) continue;
                if (action_command(visible[j], object, NULL, vline) &&
                    z_probe(vline, vreply, sizeof(vreply), 20000)) {
                    action_reply_normalized(vreply, vnorm, sizeof(vnorm));
                    if (vnorm[0] && !strcmp(vnorm, expected)) found = true;
                }
            }
        }
        assert(found == should_be_visible);
        return;
    }
    assert(false);
}

static bool reply_blocks_climb_direction(const char *reply, bool upward) {
    const char *word = upward ? "upward" : "downward";
    const char *short_word = upward ? "up" : "down";
    return (text_has(reply, "doesn't lead") && text_has(reply, word)) ||
           (text_has(reply, "don't lead") && text_has(reply, word)) ||
           (text_has(reply, "does not lead") && text_has(reply, word)) ||
           (text_has(reply, "doesn't go") && text_has(reply, short_word)) ||
           (text_has(reply, "don't go") && text_has(reply, short_word)) ||
           (text_has(reply, "does not go") && text_has(reply, short_word));
}

void audit_opening_action_family(unsigned room_id, unsigned object, bool carried) {
    char name[Z_NAME_MAX];
    story_noun(object, name);
    bool is_window = text_has(name, "window");
    bool is_door = z_attr(object, ATTR_DOOR) || text_has(name, "door");
    if (!z_attr(object, ATTR_CONTAINER) && !is_door && !is_window) return;
    if (chapter == 2 && object == ZORK3_DUNGEON_DOOR && room_id == ZORK3_DUNGEON_ENTRANCE) return;

    bool open = z_attr(object, ATTR_OPEN);
    bool *checked = &qa_opening_family_checked[chapter][room_id][object][open ? 1 : 0];
    if (*checked) return;
    *checked = true;

    Action candidates[MAX_ACTIONS], visible[MAX_ACTIONS];
    story_menu_probe_begin();
    unsigned candidate_count = story_actions(chapter, object, carried, PRIMARY, candidates);
    memcpy(visible, candidates, candidate_count * sizeof(*visible));
    unsigned visible_count = story_filter_defaults(chapter, object, visible, candidate_count);
    unsigned reference_probes = story_menu_probes_used();
    story_menu_probe_end();
    qa_total_reference_probes += reference_probes;
    if (reference_probes > qa_max_reference_probes) qa_max_reference_probes = reference_probes;
    qa_check_masked_menu(room_id, object, carried, visible, visible_count);
    qa_dump_action_profile(room_id, object, carried, visible, visible_count);
    const char *expected = open ? "Close" : "Open";
    const char *opposite = open ? "Open" : "Close";
    assert(action_list_has(candidates, candidate_count, expected));
    assert(!action_list_has(candidates, candidate_count, opposite));
    assert_candidate_filter(candidates, candidate_count, visible, visible_count, expected, object);

    bool portal = is_door || is_window;
    if (portal) {
        if (open) {
            assert(action_list_has(candidates, candidate_count, "Enter"));
            assert_candidate_filter(candidates, candidate_count, visible, visible_count, "Enter", object);
        } else assert(!action_list_has(candidates, candidate_count, "Enter"));
    }
    qa_opening_family_checks++;
}

void audit_climb_action_family(unsigned room_id, unsigned object) {
    if (!z_attr(object, ATTR_CLIMBABLE)) return;
    bool open = z_attr(object, ATTR_OPEN);
    bool *checked = &qa_climb_family_checked[chapter][room_id][object][open ? 1 : 0];
    if (*checked) return;
    *checked = true;

    Action actions[MAX_ACTIONS];
    story_menu_probe_begin();
    unsigned count = story_actions(chapter, object, false, PRIMARY, actions);
    count = story_filter_defaults(chapter, object, actions, count);
    unsigned reference_probes = story_menu_probes_used();
    story_menu_probe_end();
    qa_total_reference_probes += reference_probes;
    if (reference_probes > qa_max_reference_probes) qa_max_reference_probes = reference_probes;
    qa_check_masked_menu(room_id, object, false, actions, count);
    qa_dump_action_profile(room_id, object, false, actions, count);
    const Action *climb = NULL;
    for (unsigned i = 0; i < count; i++) {
        if (strcmp(actions[i].name, "Climb") == 0 || strcmp(actions[i].name, "Climb up") == 0 ||
            strcmp(actions[i].name, "Climb down") == 0 || strcmp(actions[i].name, "Go up") == 0 ||
            strcmp(actions[i].name, "Go down") == 0) {
            climb = &actions[i];
            break;
        }
    }
    if (!climb) return; // The story may explicitly reject climbing this target.

    char line[COMMAND_SIZE], reply[192] = {0};
    assert(action_command(*climb, object, NULL, line));
    assert(z_probe(line, reply, sizeof(reply), 20000));
    assert(!text_has(reply, "I don't know the word"));
    assert(!text_has(reply, "I don't understand that sentence"));
    assert(!text_has(reply, "That sentence isn't one I recognize"));
    assert(!text_has(reply, "That sentence is not one I recognize"));
    if (strcmp(climb->name, "Climb up") == 0 || strcmp(climb->name, "Go up") == 0)
        assert(!reply_blocks_climb_direction(reply, true));
    else if (strcmp(climb->name, "Climb down") == 0 || strcmp(climb->name, "Go down") == 0)
        assert(!reply_blocks_climb_direction(reply, false));
    else if (reply_blocks_climb_direction(reply, true) || reply_blocks_climb_direction(reply, false)) {
        fprintf(stderr, "climb audit: room %u object %u action %s reply '%s'\n",
                room_id, object, climb->name, reply);
        assert(false);
    }
    qa_climb_family_checks++;
}

// Name-row only: the story keeps these off the room view (carried, in a

void report_menu_audits(void) {
    printf("Default-action audit: %u room/inventory menus checked; %u direct action commands parsed; "
           "%u parser-rejected or explicitly impossible defaults filtered.\n",
           qa_action_menu_checks, qa_action_command_checks, qa_filtered_default_actions);
    printf("Authored-action coverage: %u suggestions (%u filtered), %u additional accepted actions discovered by probes.\n",
           qa_fast_proposed_actions, qa_fast_rejected_actions, qa_fast_discovered_actions);
    printf("Audited action states: %u unique room/object/attribute keys, %u conflicting repeats.\n",
           qa_action_profile_count, qa_action_profile_conflicts);
    printf("Masked action probes: %u total across %u audited states; max %u per state.\n",
           qa_total_masked_probes, qa_masked_menu_checks, qa_max_masked_probes);
    printf("Incremental menu audit: %u states matched the masked reference; %u probes total, "
           "max %u per state; max %u effect probes.\n",
           qa_incremental_checks, qa_total_incremental_probes, qa_max_incremental_probes,
           qa_max_incremental_effects);
    printf("Full-sweep action probes: %u total; max %u per state.\n",
           qa_total_reference_probes, qa_max_reference_probes);
    printf("Duplicate-result verification: at most %u effect probes in one menu (24-probe cap).\n",
           qa_max_action_menu_effect_probes);
    assert(qa_enter_exit_states[0][QA_BOAT][0] && qa_enter_exit_states[0][QA_BOAT][1]);
    assert(qa_enter_exit_states[1][QA_BUCKET][0] && qa_enter_exit_states[1][QA_BUCKET][1]);
    printf("Enter/exit direction audit: %u vehicle states checked; Zork I boat and Zork II bucket tested inside and outside.\n",
           qa_enter_exit_menu_checks);
    printf("In/out route audit: %u successful object command forms, %u unique focused-action gaps; "
           "%u room-level routes found, %u shown by Paths, %u by target actions, %u with no menu route.\n",
           qa_inout_candidate_hits, qa_inout_menu_gaps, qa_room_inout_routes,
           qa_room_inout_path_matches, qa_room_inout_action_matches, qa_room_inout_menu_gaps);
    assert(qa_inout_menu_gaps == 0 && qa_room_inout_menu_gaps == 0);
    assert(qa_opening_family_checks && qa_climb_family_checks);
    printf("Action-family audit: %u open/close/portal states and %u climbable target states checked.\n",
           qa_opening_family_checks, qa_climb_family_checks);
}
