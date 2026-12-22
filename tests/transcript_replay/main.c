#include "transcript_replay.h"

typedef struct {
    unsigned encoded_size;
    unsigned plain_size;
} RetainedEntry;

static uint8_t raw_transcript[RAW_TRANSCRIPT_CAPACITY];
static unsigned raw_transcript_size;
static bool refresh_route_states;

static unsigned encode_and_verify_entry(const char *command, unsigned command_size,
                                        const char *reply, unsigned reply_size,
                                        uint8_t *encoded, unsigned capacity, unsigned *plain_size) {
    char entry[ENTRY_CAPACITY];
    char expanded[ENTRY_CAPACITY];
    unsigned entry_size = 0, expanded_size = 0, encoded_size = 0;
    assert(command_size + reply_size <= sizeof(entry));
    if (command_size) {
        memcpy(entry, command, command_size);
        entry_size = command_size;
    }
    memcpy(entry + entry_size, reply, reply_size);
    entry_size += reply_size;
    *plain_size = entry_size;
    assert(transcript_codec_encode(entry, entry_size, encoded, capacity, &encoded_size));
    assert(transcript_codec_expand(encoded, encoded_size, expanded, sizeof(expanded), &expanded_size));
    assert(expanded_size == entry_size && !memcmp(entry, expanded, entry_size));
    return encoded_size;
}

static void account_entry(const char *command, const char *reply, unsigned reply_size,
                          unsigned *plain_total, unsigned *encoded_total,
                          RetainedEntry retained[ROUTE_ENTRY_LIMIT], unsigned *retained_head,
                          unsigned *retained_count, unsigned *retained_encoded, unsigned *retained_plain) {
    uint8_t encoded[ENTRY_CAPACITY];
    char command_line[1024];
    unsigned command_size = 0;
    if (command && *command) {
        int written = snprintf(command_line, sizeof(command_line), "> %s\n", command);
        assert(written > 0 && (unsigned)written < sizeof(command_line));
        command_size = (unsigned)written;
    }

    unsigned content_size = 0;
    unsigned encoded_size = encode_and_verify_entry(command_line, command_size, reply, reply_size,
                                                    encoded, sizeof(encoded), &content_size);
    unsigned record_size = content_size + 1;
    encoded_size++;
    assert(record_size <= sizeof(raw_transcript) - raw_transcript_size);
    if (command_size) memcpy(raw_transcript + raw_transcript_size, command_line, command_size);
    memcpy(raw_transcript + raw_transcript_size + command_size, reply, reply_size);
    raw_transcript_size += record_size - 1;
    raw_transcript[raw_transcript_size++] = 0;
    *plain_total += record_size;
    *encoded_total += encoded_size;

    while (*retained_count == ROUTE_ENTRY_LIMIT || *retained_encoded + encoded_size > TRANSCRIPT_CAPACITY) {
        RetainedEntry *oldest = &retained[*retained_head];
        *retained_encoded -= oldest->encoded_size;
        *retained_plain -= oldest->plain_size;
        *retained_head = (*retained_head + 1) % ROUTE_ENTRY_LIMIT;
        (*retained_count)--;
    }
    unsigned tail = (*retained_head + *retained_count) % ROUTE_ENTRY_LIMIT;
    retained[tail].encoded_size = encoded_size;
    retained[tail].plain_size = record_size;
    *retained_count += 1;
    *retained_encoded += encoded_size;
    *retained_plain += record_size;
}

static void dump_transcript(unsigned game) {
    const char *directory = getenv("ZORK_TRANSCRIPT_DUMP_DIR");
    if (!directory || !*directory) return;
    char path[512];
    int written = snprintf(path, sizeof(path), "%s/zork%u.bin", directory, game + 1);
    assert(written > 0 && (unsigned)written < sizeof(path));
    FILE *file = fopen(path, "wb");
    assert(file);
    assert(fwrite(raw_transcript, 1, raw_transcript_size, file) == raw_transcript_size);
    assert(!fclose(file));
}


// Every object's PRIMARY list must keep headroom for "More actions..." in every state the
// winning route reaches, not only at the start of each story.
static unsigned check_action_capacity(unsigned game, unsigned peak) {
    for (unsigned id = 1; id <= z_object_count(); id++) {
        for (unsigned carried = 0; carried < 2; carried++) {
            Action actions[MAX_ACTIONS];
            unsigned count = story_actions(game, id, carried, PRIMARY, actions);
            assert(count < MAX_ACTIONS && !strcmp(actions[count - 1].name, "More actions..."));
            if (count > peak) peak = count;
        }
    }
    return peak;
}

static bool parse_route_row(const char *line, unsigned *room, unsigned *score, char command[768]) {
    return sscanf(line, "%u\t%u\t%767[^\r\n]", room, score, command) == 3;
}

static void check_crlf_route(size_t story_size) {
    static const char *const route[] = {"64\t0\tsouth\r\n", "209\t0\teast\r\n"};
    response_reset();
    z_start(story, story_size, &platform);
    assert(z_run(1000000) == Z_PROMPT);
    for (unsigned i = 0; i < sizeof(route) / sizeof(*route); i++) {
        unsigned room, score;
        char command[768];
        assert(parse_route_row(route[i], &room, &score, command));
        assert(z_global(0) == room && z_global(1) == score);
        response_reset();
        assert(z_submit(command) && z_run(1000000) == Z_PROMPT);
    }
    assert(z_global(0) == 85 && z_global(1) == 0);
}

