#include <assert.h>
#include "story/zork1/ids.h"
#include "story/zork2/ids.h"
#include "story/zork3/ids.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "interaction.h"
#include "reference_filter.h"
#include "puzzle_map.h"
#include "save.h"
#include "transcript_codec.h"
#include "visual_state.h"
#include "scenes.h"
#include "story/zork1/rules.h"
#include "story/zork2/rules.h"
#include "story/zork3/rules.h"

extern const Color art_living_moved[];

static uint8_t story[96 * 1024], sram[SRAM_SIZE], visited[VISITED_BYTES];
static unsigned chapter;
static WorldGraph graph;
static PuzzleMap saved_map;
static char captured_story_text[8192];
static unsigned captured_story_size, replay_plain_bytes, replay_encoded_bytes;
static bool capture_overflow;
static uint8_t replay_corpus[32768];
static unsigned replay_corpus_size;
static bool replay_corpus_overflow;

static void ignore_text(const char *s, size_t size) {
    visual_state_observe(chapter, z_global(0), s, size);
    if (size > sizeof(captured_story_text) - 1 - captured_story_size) capture_overflow = true;
    else {
        memcpy(captured_story_text + captured_story_size, s, size);
        captured_story_size += (unsigned)size;
    }
}
static void fatal(const char *reason, unsigned pc, unsigned opcode) {
    fprintf(stderr, "%s (PC %x, opcode %x)\n", reason, pc, opcode);
    abort();
}
static uint32_t entropy(void) { return 7; }
// The story's own SAVE and RESTORE keep the map and graph, as a checkpoint without a transcript would.
static bool save_vm(void) {
    RunState run = {.seen = visited, .graph = &graph, .puzzle_map = &saved_map, .attempt = 1};
    return save_write(sram, chapter, &run);
}
static bool restore_vm(void) {
    RunState run = {.seen = visited, .graph = &graph, .puzzle_map = &saved_map};
    return save_read(sram, chapter, &run);
}
static const ZPlatform io = {ignore_text, fatal, entropy, save_vm, restore_vm, NULL};

static void start(unsigned game) {
    char path[32];
    snprintf(path, sizeof(path), "stories/zork%u.z3", game + 1);
    FILE *file = fopen(path, "rb");
    assert(file);
    size_t length = fread(story, 1, sizeof(story), file);
    assert(!ferror(file));
    assert(feof(file)); // The story fits in the fixed test buffer.
    fclose(file);
    chapter = game;
    graph.count = 0;
    saved_map.valid = false;
    memset(visited, 0, sizeof(visited));
    visual_state_reset();
    z_start(story, length, &io);
    assert(z_run(1000000) == Z_PROMPT);
}

static void command(const char *line) {
    captured_story_size = 0;
    capture_overflow = false;
    char history_line[COMMAND_SIZE + 4];
    unsigned history_length = 0;
    history_line[history_length++] = '>';
    history_line[history_length++] = ' ';
    while (line[history_length - 2] && history_length < sizeof(history_line) - 1) {
        history_line[history_length] = line[history_length - 2];
        history_length++;
    }
    history_line[history_length++] = '\n';
    unsigned encoded_command_size = transcript_codec_encoded_size(history_line, history_length);
    assert(z_submit(line));
    assert(z_run(1000000) == Z_PROMPT);
    while (captured_story_size &&
           (captured_story_text[captured_story_size - 1] == '\n' ||
            captured_story_text[captured_story_size - 1] == ' ' ||
            captured_story_text[captured_story_size - 1] == '>')) captured_story_size--;
    if (!capture_overflow) {
        replay_plain_bytes += history_length + captured_story_size;
        replay_encoded_bytes += encoded_command_size +
            transcript_codec_encoded_size(captured_story_text, captured_story_size);
        unsigned record_size = history_length + captured_story_size + 1;
        if (record_size <= sizeof(replay_corpus) - replay_corpus_size) {
            memcpy(replay_corpus + replay_corpus_size, history_line, history_length);
            replay_corpus_size += history_length;
            memcpy(replay_corpus + replay_corpus_size, captured_story_text, captured_story_size);
            replay_corpus_size += captured_story_size;
            replay_corpus[replay_corpus_size++] = 0;
        } else replay_corpus_overflow = true;
    }
}

static void dump_replay_corpus(void) {
    const char *path = getenv("ZORK_TRANSCRIPT_DUMP");
    if (!path || !*path) return;
    assert(!replay_corpus_overflow);
    FILE *file = fopen(path, "wb");
    assert(file);
    assert(fwrite(replay_corpus, 1, replay_corpus_size, file) == replay_corpus_size);
    assert(!fclose(file));
}

static void check_dictionary(const char *const expected[], unsigned count) {
    unsigned found = 0, size = z_dictionary_size();
    char word[Z_WORD_MAX];
    assert(size > 500);
    for (unsigned i = 0; i < size; i++) {
        z_dictionary_word(i, word);
        for (unsigned j = 0; j < count; j++) {
            if (!strcmp(word, expected[j])) found |= 1u << j;
        }
    }
    z_dictionary_word(size, word);
    assert(!*word && found == (1u << count) - 1);
}

static bool has_target(const Targets *targets, unsigned id) {
    for (unsigned i = 0; i < targets->count; i++) if (targets->id[i] == id) return true;
    return false;
}

static void check_transcript_codec(void) {
    const char sample[] = "> look\nYou are in a small room. The door is open.\n"
                          "There is nothing behind the door.\nYou can't see the floor.\n"
                          "That would be quite odd.\n be \n";
    uint8_t encoded[512];
    char expanded[512];
    unsigned encoded_size = 0, expanded_size = 0;
    unsigned sample_size = strlen(sample);
    assert(transcript_codec_encoded_size(sample, sample_size) < sample_size);
    assert(transcript_codec_encode(sample, sample_size, encoded, sizeof(encoded), &encoded_size));
    assert(transcript_codec_expand(encoded, encoded_size, expanded, sizeof(expanded), &expanded_size));
    assert(expanded_size == sample_size && !memcmp(sample, expanded, sample_size) && !expanded[expanded_size]);
    unsigned ignored_size = 0;
    assert(!transcript_codec_encode(sample, sample_size, encoded, encoded_size - 1, &ignored_size));
    printf("Transcript sample: %u -> %u bytes (%u%% saved).\n", sample_size, encoded_size,
           (sample_size - encoded_size) * 100 / sample_size);

    const char unusual[] = {(char)0x1b, (char)0x80, (char)0xff, 'x'};
    assert(transcript_codec_encode(unusual, sizeof(unusual), encoded, sizeof(encoded), &encoded_size));
    assert(transcript_codec_expand(encoded, encoded_size, expanded, sizeof(expanded), &expanded_size));
    assert(expanded_size == sizeof(unusual) && !memcmp(unusual, expanded, sizeof(unusual)));

    const uint8_t truncated_escape[] = {0x1b};
    assert(!transcript_codec_expand(truncated_escape, sizeof(truncated_escape), expanded,
                                    sizeof(expanded), &expanded_size));

    // Pin a representative encoding as well as the meaning of every saved token ID.
    const char golden[] = "look\ntaken\n";
    static const uint8_t golden_bytes[] = {0xa9, 0x6f, 0x6b, 0x0a, 0xfd, 0x6b, 0x8f, 0x0a};
    assert(transcript_codec_encode(golden, strlen(golden), encoded, sizeof(encoded), &encoded_size));
    assert(encoded_size == sizeof(golden_bytes) &&
           !memcmp(encoded, golden_bytes, sizeof(golden_bytes)));
    uint32_t vocabulary = 2166136261u;
    for (unsigned id = 0x80; id <= 0xff; id++) {
        uint8_t token = id;
        assert(transcript_codec_expand(&token, 1, expanded, sizeof(expanded), &expanded_size));
        for (unsigned i = 0; i <= expanded_size; i++)
            vocabulary = (vocabulary ^ (uint8_t)expanded[i]) * 16777619u;
    }
    // Update the fingerprint and codec version together when changing the vocabulary.
    assert(vocabulary == 0xf7b6694bu);
}

