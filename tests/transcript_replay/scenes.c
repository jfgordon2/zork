#include "transcript_replay.h"
#include "story/zork1/ids.h"
#include "story/zork3/ids.h"
#include "story/zork2/ids.h"
#include "scenes.h"
#include "room_art.h"
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wunused-const-variable"
#include "story/zork2/oak_lock_art.h"
#pragma GCC diagnostic pop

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

static void qa_write_focus_pixels(FILE *image) {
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
}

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
    qa_write_focus_pixels(image);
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
    // The Guardians are out of view inside the mirror and too far off in these narrow rooms.
    if (chapter == 2 && (room == 160 || room == 51 || room == 119 || room == 178 || room == 221))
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
    if (chapter_id == 1 && room == 91 && (object == 166 || object == 208 || object == 222))
        return true; // Remote subjects of the demon's commands.
    if (chapter_id == 1 && room == 46 && object == 105)
        return true; // The chasm is outside the Tiny Room view.
    if (chapter_id == 1 && room == 204 && object == 199)
        return true; // The south wall is behind the camera in the viewing-room view.
    if (chapter_id == 1 && room == ZORK2_CRYPT && object == ZORK2_CRYPT_DOOR)
        return true; // The Crypt looks south; its north door is behind the camera.
    if (chapter_id == 2 && (object == ZORK3_WOODEN_WALL || object == ZORK3_MIRROR || object == ZORK3_PANEL_29) &&
        (room == ZORK3_HALLWAY_113 || room == ZORK3_GUARDIANS_SOUTH || room == ZORK3_GUARDIANS_HALL ||
         room == ZORK3_GUARDIANS_NORTH || room == ZORK3_DUNGEON_ENTRANCE) && zork3_hall_view(room) == HALL_CLEAR)
        return true; // The mirror box is to the south, behind the camera.
    if (chapter_id == 2 && object == 152 && (room == 8 || room == 100))
        return true; // The text describes the pair to the south, behind the camera.
    static const struct { uint8_t chapter; uint16_t room, object; } hidden[] = {
        {0, 89, 60}
    };
    for (unsigned i = 0; i < sizeof(hidden) / sizeof(hidden[0]); i++)
        if (hidden[i].chapter == chapter_id && hidden[i].room == room && hidden[i].object == object)
            return true;
    return false;
}

static unsigned qa_box_mismatch;

// The key's shaft must meet the frame-mounted lock on the Dreary side.
static void qa_check_oak_key_anchor(unsigned room, unsigned object) {
    if (chapter != 1 || room != ZORK2_DREARY_ROOM || object != ZORK2_RUSTY_IRON_KEY ||
        z_parent(object) != ZORK2_KEYHOLE_108) return;
    assert(qa_visual_seen && qa_visual_kind == 0);
    assert(qa_visual_rect[0] < 102 && qa_visual_rect[0] + qa_visual_rect[2] >= 102);
    assert(qa_visual_rect[1] <= 55 && qa_visual_rect[1] + qa_visual_rect[3] >= 55);
}

static void qa_check_jewel_cage_anchor(unsigned room, unsigned object) {
    if (chapter != 2 || (room != ZORK3_JEWEL_PRESENT && room != ZORK3_JEWEL_947) ||
        object != ZORK3_STEEL_CAGE) return;
    // The finished cage extends from the left bars through the right base.
    assert(qa_box_seen && qa_box_rect[0] <= 75 && qa_box_rect[0] + qa_box_rect[2] >= 188);
    assert(qa_box_rect[1] <= 17 && qa_box_rect[1] + qa_box_rect[3] >= 89);
}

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
        qa_check_jewel_cage_anchor(room_id, object);
        qa_check_oak_key_anchor(room_id, object);
        if (chapter == 0 && room_id == ZORK1_EAST_WEST_PASSAGE && object == ZORK1_STAIRS) {
            assert(qa_box_rect[0] >= 60 && qa_box_rect[0] <= 63);
            assert(qa_box_rect[1] >= 28 && qa_box_rect[1] <= 32);
            assert(qa_box_rect[0] + qa_box_rect[2] <= 86);
        }
        if (chapter == 0 && room_id == ZORK1_LOUD_ROOM && object == ZORK1_STAIRS) {
            // The flight climbs from the floor at the left to its top step at the right.
            assert(qa_box_rect[0] >= 165 && qa_box_rect[0] + qa_box_rect[2] <= 228);
            assert(qa_box_rect[1] >= 29 && qa_box_rect[1] + qa_box_rect[3] <= 80);
        }
        if (chapter == 0 && room_id == ZORK1_ENGRAVINGS_CAVE && object == ZORK1_WALL_WITH_ENGRAVINGS) {
            assert(qa_box_rect[0] >= 49 && qa_box_rect[0] + qa_box_rect[2] <= 196);
            assert(qa_box_rect[1] >= 33 && qa_box_rect[1] + qa_box_rect[3] <= 72);
        }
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
        draw_puzzle_map(&map, &targets, targets.id[selected], true);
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

