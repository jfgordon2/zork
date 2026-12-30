#include "interaction_internal.h"
#include "qa_hooks.h"
#include "travel_rules.h"

enum { ACTION_MENU_PROBE_LIMIT = 48, ACTION_MENU_EFFECT_PROBE_LIMIT = 24 };

static bool action_menu_probe_limited;
static unsigned action_menu_probes_remaining;
static unsigned action_menu_probes_used_count;
static unsigned action_menu_effect_probes_remaining;
static unsigned action_menu_effect_probes_used_count;
static unsigned action_menu_probe_budget;

void story_menu_probe_begin(void) {
    action_menu_probe_limited = true;
    action_menu_probes_remaining = ACTION_MENU_PROBE_LIMIT;
    action_menu_probes_used_count = 0;
    action_menu_effect_probes_remaining = ACTION_MENU_EFFECT_PROBE_LIMIT;
    action_menu_effect_probes_used_count = 0;
    action_menu_probe_budget = ACTION_REFERENCE_PROBE_BUDGET;
    z_probe_batch_begin();
}

void story_menu_probe_end(void) {
    action_menu_probe_limited = false;
    z_probe_batch_end();
}

unsigned story_menu_effect_probes_used(void) {
    return action_menu_effect_probes_used_count;
}

unsigned story_menu_probes_used(void) {
    return action_menu_probes_used_count;
}

void story_menu_probe_set_budget(unsigned budget) {
    if (budget) action_menu_probe_budget = budget;
}

bool action_probe_spend(void) {
    if (!action_menu_probe_limited) return true;
    if (!action_menu_probes_remaining) return false;
    action_menu_probes_remaining--;
    action_menu_probes_used_count++;
    return true;
}

bool action_effect_probe_spend(void) {
    if (!action_menu_probe_limited) return true;
    if (!action_menu_effect_probes_remaining) return false;
    action_menu_effect_probes_remaining--;
    action_menu_effect_probes_used_count++;
    return true;
}

unsigned action_probe_budget(void) {
    return action_menu_probe_limited ? action_menu_probe_budget : ACTION_REFERENCE_PROBE_BUDGET;
}

unsigned action_probe_swap_budget(unsigned budget) {
    unsigned old = action_menu_probe_budget;
    action_menu_probe_budget = budget;
    return old;
}

bool action_needs_object_noun(Action action) {
    return action.kind == DO_OBJECT || action.kind == PICK_ITEM ||
           ((action.kind == PICK_TARGET || action.kind == PICK_SELF) && action.argument) ||
           (action.kind == PICK_DIRECTION && text_equal(action.verb, "push"));
}

bool raw_action_command(Action action, const char *noun, const char *value,
                        char line[COMMAND_SIZE]) {
    line[0] = 0;
    if (!action.verb || !append_text(line, COMMAND_SIZE, action.verb)) return false;
    if (action.kind == PICK_ITEM) {
        return noun && *noun && value && *value && action.argument &&
               append_text(line, COMMAND_SIZE, " ") && append_text(line, COMMAND_SIZE, value) &&
               append_text(line, COMMAND_SIZE, " ") && append_text(line, COMMAND_SIZE, action.argument) &&
               append_text(line, COMMAND_SIZE, " ") && append_text(line, COMMAND_SIZE, noun);
    }
    if (action_needs_object_noun(action)) {
        if (!noun || !*noun || !append_text(line, COMMAND_SIZE, " ") ||
            !append_text(line, COMMAND_SIZE, noun)) return false;
    }
    if (action.argument &&
        (!append_text(line, COMMAND_SIZE, " ") || !append_text(line, COMMAND_SIZE, action.argument))) return false;
    if (value && (!append_text(line, COMMAND_SIZE, " ") || !append_text(line, COMMAND_SIZE, value))) return false;
    return true;
}

// Reply text reduced to its first sentence: parenthetical parser notes dropped,
// lowercased, whitespace collapsed. Used for refusal classification and reports;
// full-response signatures below decide whether two actions can be merged.
void action_reply_normalized(const char *reply, char *out, unsigned capacity) {
    if (!capacity) return;
    unsigned used = 0;
    const char *p = reply;
    while (*p == ' ' || *p == '\n' || *p == '\r') p++;
    if (*p == '(') {
        while (*p && *p != ')') p++;
        if (*p == ')') p++;
        while (*p == ' ' || *p == '\n' || *p == '\r') p++;
    }
    // Replies that open with punctuation (Zork I's boat label starts "!!!!")
    // still describe a result; start at the first alphanumeric character.
    while (*p && !((*p >= 'a' && *p <= 'z') || (*p >= 'A' && *p <= 'Z') || (*p >= '0' && *p <= '9')))
        p++;
    if (!*p) { out[0] = 0; return; }
    while (*p && *p != '.' && *p != '!' && *p != '?' && *p != '\n' && *p != '\r') {
        char ch = *p++;
        if (ch >= 'A' && ch <= 'Z') ch = (char)(ch - 'A' + 'a');
        if (ch == ' ' && used && out[used - 1] == ' ') continue;
        if (used + 1 < capacity) out[used++] = ch;
    }
    while (used && out[used - 1] == ' ') used--;
    out[used] = 0;
}