static void check_transcript_save(void) {
    const char *const entries[] = {
        "> look\nYou are in a small room. The door is open.\n",
        "> wait\nThere is nothing behind the door.\n"
    };
    uint8_t packed[256], restored[256];
    char expanded[256], expanded_tail[8192];
    unsigned packed_size = 0;
    for (unsigned i = 0; i < sizeof(entries) / sizeof(entries[0]); i++) {
        unsigned written = 0, length = strlen(entries[i]);
        assert(transcript_codec_encode(entries[i], length, packed + packed_size,
                                       sizeof(packed) - packed_size - 1, &written));
        packed_size += written;
        packed[packed_size++] = 0;
    }

    WorldGraph expected_graph = {0}, restored_graph = {0};
    world_graph_record(&expected_graph, 64, 1, 77);
    world_graph_record(&expected_graph, 77, 2, 64);
    PuzzleMap map = {0}, restored_map = {0};
    RunState written = {.seen = visited, .graph = &expected_graph, .puzzle_map = &map,
                        .transcript = packed, .transcript_size = packed_size, .attempt = 1};
    assert(save_write(sram, chapter, &written));
    RunState read = {.seen = visited, .graph = &restored_graph, .puzzle_map = &restored_map,
                     .transcript = restored, .transcript_capacity = sizeof(restored), .transcript_trimmed = true};
    assert(save_read(sram, chapter, &read));
    unsigned restored_size = read.transcript_size;
    bool trimmed = read.transcript_trimmed;
    assert(restored_size == packed_size && !memcmp(packed, restored, packed_size) && !trimmed);
    assert(restored_graph.count == expected_graph.count &&
           world_graph_destination(&restored_graph, 64, 1) == 77 &&
           world_graph_destination(&restored_graph, 77, 2) == 64);

    unsigned pos = 0;
    for (unsigned i = 0; i < sizeof(entries) / sizeof(entries[0]); i++) {
        unsigned length = 0, expanded_size = 0;
        while (pos + length < restored_size && restored[pos + length]) length++;
        assert(transcript_codec_expand(restored + pos, length, expanded, sizeof(expanded), &expanded_size));
        assert(expanded_size == strlen(entries[i]) && !memcmp(expanded, entries[i], expanded_size));
        pos += length + 1;
    }
    assert(pos == restored_size);

    // A single oversized newest entry should be stored from a safe encoded boundary.
    char long_entry[7000];
    unsigned long_prefix = sizeof(long_entry) - sizeof("LAST MARKER.");
    for (unsigned i = 0; i < long_prefix; i++) {
        if (i % 97 == 0) long_entry[i] = 0x1b;
        else if (i % 97 == 1) long_entry[i] = (char)0xfe;
        else long_entry[i] = "QWERTYUIOPASDFGHJKLZXCVBNM"[i % 26];
    }
    strcpy(long_entry + long_prefix, "LAST MARKER.");
    unsigned long_length = sizeof(long_entry) - 1;
    uint8_t oversized[8192], oversized_restored[8192];
    unsigned oversized_size = 0;
    assert(transcript_codec_encode(long_entry, long_length, oversized, sizeof(oversized) - 1,
                                   &oversized_size));
    oversized[oversized_size++] = 0;
    written.transcript = oversized;
    written.transcript_size = oversized_size;
    assert(save_write(sram, chapter, &written));
    read.transcript = oversized_restored;
    read.transcript_capacity = sizeof(oversized_restored);
    assert(save_read(sram, chapter, &read));
    restored_size = read.transcript_size;
    trimmed = read.transcript_trimmed;
    assert(trimmed && restored_size > 0 && restored_size < oversized_size);
    assert(restored_graph.count == expected_graph.count &&
           world_graph_destination(&restored_graph, 64, 1) == 77 &&
           world_graph_destination(&restored_graph, 77, 2) == 64);
    unsigned tail_length = 0;
    while (tail_length < restored_size && oversized_restored[tail_length]) tail_length++;
    assert(tail_length + 1 == restored_size);
    unsigned expanded_tail_size = 0;
    assert(transcript_codec_expand(oversized_restored, tail_length, expanded_tail, sizeof(expanded_tail),
                                  &expanded_tail_size));
    assert(expanded_tail_size >= sizeof("LAST MARKER.") - 1 &&
           !strcmp(expanded_tail + expanded_tail_size - (sizeof("LAST MARKER.") - 1), "LAST MARKER."));
}

static void check_action(unsigned object, ActionGroup group, const char *name, const char *item, const char *expected) {
    Action actions[MAX_ACTIONS];
    unsigned count = story_actions(chapter, object, false, group, actions);
    if (group == PRIMARY) count = story_filter_defaults(chapter, object, actions, count);
    unsigned row = 0;
    while (row < count && strcmp(actions[row].name, name)) row++;
    if (row == count) fprintf(stderr, "missing action %s for object %u in group %u\n", name, object, group);
    assert(row < count);
    char line[COMMAND_SIZE];
    assert(action_command(actions[row], object, item, line));
    if (strcmp(line, expected)) fprintf(stderr, "action %s for object %u produced '%s', expected '%s'\n",
                                       name, object, line, expected);
    assert(!strcmp(line, expected));
}

static void check_action_phrase(unsigned object, ActionGroup group, const char *name,
                                const char *item, const char *expected) {
    Action actions[MAX_ACTIONS];
    unsigned count = story_actions(chapter, object, false, group, actions);
    unsigned row = 0;
    while (row < count && strcmp(actions[row].name, name)) row++;
    if (row == count) fprintf(stderr, "missing action phrase %s for object %u in group %u\n",
                              name, object, group);
    assert(row < count);
    char line[COMMAND_SIZE];
    assert(action_command(actions[row], object, item, line));
    if (strcmp(line, expected)) fprintf(stderr, "action phrase %s for object %u produced '%s', expected '%s'\n",
                                       name, object, line, expected);
    assert(!strcmp(line, expected));
}

static void check_action_absent(unsigned object, ActionGroup group, const char *name) {
    Action actions[MAX_ACTIONS];
    unsigned count = story_actions(chapter, object, false, group, actions);
    if (group == PRIMARY) count = story_filter_defaults(chapter, object, actions, count);
    for (unsigned i = 0; i < count; i++) assert(strcmp(actions[i].name, name));
}

// Test-only: rewrite the story's object table and globals to set up a scene directly.
static uint8_t *qa_object(unsigned object) {
    unsigned address = ((unsigned)story[0x0A] << 8 | story[0x0B]) + 62u + 9u * (object - 1u);
    assert(object && object <= z_object_count() && address + 9u <= z_dynamic_size());
    return (uint8_t *)z_dynamic() + address;
}

static void qa_set_attr(unsigned object, unsigned attribute, bool on) {
    uint8_t *entry = qa_object(object), bit = (uint8_t)(0x80u >> (attribute % 8));
    if (on) entry[attribute / 8] |= bit;
    else entry[attribute / 8] &= (uint8_t)~bit;
}

static void qa_move(unsigned object, unsigned parent) {
    uint8_t *entry = qa_object(object);
    if (entry[4]) {
        uint8_t *link = &qa_object(entry[4])[6];
        while (*link != object) link = &qa_object(*link)[5];
        *link = entry[5];
    }
    uint8_t *destination = qa_object(parent);
    entry[4] = (uint8_t)parent;
    entry[5] = destination[6];
    destination[6] = (uint8_t)object;
}

static void qa_set_location(unsigned room) {
    uint8_t *dynamic = (uint8_t *)z_dynamic();
    unsigned address = (unsigned)story[0x0C] << 8 | story[0x0D];
    dynamic[address] = (uint8_t)(room >> 8);
    dynamic[address + 1] = (uint8_t)room;
    qa_move(chapters[chapter].player, room);
}

static void qa_set_global(unsigned number, unsigned value) {
    uint8_t *dynamic = (uint8_t *)z_dynamic();
    unsigned address = ((unsigned)story[0x0C] << 8 | story[0x0D]) + number * 2;
    assert(address + 1 < z_dynamic_size());
    dynamic[address] = (uint8_t)(value >> 8);
    dynamic[address + 1] = (uint8_t)value;
}

// Runs a command without adding it to the replay corpus.
static void quiet_command(const char *line) {
    assert(z_submit(line));
    assert(z_run(1000000) == Z_PROMPT);
}

static bool in_room_targets(unsigned id) {
    Targets room, bag;
    story_targets(chapter, &room, &bag);
    return has_target(&room, id);
}

// Infocom numbered touched, worn, invisible and transparent differently in
// each game, so each game must be checked with its own numbers.
// Zork II and III call the brass lantern "lamp"; the menus title it as Zork I does.
static void check_lantern_titles(void) {
    char name[Z_NAME_MAX];
    start(0);
    story_name(0, ZORK1_BRASS_LANTERN, name);
    assert(!strcmp(name, "Brass lantern"));
    start(1);
    story_name(1, ZORK2_LAMP, name);
    assert(!strcmp(name, "Brass lantern"));
    story_name(1, ZORK2_TEAPOT, name);
    assert(!strcmp(name, "China teapot"));
    start(2);
    story_name(2, ZORK3_LAMP_126, name);
    assert(!strcmp(name, "Brass lantern"));
}

