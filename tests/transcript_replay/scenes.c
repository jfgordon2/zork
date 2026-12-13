#include "transcript_replay.h"
#include "story/zork1/ids.h"
#include "story/zork3/ids.h"

static unsigned qa_marker_count, qa_bad_marker_bounds;
static unsigned qa_scene_checks, qa_target_checks;
static unsigned qa_dropped_item_checks;
static unsigned qa_target_visibility_appearances, qa_hidden_target_rejections;
static unsigned qa_parser_target_checks;
static unsigned qa_parser_probe_checks, qa_room_definition_checks;
static bool qa_parser_checked[QA_CHAPTERS][512];
static bool qa_missing[QA_CHAPTERS][256][512];
static bool qa_bad_bounds[QA_CHAPTERS][256][512];
static bool qa_hidden_target_reported[QA_CHAPTERS][256][512];

static int qa_first_marker[4];
static int qa_conflicting_marker[4];
static unsigned qa_distinct_markers;


void visual_qa_marker(int x, int y, int width, int height) {
    // A focused target gets exactly one scene box; redrawing the identical box is allowed.
    if (!qa_marker_count) {
        qa_first_marker[0] = x, qa_first_marker[1] = y, qa_first_marker[2] = width, qa_first_marker[3] = height;
        qa_distinct_markers = 1;
    } else if (x != qa_first_marker[0] || y != qa_first_marker[1] ||
               width != qa_first_marker[2] || height != qa_first_marker[3]) {
        qa_conflicting_marker[0] = x, qa_conflicting_marker[1] = y;
        qa_conflicting_marker[2] = width, qa_conflicting_marker[3] = height;
        qa_distinct_markers++;
    }
    qa_marker_count++;
    if (x < 0 || y < 15 || width <= 0 || height <= 0 || x + width > SCREEN_W || y + height > 91)
        qa_bad_marker_bounds++;
}

void visual_qa_abort(void) { abort(); }

// The scene renderer reports the focused visual independently of the box. A
// visual is either a drawn sprite (kind 0) or a named scene feature (kind 1).
static unsigned qa_box_object, qa_visual_object, qa_visual_kind;
static int qa_box_rect[4], qa_visual_rect[4];
static bool qa_box_seen, qa_visual_seen;
static unsigned qa_reported, qa_visual_reports, qa_sprite_visual_reports, qa_feature_visual_reports;

typedef struct {
    unsigned chapter, room, object;
    uint64_t image_hash;
} QAFocusFrameKey;

static QAFocusFrameKey qa_focus_frame_keys[8192];
static unsigned qa_focus_frame_key_count, qa_focus_frame_count;
static FILE *qa_focus_frame_manifest;