// Replies that acknowledge a verb but change nothing. An action whose reply
// matches one of these is not offered in the primary list.
static const char *const no_effect_patterns[] = {
    "has no effect", "reveals nothing", "fiddling with", "playing in this way",
    "you can't do that", "i don't think that", "how does one", "you must tell me how",
    "what do you want to", "first tell me what", "you're not carrying", "you don't have",
    "already closed", "already open", "securely fastened", "extremely heavy",
    "cannot be carried", "you find nothing unusual", "there is nothing special",
    "isn't sleeping", "i'd sooner kiss", "that's pretty weird", "you have lost your mind",
    "there is nothing to fill", "is it empty", "how, exactly", "why knock",
    "your bare hands", "an interesting idea", "you can't cross", "you can't look inside",
    "you hear nothing", "you can hear nothing", "nothing but dust",
    "nothing happens", "you wave the", "is closed", "is locked", "isn't open yet",
    "already in", "you're already", "you are already", "hit your head",
    "makes no sound", "already on", "already off", "already lit",
    "you already have", "a valiant attempt", "isn't notably helpful",
    "you can't move the", "you can't turn that",
    // The stock reply to TURN with nothing to turn it to.
    "you should turn the",
    "contortion", "accomplished enough juggler", "can't be done",
    "doesn't seem to work", "you can't open that", "not openable",
    "you should say whether you want to go up or down", "climbing the walls is to no avail",
    "doesn't lead upward", "don't lead upward",
    "does not lead upward", "doesn't lead downward", "don't lead downward",
    "does not lead downward", "you can't go that way", "you cannot go that way",
    "what a concept", "you can't be serious", "you can't even do that",
    "such an action is beyond your capabilities", "it is impossible to read in the dark",
    "how can you drink that", "you're not holding that", "and can't be opened",
    "you can't fit through", "you can't swim", "swimming isn't usually allowed",
    "you can't force it open", "you can't reach it through", "you can't reach him",
    "sounds reasonable, but this isn't how", "greek to you", "doesn't take kindly to being grabbed",
    // The stock replies to smelling and knocking on anything.
    "it smells like a", "nobody's home"
};

bool action_reply_is_no_effect(const char *reply) {
    char normalized[ACTION_REPLY_SIZE];
    action_reply_normalized(reply, normalized, sizeof(normalized));
    // The stock reply to shaking anything; a longer reply says what was inside.
    if (text_equal(normalized, "shaken")) return true;
    for (unsigned i = 0; i < sizeof(no_effect_patterns) / sizeof(no_effect_patterns[0]); i++)
        if (text_has(normalized, no_effect_patterns[i])) return true;
    return false;
}

// A generic no-effect reply, or one only this story prints.
static bool reply_is_no_effect(unsigned chapter, const char *reply) {
    if (action_reply_is_no_effect(reply)) return true;
    char normalized[ACTION_REPLY_SIZE];
    action_reply_normalized(reply, normalized, sizeof(normalized));
    return reply_has_any(normalized, story_rules(chapter)->no_effect);
}

bool story_action_reply_is_no_effect(unsigned chapter, unsigned id, const char *verb,
                                     const char *reply) {
    if (reply_is_no_effect(chapter, reply)) return true;
    // These story handlers return prose for declined actions, sometimes
    // followed by unrelated turn events. Each story keeps its refusals scoped to targets.
    return story_rules(chapter)->refusal(id, verb, reply);
}

bool reply_has_no_matching_target(const char *reply) {
    char normalized[ACTION_REPLY_SIZE];
    action_reply_normalized(reply, normalized, sizeof(normalized));
    return text_has(normalized, "you can't see any") ||
           text_has(normalized, "i don't see any") ||
           text_has(normalized, "you're not at") ||
           text_has(normalized, "you are not at");
}

// Noun resolution can retry shorter display-name forms after the parser rejects
// a phrase or fails to find the named target. Callers that already tried the
// full noun reuse this helper to avoid repeating that same probe.
bool reply_allows_noun_fallback(const char *reply) {
    return story_parser_rejected(reply) || reply_has_no_matching_target(reply);
}

bool probe_action_form(Action action, const char *value,
                       const char *noun, char reply[ACTION_REPLY_SIZE]) {
    char line[COMMAND_SIZE];
    reply[0] = 0;
    if (!raw_action_command(action, noun, value, line)) return false;
    if (!action_probe_spend()) return false;
    // A probe that crashes the story (or exceeds its budget) proves nothing;
    // treat it as rejected rather than offering the action.
    unsigned budget = action_probe_budget();
    bool answered = action_menu_probe_limited
        ? z_probe_menu(line, reply, ACTION_REPLY_SIZE, budget)
        : z_probe(line, reply, ACTION_REPLY_SIZE, budget);
    if (!answered) {
        reply[0] = 0;
        return false;
    }
    return !story_parser_rejected(reply) && (!noun || !reply_has_no_matching_target(reply));
}