static void check_story_attributes(void) {
    // Zork II: a lit lamp inside the closed china teapot still lights the Crypt,
    // because the teapot is glass-clear (TRANSBIT is 7 in Zork II, not 12).
    start(1);
    qa_set_location(ZORK2_CRYPT);
    qa_move(ZORK2_TEAPOT, ZORK2_PLAYER);
    qa_set_attr(ZORK2_TEAPOT, ATTR_OPEN, false);
    qa_move(ZORK2_LAMP, ZORK2_TEAPOT);
    qa_set_attr(ZORK2_LAMP, ATTR_LIT, true);
    assert(story_transparent(1, ZORK2_TEAPOT) && !story_transparent(1, ZORK2_CRYPT));
    assert(story_scene(1, "Crypt") == art_z2_crypt);
    qa_set_attr(ZORK2_LAMP, ATTR_LIT, false);
    assert(story_scene(1, "Crypt") == art_z2_crypt_dark);

    // The shortcut and oak door have one story state shared by both views.
    for (unsigned open = 0; open < 2; open++) {
        qa_set_location(ZORK2_MARBLE_HALL);
        qa_set_global(ZORK2_MARBLE_SHORTCUT_OPEN, open);
        assert(story_scene(1, "Marble Hall") == (open ? art_z2_marble_open : art_z2_marble_hall));
        qa_set_location(ZORK2_PATH_NEAR_STREAM);
        assert(story_scene(1, "Path Near Stream") == (open ? art_z2_stream_path_open : art_z2_stream_path));
        qa_set_location(ZORK2_MARBLE_HALL);
        qa_set_attr(ZORK2_OAK_DOOR, ATTR_OPEN, open != 0);
        qa_set_location(ZORK2_TINY_ROOM);
        assert(story_scene(1, "Tiny Room") == (open ? art_z2_tiny_open : art_z2_tiny_room));
        qa_set_location(ZORK2_DREARY_ROOM);
        assert(story_scene(1, "Dreary Room") == (open ? art_z2_dreary_open : art_z2_dreary_room));
    }

    // Smashing the mirror shows from both of its rooms.
    start(0);
    qa_move(ZORK1_BRASS_LANTERN, ZORK1_PLAYER);
    qa_set_attr(ZORK1_BRASS_LANTERN, ATTR_LIT, true);
    qa_move(ZORK1_SWORD, ZORK1_PLAYER);
    qa_set_location(ZORK1_MIRROR_NORTH);
    assert(story_scene(0, "Mirror Room") == art_z1_mirror_north);
    command("break mirror with sword");
    assert(z_global(ZORK1_MIRROR_BROKEN) && story_scene(0, "Mirror Room") == art_z1_mirror_broken);
    qa_set_location(ZORK1_MIRROR_SOUTH);
    assert(story_scene(0, "Mirror Room") == art_z1_mirror_broken);

    // Both ends of the span show it gone once the earthquake cuts the aqueduct.
    start(2);
    qa_set_location(ZORK3_HIGH_ARCH);
    assert(story_scene(2, "High Arch") == art_z3_high_arch);
    qa_set_location(ZORK3_WATER_SLIDE);
    assert(story_scene(2, "Water Slide") == art_z3_water_slide);
    qa_set_global(ZORK3_AQUEDUCT_LINK_OPEN, 0);
    assert(story_scene(2, "Water Slide") == art_z3_water_slide_broken);
    qa_set_location(ZORK3_HIGH_ARCH);
    assert(story_scene(2, "High Arch") == art_z3_high_arch_broken);

    // A mirror hallway shows the box only from the hallway just south of it, and by the side it turns.
    static const uint8_t halls[] = {ZORK3_HALLWAY_169, ZORK3_HALLWAY_113, ZORK3_GUARDIANS_SOUTH, ZORK3_GUARDIANS_HALL,
                                    ZORK3_GUARDIANS_NORTH};
    start(2);
    for (unsigned i = 0; i < 5; i++) for (unsigned at = 0; at < 5; at++) for (unsigned heading = 0; heading < 360; heading += 45) {
        qa_set_location(halls[i]);
        qa_set_global(ZORK3_MIRROR_HALLWAY, halls[at]);
        qa_set_global(ZORK3_MIRROR_HEADING, heading);
        for (unsigned open = 0; open < 2; open++) {
            qa_set_global(ZORK3_MIRROR_PANEL_OPEN, open);
            assert(story_scene(2, "Hallway") ==
                   (at != i + 1                    ? art_z3_guardian_hallway_v3 :
                    heading == 0 || heading == 180 ? art_z3_mirror_hall_wood :
                    open && heading > 180          ? art_z3_mirror_hall_open : art_z3_mirror_hall_closed));
        }
    }
    qa_set_location(ZORK3_SOUTH_CORRIDOR);
    for (unsigned cell = 1; cell <= 8; cell++) {
        qa_set_global(ZORK3_ACTIVE_CELL, cell);
        assert(story_scene(2, "South Corridor") == (cell == 4 ? art_z3_south_corridor_bronze : art_z3_south_corridor));
    }

    start(2);
    unsigned here = z_global(Z_GLOBAL_LOCATION);
    // Zork III hides objects with attribute 10; Zork I's 7 means something else here.
    qa_move(ZORK3_CHEST, here);
    assert(in_room_targets(ZORK3_CHEST));
    qa_set_attr(ZORK3_CHEST, ZORK1_ATTR_INVISIBLE, true);
    assert(in_room_targets(ZORK3_CHEST));
    qa_set_attr(ZORK3_CHEST, ZORK1_ATTR_INVISIBLE, false);
    qa_set_attr(ZORK3_CHEST, ZORK3_ATTR_INVISIBLE, true);
    assert(!in_room_targets(ZORK3_CHEST));
    qa_set_attr(ZORK3_CHEST, ZORK3_ATTR_INVISIBLE, false);
    // A closed chest shows its contents only when it is see-through (6 in Zork III).
    qa_move(ZORK3_VIAL, ZORK3_CHEST);
    assert(!z_attr(ZORK3_CHEST, ATTR_OPEN) && !in_room_targets(ZORK3_VIAL));
    qa_set_attr(ZORK3_CHEST, ZORK1_ATTR_TRANSPARENT, true);
    assert(!in_room_targets(ZORK3_VIAL));
    qa_set_attr(ZORK3_CHEST, ZORK1_ATTR_TRANSPARENT, false);
    qa_set_attr(ZORK3_CHEST, ZORK3_ATTR_TRANSPARENT, true);
    assert(in_room_targets(ZORK3_VIAL));
    // The torch counts as touched once taken (9 in Zork III; 3 means worn).
    qa_set_location(ZORK3_SCENIC_VISTA);
    assert(z_parent(ZORK3_TORCH) == ZORK3_SCENIC_VISTA && !story_touched(2, ZORK3_TORCH));
    quiet_command("take torch");
    assert(z_parent(ZORK3_TORCH) == chapters[2].player);
    quiet_command("drop torch");
    assert(z_parent(ZORK3_TORCH) == ZORK3_SCENIC_VISTA && story_touched(2, ZORK3_TORCH));
    assert(!z_attr(ZORK3_TORCH, ZORK3_ATTR_WORN));
}

// The shared text helpers keep the behavior of the copies they replaced.
static void check_text_helpers(void) {
    const char *reply = "Taken. The Brass Lantern is here.";
    assert(text_find(reply, "Brass") == reply + 11 && !text_find(reply, "brass"));
    assert(text_find(reply, "") == reply && !text_find("", "x"));
    assert(text_has(reply, "brass lantern") && text_has(reply, "") && text_has("", "") && !text_has(reply, "lamp"));
    assert(text_equal("West of House", "west OF house") && !text_equal("West", "West of House"));
    char out[8] = "ab";
    assert(append_text(out, sizeof(out), "cde") && !strcmp(out, "abcde"));
    assert(!append_text(out, sizeof(out), "fghij") && !strcmp(out, "abcdefg"));
    assert(text_lower('Q') == 'q' && text_lower('7') == '7');
}

static void check_leaves_move_action(void) {
    start(0);
    command("west");
    command("north");
    assert(z_global(0) == 160);
    check_action(157, PRIMARY, "Move", NULL, "move pile of leaves");
    command("move pile of leaves");
    captured_story_text[captured_story_size] = 0;
    assert(strstr(captured_story_text, "a grating is revealed"));
    start(0); // Restore the West of House context for the checks that follow.
}

static void check_window_enter_action(void) {
    const unsigned window = 243;
    start(0);
    command("south"); command("east");
    assert(z_global(0) == 85 && !z_attr(window, ATTR_OPEN));
    check_action(window, PRIMARY, "Open", NULL, "open kitchen window");
    check_action_absent(window, PRIMARY, "Enter");

    command("open window");
    assert(z_global(0) == 85 && z_attr(window, ATTR_OPEN));
    check_action(window, PRIMARY, "Close", NULL, "close kitchen window");
    check_action(window, PRIMARY, "Enter", NULL, "enter kitchen window");
    command("enter window");
    assert(z_global(0) == 27);

    Targets room, bag;
    story_targets(0, &room, &bag);
    unsigned table = 0;
    for (unsigned i = 0; i < room.count; i++) {
        char noun[Z_NAME_MAX];
        story_noun(room.id[i], noun);
        if (text_has(noun, "table")) table = room.id[i];
    }
    assert(table);
    check_action_absent(table, PRIMARY, "Close");
    char reply[256] = {0};
    assert(z_probe("close kitchen table", reply, sizeof(reply), 20000));
    assert(strstr(reply, "You cannot close that"));
}

static void check_climb_action_defaults(void) {
    start(0);
    command("south"); command("east"); command("open window"); command("enter window");
    assert(z_global(0) == 27);
    check_action(43, PRIMARY, "Climb down", NULL, "climb down chimney");
    check_action(177, PRIMARY, "Go up", NULL, "up");
    check_action_absent(177, PRIMARY, "Climb");
    char reply[256] = {0};
    assert(z_probe("climb down chimney", reply, sizeof(reply), 20000));
    assert(strstr(reply, "Santa Claus climbs down chimneys"));
    assert(z_global(0) == 27);

    start(0);
    command("north"); command("north"); command("east"); command("east");
    assert(z_global(0) == 167);
    check_action(118, PRIMARY, "Climb", NULL, "climb mountain");
    memset(reply, 0, sizeof(reply));
    assert(z_probe("climb mountain range", reply, sizeof(reply), 20000));
    assert(strstr(reply, "That sentence isn't one I recognize"));
    memset(reply, 0, sizeof(reply));
    assert(z_probe("climb mountain", reply, sizeof(reply), 20000));
    assert(strstr(reply, "mountains are impassable"));
    assert(z_global(0) == 167);
}