// Optional evidence export for reviewing hotspots on art baked into a room
// background. The capture contains the actual rendered art band, including the
// current focus box. Set ZORK_FOCUS_REVIEW_DIR to an existing output directory.
static void qa_capture_focus_frame(unsigned chapter_id, unsigned room, unsigned object) {
    const char *directory = getenv("ZORK_FOCUS_REVIEW_DIR");
    if (!directory || !*directory || qa_visual_kind != 1) return;

    uint64_t hash = 1469598103934665603ull;
    for (int y = 15; y < 91; y++) {
        for (int x = 0; x < SCREEN_W; x++) {
            uint16_t pixel = visual_qa_pixel(x, y);
            hash = (hash ^ (pixel & 0xffu)) * 1099511628211ull;
            hash = (hash ^ (pixel >> 8)) * 1099511628211ull;
        }
    }
    for (unsigned i = 0; i < qa_focus_frame_key_count; i++) {
        QAFocusFrameKey *key = &qa_focus_frame_keys[i];
        if (key->chapter == chapter_id && key->room == room && key->object == object &&
            key->image_hash == hash) return;
    }
    if (qa_focus_frame_key_count >= sizeof(qa_focus_frame_keys) / sizeof(qa_focus_frame_keys[0])) {
        fprintf(stderr, "Focus review capture limit exceeded.\n");
        abort();
    }
    qa_focus_frame_keys[qa_focus_frame_key_count++] =
        (QAFocusFrameKey){chapter_id, room, object, hash};

    if (!qa_focus_frame_manifest) {
        char manifest_path[1024];
        int length = snprintf(manifest_path, sizeof(manifest_path), "%s/frames.tsv", directory);
        if (length < 0 || (size_t)length >= sizeof(manifest_path)) abort();
        qa_focus_frame_manifest = fopen(manifest_path, "w");
        if (!qa_focus_frame_manifest) {
            perror(manifest_path);
            abort();
        }
        fputs("chapter\troom\troom_name\tobject\ttarget_name\timage_hash\tbox_x\tbox_y\tbox_w\tbox_h\tfile\n",
              qa_focus_frame_manifest);
    }

    char image_path[1024], image_name[96];
    snprintf(image_name, sizeof(image_name), "z%u-r%03u-o%03u-%016llx.ppm",
             chapter_id + 1, room, object, (unsigned long long)hash);
    int length = snprintf(image_path, sizeof(image_path), "%s/%s", directory, image_name);
    if (length < 0 || (size_t)length >= sizeof(image_path)) abort();
    FILE *image = fopen(image_path, "wb");
    if (!image) {
        perror(image_path);
        abort();
    }
    fprintf(image, "P6\n%u 76\n255\n", SCREEN_W);
    for (int y = 15; y < 91; y++) {
        for (int x = 0; x < SCREEN_W; x++) {
            uint16_t pixel = visual_qa_pixel(x, y);
            unsigned red = pixel & 31u, green = (pixel >> 5) & 31u, blue = (pixel >> 10) & 31u;
            uint8_t rgb[3] = {(uint8_t)(red * 255u / 31u), (uint8_t)(green * 255u / 31u),
                              (uint8_t)(blue * 255u / 31u)};
            fwrite(rgb, sizeof(rgb), 1, image);
        }
    }
    fclose(image);
    char room_name[Z_NAME_MAX], target_name[Z_NAME_MAX];
    z_name(room, room_name, sizeof(room_name));
    story_name(chapter_id, object, target_name);
    fprintf(qa_focus_frame_manifest, "%u\t%u\t%s\t%u\t%s\t%016llx\t%d\t%d\t%d\t%d\t%s\n",
            chapter_id + 1, room, room_name, object, target_name, (unsigned long long)hash,
            qa_box_rect[0], qa_box_rect[1] - 15, qa_box_rect[2], qa_box_rect[3], image_name);
    fflush(qa_focus_frame_manifest);
    qa_focus_frame_count++;
}

void visual_qa_focused_box(unsigned object, int x, int y, int width, int height) {
    if (qa_box_seen) return; // first box of the frame
    qa_reported++;
    qa_box_seen = true;
    qa_box_object = object;
    qa_box_rect[0] = x; qa_box_rect[1] = y; qa_box_rect[2] = width; qa_box_rect[3] = height;
}

void visual_qa_focused_visual(unsigned object, int kind, int x, int y, int width, int height) {
    if (qa_visual_seen) return; // first visual representation of the frame
    qa_visual_reports++;
    if (kind == 0) qa_sprite_visual_reports++;
    else qa_feature_visual_reports++;
    qa_visual_seen = true;
    qa_visual_object = object;
    qa_visual_kind = (unsigned)kind;
    qa_visual_rect[0] = x; qa_visual_rect[1] = y; qa_visual_rect[2] = width; qa_visual_rect[3] = height;
}


static void audit_parser_targets(const Targets *targets) {
    for (unsigned i = 0; i < targets->count; i++) {
        unsigned id = targets->id[i];
        char noun[Z_NAME_MAX];
        story_parser_noun(id, noun);
        if (!*noun) {
            char name[Z_NAME_MAX];
            story_name(chapter, id, name);
            fprintf(stderr, "Unaddressable target: Z%u room %u object %u (%s)\n",
                    chapter + 1, z_global(0), id, name);
        }
        assert(*noun);
        if (id < 512 && !qa_parser_checked[chapter][id]) {
            char line[COMMAND_SIZE] = "examine ", reply[96] = {0};
            assert(append_text(line, sizeof(line), noun));
            assert(z_probe(line, reply, sizeof(reply), 20000));
            if (text_has(reply, "I don't know the word")) {
                char name[Z_NAME_MAX];
                story_name(chapter, id, name);
                fprintf(stderr, "Parser rejected target noun: Z%u room %u object %u (%s): %s\n",
                        chapter + 1, z_global(0), id, name, reply);
            }
            assert(!text_has(reply, "I don't know the word"));
            qa_parser_checked[chapter][id] = true;
            qa_parser_probe_checks++;
        }
        qa_parser_target_checks++;
    }
}