void copy_noun_words(const char *noun, unsigned first, unsigned count,
                     const unsigned starts[MAX_NOUN_WORDS],
                     const unsigned lengths[MAX_NOUN_WORDS], char out[Z_NAME_MAX]) {
    out[0] = 0;
    for (unsigned i = 0; i < count; i++) {
        if (i) append_text(out, Z_NAME_MAX, " ");
        unsigned at = 0;
        while (at < starts[first + i] && noun[at]) at++;
        unsigned end = starts[first + i] + lengths[first + i];
        while (at < end && noun[at] && at + 1 < Z_NAME_MAX) {
            unsigned used = 0;
            while (out[used]) used++;
            out[used] = noun[at++];
            out[used + 1] = 0;
        }
    }
}

bool resolve_action_noun_short_forms(Action action, const char *value,
                                     const char *full, char chosen[Z_NAME_MAX],
                                     char reply[ACTION_REPLY_SIZE]) {
    unsigned starts[MAX_NOUN_WORDS], lengths[MAX_NOUN_WORDS], words = 0;
    for (unsigned i = 0; full[i] && words < MAX_NOUN_WORDS;) {
        while (full[i] == ' ') i++;
        if (!full[i]) break;
        starts[words] = i;
        while (full[i] && full[i] != ' ') i++;
        lengths[words] = i - starts[words];
        words++;
    }
    if (words < 2 || !reply_allows_noun_fallback(reply)) return false;
    // A display name can contain adjectives or trailing descriptions around
    // the parser's headword. Try each bounded single word, then the final pair.
    for (unsigned first = 0; first < words; first++) {
        char candidate[Z_NAME_MAX] = {0};
        copy_noun_words(full, first, 1, starts, lengths, candidate);
        if (probe_action_form(action, value, candidate, reply)) {
            append_text(chosen, Z_NAME_MAX, candidate);
            return true;
        }
        if (!reply_allows_noun_fallback(reply)) return false;
    }
    if (words > 2) {
        char candidate[Z_NAME_MAX] = {0};
        copy_noun_words(full, words - 2, 2, starts, lengths, candidate);
        if (probe_action_form(action, value, candidate, reply)) {
            append_text(chosen, Z_NAME_MAX, candidate);
            return true;
        }
    }
    return false;
}

// Some Z-machine grammars accept an object's short headword in an action but
// reject its full display name (for example, "climb mountain range" versus
// "climb mountain"). Probe the actual story parser and try bounded short forms
// before exposing a generated default action.
bool resolve_action_noun(Action action, unsigned object, const char *value,
                         char chosen[Z_NAME_MAX], char reply[ACTION_REPLY_SIZE]) {
    char full[Z_NAME_MAX];
    chosen[0] = 0;
    story_parser_noun(object, full);
    if (!*full) return false;
    if (probe_action_form(action, value, full, reply)) {
        append_text(chosen, Z_NAME_MAX, full);
        return true;
    }
    return resolve_action_noun_short_forms(action, value, full, chosen, reply);
}

bool reply_says_climb_direction_fails(const char *reply, bool upward) {
    const char *word = upward ? "upward" : "downward";
    const char *short_word = upward ? "up" : "down";
    return (text_has(reply, "doesn't lead") && text_has(reply, word)) ||
           (text_has(reply, "don't lead") && text_has(reply, word)) ||
           (text_has(reply, "does not lead") && text_has(reply, word)) ||
           (text_has(reply, "doesn't go") && text_has(reply, short_word)) ||
           (text_has(reply, "don't go") && text_has(reply, short_word)) ||
           (text_has(reply, "does not go") && text_has(reply, short_word));
}