static void check_living_room_stairs_visibility(void) {
    start(0);
    command("south"); command("east"); command("open window"); command("enter window");
    command("west");
    assert(z_global(0) == ZORK1_LIVING_ROOM);

    Targets room, bag;
    story_targets(0, &room, &bag);
    assert(!has_target(&room, ZORK1_STAIRS));

    command("move rug");
    assert(story_scene(0, "Living Room") == art_living_moved);
    story_targets(0, &room, &bag);
    assert(!has_target(&room, ZORK1_STAIRS));

    command("open trap door");
    assert(story_scene(0, "Living Room") == art_z1_hatch_open);
    story_targets(0, &room, &bag);
    assert(has_target(&room, ZORK1_STAIRS));
}

// Objects that have an exit property are rooms; their names are displayed, not
// typed as parser nouns, so they are out of scope for this check.
static bool is_room(unsigned id) {
    static const uint8_t exit_props[12] = {31, 30, 28, 29, 27, 25, 24, 26, 23, 22, 21, 20};
    for (unsigned i = 0; i < 12; i++) {
        const uint8_t *bytes;
        if (z_property(id, exit_props[i], &bytes)) return true;
    }
    return false;
}

// A noun built for a parser command must not contain a word the story can't
// tokenize; otherwise the story answers "I don't know the word ...".
static void check_parser_nouns(unsigned story) {
    unsigned bad = 0, unaddressable = 0;
    for (unsigned id = 1; id <= z_object_count(); id++) {
        if (is_room(id)) continue;
        // Global pseudo-objects ("you", "number", "random object", ...) hang off
        // an unnamed container and are never offered as parser targets.
        unsigned parent = z_parent(id);
        char parent_name[Z_NAME_MAX];
        if (!parent) continue;
        z_name(parent, parent_name, sizeof(parent_name));
        if (!*parent_name) continue;
        char name[Z_NAME_MAX], noun[Z_NAME_MAX];
        z_name(id, name, sizeof(name));
        if (!*name) continue;
        story_parser_noun(id, noun);
        if (!*noun) {
            if (unaddressable < 12) fprintf(stderr, "Story %u object %u (%s): no parser noun; excluded from focus\n",
                                            story + 1, id, name);
            unaddressable++;
            if (story != 1 || id != 203) bad++;
            continue;
        }
        // Exercise the actual Z-machine tokenizer, including punctuation
        // separators and words that have no dictionary entry.
        char line[COMMAND_SIZE] = "examine ", reply[128] = {0};
        assert(append_text(line, sizeof(line), noun));
        if (!z_probe(line, reply, sizeof(reply), 20000) || text_has(reply, "I don't know the word")) {
            if (bad < 12) fprintf(stderr, "Story %u object %u (%s), parent %u (%s): parser rejected '%s' (%s)\n",
                                  story + 1, id, name, parent, parent_name, line, reply);
            bad++;
        }
    }
    printf("Story %u parser noun check: %u bad nouns; %u objects have no parser noun.\n",
           story + 1, bad, unaddressable);
    assert(bad == 0);
    assert(unaddressable == (story == 1 ? 1u : 0u));
}

// The bird's nest's short name is "bird's nest", which the story can't tokenize.
// The generic dictionary normalizer must derive "nest" without a special alias.
static void check_birds_nest_command(void) {
    Action examine = {"Examine", "examine", NULL, DO_OBJECT};
    char line[COMMAND_SIZE], noun[Z_NAME_MAX], raw[Z_NAME_MAX];
    story_noun(135, raw);
    story_parser_noun(135, noun);
    assert(text_equal(raw, "Bird's nest"));
    assert(text_equal(noun, "nest"));
    assert(action_command(examine, 135, NULL, line));
    assert(!strcmp(line, "examine nest"));
}

// Every object's action list must fit in MAX_ACTIONS without story_actions' cap kicking in.
static void check_action_capacity(unsigned story) {
    static const ActionGroup groups[] = {PRIMARY, INSPECT, HANDLE, USE, COMBINE, TOOLS, MOVE, ORDERS};
    unsigned peak = 0;
    for (unsigned id = 1; id <= z_object_count(); id++) {
        for (unsigned carried = 0; carried < 2; carried++) {
            for (unsigned g = 0; g < sizeof(groups) / sizeof(groups[0]); g++) {
                Action actions[MAX_ACTIONS];
                unsigned count = story_actions(story, id, carried, groups[g], actions);
                assert(count <= MAX_ACTIONS);
                if (groups[g] == PRIMARY) {
                    for (unsigned i = 0; i < count; i++) assert(actions[i].name);
                    assert(count > 0 && count < MAX_ACTIONS);  // Headroom: the conditional cap was never reached.
                    assert(!strcmp(actions[count - 1].name, "More actions..."));
                    if (count > peak) peak = count;
                }
            }
        }
    }
    printf("Story %u primary action peak: %u of %u.\n", story + 1, peak, MAX_ACTIONS);
}

static void check_gazebo_targets(void) {
    const char *const route[] = {"turn on lamp", "s", "s", "s", "sw", "s", "se", "enter gazebo"};
    for (unsigned i = 0; i < sizeof(route) / sizeof(route[0]); i++) command(route[i]);
    assert(z_global(0) == 16);

    const unsigned teapot = 107;
    Targets room, bag;
    story_targets(1, &room, &bag);
    assert(has_target(&room, teapot));
    Action actions[MAX_ACTIONS];
    unsigned count = story_actions(1, teapot, false, PRIMARY, actions);
    unsigned take = 0;
    while (take < count && strcmp(actions[take].name, "Take")) take++;
    assert(take < count);
    char line[COMMAND_SIZE];
    assert(action_command(actions[take], teapot, NULL, line));
    command(line);
    story_targets(1, &room, &bag);
    assert(has_target(&bag, teapot) && !has_target(&room, teapot));
}

// The forest lists the songbird you only hear and the house you can only see
// from afar; the story refuses to examine either there, so neither is offered.
static void check_distant_scenery(void) {
    Targets room, bag;
    story_targets(chapter, &room, &bag);
    assert(has_target(&room, 65));  // West of House: the white house is right there.
    command("north");
    command("north");
    assert(z_global(0) == 238);
    uint8_t before[Z_DYNAMIC_MAX];
    memcpy(before, z_dynamic(), z_dynamic_size());
    story_targets(chapter, &room, &bag);
    assert(!has_target(&room, 56) && !has_target(&room, 65) && has_target(&room, 107));
    // Asking the story leaves no trace: same memory, same prompt.
    assert(!memcmp(before, z_dynamic(), z_dynamic_size()) && z_input_limit());
    command("examine tree");
    captured_story_text[captured_story_size] = 0;
    assert(strstr(captured_story_text, "nothing special about the tree"));
    command("up");
    assert(z_global(0) == 5);
    story_targets(chapter, &room, &bag);
    assert(has_target(&room, 135) && has_target(&room, 105));
    assert(!has_target(&room, 56) && !has_target(&room, 65));
    Action examine = {"Examine", "examine", NULL, DO_OBJECT};
    char line[COMMAND_SIZE];
    assert(action_command(examine, 135, NULL, line) && !strcmp(line, "examine nest"));
    command(line);
    captured_story_text[captured_story_size] = 0;
    assert(strstr(captured_story_text, "nest"));
}

