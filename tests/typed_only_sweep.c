// Tries nearly every sentence the stories' parsers accept in the states along
// the button routes and in the gallery's saves, and writes what each one
// answers. tools/typed_only.py builds the sentence list from the story's own
// grammar, runs this once per story, and reports the answers no button reaches.
//
//   build/typed-only-sweep GAME FORMS SAVES OUTPUT
//
// Output rows are B (sent by a button) or T (only typed), the command, and the
// reply. Rows starting with N name the story's objects.

#include "transcript_replay/transcript_replay.h"
#include "story/zork2/ids.h"
#include "trilogy_internal.h"

enum { FORM_LIMIT = 256, FORM_TEXT = 32, REPLY_LIMIT = 4096, SEEN_SLOTS = 1 << 23, PROBE_BUDGET = 200000 };

typedef struct { char verb[FORM_TEXT], preposition[FORM_TEXT]; } Form;
static Form forms[3][FORM_LIMIT]; // By the number of objects the sentence names.
static unsigned form_count[3];

typedef struct {
    unsigned id;
    bool held;
    char noun[Z_NAME_MAX];
    char state[40]; // Where it is, what is in it and its attributes, so an unchanged pair is asked once.
} Thing;
static Thing things[2 * TARGET_LIMIT];
static unsigned thing_count;
static char scene[24]; // Everything in view, for the commands asked again in each state.

// Nothing is drawn here, but the app's drawing code reports to these.
void visual_qa_abort(void) { abort(); }
void visual_qa_marker(int x, int y, int width, int height) { (void)x, (void)y, (void)width, (void)height; }
void visual_qa_focused_box(unsigned object, int x, int y, int width, int height) {
    (void)object, (void)x, (void)y, (void)width, (void)height;
}
void visual_qa_focused_visual(unsigned object, int kind, int x, int y, int width, int height) {
    (void)object, (void)kind, (void)x, (void)y, (void)width, (void)height;
}

static FILE *output;
static uint64_t seen[SEEN_SLOTS];
static unsigned long seen_count, probes, states;

static uint64_t hash_text(uint64_t hash, const char *text) {
    for (; *text; text++) hash = (hash ^ (uint8_t)*text) * 1099511628211ull;
    return (hash ^ 0xFF) * 1099511628211ull;
}

static bool first_time(uint64_t hash) {
    if (!hash) hash = 1;
    unsigned slot = hash & (SEEN_SLOTS - 1);
    while (seen[slot]) {
        if (seen[slot] == hash) return false;
        slot = (slot + 1) & (SEEN_SLOTS - 1);
    }
    assert(++seen_count < SEEN_SLOTS / 4 * 3);
    seen[slot] = hash;
    return true;
}

// Every button and one-object sentence is asked in each state. A typed pair is
// the bulk of the work, so it waits until one of the two things has changed.
static void ask(char kind, const char *command, const Thing *first, const Thing *second) {
    char place[16];
    snprintf(place, sizeof place, "%c%u", kind, z_global(Z_GLOBAL_LOCATION));
    uint64_t hash = hash_text(hash_text(14695981039346656037ull, place), command);
    if (kind == 'T' && second) hash = hash_text(hash_text(hash, first->state), second->state);
    else hash = hash_text(hash, scene);
    if (!first_time(hash)) return;
    static char reply[REPLY_LIMIT];
    reply[0] = 0;
    probes++;
    // A command that never returns to the prompt is worth seeing in the report.
    if (!z_probe(command, reply, sizeof reply, PROBE_BUDGET)) strcpy(reply, "(no reply)");
    unsigned length = 0;
    for (const char *from = reply; *from; from++) {
        char ch = *from == '\n' || *from == '\r' || *from == '\t' || *from == '>' ? ' ' : *from;
        if (ch != ' ' || (length && reply[length - 1] != ' ')) reply[length++] = ch;
    }
    reply[length] = 0;
    hash = hash_text(hash_text(hash_text(1, kind == 'B' ? "B" : "T"), command), reply);
    if (first_time(hash)) fprintf(output, "%c\t%s\t%s\n", kind, command, reply);
}