static void audit_lantern_room_floor_focus(void) {
    // Place one portable item in each room to check its rendered focus and floor contact.
    static const struct { unsigned room; int x, y; } rooms[] = {
        {ZORK1_ROUND_ROOM, 168, 85}, {ZORK1_EAST_WEST_PASSAGE, 161, 86},
        {ZORK1_NORTH_SOUTH_PASSAGE, 152, 87}, {ZORK1_NARROW_PASSAGE, 153, 87},
        {ZORK1_LOUD_ROOM, 149, 85}, {ZORK1_ENGRAVINGS_CAVE, 174, 87},
    };
    unsigned address = (((unsigned)story[0x0A] << 8) | story[0x0B]) + 62u +
                       9u * (ZORK1_SWORD - 1u) + 4u;
    assert(address < z_dynamic_size());
    uint8_t *parent = (uint8_t *)z_dynamic() + address, saved_parent = *parent;
    uint16_t saved_here = z_global(0);
    Targets targets = {.id = {ZORK1_SWORD}, .count = 1};
    for (unsigned i = 0; i < sizeof(rooms) / sizeof(rooms[0]); i++) {
        char name[Z_NAME_MAX];
        *parent = rooms[i].room;
        poke_global(0, rooms[i].room);
        z_name(rooms[i].room, name, sizeof(name));
        const Color *background = story_scene(0, name);
        assert(background);
        qa_box_seen = qa_visual_seen = false;
        scene_rows(15, background + 10 * SCREEN_W, 76);
        draw_room_details(0, rooms[i].room, background, &targets, ZORK1_SWORD);
        assert(qa_box_seen && qa_box_object == ZORK1_SWORD);
        assert(qa_visual_seen && qa_visual_object == ZORK1_SWORD && qa_visual_kind == 0);
        if (qa_visual_rect[0] + qa_visual_rect[2] / 2 != rooms[i].x ||
            qa_visual_rect[1] + qa_visual_rect[3] != rooms[i].y)
            fprintf(stderr, "Lantern floor room %u: item %d,%d %dx%d, expected contact %d,%d\n",
                    rooms[i].room, qa_visual_rect[0], qa_visual_rect[1], qa_visual_rect[2],
                    qa_visual_rect[3], rooms[i].x, rooms[i].y);
        assert(qa_visual_rect[0] + qa_visual_rect[2] / 2 == rooms[i].x);
        assert(qa_visual_rect[1] + qa_visual_rect[3] == rooms[i].y);
        assert(qa_box_rect[0] <= qa_visual_rect[0] && qa_box_rect[1] <= qa_visual_rect[1]);
        assert(qa_box_rect[0] + qa_box_rect[2] >= qa_visual_rect[0] + qa_visual_rect[2]);
        assert(qa_box_rect[1] + qa_box_rect[3] >= qa_visual_rect[1] + qa_visual_rect[3]);
        Color gold = RGB(249, 192, 93);
        assert(visual_qa_pixel(qa_box_rect[0], qa_box_rect[1]) == gold);
        assert(visual_qa_pixel(qa_box_rect[0] + qa_box_rect[2] - 1,
                               qa_box_rect[1] + qa_box_rect[3] - 1) == gold);
        const char *directory = getenv("ZORK_LANTERN_FOCUS_DIR");
        if (directory && *directory) {
            char path[1024];
            int length = snprintf(path, sizeof(path), "%s/room-%u.ppm", directory, rooms[i].room);
            assert(length > 0 && (size_t)length < sizeof(path));
            FILE *image = fopen(path, "wb");
            assert(image);
            qa_write_focus_pixels(image);
            assert(!fclose(image));
        }
    }
    *parent = saved_parent;
    poke_global(0, saved_here);
    printf("Lantern room focus audit: all six backgrounds checked with a floor item.\n");
}