// More actions, likeliest first. A verb the story treats as another word for a
// listed one stays out: get, grab and remove mean take, and press means push.
// group_action_applies leaves out the ones that make no sense for the object.
static const Action inspect[] = {
    OBJECT("Read", "read"), OBJECT("Look inside", "look in"), OBJECT("Look under", "look under"),
    OBJECT("Search", "search"), OBJECT("Listen to", "listen to"), OBJECT("Smell", "smell"),
    OBJECT("Look behind", "look behind"), OBJECT("Talk to", "talk to"), OBJECT("Count", "count"), OBJECT("Find", "find")
};
static const Action handle[] = {
    OBJECT("Take", "take"), OBJECT("Drop", "drop"), OBJECT("Open", "open"), OBJECT("Close", "close"),
    OBJECT("Ring", "ring"), OBJECT("Wind", "wind"), OBJECT("Untie", "untie"), OBJECT("Wake", "wake"),
    OBJECT("Knock on", "knock on"), OBJECT("Push", "push"), OBJECT("Pull", "pull"),
    OBJECT("Lift", "lift"), OBJECT("Lower", "lower"), OBJECT("Turn", "turn"),
    OBJECT("Shake", "shake"), OBJECT("Touch", "touch"), OBJECT("Spin", "spin"), OBJECT("Pick lock", "pick")
};
static const Action use[] = {
    OBJECT("Light", "light"), OBJECT("Extinguish", "extinguish"), OBJECT("Wear", "wear"),
    OBJECT("Eat", "eat"), OBJECT("Drink", "drink"), OBJECT("Drink from", "drink from"),
    OBJECT("Fill", "fill"), OBJECT("Kiss", "kiss"), OBJECT("Wave", "wave"),
    OBJECT("Blow into", "blow into"), OBJECT("Deflate", "deflate"), OBJECT("Play", "play"),
    OBJECT("Sit on", "sit on"), OBJECT("Exorcise", "exorcise"), OBJECT("Knock down", "knock down"),
    OBJECT("Hatch", "hatch")
};
static const Action with[] = {
    TARGET("Tie to...", "tie", "to"), SELF("Pour on...", "pour", "on"),
    TARGET("Pour in...", "pour", "in"), SELF("Spray on...", "spray", "on"),
    SELF("Apply to...", "apply", "to"), TARGET("Put in...", "put", "in"),
    TARGET("Put on...", "put", "on"), TARGET("Give to...", "give", "to"),
    TARGET("Put under...", "put", "under"), SELF("Throw at...", "throw", "at"),
    TARGET("Throw in...", "throw", "in"), TARGET("Wave at...", "wave", "at")
};
static const Action tools[] = {
    TARGET("Attack with...", "attack", "with"), TARGET("Unlock with...", "unlock", "with"),
    TARGET("Open with...", "open", "with"), TARGET("Inflate with...", "inflate", "with"),
    TARGET("Patch with...", "plug", "with"), TARGET("Light with...", "light", "with"),
    TARGET("Burn with...", "burn", "with"), TARGET("Turn with...", "turn", "with"),
    TARGET("Dig with...", "dig", "with"), TARGET("Break with...", "break", "with"),
    TARGET("Lock with...", "lock", "with"),
    TARGET("Cut with...", "cut", "with"), TARGET("Grease with...", "grease", "with"),
    TARGET("Touch with...", "touch", "with")
};
static const Action travel[] = {
    OBJECT("Climb", "climb"), OBJECT("Enter", "enter"),
    OBJECT("Walk through", "walk through"), OBJECT("Cross", "cross"), OBJECT("Get out of", "get out of"),
    SENTENCE("Stand up", "stand"), SENTENCE("Land", "land"),
    DIRECTION("Push toward...", "push"), OBJECT("Jump over", "jump over"),
    OBJECT("Follow", "follow"), OBJECT("Stand in", "get in")
};

bool object_is_surface(unsigned chapter, unsigned id) {
    return z_attr(id, story_rules(chapter)->surface_attribute);
}

bool object_is_landscape(unsigned id) {
    char name[Z_NAME_MAX];
    story_noun(id, name);
    return text_has_word(name, "house forest mountain mountains cliff cliffs sky");
}