static void collect_things(void) {
    Targets nearby, bag;
    story_targets(chapter, &nearby, &bag);
    thing_count = 0;
    for (unsigned held = 0; held < 2; held++) {
        const Targets *from = held ? &bag : &nearby;
        for (unsigned i = 0; i < from->count; i++) {
            Thing *thing = &things[thing_count++];
            thing->id = from->id[i];
            thing->held = held;
            char line[COMMAND_SIZE];
            Action examine = {"Examine", "examine", NULL, DO_OBJECT};
            if (action_command(examine, thing->id, NULL, line)) snprintf(thing->noun, sizeof thing->noun, "%s", line + 8);
            else story_noun(thing->id, thing->noun);
            // "And" would ask about two things at once.
            char *and = strstr(thing->noun, " and ");
            if (and) *and = 0;
            bool story_object = thing->id <= z_object_count();
            snprintf(thing->state, sizeof thing->state, "%u.%u.%u.%u.%x", thing->id, held,
                     story_object ? z_parent(thing->id) : 0, story_object ? z_child(thing->id) : 0, story_object ? z_attr_mask(thing->id) : 0);
        }
    }
}

// Every command an action can send from its menu and pickers.
static void press(Action action, const Thing *thing) {
    static const char *const headings[] = {"north", "northeast", "east", "southeast", "south", "southwest",
                                           "west", "northwest", "up", "down", "in", "out"};
    char line[COMMAND_SIZE];
    switch (action.kind) {
        case DO_OBJECT: case DO_LITERAL:
            if (action_command(action, thing->id, NULL, line)) ask('B', line, thing, NULL);
            break;
        case PICK_TARGET: case PICK_SELF: case PICK_ITEM:
            // An order names what the one ordered holds, then where it goes.
            if (order_names_held_item(action)) {
                for (unsigned a = 0; a < thing_count; a++) {
                    if (things[a].id > z_object_count() || z_parent(things[a].id) != thing->id) continue;
                    for (unsigned b = 0; b < thing_count; b++)
                        if (b != a && raw_action_command(action, things[a].noun, things[b].noun, line))
                            ask('B', line, &things[a], &things[b]);
                    if (action.kind == PICK_SELF && raw_action_command(action, things[a].noun, "me", line))
                        ask('B', line, &things[a], NULL);
                }
                break;
            }
            for (unsigned i = 0; i < thing_count; i++) {
                bool lens = action.argument && !strcmp(action.argument, "through");
                if (action.kind == PICK_ITEM && !things[i].held && !lens) continue;
                if (raw_action_command(action, thing->noun, things[i].noun, line)) ask('B', line, thing, &things[i]);
            }
            if (action.kind == PICK_SELF && raw_action_command(action, thing->noun, "me", line))
                ask('B', line, thing, NULL);
            break;
        case PICK_DIRECTION:
            for (unsigned i = 0; i < sizeof headings / sizeof *headings; i++)
                if (raw_action_command(action, thing->noun, headings[i], line)) ask('B', line, thing, NULL);
            break;
        case PICK_DIGIT:
            for (char digit[] = "1"; digit[0] <= '8'; digit[0]++)
                if (raw_action_command(action, thing->noun, digit, line)) ask('B', line, thing, NULL);
            break;
        default: break; // A menu of its own, or the year dial, which any number answers alike.
    }
}