// Optional visual review export. The asset list contains one scene symbol per line.
// Story memory is restored after each synthetic state and before returning to replay.
static void export_recent_focus_frames(void) {
    const char *list_path = getenv("ZORK_RECENT_FOCUS_ASSETS");
    const char *directory = getenv("ZORK_RECENT_FOCUS_DIR");
    if (!list_path || !directory) return;
    static const struct { const char *name; const Color *art; } scenes[] = {
#define SCENE_ART(name) {#name, art_##name},
#include "scenes.def"
#undef SCENE_ART
    };
    char names[128][96];
    unsigned name_count = 0;
    FILE *list = fopen(list_path, "r");
    assert(list);
    while (name_count < 128 && fgets(names[name_count], sizeof(names[0]), list)) {
        names[name_count][strcspn(names[name_count], "\r\n")] = 0;
        if (*names[name_count]) name_count++;
    }
    assert(!fclose(list));
    char path[1024];
    int length = snprintf(path, sizeof(path), "%s/z%u.tsv", directory, chapter + 1);
    assert(length > 0 && (size_t)length < sizeof(path));
    FILE *manifest = fopen(path, "w");
    assert(manifest);
    fputs("chapter\troom\troom_name\tstate\tscene\tobject\ttarget\tbox_x\tbox_y\tbox_w\tbox_h\tvisual_x\tvisual_y\tvisual_w\tvisual_h\tkind\tstatus\tfile\n", manifest);
    length = snprintf(path, sizeof(path), "%s/z%u-scenes.tsv", directory, chapter + 1);
    assert(length > 0 && (size_t)length < sizeof(path));
    FILE *scene_manifest = fopen(path, "w");
    assert(scene_manifest);
    fputs("chapter\troom\troom_name\tstate\tscene\ttargets\n", scene_manifest);
    unsigned memory_size = z_dynamic_size();
    uint8_t *memory = (uint8_t *)z_dynamic(), *saved = malloc(memory_size);
    assert(saved);
    memcpy(saved, memory, memory_size);
    for (unsigned room = 1; room <= z_object_count(); room++) {
        if (!object_is_room(room)) continue;
        unsigned states = 1;
        if (chapter == 0 && room == ZORK1_LIVING_ROOM) states = 6;
        if (chapter == 0 && room == ZORK1_CYCLOPS_ROOM) states = 3;
        if (chapter == 1 && room == ZORK2_CRYPT_ANTEROOM) states = 2;
        if (chapter == 1 && (room == ZORK2_TINY_ROOM || room == ZORK2_DREARY_ROOM)) states = 4;
        if (chapter == 2 && (room == ZORK3_MUSEUM_ENTRANCE || room == ZORK3_MUSEUM_ENTRANCE_ALT ||
            room == ZORK3_MUSEUM_ENTRANCE_PRESENT || room == ZORK3_TECHNOLOGY_PAST ||
            room == ZORK3_TECHNOLOGY_947 || room == ZORK3_TECHNOLOGY_PRESENT ||
            room == ZORK3_JEWEL_PAST || room == ZORK3_JEWEL_947 || room == ZORK3_JEWEL_PRESENT)) states = 4;
        if (chapter == 2 && room == ZORK3_GREAT_DOOR) states = 2;
        for (unsigned state = 0; state < states; state++) {
            memcpy(memory, saved, memory_size);
            poke_global(chapters[chapter].lit_global, 1);
            poke_global(0, room);
            qa_place_player_in_room(room);
            unsigned attrs[2] = {0, 0}, objects[2] = {0, 0}, count = 0;
            if (chapter == 0 && room == ZORK1_LIVING_ROOM) {
                poke_global(ZORK1_CYCLOPS_FLED, state / 3);
                objects[0] = objects[1] = ZORK1_TRAP_DOOR;
                attrs[0] = ZORK1_ATTR_INVISIBLE; attrs[1] = ATTR_OPEN; count = 2;
            } else if (chapter == 0 && room == ZORK1_CYCLOPS_ROOM) {
                poke_global(ZORK1_CYCLOPS_FLED, state == 2);
                poke_global(ZORK1_CYCLOPS_PASSABLE, state != 0);
            } else if (chapter == 1 && room == ZORK2_CRYPT_ANTEROOM) {
                objects[0] = ZORK2_CRYPT_DOOR; attrs[0] = ATTR_OPEN; count = 1;
            } else if (chapter == 1 && states == 4) {
                objects[0] = ZORK2_OAK_DOOR; attrs[0] = ATTR_OPEN;
                objects[1] = room == ZORK2_TINY_ROOM ? ZORK2_METAL_LID_112 : ZORK2_METAL_LID_109;
                attrs[1] = ATTR_OPEN; count = 2;
            } else if (chapter == 2 && states == 4) {
                objects[0] = ZORK3_STONE_DOOR; attrs[0] = ATTR_OPEN;
                objects[1] = ZORK3_WOODEN_DOOR_82; attrs[1] = ATTR_OPEN; count = 2;
            } else if (chapter == 2 && room == ZORK3_GREAT_DOOR) {
                poke_global(ZORK3_EARTHQUAKE_DONE, state);
            }
            for (unsigned i = 0; i < count; i++) {
                unsigned address = (((unsigned)story[0x0A] << 8) | story[0x0B]) + 62u + 9u * (objects[i] - 1u);
                assert(address + 4 <= memory_size);
                uint8_t mask = (uint8_t)(0x80u >> (attrs[i] & 7u));
                uint8_t *byte = memory + address + (attrs[i] >> 3);
                bool set = chapter == 0 ? (state % 3 == (i == 0 ? 0u : 2u)) : ((state >> i) & 1u);
                if (set) *byte |= mask; else *byte &= (uint8_t)~mask;
            }
            // Story routines reveal the cleft after the earthquake and remove
            // the fleeing Cyclops from the set of visible targets.
            if ((chapter == 2 && (room == ZORK3_GREAT_DOOR || room == ZORK3_MUSEUM_ENTRANCE_PRESENT)) ||
                (chapter == 0 && room == ZORK1_CYCLOPS_ROOM)) {
                unsigned object = chapter == 2 ? ZORK3_CLEFT : ZORK1_CYCLOPS;
                unsigned invisible = chapter == 2 ? ZORK3_ATTR_INVISIBLE : ZORK1_ATTR_INVISIBLE;
                unsigned address = (((unsigned)story[0x0A] << 8) | story[0x0B]) + 62u + 9u * (object - 1u);
                uint8_t *byte = memory + address + (invisible >> 3);
                uint8_t mask = (uint8_t)(0x80u >> (invisible & 7u));
                bool hidden = chapter == 0 ? state == 2 : room == ZORK3_GREAT_DOOR && state == 0;
                if (hidden) *byte |= mask; else *byte &= (uint8_t)~mask;
                if (chapter == 2 && room == ZORK3_MUSEUM_ENTRANCE_PRESENT)
                    poke_global(ZORK3_EARTHQUAKE_DONE, 1);
            }
            char room_name[Z_NAME_MAX];
            z_name(room, room_name, sizeof(room_name));
            const Color *art = story_scene(chapter, room_name);
            const char *scene = NULL;
            for (unsigned i = 0; i < sizeof(scenes) / sizeof(*scenes) && !scene; i++) {
                if (scenes[i].art != art) continue;
                for (unsigned j = 0; j < name_count; j++)
                    if (!strcmp(scenes[i].name, names[j])) { scene = scenes[i].name; break; }
            }
            if (!scene) continue;
            Targets targets, bag;
            story_targets(chapter, &targets, &bag);
            fprintf(scene_manifest, "%u\t%u\t%s\t%u\t%s\t%u\n", chapter + 1, room, room_name,
                    state, scene, targets.count);
            for (unsigned i = 0; i < targets.count; i++) {
                unsigned object = targets.id[i];
                qa_box_seen = qa_visual_seen = false;
                memset(qa_box_rect, 0, sizeof(qa_box_rect));
                memset(qa_visual_rect, 0, sizeof(qa_visual_rect));
                assert(visual_qa_render_focus_frame(chapter, room, object));
                qa_check_jewel_cage_anchor(room, object);
                qa_check_oak_key_anchor(room, object);
                if (chapter == 1 && ((room == ZORK2_TINY_ROOM && object == ZORK2_KEYHOLE_130) ||
                    (room == ZORK2_DREARY_ROOM && object == ZORK2_KEYHOLE_108))) {
                    int x = room == ZORK2_TINY_ROOM ? 137 : 102;
                    int y = 55;
                    // Opening the cover exposes the same fixed backplate.
                    Color expected = (state & 2) ? oak_plate_pixels[22] : oak_lid_pixels[22];
                    assert(visual_qa_pixel(x, y) == (expected & 0x7fff));
                }
                int x = qa_box_rect[0], y = qa_box_rect[1], w = qa_box_rect[2], h = qa_box_rect[3];
                bool reported = qa_box_seen && qa_visual_seen && qa_box_object == object && qa_visual_object == object;
                bool bounds = reported && x >= 0 && y >= 15 && w > 0 && h > 0 && x + w <= SCREEN_W && y + h <= 91;
                bool matches = bounds && x <= qa_visual_rect[0] + 3 && y <= qa_visual_rect[1] + 3 &&
                    x + w >= qa_visual_rect[0] + qa_visual_rect[2] - 3 &&
                    y + h >= qa_visual_rect[1] + qa_visual_rect[3] - 3 &&
                    w <= qa_visual_rect[2] + 6 && h <= qa_visual_rect[3] + 6;
                Color gold = RGB(249, 192, 93);
                bool gold_corners = bounds && visual_qa_pixel(x, y) == gold &&
                    visual_qa_pixel(x + w - 1, y) == gold && visual_qa_pixel(x, y + h - 1) == gold &&
                    visual_qa_pixel(x + w - 1, y + h - 1) == gold;
                const char *status = !reported ? "missing" : !matches || !gold_corners ? "mismatch" : "pass";
                char target[Z_NAME_MAX], file[96];
                story_name(chapter, object, target);
                snprintf(file, sizeof(file), "z%u-r%03u-s%u-o%03u.ppm", chapter + 1, room, state, object);
                length = snprintf(path, sizeof(path), "%s/%s", directory, file);
                assert(length > 0 && (size_t)length < sizeof(path));
                FILE *image = fopen(path, "wb");
                assert(image);
                qa_write_focus_pixels(image);
                assert(!fclose(image));
                fprintf(manifest, "%u\t%u\t%s\t%u\t%s\t%u\t%s\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%u\t%s\t%s\n",
                        chapter + 1, room, room_name, state, scene, object, target,
                        qa_box_rect[0], qa_box_rect[1], qa_box_rect[2], qa_box_rect[3],
                        qa_visual_rect[0], qa_visual_rect[1], qa_visual_rect[2], qa_visual_rect[3],
                        qa_visual_kind, status, file);
            }
        }
    }
    memcpy(memory, saved, memory_size);
    free(saved);
    assert(!fclose(manifest));
    assert(!fclose(scene_manifest));
}

void audit_all_room_parser_targets(void) {
    export_recent_focus_frames();
    if (chapter == 0) audit_lantern_room_floor_focus();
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