// Whether a More actions row makes sense for the object. This goes by what the
// object is, never by whether the action would work, so it gives nothing away.
// Enter command still sends any verb to anything.
static bool group_action_applies(unsigned chapter, unsigned id, bool carried, const char *name, Action action) {
    bool actor = z_attr(id, ATTR_ACTOR), portable = carried || z_attr(id, ATTR_PORTABLE);
    bool fixture = !actor && !portable;
    bool container = z_attr(id, ATTR_CONTAINER) && !object_is_surface(chapter, id);
    bool door = z_attr(id, ATTR_DOOR) || text_has_word(name, "door window grating");
    bool liquid = text_has_word(name, "water tears");
    bool burns = z_attr(id, ATTR_LIGHT) || text_has_word(name, "match matchbook candles torch lantern lamp");
    unsigned rider = chapters[chapter].player, rider_in = z_parent(rider);
    #define VERB(word) if (text_equal(action.verb, word)) return
    #define NAMED(words) text_has_word(name, words)
    if (action.kind == DO_LITERAL) return rider_in != z_global(Z_GLOBAL_LOCATION); // Stand up, Land
    if (action.kind == PICK_DIRECTION) return fixture;
    if (action.argument && text_equal(action.argument, "with")) {
        VERB("attack") actor || NAMED("curtain");
        VERB("unlock") !actor && (door || container || NAMED("keyhole"));
        VERB("lock") !actor && (door || NAMED("keyhole"));
        VERB("open") !actor && (door || container);
        VERB("inflate") NAMED("boat plastic balloon");
        VERB("plug") NAMED("boat plastic leak pipe hole");
        VERB("light") burns || NAMED("string wick coal");
        VERB("burn") portable || NAMED("leaves web cobwebs");
        VERB("dig") NAMED("sand ground dirt earth");
        VERB("turn") fixture;
        VERB("cut") !actor && (portable || NAMED("web cobwebs"));
        VERB("grease") NAMED("bolt");
        VERB("touch") NAMED("mirror");
        return !actor || NAMED("troll cyclops"); // Break with; both laugh it off.
    }
    if (action.argument) {
        VERB("tie") NAMED("rope wire string");
        VERB("pour") liquid || NAMED("material gunk");
        VERB("spray") NAMED("repellent");
        VERB("apply") NAMED("material gunk repellent");
        VERB("wave") portable && NAMED("wand sceptre");
        return portable; // Put, Give, Throw
    }
    // Something in a carried container can be taken out of it. Zork III lets the
    // player take its shiny object and its hanging rope without marking them portable.
    VERB("take") carried ? z_parent(id) != rider : portable || NAMED("shiny rope");
    VERB("drop") carried;
    VERB("open") !actor && !(z_attr(id, ATTR_OPEN) && (container || door) && !NAMED("lid")) &&
        (container || door || NAMED("bag trunk book matchbook cover panel lid crypt"));
    VERB("close") !actor && (container || door) && (z_attr(id, ATTR_OPEN) || NAMED("lid"));
    VERB("ring") NAMED("bell");
    VERB("wind") NAMED("clockwork");
    VERB("untie") NAMED("rope wire");
    VERB("wake") actor;
    VERB("kiss") actor;
    VERB("knock on") door;
    VERB("push") fixture;
    VERB("pull") !carried;
    VERB("lift") fixture || NAMED("wand");
    VERB("lower") fixture;
    VERB("turn") fixture || NAMED("book");
    VERB("shake") portable && (container || !z_attr(id, ATTR_READABLE) || NAMED("repellent"));
    VERB("read") z_attr(id, ATTR_READABLE);
    VERB("look under") !carried;
    VERB("light") burns;
    VERB("extinguish") burns;
    VERB("wear") NAMED("crown cloak hood amulet ring");
    VERB("eat") (portable && (z_attr(id, ATTR_EDIBLE) || NAMED("garlic candy water"))) || NAMED("plants moss");
    VERB("drink") liquid;
    VERB("drink from") container && NAMED("bottle bucket teapot vial chalice");
    VERB("fill") container && NAMED("bottle bucket teapot vial chalice");
    // The stories answer these with a joke, a clue or a mishap of their own.
    VERB("blow into") NAMED("boat plastic balloon basket");
    VERB("deflate") NAMED("boat");
    VERB("play") actor || NAMED("violin");
    VERB("sit on") NAMED("carpet");
    VERB("exorcise") NAMED("ghosts");
    VERB("hatch") NAMED("egg");
    VERB("knock down") actor;
    VERB("look behind") door || NAMED("lid");
    VERB("talk to") actor || NAMED("ghosts");
    VERB("count") NAMED("candles leaves matchbook match");
    VERB("find") NAMED("forest house unicorn");
    VERB("spin") NAMED("sundial dial");
    VERB("pick") NAMED("grating");
    VERB("follow") NAMED("princess beam");
    VERB("get in") NAMED("channel");
    VERB("wave") portable && id != rider_in; // Not the boat the player sits in.
    VERB("climb") fixture;
    VERB("enter") fixture || NAMED("boat");
    VERB("walk through") door || NAMED("wall curtain light mirror");
    VERB("cross") NAMED("bridge rainbow chasm stream river lake");
    VERB("jump over") NAMED("beam bridge chasm cliff aqueduct");
    VERB("get out of") rider_in == id;
    return true;
    #undef NAMED
    #undef VERB
}

// Whether the story answers an action that can't work with a line of its own.
static bool has_own_reply(unsigned chapter, unsigned id, Action action) {
    const StoryActions *rules = story_rules(chapter);
    for (unsigned i = 0; i < rules->own_reply_count; i++) {
        const OwnReply *own = &rules->own_replies[i];
        if (own->object != id || !text_equal(own->verb, action.verb)) continue;
        if (own->argument ? action.argument && text_equal(own->argument, action.argument) : !action.argument)
            return true;
    }
    return false;
}

static unsigned keep_applicable(unsigned chapter, unsigned id, bool carried, const char *name,
                                Action *list, unsigned count) {
    Action answered[MAX_ACTIONS];
    unsigned kept = 0, extra = 0;
    for (unsigned i = 0; i < count; i++) {
        if (group_action_applies(chapter, id, carried, name, list[i])) list[kept++] = list[i];
        else if (has_own_reply(chapter, id, list[i])) answered[extra++] = list[i];
    }
    for (unsigned i = 0; i < extra; i++) list[kept++] = answered[i];
    return kept;
}

#define COPY(group) copy_actions(list, group, sizeof(group) / sizeof(group[0]))
#define APPLICABLE(count) keep_applicable(chapter, id, carried, title, list, count)

// A carried vessel pours what it holds, as the contents' own rows do. The
// story pours only the contents: "pour teapot in bucket" drops the teapot.
// So these rows name the contents, and take no noun for the vessel.
static const struct {
    const char *contents;
    Action rows[2];
} vessel_pours[] = {
    {"water", {{"Pour on...", "pour water on", NULL, PICK_SELF}, {"Pour in...", "pour water in", NULL, PICK_TARGET}}},
    {"material", {{"Pour on...", "pour material on", NULL, PICK_SELF},
                  {"Apply to...", "apply material to", NULL, PICK_SELF}}},
};