// The typed sentences, addressed to a character when to is not empty.
static void type_everything(const char *to) {
    char line[COMMAND_SIZE];
    for (unsigned f = 0; f < form_count[0]; f++) {
        snprintf(line, sizeof line, "%s%s", to, forms[0][f].verb);
        ask('T', line, NULL, NULL);
    }
    for (unsigned a = 0; a < thing_count; a++) {
        for (unsigned f = 0; f < form_count[1]; f++) {
            snprintf(line, sizeof line, "%s%s %s", to, forms[1][f].verb, things[a].noun);
            ask('T', line, &things[a], NULL);
        }
        for (unsigned b = 0; b < thing_count; b++) {
            if (a == b) continue;
            for (unsigned f = 0; f < form_count[2]; f++) {
                const Form *form = &forms[2][f];
                snprintf(line, sizeof line, "%s%s %s%s%s %s", to, form->verb, things[a].noun,
                         *form->preposition ? " " : "", form->preposition, things[b].noun);
                ask('T', line, &things[a], &things[b]);
            }
        }
    }
}

static void sweep_state(void) {
    static char look[REPLY_LIMIT];
    // The ending's own prompt takes only RESTART, RESTORE and QUIT.
    if (z_probe("look", look, sizeof look, PROBE_BUDGET) && strstr(look, "Would you like to restart")) return;
    collect_things();
    uint64_t hash = 2;
    char place[32];
    snprintf(place, sizeof place, "%u.%u", z_global(Z_GLOBAL_LOCATION), z_parent(chapters[chapter].player));
    hash = hash_text(hash, place);
    for (unsigned i = 0; i < thing_count; i++) hash = hash_text(hash, things[i].state);
    if (!first_time(hash)) return;
    states++;
    snprintf(scene, sizeof scene, "%llx", (unsigned long long)hash);

    static const char *const room_commands[] = {
        "score", "wait", "look", "diagnose", "take all", "drop all", "listen",
        "north", "northeast", "east", "southeast", "south", "southwest", "west", "northwest", "up", "down",
        "in", "out", "say \"yes\"", "say \"no\"",
    };
    for (unsigned i = 0; i < sizeof room_commands / sizeof *room_commands; i++) 
        ask('B', room_commands[i], NULL, NULL);
    for (unsigned i = 0; i < OTHER_ACTION_COUNT; i++) ask('B', other_actions[i].command, NULL, NULL);
    // Speak sends any words, so it covers a magic word but not an order.
    static const char *const names[] = {"ulysses", "odysseus"};
    for (unsigned i = 0; i < sizeof names / sizeof *names; i++) {
        char line[COMMAND_SIZE];
        if (spoken_command(WORDS_SAY, names[i], line)) ask('B', line, NULL, NULL);
    }
    for (unsigned f = 0; f < form_count[0]; f++) {
        char line[COMMAND_SIZE];
        if (speech_command(WORDS_SAY, forms[0][f].verb, line)) ask('B', line, NULL, NULL);
        if (speech_command(WORDS_ANSWER, forms[0][f].verb, line)) ask('B', line, NULL, NULL);
    }
    for (unsigned i = 0; i < thing_count; i++) {
        char line[COMMAND_SIZE];
        if (speech_command(WORDS_GREET, things[i].noun, line)) ask('B', line, &things[i], NULL);
        for (unsigned group = PRIMARY; group <= ORDERS; group++) {
            Action list[MAX_ACTIONS];
            unsigned count = story_actions(chapter, things[i].id, things[i].held, (ActionGroup)group, list);
            for (unsigned a = 0; a < count; a++) press(list[a], &things[i]);
        }
    }
    type_everything("");
    for (unsigned i = 0; i < thing_count; i++) {
        Action list[MAX_ACTIONS];
        if (!story_actions(chapter, things[i].id, false, ORDERS, list)) continue;
        // An order's own words name who it is for: "robot, go".
        const char *comma = strchr(list[0].verb, ',');
        assert(comma);
        char to[FORM_TEXT];
        snprintf(to, sizeof to, "%.*s, ", (int)(comma - list[0].verb), list[0].verb);
        type_everything(to);
    }
}

static bool command(const char *line) {
    response_reset();
    return z_submit(line) && z_run(1000000) == Z_PROMPT;
}