static void check_first_zork_dam(void) {
    const char *const approach[] = {"s", "e"};
    for (unsigned i = 0; i < sizeof(approach) / sizeof(*approach); i++) command(approach[i]);
    const Color *ajar = story_scene(0, "Behind House");
    command("open window");
    assert(story_scene(0, "Behind House") == art_z1_rear_open && ajar != art_z1_rear_open);
    const char *const house[] = {
        "enter window", "open sack", "take garlic", "w", "take lamp", "take sword", "turn on lamp", "move rug"
    };
    for (unsigned i = 0; i < sizeof(house) / sizeof(*house); i++) command(house[i]);
    assert(story_scene(0, "Living Room") == art_living_moved);
    command("open trap door");
    assert(story_scene(0, "Living Room") == art_z1_hatch_open);
    const char *const below[] = {
        "down", "n", "kill troll with sword", "kill troll with sword", "kill troll with sword",
        "kill troll with sword", "kill troll with sword", "e", "e", "n", "n", "ne", "e", "down"
    };
    for (unsigned i = 0; i < sizeof(below) / sizeof(*below); i++) command(below[i]);
    assert(z_global(0) == 111 && z_parent(219) == 111);
    command("swim");
    assert(z_global(0) == 111 && z_parent(219) == 111);
    command("look");
    const char *const mine[] = {
        "up", "north", "east", "take wrench", "press yellow button", "west", "south",
        "turn bolt with wrench", "west", "wait", "wait", "wait", "north", "north", "north",
        "up", "north", "north", "west", "north", "west", "north", "east", "north", "down"
    };
    for (unsigned i = 0; i < sizeof(mine) / sizeof(*mine); i++) command(mine[i]);
    assert(z_global(0) == ZORK1_GAS_ROOM && story_scene(0, "Gas Room") == art_z1_gas_room);
    check_action(ZORK1_STAIRS, PRIMARY, "Go up", NULL, "up");
    check_action(ZORK1_STAIRS, MOVE, "Go up", NULL, "up");
    command("take sapphire-encrusted bracelet");
    assert(z_parent(ZORK1_BRACELET) == 44 && save_vm());
    command("up");
    command("down");
    assert(z_global(0) == ZORK1_GAS_ROOM && z_parent(ZORK1_BRACELET) == 44);
    Targets before_drop, carried_before_drop, after_drop, carried_after_drop;
    story_targets(0, &before_drop, &carried_before_drop);
    assert(has_target(&carried_before_drop, ZORK1_BRACELET));
    command("drop sapphire-encrusted bracelet");
    assert(z_parent(ZORK1_BRACELET) == ZORK1_GAS_ROOM);
    story_targets(0, &after_drop, &carried_after_drop);
    unsigned drop_focus = story_focus_dropped_item(&carried_before_drop, z_global(0), &after_drop);
    assert(drop_focus < after_drop.count && after_drop.id[drop_focus] == ZORK1_BRACELET);
    assert(restore_vm() && z_parent(ZORK1_BRACELET) == 44);
    const char *const ladder[] = {"east", "ne", "se", "sw", "down"};
    for (unsigned i = 0; i < sizeof(ladder) / sizeof(*ladder); i++) command(ladder[i]);
    assert(z_global(0) == ZORK1_LADDER_TOP && story_scene(0, "Ladder Top") == art_z1_ladder_top);
    check_action(ZORK1_MINE_LADDER, PRIMARY, "Go down", NULL, "down");
    check_action(ZORK1_MINE_LADDER, MOVE, "Go down", NULL, "down");
    command("climb down wooden ladder");
    assert(z_global(0) == ZORK1_LADDER_BOTTOM && story_scene(0, "Ladder Bottom") == art_z1_ladder_bottom);
    check_action(ZORK1_MINE_LADDER, PRIMARY, "Go up", NULL, "up");
    check_action(ZORK1_MINE_LADDER, MOVE, "Go up", NULL, "up");
    command("climb up wooden ladder");
    assert(z_global(0) == ZORK1_LADDER_TOP);
    check_action(ZORK1_STAIRS, PRIMARY, "Go up", NULL, "up");
    check_action(ZORK1_STAIRS, MOVE, "Go up", NULL, "up");
    command("climb up stairs");
    assert(z_global(0) == 3);
}

static void check_puzzle_map(void) {
    PuzzleMap map = {0};
    char response[] = "Room in a Puzzle\n"
                      "      +MM MM ??+\n"
                      "West  +   .. SS+  East\n"
                      "      +SS    MM+\n"
                      "There is a ladder on the east wall.\n";
    unsigned size = strlen(response);
    puzzle_map_update(&map, response, &size);
    assert(map.valid);
    assert(map.tiles[0] == PUZZLE_MARBLE && map.tiles[2] == PUZZLE_UNKNOWN);
    assert(map.tiles[4] == PUZZLE_PLAYER && map.tiles[5] == PUZZLE_SANDSTONE);
    assert(map.tiles[7] == PUZZLE_FLOOR);
    assert(!strcmp(response, "Room in a Puzzle\nThere is a ladder on the east wall.\n"));
    assert(size == strlen(response));

    char partial[] = "      +MM MM ??+\nWest  +   .. SS+";
    size = strlen(partial);
    puzzle_map_update(&map, partial, &size);
    assert(map.tiles[7] == PUZZLE_FLOOR && strlen(partial) == size);

    char first_look[] = "You are in a small square room bounded to the north and west with marble walls and to the east and south with sandstone walls.";
    map.valid = false;
    size = strlen(first_look);
    puzzle_map_update(&map, first_look, &size);
    assert(map.valid && map.tiles[1] == PUZZLE_MARBLE && map.tiles[7] == PUZZLE_SANDSTONE);

    char introduced[] = "The wall slides forward.\n"
                        "The architecture of this region is getting complex, so here's a diagram.\n"
                        "  MM = marble wall\n  ?? = unknown (blocked by walls)\n\n"
                        "      +MM MM ??+\nWest  +   .. SS+  East\n      +SS    MM+\n";
    size = strlen(introduced);
    puzzle_map_update(&map, introduced, &size);
    assert(!strcmp(introduced, "The wall slides forward.\n") && size == strlen(introduced));
    assert(map.tiles[7] == PUZZLE_FLOOR);
}

static void check_visual_save(void) {
    // A randomly described room must keep its displayed appearance through Restore,
    // even though no story variable records which description was printed.
    visual_state_reset();
    const char *description = "decorated in the Louis XIV style.\n";
    for (unsigned i = 0; description[i]; i++) visual_state_observe(1, 69, description + i, 1);
    assert(visual_state_save(1) == QUARTERS_LOUIS);
    uint32_t random = z_resume().random;
    assert(save_vm());
    visual_state_observe(1, 69, "complete with bunk beds", sizeof("complete with bunk beds") - 1);
    assert(visual_state_save(1) == QUARTERS_BUNKS);
    assert(restore_vm());
    assert(visual_state_save(1) == QUARTERS_LOUIS && z_resume().random == random);
    visual_state_reset();
    assert(save_vm()); // Saved before the quarters were described.
    visual_state_observe(1, 69, "a hammock", 9);
    assert(restore_vm() && visual_state_save(1) == QUARTERS_UNKNOWN);

    static const struct {
        const char *description;
        uint8_t variant;
    } quarters[] = {
        {"The room is strewn with furs and old bones.", QUARTERS_CAVE},
        {"The room is decorated in the Louis XIV style.", QUARTERS_LOUIS},
        {"The room is furnished with bunk beds.", QUARTERS_BUNKS},
        {"The room is furnished with a hammock.", QUARTERS_HAMMOCK},
        {"The room is monkish.", QUARTERS_AUSTERE},
        {"The room is decorated like a seraglio.", QUARTERS_ARABIAN},
        {"The room is furnished in plastic and metal and looks like the control deck of a spaceship.",
         QUARTERS_SPACESHIP},
        {"The room is constructed of delicate and wispy cloud-stuffs.", QUARTERS_CLOUDS},
    };
    for (unsigned i = 0; i < sizeof(quarters) / sizeof(*quarters); i++) {
        const char *line = quarters[i].description;
        const char *unknown = "The room is decorated in an unfamiliar style.";
        visual_state_observe(1, 69, "\n", 1);
        for (; *line; line++) visual_state_observe(1, 69, line, 1);
        assert(zork2_quarters() == quarters[i].variant);
        assert(save_vm());
        visual_state_observe(1, 69, "\n", 1);
        visual_state_observe(1, 69, unknown, strlen(unknown));
        assert(zork2_quarters() == QUARTERS_CAVE);
        assert(restore_vm() && zork2_quarters() == quarters[i].variant);
    }
}

static void check_probe_failure_paths(void) {
    char reply[256];
    ZProbeEffect effect;
    start(0);
    story_menu_probe_begin();
    assert(z_probe_menu_begin("look", reply, sizeof(reply), 0, 64) == Z_PROBE_FAILED);
    assert(z_probe_menu_begin("look", reply, sizeof(reply), 20000, 0) == Z_PROBE_FAILED);
    assert(z_probe_menu_state_is_base() && !z_probe_last_line());
    ZResume base = z_resume();
    unsigned room = z_global(0);
    z_probe_menu_set_hot(true);
    ZProbeStep step = z_probe_menu_begin("south", reply, sizeof(reply), 20000, 64);
    while (step == Z_PROBE_BUSY) step = z_probe_menu_continue(64);
    assert(step == Z_PROBE_DONE && z_probe_menu_is_live() && z_global(0) != room);
    assert(z_probe_menu_hash(&effect) == Z_PROBE_FAILED); // Not normalized yet.
    assert(!z_probe_menu_is_live() && z_probe_menu_state_is_base() && z_global(0) == room);
    ZResume restored = z_resume();
    assert(restored.waiting && restored.pc == base.pc && restored.sp == base.sp &&
           restored.bp == base.bp && restored.random == base.random);
    assert(!z_probe_last_line());
    step = z_probe_menu_begin("look", reply, sizeof(reply), 20000, 64);
    while (step == Z_PROBE_BUSY) step = z_probe_menu_continue(64);
    assert(step == Z_PROBE_DONE && z_probe_menu_complete(NULL));
    assert(z_global(0) == room);
    z_probe_menu_set_hot(false);
    story_menu_probe_end();
}

static void check_probe_line_copy(void) {
    char reply[256], line[16] = "look";
    start(0);
    story_menu_probe_begin();
    ZProbeStep step = z_probe_menu_begin(line, reply, sizeof(reply), 20000, 64);
    while (step == Z_PROBE_BUSY) step = z_probe_menu_continue(64);
    assert(step == Z_PROBE_DONE);
    memset(line, 'x', sizeof(line) - 1);
    line[sizeof(line) - 1] = 0;
    assert(!strcmp(z_probe_last_line(), "look"));
    z_probe_menu_abort();
    story_menu_probe_end();
}