static bool target_examine_says_absent(const char *reply) {
    return text_has(reply, "You can't see any") || text_has(reply, "I don't see any") ||
           text_has(reply, "You're not at") || text_has(reply, "You are not at") ||
           text_has(reply, "There is no ") || text_has(reply, "isn't here") ||
           text_has(reply, "is not here");
}

// The Master outside a shut cell door is addressed through the barred window;
// "examine" says he is not in the cell, but the story still accepts orders to
// him from inside, so he stays a legitimate target.
static bool target_is_outside_cell(unsigned room, unsigned object) {
    return chapter == 2 && object == 11 && (room == 45 || room == 204 || room == 225);
}

static void audit_room_target_visibility(const Targets *targets) {
    unsigned room = z_global(0);
    if (chapter == 2 && room == 160)
        for (unsigned i = 0; i < targets->count; i++) assert(targets->id[i] != 152);
    for (unsigned i = 0; i < targets->count; i++) {
        unsigned object = targets->id[i];
        if (object >= TARGET_SELF || object >= 512) continue;
        qa_target_visibility_appearances++;
        char noun[Z_NAME_MAX], line[COMMAND_SIZE] = "examine ", reply[192] = {0};
        story_parser_noun(object, noun);
        if (!*noun || !append_text(line, sizeof(line), noun) ||
            !z_probe(line, reply, sizeof(reply), 20000)) continue;
        if (!target_examine_says_absent(reply) || qa_hidden_target_reported[chapter][room][object]) continue;
        if (target_is_outside_cell(room, object)) continue;
        char room_name[Z_NAME_MAX], object_name[Z_NAME_MAX];
        z_name(room, room_name, sizeof(room_name));
        story_name(chapter, object, object_name);
        fprintf(stderr, "Target may be hidden: Z%u room %u (%s), object %u (%s): %s\n",
                chapter + 1, room, room_name, object, object_name, reply);
        qa_hidden_target_reported[chapter][room][object] = true;
        qa_hidden_target_rejections++;
    }
}


// container, or no scene art), so a scene box would frame the wrong thing.
static bool focus_allowlisted(unsigned chapter_id, unsigned room, unsigned object) {
    if (chapter_id == 1 && room == 19 && object == 216)
        return true; // The stairs view does not show a floor window.
    if (chapter_id == 1 && room == 91 && (object == 166 || object == 208 || object == 222))
        return true; // Remote subjects of the demon's commands.
    if (chapter_id == 1 && room == 46 && object == 105)
        return true; // The chasm is outside the Tiny Room view.
    if (chapter_id == 1 && room == 204 && object == 199)
        return true; // The south wall is behind the camera in the viewing-room view.
    if (chapter_id == 2 && room == 54 && object == 80)
        return true; // The south wooden wall is behind the camera in the mirror-hall view.
    if (chapter_id == 2 && object == 152 && room != 44 && room != 54 && room != 224 && room != 160)
        return true; // The narrow-room text describes the pair even though the statues are off-screen.
    static const struct { uint8_t chapter; uint16_t room, object; } hidden[] = {
        {0, 89, 60},
        {1, 233, 31}
    };
    for (unsigned i = 0; i < sizeof(hidden) / sizeof(hidden[0]); i++)
        if (hidden[i].chapter == chapter_id && hidden[i].room == room && hidden[i].object == object)
            return true;
    return false;
}

static unsigned qa_box_mismatch;