static unsigned add_vessel_pours(unsigned chapter, unsigned id, bool carried, Action list[MAX_ACTIONS],
                                 unsigned count) {
    if (!carried || !z_attr(id, ATTR_CONTAINER) ||
        !(z_attr(id, ATTR_OPEN) || story_transparent(chapter, id))) return count;
    for (unsigned child = z_child(id); child; child = z_sibling(child)) {
        char name[Z_NAME_MAX];
        z_name(child, name, Z_NAME_MAX);
        for (unsigned i = 0; i < sizeof(vessel_pours) / sizeof(*vessel_pours); i++) {
            if (!text_has_word(name, vessel_pours[i].contents)) continue;
            for (unsigned row = 0; row < 2 && count < MAX_ACTIONS; row++)
                list[count++] = vessel_pours[i].rows[row];
            return count;
        }
    }
    return count;
}

// The story's own direction for a climbable it maps by hand, if any.
static bool story_climb(unsigned chapter, unsigned id, Action *action) {
    if (!story_rules(chapter)->climb) return false;
    *action = story_rules(chapter)->climb(id, z_global(Z_GLOBAL_LOCATION));
    return action->verb != NULL;
}

static Action climb_action(unsigned chapter, unsigned id) {
    // Keep the story's established ladder and stair directions; probe the
    // story parser for other climbables.
    Action fixed;
    if (story_climb(chapter, id, &fixed)) return fixed;

    Action generic = travel[0];
    char noun[Z_NAME_MAX], reply[ACTION_REPLY_SIZE];
    if (!resolve_action_noun(generic, id, NULL, noun, reply))
        return (Action){NULL, NULL, NULL, DO_OBJECT};

    // A generic climb reply can be misleading (Zork III's endless stair reports
    // "don't lead upward" even though climbing up works), so verify both
    // directions instead of trusting it.
    Action up = OBJECT("Climb up", "climb up");
    Action down = OBJECT("Climb down", "climb down");
    char up_reply[ACTION_REPLY_SIZE], down_reply[ACTION_REPLY_SIZE];
    bool up_known = resolve_action_noun(up, id, NULL, noun, up_reply);
    bool down_known = resolve_action_noun(down, id, NULL, noun, down_reply);
    bool up_blocked = !up_known || reply_says_climb_direction_fails(up_reply, true) ||
                      reply_is_no_effect(chapter, up_reply);
    bool down_blocked = !down_known || reply_says_climb_direction_fails(down_reply, false) ||
                        reply_is_no_effect(chapter, down_reply);
    // Prefer the direction the generic reply points at, but never when that
    // direction is actually blocked (Zork III's endless stair is the known case).
    bool hint_down = reply_says_climb_direction_fails(reply, true);
    bool hint_up = reply_says_climb_direction_fails(reply, false);
    if (hint_down && !down_blocked) return down;
    if (hint_up && !up_blocked) return up;
    if (hint_down && !up_blocked) return up;
    if (hint_up && !down_blocked) return down;
    if (!hint_down && !hint_up && up_blocked != down_blocked) return down_blocked ? up : down;
    return generic;
}

static Action climb_action_fast(unsigned chapter, unsigned id) {
    Action fixed;
    return story_climb(chapter, id, &fixed) ? fixed : travel[0];
}

bool is_stair_or_ladder(unsigned id) {
    char name[Z_NAME_MAX];
    story_noun(id, name);
    return text_has(name, "stair") || text_has(name, "ladder") || text_has(name, "step");
}

// Whether the room's exit could lead somewhere as the story stands. Some exits
// only ever refuse, such as the drop from Zork III's Aqueduct View, and others
// wait for a flag or an open door. Only the story knows about a routine exit.
static bool exit_open(unsigned room, unsigned direction) {
    const uint8_t *exit;
    size_t size = z_property(room, path_properties[direction], &exit);
    if (size == EXIT_FLAG) return z_global(exit[1] - 16) != 0;  // A variable number: globals start at 16.
    if (size == EXIT_DOOR) return z_attr(exit[1], ATTR_OPEN);
    return size && size != EXIT_REFUSED;
}

// The ways up and down open now, for states no route audit covers.
uint8_t room_vertical_exits(unsigned room) {
    return (uint8_t)((exit_open(room, 8) ? VERTICAL_ROUTE_UP : 0) |
                     (exit_open(room, 9) ? VERTICAL_ROUTE_DOWN : 0));
}

// The ways that lead nowhere from here but whose refusal is worth reading.
uint8_t kept_vertical_exits(unsigned chapter, unsigned room) {
    const StoryActions *rules = story_rules(chapter);
    uint8_t directions = 0;
    for (unsigned i = 0; i < rules->kept_stair_count; i++)
        if (rules->kept_stairs[i].room == room)
            directions |= text_equal(rules->kept_stairs[i].verb, "up") ? VERTICAL_ROUTE_UP : VERTICAL_ROUTE_DOWN;
    return directions;
}