static void check_probe_incomplete_effect(void) {
    char reply[256];
    ZProbeEffect effect;
    start(0);
    story_menu_probe_begin();
    ZProbeStep step = z_probe_menu_begin("look", reply, sizeof(reply), 20000, 64);
    while (step == Z_PROBE_BUSY) step = z_probe_menu_continue(64);
    assert(step == Z_PROBE_DONE);
    step = z_probe_menu_normalize(64);
    while (step == Z_PROBE_BUSY) step = z_probe_menu_continue(64);
    assert(step == Z_PROBE_DONE);
    memset(&effect, 0xff, sizeof(effect));
    assert(z_probe_menu_complete(&effect));
    assert(!effect.valid); // No hash was requested, so there is no fingerprint.
    story_menu_probe_end();
}

static void check_probe_truncated_output(void) {
    for (unsigned game = 0; game < 3; game++) {
        char full[512], prefix[8];
        ZProbeEffect reference, effect;
        start(game);
        assert(z_probe_with_effect("look", full, sizeof(full), 20000, &reference));
        assert(strlen(full) >= sizeof(prefix) && reference.valid);
        story_menu_probe_begin();
        ZProbeStep step = z_probe_menu_begin("look", prefix, sizeof(prefix), 20000, 64);
        while (step == Z_PROBE_BUSY) step = z_probe_menu_continue(64);
        assert(step == Z_PROBE_DONE);
        step = z_probe_menu_normalize(64);
        while (step == Z_PROBE_BUSY) step = z_probe_menu_continue(64);
        assert(step == Z_PROBE_DONE);
        assert(z_probe_menu_hash(&effect) == Z_PROBE_DONE);
        assert(z_probe_menu_complete(&effect) && effect.valid);
        assert(effect.first == reference.first && effect.second == reference.second);
        full[sizeof(prefix) - 1] = 0;
        assert(!strcmp(prefix, full));
        story_menu_probe_end();
    }
}

static void check_save_corruption_bounds(void) {
    start(0);
    command("look");
    assert(save_vm());
    // Flip bytes across headers, trail metadata, transcript metadata, and payload
    // boundaries; every damaged image must be rejected without crashing.
    for (unsigned i = 0; i < SRAM_SIZE; i += 37) {
        uint8_t saved = sram[i];
        sram[i] ^= 0xff;
        (void)restore_vm();
        sram[i] = saved;
    }
    assert(restore_vm());
}

static void check_exact_save_boundaries(void) {
    enum { BANK_BYTES = 5120, HEADER_BYTES = 16, GRAPH_HEADER_BYTES = 11 };
    static const struct { unsigned changed, remaining; } cases[] = {
        {4955, 0}, {4944, GRAPH_HEADER_BYTES}, {4942, GRAPH_HEADER_BYTES + 2},
    };
    static uint8_t slots[SRAM_SIZE], saved_slots[SRAM_SIZE];
    start(0);
    ZResume state = z_resume();
    state.sp = state.bp = 0; // The synthetic snapshot is inspected, never executed.
    uint8_t *dynamic, *stack;
    z_scratch(&dynamic, &stack);
    for (unsigned i = 0; i < sizeof(cases) / sizeof(*cases); i++) {
        // A literal XOR run followed by unchanged bytes gives exact payload sizes.
        memcpy(dynamic, z_original(), z_dynamic_size());
        for (unsigned j = 0; j < cases[i].changed; j++) dynamic[j] ^= 1;
        z_load(&state, dynamic, stack);
        memset(slots, 0xa5, sizeof(slots));
        assert(save_write(slots, 0, &(RunState){.seen = visited, .attempt = 1}));
        unsigned size = slots[8] | (unsigned)slots[9] << 8;
        assert(size == BANK_BYTES - HEADER_BYTES - cases[i].remaining);
        if (cases[i].remaining == GRAPH_HEADER_BYTES)
            for (unsigned j = HEADER_BYTES + size; j < BANK_BYTES; j++) assert(slots[j] == 0xa5);
        if (cases[i].remaining == GRAPH_HEADER_BYTES + 2) {
            assert(slots[BANK_BYTES - 13] == 0x57 && slots[BANK_BYTES - 12] == 0x47);
            assert(slots[BANK_BYTES - 2] == 0 && slots[BANK_BYTES - 1] == 0);
        }
        for (unsigned j = BANK_BYTES; j < sizeof(slots); j++) assert(slots[j] == 0xa5);
        memcpy(saved_slots, slots, sizeof(slots));
        assert(save_read(slots, 0, &(RunState){.seen = visited, .graph = &graph}));
        assert(z_dynamic()[cases[i].changed - 1] == (uint8_t)(z_original()[cases[i].changed - 1] ^ 1));
        assert(!memcmp(slots, saved_slots, sizeof(slots)));
    }
    memcpy(dynamic, z_original(), z_dynamic_size());
    for (unsigned j = 0; j < 4956; j++) dynamic[j] ^= 1;
    z_load(&state, dynamic, stack);
    assert(!save_write(slots, 0, &(RunState){.seen = visited, .attempt = 1}));
    assert(!memcmp(slots, saved_slots, sizeof(slots)));
    start(0);
}

static void check_save_format(void) {
    static uint8_t slots[SRAM_SIZE];
    start(0);
    assert(save_write(slots, 0, &(RunState){.seen = visited}));
    assert(save_exists(slots, 0));
    assert(save_read(slots, 0, &(RunState){.seen = visited}));

    // Only the version changes, so the previous signature is rejected even
    // with a valid payload and checksum.
    memcpy(slots, "ZOR2", 4);
    assert(!save_exists(slots, 0));
    assert(!save_read(slots, 0, &(RunState){.seen = visited}));
}

static void check_z3_visual_roundtrip(void) {
    start(2);
    static const struct { unsigned room; const char *text; } shown[] = {
        {ZORK3_PARAPET, "The dial now points to 5.\n"},
        {ZORK3_MIRROR_INTERIOR, "The arrow on the compass rose now indicates southeast.\n"},
        {ZORK3_MIRROR_INTERIOR, "The pole is now slightly above the floor.\n"},
        {ZORK3_MIRROR_INTERIOR, "The pine wall swings open.\n"},
    };
    for (unsigned i = 0; i < sizeof(shown) / sizeof(*shown); i++)
        visual_state_observe(2, shown[i].room, shown[i].text, strlen(shown[i].text));
    assert(zork3_parapet_dial() == 5 && zork3_mirror_arrow() == 3);
    saved_map.valid = true;
    for (unsigned i = 0; i < 9; i++) saved_map.tiles[i] = (PuzzleTile)(i % 4);
    saved_map.tiles[4] = PUZZLE_PLAYER;
    static uint8_t scratch[SRAM_SIZE];
    RunState run = {.seen = visited, .graph = &graph, .puzzle_map = &saved_map, .attempt = 1,
                    .notes = ZORK3_NOTE_BOOK_READ | ZORK3_NOTE_OLD_MAN_MET};
    assert(save_write(scratch, 2, &run));
    visual_state_reset();
    saved_map.valid = false;
    memset(saved_map.tiles, 0, sizeof(saved_map.tiles));
    run.notes = 0;
    assert(save_read(scratch, 2, &run));
    assert(run.notes == (ZORK3_NOTE_BOOK_READ | ZORK3_NOTE_OLD_MAN_MET));
    assert(zork3_parapet_dial() == 5 && zork3_mirror_arrow() == 3);
    assert(zork3_mirror_pole() == MIRROR_POLE_RAISED && zork3_mirror_pine_open());
    assert(saved_map.valid && saved_map.tiles[4] == PUZZLE_PLAYER);
    // A pole resting on the floor comes back resting.
    static const char rests[] = "The pole now rests on the stone floor.\n";
    visual_state_observe(2, ZORK3_MIRROR_INTERIOR, rests, strlen(rests));
    assert(zork3_mirror_pole() == MIRROR_POLE_RESTING);
    assert(save_write(scratch, 2, &run));
    visual_state_reset();
    assert(zork3_mirror_pole() == MIRROR_POLE_DOWN);
    assert(save_read(scratch, 2, &run));
    assert(zork3_mirror_pole() == MIRROR_POLE_RESTING && zork3_mirror_pine_open());
    for (unsigned i = 0; i < 9; i++)
        if (i != 4) assert(saved_map.tiles[i] == (PuzzleTile)(i % 4));
}

static void check_graph_capacity(void) {
    WorldGraph local = {0};
    for (unsigned i = 0; i < GRAPH_EDGE_CAP; i++)
        world_graph_record(&local, i / 12 + 1, i % 12, 200 + i % 50);
    assert(local.count == GRAPH_EDGE_CAP);
    world_graph_record(&local, 250, 0, 251);
    assert(local.count == GRAPH_EDGE_CAP);
    for (unsigned i = 0; i < local.count; i++)
        assert(!(local.edges[i].from == 1 && (local.edges[i].dir_flags & 0x0f) == 0));
    assert(local.edges[local.count - 1].from == 250 &&
           (local.edges[local.count - 1].dir_flags & 0x0f) == 0 &&
           local.edges[local.count - 1].to == 251);
}

static void check_parser_rejection_predicate(void) {
    static const char *const rejected[] = {
        "I don't know the word \"frotz\".",
        "You used the word \"answer\" in a way that I don't understand.",
        "You can't use multiple direct objects with \"open\".",
        "I don't understand that sentence.",
        "That sentence isn't one I recognize.",
        "That sentence is not one I recognize.",
    };
    for (unsigned i = 0; i < sizeof(rejected) / sizeof(rejected[0]); i++)
        assert(story_parser_rejected(rejected[i]));
    static const char *const allowed[] = {
        "Taken.",
        "The troll is dead.",
        "You can't go that way.",
    };
    for (unsigned i = 0; i < sizeof(allowed) / sizeof(allowed[0]); i++)
        assert(!story_parser_rejected(allowed[i]));
}