void audit_scene_target_boxes(void) {
    unsigned room_id = z_global(0);
    if (zork1_barrow_finished()) return;

    Targets targets, carried;
    story_targets(chapter, &targets, &carried);
    audit_parser_targets(&targets);
    audit_parser_targets(&carried);
    audit_room_target_visibility(&targets);
    audit_room_inout(room_id, &targets);
    for (unsigned i = 0; i < targets.count; i++)
    {
        audit_default_action_menu(room_id, targets.id[i], false);
        audit_enter_exit_menu(targets.id[i]);
        audit_inout_object(room_id, targets.id[i]);
        audit_opening_action_family(room_id, targets.id[i], false);
        audit_climb_action_family(room_id, targets.id[i]);
    }
    for (unsigned i = 0; i < carried.count; i++) {
        audit_default_action_menu(room_id, carried.id[i], true);
        audit_opening_action_family(room_id, carried.id[i], true);
    }
    if (!targets.count) return;
    char room_name[Z_NAME_MAX];
    z_name(room_id, room_name, sizeof(room_name));
    qa_scene_checks++;

    for (unsigned i = 0; i < targets.count; i++) {
        unsigned object = targets.id[i];
        qa_target_checks++;
        qa_marker_count = qa_bad_marker_bounds = 0;
        qa_box_seen = qa_visual_seen = false;
        qa_box_object = qa_visual_object = 0;
        assert(visual_qa_render_focus_frame(chapter, room_id, object));
        if (chapter == 0 && room_id == 2 && object == ZORK1_STAIRS) {
            assert(qa_box_rect[0] >= 180); // Temple stairs are on the right, beyond the entrance.
            assert(qa_box_rect[1] >= 50);  // They descend from the right-hand floor opening.
        }
        if (chapter == 1 && room_id == 8 && object == 6)
            assert(qa_box_rect[0] + qa_box_rect[2] <= 160); // keep the well box clear of the doorway
        if (chapter == 2 && room_id == 160 && object == 107)
            assert(qa_box_rect[1] >= 75); // stone channel is on the floor, below the pole
        Color focus_gold = RGB(249, 192, 93);
        assert(visual_qa_pixel(2, 92) == focus_gold);
        assert(visual_qa_pixel(237, 92) == focus_gold);
        assert(visual_qa_pixel(2, 102) == focus_gold);
        assert(visual_qa_pixel(237, 102) == focus_gold);
        bool scene_is_visible = !story_dark(chapter) || (chapter == 1 && room_id == 125);
        if (scene_is_visible && !focus_allowlisted(chapter, room_id, object))
            qa_capture_focus_frame(chapter, room_id, object);
        if (scene_is_visible && !focus_allowlisted(chapter, room_id, object)) {
            // The box owner and the separately reported drawn visual must both
            // identify this target; a box can no longer label itself as proof.
            if (!qa_box_seen || qa_box_object != object) {
                fprintf(stderr, "No focus report: Z%u room %u object %u (got %u, parent %u, "
                                "%u box markers, visual %u)\n",
                        chapter + 1, room_id, object, qa_box_object, z_parent(object),
                        qa_marker_count, qa_visual_object);
                assert(false);
            }
            if (!qa_visual_seen || qa_visual_object != object) {
                fprintf(stderr, "No focused visual: Z%u room %u object %u (got %u)\n",
                        chapter + 1, room_id, object, qa_visual_object);
                assert(false);
            }
            int mx = qa_box_rect[0], my = qa_box_rect[1];
            int mw = qa_box_rect[2], mh = qa_box_rect[3];
            assert(mx == qa_first_marker[0] && my == qa_first_marker[1] &&
                   mw == qa_first_marker[2] && mh == qa_first_marker[3]);
            assert(visual_qa_pixel(mx, my) == focus_gold &&
                   visual_qa_pixel(mx + mw - 1, my) == focus_gold &&
                   visual_qa_pixel(mx, my + mh - 1) == focus_gold &&
                   visual_qa_pixel(mx + mw - 1, my + mh - 1) == focus_gold);
            bool mismatch = mx > qa_visual_rect[0] + 3 || my > qa_visual_rect[1] + 3 ||
                mx + mw < qa_visual_rect[0] + qa_visual_rect[2] - 3 ||
                my + mh < qa_visual_rect[1] + qa_visual_rect[3] - 3 ||
                mw > qa_visual_rect[2] + 6 || mh > qa_visual_rect[3] + 6;
            if (mismatch) {
                fprintf(stderr, "Box mismatch: Z%u room %u object %u box %d,%d %dx%d visual %d,%d %dx%d kind %u\n",
                        chapter + 1, room_id, object, mx, my, mw, mh,
                        qa_visual_rect[0], qa_visual_rect[1], qa_visual_rect[2], qa_visual_rect[3],
                        qa_visual_kind);
                qa_box_mismatch++;
            }
        }
        if (scene_is_visible && !focus_allowlisted(chapter, room_id, object) &&
            !qa_marker_count && !qa_missing[chapter][room_id][object]) {
            char object_name[Z_NAME_MAX];
            story_name(chapter, object, object_name);
            fprintf(stderr, "No scene box: Z%u room %u (%s) object %u (%s)\n",
                    chapter + 1, room_id, room_name, object, object_name);
            qa_missing[chapter][room_id][object] = true;
        }
        if (qa_distinct_markers > 1) {
            char object_name[Z_NAME_MAX];
            story_name(chapter, object, object_name);
            fprintf(stderr, "Two scene boxes: Z%u room %u (%s) object %u (%s): "
                            "%d,%d %dx%d and %d,%d %dx%d\n",
                    chapter + 1, room_id, room_name, object, object_name,
                    qa_first_marker[0], qa_first_marker[1], qa_first_marker[2], qa_first_marker[3],
                    qa_conflicting_marker[0], qa_conflicting_marker[1],
                    qa_conflicting_marker[2], qa_conflicting_marker[3]);
        }
        assert(qa_distinct_markers <= 1);
        qa_distinct_markers = 0;
        if (qa_bad_marker_bounds && !qa_bad_bounds[chapter][room_id][object]) {
            char object_name[Z_NAME_MAX];
            story_name(chapter, object, object_name);
            fprintf(stderr, "Box outside art: Z%u room %u (%s) object %u (%s) box %d,%d %dx%d\n",
                    chapter + 1, room_id, room_name, object, object_name,
                    qa_first_marker[0], qa_first_marker[1], qa_first_marker[2], qa_first_marker[3]);
            qa_bad_bounds[chapter][room_id][object] = true;
        }
    }
}