// Things the routes never pick up, whose use needs them in hand. Each is tried
// at every state that shows it, then the story goes back to the route.
static void sweep_with_item(unsigned object, const char *take) {
    if (z_parent(object) != z_global(Z_GLOBAL_LOCATION)) return;
    static uint8_t dynamic[Z_DYNAMIC_MAX], stack[Z_STACK_WORDS * sizeof(uint16_t)];
    ZResume resume = z_resume();
    memcpy(dynamic, z_dynamic(), z_dynamic_size());
    memcpy(stack, z_stack_bytes(), sizeof stack);
    if (command(take)) sweep_state();
    z_load(&resume, dynamic, stack);
}

static void sweep_here(void) {
    sweep_state();
    if (chapter == 1) sweep_with_item(ZORK2_FLASK, "take flask");
}

static void sweep_route(const char *kind, size_t story_size) {
    char path[96], line[4096];
    snprintf(path, sizeof path, "tests/fixtures/zork%u-%s-route.tsv", chapter + 1, kind);
    FILE *route = fopen(path, "r");
    assert(route);
    visual_state_reset();
    response_reset();
    z_start(story, story_size, &platform);
    assert(z_run(1000000) == Z_PROMPT);
    for (unsigned id = 1; id <= z_object_count(); id++) {
        char name[Z_NAME_MAX];
        z_name(id, name, sizeof name);
        if (*name && !strcmp(kind, "button")) fprintf(output, "N\t%s\t\n", name);
    }
    sweep_here();
    while (fgets(line, sizeof line, route)) {
        if (line[0] == '#') continue;
        line[strcspn(line, "\r\n")] = 0;
        const char *typed = strrchr(line, '\t');
        if (!typed) continue;
        if (!command(typed + 1)) break;
        sweep_here();
    }
    assert(!ferror(route) && !fclose(route));
}

static void sweep_save(const char *path) {
    static uint8_t sram[SRAM_SIZE];
    uint8_t visited[VISITED_BYTES];
    FILE *save = fopen(path, "rb");
    assert(save);
    size_t size = fread(sram, 1, sizeof sram, save);
    assert(!ferror(save) && !fclose(save));
    visual_state_reset();
    if (size == sizeof sram && save_read(sram, chapter, &(RunState){.seen = visited}) && z_resume().waiting) sweep_here();
}

static void read_forms(const char *path) {
    FILE *file = fopen(path, "r");
    assert(file);
    char line[128];
    while (fgets(line, sizeof line, file)) {
        line[strcspn(line, "\n")] = 0;
        unsigned objects = (unsigned)(line[0] - '0');
        char *verb = line + 2, *preposition = strchr(verb, '\t');
        assert(objects < 3 && preposition && form_count[objects] < FORM_LIMIT);
        *preposition++ = 0;
        Form *form = &forms[objects][form_count[objects]++];
        snprintf(form->verb, sizeof form->verb, "%s", verb);
        snprintf(form->preposition, sizeof form->preposition, "%s", preposition);
    }
    assert(!ferror(file) && !fclose(file));
}

int main(int argc, char **argv) {
    static const unsigned seeds[] = {7, 4372, 15};
    assert(argc == 5);
    chapter = (unsigned)atoi(argv[1]);
    assert(chapter < QA_CHAPTERS);
    seed = seeds[chapter];
    read_forms(argv[2]);
    output = fopen(argv[4], "w");
    assert(output);

    char path[64], line[512];
    snprintf(path, sizeof path, "stories/zork%u.z3", chapter + 1);
    FILE *file = fopen(path, "rb");
    assert(file);
    size_t story_size = fread(story, 1, sizeof story, file);
    assert(story_size && !ferror(file) && !fclose(file));

    sweep_route("button", story_size);
    sweep_route("alternate-button", story_size);
    FILE *saves = fopen(argv[3], "r");
    assert(saves);
    while (fgets(line, sizeof line, saves)) {
        line[strcspn(line, "\n")] = 0;
        sweep_save(line);
    }
    assert(!ferror(saves) && !fclose(saves));
    assert(!ferror(output) && !fclose(output));
    printf("Zork %u: %lu states, %lu commands tried.\n", chapter + 1, states, probes);
    return 0;
}