static void check_graph_save_roundtrip(void) {
    start(0);
    world_graph_reset(&graph);
    world_graph_record(&graph, 64, 0, 77);
    world_graph_record(&graph, 77, 2, 64);       // two-way
    world_graph_record(&graph, 77, 1, 78);       // unreturned
    world_graph_record(&graph, 77, 1, 79);       // two destinations -> conditional
    world_graph_record(&graph, 78, GRAPH_DIR_OTHER, 64); // portal
    world_graph_blocked(&graph, 79, 3);
    unsigned expected = graph.count;
    assert(save_vm());
    world_graph_reset(&graph);
    assert(restore_vm());
    assert(graph.count == expected);
    assert(graph.last_from == 78 && graph.last_dir == GRAPH_DIR_OTHER);
    assert(world_graph_destination(&graph, 64, 0) == 77);
    assert(world_graph_destination(&graph, 77, 2) == 64);
    assert(world_graph_destination(&graph, 78, GRAPH_DIR_OTHER) == 64);
    bool conditional = false, portal = false;
    for (unsigned i = 0; i < graph.count; i++) {
        if (graph.edges[i].from == 77 && (graph.edges[i].dir_flags & 0x0f) == 1)
            conditional |= (graph.edges[i].dir_flags & GRAPH_CONDITIONAL) != 0;
        if (graph.edges[i].from == 78 && (graph.edges[i].dir_flags & 0x0f) == GRAPH_DIR_OTHER)
            portal = true;
    }
    assert(conditional && portal);
    start(0);
}

static void check_graph_save_pressure(void) {
    start(0);
    world_graph_reset(&graph);
    for (unsigned i = 0; i < GRAPH_EDGE_CAP; i++)
        world_graph_record(&graph, i / 12 + 1, i % 12, 200 + i % 50);
    uint8_t packed[4096];
    for (unsigned i = 0; i < sizeof(packed); i++) packed[i] = (uint8_t)(i % 97 + 1);
    for (unsigned i = 0; i < sizeof(packed); i += 64) packed[i] = 0;
    assert(save_write(sram, 0, &(RunState){.seen = visited, .graph = &graph, .puzzle_map = &saved_map,
                                           .transcript = packed, .transcript_size = sizeof(packed), .attempt = 1}));
    world_graph_reset(&graph);
    RunState read = {.seen = visited, .graph = &graph, .puzzle_map = &saved_map,
                     .transcript = packed, .transcript_capacity = sizeof(packed)};
    assert(save_read(sram, 0, &read));
    unsigned transcript_size = read.transcript_size;
    bool trimmed = read.transcript_trimmed;
    assert(graph.count == GRAPH_EDGE_CAP);
    assert(transcript_size > 0 && transcript_size < sizeof(packed) && trimmed);
    start(0);
}

static void check_checkpoint_without_graph(void) {
    static uint8_t old_sram[SRAM_SIZE];
    FILE *file = fopen("qa/mgba-room-gallery/route-data/zork-iii-audit/puzzle-initial.sav", "rb");
    assert(file);
    assert(fread(old_sram, 1, sizeof(old_sram), file) == sizeof(old_sram));
    fclose(file);
    start(2);
    world_graph_record(&graph, 1, 0, 2);
    assert(save_read(old_sram, 2, &(RunState){.seen = visited, .graph = &graph, .puzzle_map = &saved_map}));
    assert(graph.count == 0); // a save without a map: the story loads and the graph starts empty
    start(2);
}

static void check_mirror_door_text(void) {
    visual_state_reset();
    const char *opened = "The pine wall swings open.";
    const char *closed = "As you leave, the door swings shut.";
    visual_state_observe(2, 160, opened, strlen(opened));
    assert(zork3_mirror_pine_open());
    visual_state_observe(2, 160, closed, strlen(closed));
    assert(!zork3_mirror_pine_open());
}

static void check_wrap_progress(void) {
    // A line narrower than one glyph must still advance, one glyph per row.
    const char *text = "AB C", *end;
    const char *next = wrap_line(text, 0, &end);
    assert(end == text + 1 && next == text + 1);
    next = wrap_line(next, 0, &end);
    assert(end == text + 2 && next == text + 3);
}

static void check_reply_classification(void) {
    char out[64];
    action_reply_normalized("With a great effort, the rug is moved to one side.", out, sizeof(out));
    assert(!strcmp(out, "with a great effort, the rug is moved to one side"));
    action_reply_normalized("Pushing the brass lantern has no effect.\nMore text.", out, sizeof(out));
    assert(!strcmp(out, "pushing the brass lantern has no effect"));
    action_reply_normalized("(with the sword) A clean cut.", out, sizeof(out));
    assert(!strcmp(out, "a clean cut"));
    action_reply_normalized("!!!!FROBBOZZ LABEL", out, sizeof(out));
    assert(!strcmp(out, "frobbozz label"));
    assert(action_reply_is_no_effect("Pushing the brass lantern has no effect."));
    assert(action_reply_is_no_effect("You find nothing unusual."));
    assert(story_action_reply_is_no_effect(0, 0, "enter", "I can't see how to get in from here."));
    assert(action_reply_is_no_effect("You should say whether you want to go up or down."));
    assert(story_action_reply_is_no_effect(2, 0, "climb", "The stairs are endless."));
    assert(!action_reply_is_no_effect("The stairs are endless."));
    assert(!story_action_reply_is_no_effect(0, 0, "climb", "The stairs are endless."));
    assert(story_action_reply_is_no_effect(2, 0, "climb", "The exit is too far above your head."));
    assert(story_action_reply_is_no_effect(2, 0, "pull", "You can't grab the wall to pull it."));
    assert(story_action_reply_is_no_effect(2, 257, "move", "The wall doesn't budge."));
    assert(story_action_reply_is_no_effect(2, 260, "press", "kckhfb"));
    assert(!story_action_reply_is_no_effect(2, 257, "push", "The wall doesn't budge."));
    assert(!story_action_reply_is_no_effect(0, 257, "move", "The wall doesn't budge."));
    assert(!action_reply_is_no_effect("The rug is too heavy to lift, but in trying to do so you notice a trap door."));
    assert(!action_reply_is_no_effect("The rug is moved to one side, revealing a closed trap door."));
}

static void check_primary_enrichment(void) {
    // Living Room (75) holds the carpet (55), lantern (146), sword (227), trophy case (197).
    command("n"); command("e"); command("open window"); command("climb through window"); command("w");
    assert(z_global(0) == 75);
    Action actions[MAX_ACTIONS];
    story_menu_probe_begin();
    unsigned count = story_actions(0, 55, false, PRIMARY, actions);
    count = story_filter_defaults(chapter, 55, actions, count);
    story_menu_probe_end();
    assert(count <= MAX_ACTIONS - 1);
    // The carpet's heuristic list is Examine, Look under, Move. Enrichment must
    // add at least one further effectful action (currently Lift).
    bool extra = false;
    for (unsigned i = 0; i < count; i++)
        if (actions[i].kind == DO_OBJECT && actions[i].verb &&
            strcmp(actions[i].verb, "examine") && strcmp(actions[i].verb, "look under") &&
            strcmp(actions[i].verb, "move")) extra = true;
    assert(extra);
}

static void check_examine_always_offered(void) {
    start(0);
    Action actions[MAX_ACTIONS];
    unsigned count = story_actions(0, 230, false, PRIMARY, actions); // closed mailbox
    count = story_filter_defaults(chapter, 230, actions, count);
    bool found = false;
    for (unsigned i = 0; i < count; i++) if (!strcmp(actions[i].name, "Examine")) found = true;
    assert(found);
}

static void check_carried_item_menu(void) {
    start(0);
    command("open mailbox");
    command("take leaflet");
    Action actions[MAX_ACTIONS];
    unsigned count = story_actions(0, 76, true, PRIMARY, actions);
    count = story_filter_defaults(chapter, 76, actions, count);
    for (unsigned i = 0; i < count; i++)
        assert(strcmp(actions[i].name, "Take")); // You already have it.
}