// Make only proven vertical routes available from a stair or ladder target.
// Audited states use interpreter-derived masks; unprofiled states fall back to
// explicit room exits, which are checked again by the action filter.
// Movement also lists the ways kept for their refusal.
static unsigned append_vertical_route_actions(unsigned chapter, unsigned id, bool carried, ActionGroup group,
                                              Action list[MAX_ACTIONS], unsigned count) {
    if (carried || !is_stair_or_ladder(id)) return 0;
    unsigned added = 0;
    uint8_t directions = 0;
    bool profiled = find_action_vertical_route_mask(chapter, id, carried, &directions);
    if (!profiled) directions = room_vertical_exits(z_global(Z_GLOBAL_LOCATION));
    if (group == MOVE) directions |= kept_vertical_exits(chapter, z_global(Z_GLOBAL_LOCATION));
    // Leave the final slot for "More actions..."; never write past it.
    unsigned capacity = MAX_ACTIONS - 1;
    if (count >= capacity) return 0;
    if ((directions & VERTICAL_ROUTE_UP) && count + added < capacity)
        list[count + added++] = (Action)SENTENCE("Go up", "up");
    if ((directions & VERTICAL_ROUTE_DOWN) && count + added < capacity)
        list[count + added++] = (Action)SENTENCE("Go down", "down");
    return added;
}

#ifdef VISUAL_QA
unsigned visual_qa_vertical_routes(unsigned chapter, unsigned id, unsigned count) {
    Action list[MAX_ACTIONS + 2];
    for (unsigned i = 0; i < MAX_ACTIONS + 2; i++) list[i] = (Action){0};
    return append_vertical_route_actions(chapter, id, false, PRIMARY, list, count);
}
#endif

static unsigned story_actions_internal(unsigned chapter, unsigned id, bool carried,
                                       ActionGroup group, Action list[MAX_ACTIONS],
                                       bool probe_climb_direction) {
    char name[Z_NAME_MAX], title[Z_NAME_MAX];
    story_noun(id, name);
    story_name(chapter, id, title);
    switch (group) {
        case INSPECT: return APPLICABLE(COPY(inspect));
        case HANDLE: return APPLICABLE(COPY(handle));
        case USE: return APPLICABLE(COPY(use));
        case COMBINE: {
            // A vessel's pour rows come first, where the contents' own would.
            unsigned poured = add_vessel_pours(chapter, id, carried, list, 0), count = sizeof(with) / sizeof(*with);
            for (unsigned i = 0; i < count; i++) list[poured + i] = with[i];
            return poured + keep_applicable(chapter, id, carried, title, list + poured, count);
        }
        case TOOLS: return APPLICABLE(COPY(tools));
        case MOVE: {
            unsigned count = append_vertical_route_actions(chapter, id, carried, MOVE, list, 0);
            if (count) {
                // The direct route is clearer than the generic "Climb" entry;
                // keep the other movement verbs available after it.
                for (unsigned i = 1; i < sizeof(travel) / sizeof(travel[0]); i++)
                    if (group_action_applies(chapter, id, carried, title, travel[i])) list[count++] = travel[i];
                return count;
            }
            uint8_t profiled_directions = 0;
            if (!carried && is_stair_or_ladder(id) &&
                find_action_vertical_route_mask(chapter, id, carried, &profiled_directions)) {
                count = 0;
                for (unsigned i = 1; i < sizeof(travel) / sizeof(travel[0]); i++)
                    if (group_action_applies(chapter, id, carried, title, travel[i])) list[count++] = travel[i];
                return count;
            }
            count = COPY(travel);
            Action suggested = probe_climb_direction ? climb_action(chapter, id) : climb_action_fast(chapter, id);
            list[0] = suggested.verb ? suggested : travel[0];
            return APPLICABLE(count);
        }
        case ORDERS:
            return story_rules(chapter)->orders ? story_rules(chapter)->orders(name, list) : 0;
        default: break;
    }

    unsigned count = 0;
    // Conditional actions stop one short of MAX_ACTIONS so "More actions..." always fits.
    #define ADD(action) do { if (count < MAX_ACTIONS - 1) list[count++] = (Action)action; } while (0)
    ADD(OBJECT("Examine", "examine"));
    unsigned vertical_routes = append_vertical_route_actions(chapter, id, carried, PRIMARY, list, count);
    count += vertical_routes;
    count = story_rules(chapter)->actions(id, name, STORY_ACTIONS_EARLY, list, count);
    if (text_has(name, "basket")) {
        if (z_parent(chapters[chapter].player) == id) ADD(SENTENCE("Stand up", "stand"));
        else ADD(OBJECT("Enter", "enter"));
    }
    if (text_has(name, "panel") || text_has(name, "button")) ADD(OBJECT("Push", "push"));
    if (id >= TARGET_NORTH_WALL && id <= TARGET_WEST_WALL) ADD(OBJECT("Push", "push"));
    // A story can replace Open and Close (Zork III's dungeon door takes a knock).
    unsigned before_door = count;
    count = story_rules(chapter)->actions(id, name, STORY_ACTIONS_DOOR, list, count);
    if (count == before_door &&
        (z_attr(id, ATTR_CONTAINER) || z_attr(id, ATTR_DOOR) || text_has(name, "window") || text_has(name, "door"))) {
        if (z_attr(id, ATTR_OPEN)) {
            ADD(OBJECT("Close", "close"));
            if (z_attr(id, ATTR_DOOR) || text_has(name, "window"))
                ADD(OBJECT("Enter", "enter"));
        } else ADD(OBJECT("Open", "open"));
    }
    if (text_has(name, "match")) ADD(OBJECT("Light", "light"));
    count = story_rules(chapter)->actions(id, name, STORY_ACTIONS_LATE, list, count);
    if (text_has(name, "basket")) {
        ADD(OBJECT("Lift", "lift"));
        ADD(OBJECT("Lower", "lower"));
    }
    if (z_attr(id, ATTR_READABLE)) ADD(OBJECT("Read", "read"));
    if (z_attr(id, ATTR_LIGHT)) {
        if (z_attr(id, ATTR_LIT)) ADD(OBJECT("Switch off", "turn off"));
        else ADD(OBJECT("Switch on", "turn on"));
    }
    uint8_t profiled_directions = 0;
    bool vertical_profiled = !carried && is_stair_or_ladder(id) &&
        find_action_vertical_route_mask(chapter, id, carried, &profiled_directions);
    if (z_attr(id, ATTR_CLIMBABLE) && !vertical_routes && !vertical_profiled &&
        count < MAX_ACTIONS - 1) {
        Action climb = probe_climb_direction ? climb_action(chapter, id) : climb_action_fast(chapter, id);
        if (climb.name) list[count++] = climb;
    }
    if (z_attr(id, ATTR_ACTOR)) {
        ADD(OFFER("Give item...", "give", "to"));
        ADD(TARGET("Attack with...", "attack", "with"));
    }
    if (z_attr(id, ATTR_WEAPON)) ADD(TARGET("Swing at...", "swing", "at"));
    if (z_attr(id, ATTR_EDIBLE)) ADD(OBJECT("Eat", "eat"));
    if (carried) {
        ADD(OBJECT("Drop", "drop"));
        ADD(TARGET("Put in...", "put", "in"));
    } else if (z_attr(id, ATTR_PORTABLE)) ADD(OBJECT("Take", "take"));
    list[count++] = (Action)MENU("More actions...", SHOW_CATEGORIES);
    #undef ADD
    return count;
}