void audit_dropped_item_box(const Targets *previous_carried) {
    unsigned room_id = z_global(0);
    if (story_dark(chapter)) return;

    Targets targets, carried_now;
    story_targets(chapter, &targets, &carried_now);
    unsigned selected = story_focus_dropped_item(previous_carried, room_id, &targets);
    if (selected >= targets.count) return;

    char room_name[Z_NAME_MAX];
    z_name(room_id, room_name, sizeof(room_name));
    const Color *background = story_scene(chapter, room_name);
    qa_marker_count = qa_bad_marker_bounds = 0;
    qa_box_seen = qa_visual_seen = false;
    qa_box_object = qa_visual_object = 0;
    fill(0, 15, SCREEN_W, 76, RGB(20, 25, 24));
    if (chapter == 2 && room_id == ZORK3_ROYAL_PUZZLE_ROOM) {
        PuzzleMap map = {0};
        draw_puzzle_map(&map, &targets, targets.id[selected]);
    } else {
        draw_room_details(chapter, room_id, background, &targets, targets.id[selected]);
    }
    assert(qa_marker_count > 0);
    assert(qa_bad_marker_bounds == 0);
    assert(qa_box_seen && qa_box_object == targets.id[selected]);
    assert(qa_visual_seen && qa_visual_object == targets.id[selected]);
    int mx = qa_box_rect[0], my = qa_box_rect[1];
    int mw = qa_box_rect[2], mh = qa_box_rect[3];
    assert(mx == qa_first_marker[0] && my == qa_first_marker[1] &&
           mw == qa_first_marker[2] && mh == qa_first_marker[3]);
    assert(mx <= qa_visual_rect[0] + 3 && my <= qa_visual_rect[1] + 3);
    assert(mx + mw >= qa_visual_rect[0] + qa_visual_rect[2] - 3);
    assert(my + mh >= qa_visual_rect[1] + qa_visual_rect[3] - 3);
    assert(mw <= qa_visual_rect[2] + 6 && mh <= qa_visual_rect[3] + 6);
    qa_dropped_item_checks++;
}


void report_scene_audits(void) {
    unsigned missing = 0, outside = 0;
    for (unsigned game = 0; game < QA_CHAPTERS; game++) {
        for (unsigned room = 0; room < 256; room++) {
            for (unsigned object = 1; object < 512; object++) {
                if (qa_missing[game][room][object]) {
                    missing++;
                }
                if (qa_bad_bounds[game][room][object]) {
                    outside++;
                }
            }
        }
    }
    printf("Scene target-box audit: %u states, %u focused targets, %u without a scene-specific box, "
           "%u scene boxes outside the art band, %u boxes reported, %u focused visuals "
           "(%u sprites, %u scene features), %u box mismatches; "
           "every visible target had a visual report and at most one distinct box.\n",
           qa_scene_checks, qa_target_checks, missing, outside, qa_reported,
           qa_visual_reports, qa_sprite_visual_reports, qa_feature_visual_reports, qa_box_mismatch);
    assert(qa_reported > 0); // The correspondence hook must be wired up.
    assert(qa_box_mismatch == 0);
    assert(missing == 0); // Every visible room-screen target has a scene box or is allowlisted.
    printf("Parser target audit: %u visible and carried target appearances had usable parser nouns.\n",
           qa_parser_target_checks);
    printf("Room target visibility audit: %u appearances checked; %u room/object pairs were rejected by examine.\n",
           qa_target_visibility_appearances, qa_hidden_target_rejections);
    assert(qa_hidden_target_rejections == 0);
    printf("All-room parser audit: %u room definitions checked; %u distinct target names accepted by the interpreter.\n",
           qa_room_definition_checks, qa_parser_probe_checks);
    printf("Dropped-item scene boxes checked: %u.\n", qa_dropped_item_checks);
    assert(outside == 0);
}