static void normalize_full_reply(const char *reply, char *out, unsigned capacity) {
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

static void check_primary_dedup(void) {
    command("n"); command("e"); command("open window"); command("climb through window"); command("w");
    assert(z_global(0) == 75);

    // Zork I maps PULL to V-MOVE and PUSH to V-PUSH; RUG-FCN handles MOVE and
    // PUSH in the same branch. The four commands have the same visible reply,
    // but PRESS has a different persistent result, so it must remain separate.
    const char *rug_verbs[] = {"move", "push", "pull"};
    char rug_normalized[192];
    ZProbeEffect rug_effect = {0, 0, false};
    for (unsigned i = 0; i < sizeof(rug_verbs) / sizeof(rug_verbs[0]); i++) {
        char line[COMMAND_SIZE], reply[512], normalized[512];
        snprintf(line, sizeof(line), "%s carpet", rug_verbs[i]);
        ZProbeEffect effect = {0, 0, false};
        assert(z_probe_with_effect(line, reply, sizeof(reply), 20000, &effect));
        normalize_full_reply(reply, normalized, sizeof(normalized));
        assert(*normalized && effect.valid);
        if (!i) {
            strcpy(rug_normalized, normalized);
            rug_effect = effect;
        } else {
            assert(!strcmp(rug_normalized, normalized));
            assert(rug_effect.first == effect.first && rug_effect.second == effect.second);
        }
    }
    char press_reply[512], press_normalized[512];
    ZProbeEffect press_effect = {0, 0, false};
    assert(z_probe_with_effect("press carpet", press_reply, sizeof(press_reply), 20000, &press_effect));
    normalize_full_reply(press_reply, press_normalized, sizeof(press_normalized));
    assert(!strcmp(rug_normalized, press_normalized));
    assert(press_effect.valid && (rug_effect.first != press_effect.first ||
                                  rug_effect.second != press_effect.second));

    Action actions[MAX_ACTIONS];
    story_menu_probe_begin();
    unsigned count = story_actions(0, 55, false, PRIMARY, actions);
    count = story_filter_defaults(chapter, 55, actions, count);
    story_menu_probe_end();
    assert(story_menu_effect_probes_used() > 0 && story_menu_effect_probes_used() <= 24);
    bool has_move = false;
    bool has_press = false;
    unsigned rug_action_count = 0;
    char normalized[MAX_ACTIONS][512];
    ZProbeEffect effects[MAX_ACTIONS];
    unsigned replies = 0;
    for (unsigned i = 0; i < count; i++) {
        if (actions[i].verb && !strcmp(actions[i].verb, "move")) has_move = true;
        if (actions[i].verb && !strcmp(actions[i].verb, "press")) has_press = true;
        if (actions[i].verb && (!strcmp(actions[i].verb, "move") || !strcmp(actions[i].verb, "push") ||
                                !strcmp(actions[i].verb, "pull") || !strcmp(actions[i].verb, "press")))
            rug_action_count++;
        if (actions[i].kind != DO_OBJECT && actions[i].kind != DO_LITERAL) continue;
        char line[COMMAND_SIZE], reply[512];
        assert(action_command(actions[i], 55, NULL, line));
        assert(z_probe_with_effect(line, reply, sizeof(reply), 20000, &effects[replies]));
        normalize_full_reply(reply, normalized[replies], sizeof(normalized[replies]));
        assert(*normalized[replies] && effects[replies].valid); // offered actions must have a result
        // Deduplication is based on the complete reply and observed VM effect.
        // First-sentence equality is too broad: distinct outcomes can start the
        // same way, while equivalent actions can leave different parser scratch state.
        for (unsigned j = 0; j < replies; j++)
            assert(strcmp(normalized[j], normalized[replies]) ||
                   effects[j].first != effects[replies].first ||
                   effects[j].second != effects[replies].second);
        replies++;
    }
    assert(has_move && has_press && rug_action_count == 2);
}

int main(void) {
    check_text_helpers();
    check_reply_classification();
    check_wrap_progress();
    check_transcript_codec();
    start(0);
    assert(z_global(0) == 64 && z_global(2) == 0);
    check_action_capacity(0);
    check_parser_nouns(0);
    check_birds_nest_command();
    check_action(199, PRIMARY, "Give item...", "lunch", "give lunch to cyclops");
    check_action(ZORK1_TROLL, PRIMARY, "Throw item...", "knife", "throw knife at troll");
    check_leaves_move_action();
    check_action(29, PRIMARY, "Unlock with...", "skeleton key", "unlock grating with skeleton key");
    check_action_absent(59, PRIMARY, "Cross");
    check_action_phrase(59, PRIMARY, "Cross", NULL, "cross rainbow");
    char patch_material[Z_NAME_MAX];
    story_noun(136, patch_material);
    check_action(68, PRIMARY, "Patch with...", patch_material, "plug punctured boat with viscous material");
    check_dictionary((const char *const[]){"echo", "ulysse", "odysse"}, 3);
    command("open mailbox");
    assert(z_attr(230, 11));
    command("take leaflet");
    assert(z_parent(76) == 44);
    visited[8] = 1;
    world_graph_record(&graph, 64, 0, 77);
    world_graph_record(&graph, 64, 0, 78);
    assert(graph.count == 2 && world_graph_destination(&graph, 64, 0) == 78);
    assert(save_vm());
    command("north");
    assert(z_global(0) != 64);
    world_graph_record(&graph, 64, 0, z_global(0));
    world_graph_record(&graph, z_global(0), 2, 64);
    assert(save_vm());
    // The interrupted/corrupted newer write must leave the older bank usable.
    sram[5120 + 23] ^= 0xff;
    assert(restore_vm());
    assert(z_global(0) == 64 && z_global(2) == 2 && z_parent(76) == 44);
    assert(graph.count == 2 && world_graph_destination(&graph, 64, 0) == 78);
    // A damaged graph section leaves the story snapshot usable with an empty graph.
    unsigned extension = 16 + sram[8] + (sram[9] << 8);
    sram[extension] ^= 1;
    assert(restore_vm() && graph.count == 0 && z_parent(76) == 44);
    memset(sram + extension, 0xff, 11);
    assert(restore_vm() && graph.count == 0 && z_parent(76) == 44);

    start(0);
    check_distant_scenery();
    start(0);
    check_examine_always_offered();
    start(0);
    check_carried_item_menu();
    start(0);
    check_primary_enrichment();
    start(0);
    check_primary_dedup();
    start(0);
    check_first_zork_dam();
    check_climb_action_defaults();
    check_living_room_stairs_visibility();
    check_window_enter_action();

    start(1);
    assert(z_global(0) == 51 && !save_exists(sram, 1));
    check_action_capacity(1);
    check_parser_nouns(1);
    // The dragon starts in its lair, so the default-action filter correctly
    // hides Kick from this starting room. Check command construction without
    // pretending the remote dragon is currently interactable.
    check_action_phrase(ZORK2_DRAGON, PRIMARY, "Kick", NULL, "kick dragon");
    check_action(229, ORDERS, "Attack...", "wizard", "demon, attack wizard");
    check_dictionary((const char *const[]){"well", "float"}, 2);
    assert(z_submit("answer \"well\""));
    const uint8_t *parse = z_dynamic() + z_resume().parse;
    assert(parse[1] == 4 && parse[4] == 6 && parse[8] == 1 && parse[12] == 4 && parse[16] == 1);
    assert(parse[10] || parse[11]);  // The word between the quotes has a dictionary entry.
    assert(z_run(1000000) == Z_PROMPT);
    command("take sword. drop sword");
    assert(z_parent(223) == 51);
    command("take lamp");
    command("save");
    command("south");
    assert(z_global(0) == 168);
    command("restore");
    assert(z_global(0) == 51 && z_parent(149) == 40);
    check_gazebo_targets();
    check_visual_save();
    check_graph_save_roundtrip();
    check_graph_save_pressure();
    check_checkpoint_without_graph();
    check_z3_visual_roundtrip();
    check_graph_capacity();
    check_save_corruption_bounds();
    check_exact_save_boundaries();
    check_save_format();
    check_mirror_door_text();
    check_parser_rejection_predicate();
    check_probe_incomplete_effect();
    check_probe_truncated_output();
    check_probe_line_copy();
    check_probe_failure_paths();

    start(2);
    assert(z_global(0) == 211 && !save_exists(sram, 2));
    check_action_capacity(2);
    check_parser_nouns(2);
    assert(z_attr(ZORK3_VIKING_SHIP, ZORK3_ATTR_INVISIBLE));
    assert(!zork3_cliff_man_visible() && !zork3_figure_defenseless());
    check_action(ZORK3_OLD_MAN, PRIMARY, "Wake", NULL, "wake man");
    check_action(ZORK3_VIKING_SHIP, PRIMARY, "Hail sailor", NULL, "hello sailor");
    // The vial is not in the starting scene; this verifies the action's command
    // phrase without requiring an unavailable target to survive menu filtering.
    check_action_phrase(22, PRIMARY, "Drink from", NULL, "drink from vial");
    check_dictionary((const char *const[]){"sailor", "dial"}, 2);
    command("take lamp");
    command("turn on lamp");
    command("south");
    assert(z_global(0) == 217 && z_global(62));
    assert(save_vm());
    command("turn off lamp");
    assert(!z_global(62));
    assert(restore_vm() && z_global(62));
    saved_map.valid = true;
    saved_map.tiles[0] = PUZZLE_MARBLE;
    saved_map.tiles[1] = PUZZLE_SANDSTONE;
    assert(save_vm());
    saved_map.valid = false;
    assert(restore_vm() && saved_map.valid && saved_map.tiles[0] == PUZZLE_MARBLE &&
           saved_map.tiles[1] == PUZZLE_SANDSTONE);
    assert(save_exists(sram, 0) && save_exists(sram, 1) && save_exists(sram, 2));
    check_puzzle_map();
    check_transcript_save();
    check_story_attributes();
    check_lantern_titles();
    dump_replay_corpus();
    printf("Test replay transcript text: %u -> %u bytes (%u%% saved).\n", replay_plain_bytes, replay_encoded_bytes,
           (replay_plain_bytes - replay_encoded_bytes) * 100 / replay_plain_bytes);
    puts("All three stories, transcript compression and save round trips, object menus, puzzle maps, route history, and save recovery passed.");
    return 0;
}