static void run_game(unsigned game, unsigned final_room, unsigned final_score) {
    chapter = game;
    static const unsigned seeds[] = {7, 4372, 15};
    seed = seeds[game];
    char story_path[64], route_path[96], refreshed_route_path[104];
    snprintf(story_path, sizeof(story_path), "stories/zork%u.z3", game + 1);
    snprintf(route_path, sizeof(route_path), "tests/fixtures/zork%u-winning-route.tsv", game + 1);
    snprintf(refreshed_route_path, sizeof(refreshed_route_path), "%s.new", route_path);

    FILE *story_file = fopen(story_path, "rb");
    assert(story_file);
    size_t story_size = fread(story, 1, sizeof(story), story_file);
    assert(!ferror(story_file) && !fclose(story_file));
    assert(story_size > 0 && story_size < sizeof(story));
    if (game == 0) check_crlf_route(story_size);

    RetainedEntry retained[ROUTE_ENTRY_LIMIT] = {{0}};
    unsigned retained_head = 0, retained_count = 0, retained_encoded = 0, retained_plain = 0;
    unsigned plain_total = 0, encoded_total = 0, commands = 0, route_drifts = 0, action_peak = 0;
    raw_transcript_size = 0;
    visual_state_reset();
    response_reset();
    z_start(story, story_size, &platform);
    assert(z_run(1000000) == Z_PROMPT && !replay_response_overflow);
    for (unsigned object = 1; object <= z_object_count(); object++) {
        uint32_t mask = z_attr_mask(object);
        for (unsigned attribute = 0; attribute < 32; attribute++)
            assert(((mask >> attribute) & 1u) == z_attr(object, attribute));
    }
    response_trim();
    account_entry(NULL, replay_response, replay_response_size, &plain_total, &encoded_total,
                  retained, &retained_head, &retained_count, &retained_encoded, &retained_plain);
    audit_scene_target_boxes();
    audit_all_room_parser_targets();

    FILE *route = fopen(route_path, "r");
    assert(route);
    FILE *refreshed_route = refresh_route_states ? fopen(refreshed_route_path, "w") : NULL;
    if (refresh_route_states) {
        assert(refreshed_route);
        fputs("# Deterministic replay checkpoints: expected room and score before each command.\n", refreshed_route);
    }
    char line[1024], command[768];
    while (fgets(line, sizeof(line), route)) {
        if (line[0] == '#' || line[0] == '\n' || line[0] == '\r') continue;
        unsigned expected_room, expected_score;
        assert(parse_route_row(line, &expected_room, &expected_score, command));
        if (refresh_route_states) {
            fprintf(refreshed_route, "%u\t%u\t%s\n", z_global(0), z_global(1), command);
        } else if (z_global(0) != expected_room || z_global(1) != expected_score) {
            route_drifts++;
        }
        Targets prior_room, previous_carried;
        story_targets(chapter, &prior_room, &previous_carried);
        response_reset();
        assert(z_submit(command));
        ZResult result = z_run(1000000);
        assert((result == Z_PROMPT || result == Z_ENDED) && !replay_response_overflow);
        response_trim();
        account_entry(command, replay_response, replay_response_size, &plain_total, &encoded_total,
                      retained, &retained_head, &retained_count, &retained_encoded, &retained_plain);
        audit_dropped_item_box(&previous_carried);
        audit_scene_target_boxes();
        if (result == Z_PROMPT) action_peak = check_action_capacity(game, action_peak);
        commands++;
    }
    assert(!ferror(route) && !fclose(route));
    assert(commands > 100);
    assert(z_global(0) == final_room && z_global(1) == final_score);
    if (game == 1) audit_offroute_zork2_scenes();
    if (refresh_route_states) {
        assert(!ferror(refreshed_route) && !fclose(refreshed_route));
        assert(rename(refreshed_route_path, route_path) == 0);
    }
    dump_transcript(game);

    unsigned saved = plain_total ? (plain_total - encoded_total) * 100 / plain_total : 0;
    assert(saved >= 40);
    assert(route_drifts == 0);
    printf("Zork %u full route: %u commands / %u moves, %u transcript entries, %u -> %u bytes (%u%% saved), %u reference-state drifts.\n",
           game + 1, commands, z_global(2), commands + 1, plain_total, encoded_total, saved, route_drifts);
    printf("  Primary action peak along the route: %u of %u.\n", action_peak, MAX_ACTIONS);
    printf("  24 KiB runtime log retains %u of %u plain bytes across %u entries (%u compressed bytes).\n",
           retained_plain, plain_total, retained_count, retained_encoded);
}


int main(int argc, char **argv) {
    assert(argc == 1 || (argc == 2 && !strcmp(argv[1], "--refresh-route-states")) ||
           (argc == 3 && !strcmp(argv[1], "--dump-action-profiles")));
    refresh_route_states = argc == 2;
    if (argc == 3) {
        qa_action_profile_output = fopen(argv[2], "w");
        assert(qa_action_profile_output);
    }
    run_game(0, 244, 350);
    audit_gallery_profile_gaps(0);
    audit_gallery_save_profiles(0);
    audit_gallery_action_variants(0);
    audit_zork1_profile_branches();
    audit_damaged_equipment_profiles(0);
    run_game(1, 230, 400);
    audit_gallery_profile_gaps(1);
    audit_gallery_save_profiles(1);
    audit_gallery_action_variants(1);
    audit_damaged_equipment_profiles(1);
    audit_balloon_wreck_profile();
    run_game(2, 46, 7);
    audit_gallery_profile_gaps(2);
    audit_gallery_save_profiles(2);
    audit_gallery_action_variants(2);
    audit_damaged_equipment_profiles(2);
    audit_submerged_equipment_profiles();
    audit_zork3_puzzle_and_vial_profiles();
    report_scene_audits();
    report_menu_audits();
    puts("All full-route transcript entries decoded byte-for-byte and reached their expected endings.");
    if (qa_action_profile_output) assert(!fclose(qa_action_profile_output));
    return 0;
}