void audit_all_room_parser_targets(void) {
    enum { HERE = 0 };
    uint16_t saved_here = z_global(HERE);
    bool saved_vertical_routes = qa_profile_vertical_routes;
    if (qa_action_profile_output) qa_profile_vertical_routes = false;
    for (unsigned id = 1; id <= z_object_count(); id++) {
        if (!object_is_room(id)) continue;
        poke_global(HERE, id);
        Targets room, bag;
        story_targets(chapter, &room, &bag);
        audit_parser_targets(&room);
        audit_parser_targets(&bag);
        if (qa_action_profile_output) {
            // Profile every room's initial visible targets, including rooms the
            // winning route never visits. Keep the player object in the synthetic
            // room too, so parent-aware Enter/In/Out gates see a coherent snapshot.
            QAPlayerLocation player_location = qa_place_player_in_room(id);
            for (unsigned i = 0; i < room.count; i++)
                audit_default_action_menu(id, room.id[i], false);
            for (unsigned i = 0; i < bag.count; i++)
                audit_default_action_menu(id, bag.id[i], true);
            qa_restore_player_location(player_location);
        }
        qa_room_definition_checks++;
    }
    poke_global(HERE, saved_here);
    qa_profile_vertical_routes = saved_vertical_routes;
    if (qa_action_profile_output) {
        // The all-room sweep is a baseline snapshot. Clear its dedup marks so
        // the route replay can capture conditional and changed-attribute states.
        memset(qa_action_menu_checked, 0, sizeof(qa_action_menu_checked));
        memset(qa_carried_action_menu_checked, 0, sizeof(qa_carried_action_menu_checked));
    }
}

void audit_offroute_zork2_scenes(void) {
    // The eight floor-window angled rooms and the Murky Room are off the winning route.
    extern const Color art_z2_angled_northeast[], art_z2_murky_room[];
    enum { HERE = 0, WINDOW_PASSAGE = 13, WINDOW_GLOW = 58, LIT = 52 };
    static const unsigned bases[] = {95, 142, 185, 226, 242, 75, 121, 202};
    uint16_t saved_here = z_global(HERE), saved_open = z_global(WINDOW_PASSAGE);
    uint16_t saved_glow = z_global(WINDOW_GLOW), saved_lit = z_global(LIT);
    char room_name[Z_NAME_MAX];
    unsigned previous_glass[sizeof(bases) / sizeof(*bases)] = {0};
    poke_global(LIT, 1);
    for (unsigned state = 0; state < 6; state++) {
        poke_global(WINDOW_PASSAGE, state == 5);
        poke_global(WINDOW_GLOW, state < 5 ? state : 0);
        for (unsigned i = 0; i < sizeof(bases) / sizeof(*bases); i++) {
            poke_global(HERE, bases[i]);
            z_name(bases[i], room_name, sizeof(room_name));
            const Color *art = story_scene(1, room_name);
            if (i < 4) assert(art == art_z2_angled_northeast);
            audit_scene_target_boxes();
            // The floor window's centre pixel follows the story's six brightness states.
            Targets targets, carried;
            story_targets(1, &targets, &carried);
            fill(0, 15, SCREEN_W, 76, 0);
            draw_room_details(1, bases[i], art, &targets, 0);
            unsigned green = (visual_qa_pixel(120, 76) >> 5) & 31;
            assert(green > previous_glass[i]);
            previous_glass[i] = green;
        }
    }
    poke_global(HERE, 237);
    z_name(237, room_name, sizeof(room_name));
    assert(story_scene(1, room_name) == art_z2_murky_room);
    audit_scene_target_boxes();
    poke_global(HERE, saved_here);
    poke_global(WINDOW_PASSAGE, saved_open);
    poke_global(WINDOW_GLOW, saved_glow);
    poke_global(LIT, saved_lit);
    printf("Off-route Zork II scenes checked: 8 window rooms in 6 window states (glow colour asserted) and the Murky Room.\n");
}