// Listing a generic climbable object's actions first asks the story which way
// it climbs, in one go that can take half a second. See climb_action.
bool story_actions_block(unsigned chapter, unsigned id, bool carried) {
    Action routes[MAX_ACTIONS];
    uint8_t directions = 0;
    return z_attr(id, ATTR_CLIMBABLE) &&
           !append_vertical_route_actions(chapter, id, carried, PRIMARY, routes, 0) &&
           !(!carried && is_stair_or_ladder(id) &&
             find_action_vertical_route_mask(chapter, id, carried, &directions));
}

unsigned story_actions(unsigned chapter, unsigned id, bool carried, ActionGroup group,
                       Action list[MAX_ACTIONS]) {
    return story_actions_internal(chapter, id, carried, group, list, true);
}

unsigned story_actions_fast(unsigned chapter, unsigned id, bool carried, ActionGroup group,
                            Action list[MAX_ACTIONS]) {
    return story_actions_internal(chapter, id, carried, group, list, false);
}

bool order_names_held_item(Action action) {
    return action.verb && action.argument && (action.kind == PICK_TARGET || action.kind == PICK_SELF) &&
           text_find(action.verb, ", ");
}

bool action_command(Action action, unsigned object, const char *value, char line[COMMAND_SIZE]) {
    char noun[Z_NAME_MAX];
    if (!action_needs_object_noun(action)) return raw_action_command(action, NULL, value, line);
    if (resolve_action_noun(action, object, value, noun, (char[ACTION_REPLY_SIZE]){0}))
        return raw_action_command(action, noun, value, line);
    // Keep arbitrary menu actions available even when the current story parser
    // rejects every generated noun form; the story should return its own refusal.
    story_parser_noun(object, noun);
    return raw_action_command(action, noun, value, line);
}

bool speech_command(WordMode mode, const char *phrase, char line[COMMAND_SIZE]) {
    static const char *const prefix[] = {
        [WORDS_SAY] = "say \"", [WORDS_ANSWER] = "answer \"",
        [WORDS_GREET] = "hello "
    };
    line[0] = 0;
    return mode < sizeof(prefix) / sizeof(prefix[0]) && *phrase &&
           append_text(line, COMMAND_SIZE, prefix[mode]) && append_text(line, COMMAND_SIZE, phrase) &&
           ((mode != WORDS_SAY && mode != WORDS_ANSWER) || append_text(line, COMMAND_SIZE, "\""));
}

void speech_word(unsigned index, char word[Z_WORD_MAX]) {
    z_dictionary_word(index, word);
    // Expand six-letter dictionary stems used in the opening room and at the Cyclops.
    if (text_equal(word, "mailbo")) append_text(word, Z_WORD_MAX, "x");
    else if (text_equal(word, "ulysse")) append_text(word, Z_WORD_MAX, "s");
    else if (text_equal(word, "odysse")) append_text(word, Z_WORD_MAX, "us");
}
