#ifndef BUTTON_REPLAY_H
#define BUTTON_REPLAY_H

// The button replay test drives the cartridge's input handlers without starting
// its hardware loop. trilogy.c is built on its own (as build/trilogy-qa.o), and
// trilogy_internal.h shares its state and steps with the test. harness.c holds
// the helpers every suite uses; each other file is one suite, and main.c runs them.
#include "achievements.h"
#include "audio.h"
#include "difficulty.h"
#include "hints.h"
#include "interaction.h"
#include "iwram.h"
#include "room_visuals.h"
#include "save.h"
#include "story/zork1/rules.h"
#include "story/zork2/rules.h"
#include "story/zork3/rules.h"
#include "story_pages.h"
#include "transcript.h"
#include "transcript_codec.h"
#include "travel_rules.h"
#include "trilogy_internal.h"
#include "ui/achievements_view.h"
#include "ui/hints_view.h"
#include "ui/map_view.h"
#include "route_guidance.h"
#include "ui/pause_menu.h"
#include "ui/paths.h"
#include "ui/pickers.h"
#include "ui/room_view.h"
#include "ui/route_warnings.h"
#include "ui/settings.h"
#include "ui/theme.h"
#include "ui/ui_state.h"
#include "ui/widgets.h"
#include "visual_state.h"
#include "qa_hooks.h"
#include "timers.h"
#include "world_map.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

enum { FNV_OFFSET = 2166136261u };
typedef struct {
    unsigned room;
    const char *command, *context, *current_step, *next_step;
} ReplayHintCheckpoint;

// Shared replay state, in harness.c.
extern const char *fixture;
extern unsigned fixture_line;
extern bool award_coverage[AWARD_COUNT];
extern unsigned rendered_box_object, rendered_box_position;
extern unsigned rendered_box_width, rendered_box_height;
extern FILE *golden;
extern uint32_t golden_taps;
extern const ReplayHintCheckpoint replay_hint_checkpoints[];

// harness.c
bool footer_key_color(uint16_t key, Color color);
_Noreturn void fail(const char *message);
void require(bool condition, const char *message);
bool frame_has_label(int x, int y, const char *text, Color color);
bool footer_has(const char *text, Color color);
bool frame_shows_hint_question(const char *question);
void visual_qa_abort(void);
void visual_qa_marker(int x, int y, int width, int height);
void visual_qa_focused_box(unsigned object, int x, int y, int width, int height);
void visual_qa_focused_visual(unsigned object, int kind, int x, int y, int width, int height);
uint32_t fnv1a(uint32_t hash, const void *data, size_t size);
uint32_t golden_frame(void);
void finish_turn(void);
void tap_button(char code);
// When set, tap_button appends each button code here (the menu route writer).
extern char *tap_record;
extern size_t tap_record_len, tap_record_cap;
void start_story(unsigned game, unsigned seed);
bool has_recorded_transfer(unsigned from, unsigned to);
void expect_screen(Screen expected);
void continue_past_dead_end(void);
void read_death_reply(void);
void stage_object(unsigned object, unsigned destination);
void stage_global(unsigned number, uint16_t value);
void stage_attribute(unsigned object, unsigned attribute, bool set);
void require_row_skipped(unsigned row, unsigned count);
void select_row(unsigned row);
void browse_rows(void);
void open_room_actions(void);
void room_option(const char *name);
void walk_to(unsigned direction, unsigned destination);
void look_around(void);
void open_target(unsigned target);
void restore_checkpoint(unsigned game, const char *save);
void choose_action(const char *verb, const char *argument);
void choose_verb(const char *verb);
void choose_group(ActionGroup group);
void open_bag_item(const char *name);
void finish_command(const char *expected);
void choose_argument(const char *name);
void focus_command_letter(unsigned letter);
void append_picker_word(const char *word);
void read_cyclops_clue(void);
void enter_gallery_room(unsigned game, const char *save, unsigned start_room,
                               unsigned room, const char *step);
void set_fixture_parent(uint8_t *dynamic, unsigned object, unsigned parent);
void open_pause_row(unsigned row);
// Fixtures share save memory, so Save game may ask to replace another fixture's save.
void accept_save_replacement(void);
void award_command(const char *command);
// Called after each command replay_route_commands submits, when set.
extern void (*route_command_check)(const char *command);
void replay_route_commands(unsigned game, const char *route, unsigned seed, const char *stop,
                                  unsigned occurrence);

// menu_routes.c
void write_menu_route(unsigned game, unsigned seed, const char *source, const char *output);

// routes.c
void run_route(unsigned game, const char *route, unsigned seed,
                      unsigned final_room, unsigned final_score,
                      const char *alternate_command, FILE *summary);
void check_white_cliffs_footpaths(void);
void check_bat_routes(void);
void check_grating_route(void);
void check_light_aware_guidance(void);
void check_fluoresce_route_guidance(void);
void check_dark_stretch_before_entry(void);
void check_hades_route_guidance(void);
void check_reservoir_route_guidance(void);
void check_maintenance_flood_guidance(void);
void check_underwater_route_guidance(void);
void check_route_hazard_restrictions(void);
void check_scene_transitions(void);
void check_moving_art(void);
void check_safe_blast(void);
void check_collapse_guidance_and_banker_escort(void);
void check_guardian_route_guidance(void);
void check_other_conditional_passages(void);
void check_workshop_cerberus_and_marble_routes(void);
void check_scenic_vista_return_guidance(void);
void check_cyclops_stair_guidance(void);
void check_great_door_cleft_guidance(void);
void check_prison_door_and_rotation_guidance(void);
void check_dome_rope_guidance(void);
void check_altar_descent_guidance(void);
void check_ghost_altar_guidance(void);
void check_engraving_door_guidance(void);
void check_dungeon_entrance_guidance(void);
void check_museum_doors_by_era(void);
void check_low_room_and_crypt_guidance(void);
void check_squeeze_bank_and_arch_routes(void);
void check_mirror_volcano_and_cage_routes(void);
void check_menhir_and_revealed_stairs_guidance(void);
void check_header_compass_triangles(void);
void check_typed_travel_forms(void);
void check_compass_aliases(void);
void check_lake_return_paths(void);
void check_default_route_guidance(void);
void check_vertical_route_capacity(void);
void check_refused_stairs(void);
void check_puzzle_ladder(void);
void run_golden_trace(const char *path);
#ifdef Z_MEMORY_AUDIT
void run_memory_audit(void);
#endif

// map.c
void check_temporary_map_passages(void);
void check_world_view(void);
void check_map_vertical_navigation(void);
void check_map_unvisited_vertical(void);
void check_map_frontier_route(void);
void check_map_static_vertical_return(void);
void check_cliff_climb_and_map(void);
void check_one_way_map_above(void);
void check_royal_puzzle_world_map(void);
void check_zork1_maze_descents(void);
void check_zork1_loopback_paths(void);
void check_maze_map_labels_and_exits(void);
void check_carousel_map_spokes(void);
void check_map_areas_stay_apart(void);
void check_path_labels(void);
void check_path_blockers(void);
void check_path_refusals(void);
void check_window_map_routes(void);
void check_shared_layer_routes(void);
void check_world_graph_capture(void);
void check_last_seen_map_items(void);
void check_map_one_way_vertical(void);
void check_map_white_cliffs_labels(void);
void check_distinct_map_labels(void);
void check_gameplay_room_labels(void);
void run_map_dump(const char *dir);
void run_map_bench(const char *save_dir);

// puzzles.c
void check_zscii_decoding(void);
void check_tour_guidebook_text(void);
void check_cyclops_clue_visibility(void);
void check_learned_spells(void);
void check_place_mat_actions(void);
void check_oak_door_key(void);
void check_holder_contents_drawn(void);
void check_cake_flask_reading(void);
void check_once_typed_actions(void);
void check_bulk_story_commands(void);
void check_boat_launch(void);
void check_well_bucket(void);
void check_vessel_pours(void);
void check_aquarium_sphere(void);
void check_beam_entry(void);
void check_mirror_rotation(void);
void check_guardian_revival(void);
void check_unfinished_jewel_room_pedestal(void);
void check_cyclops_offerings(void);
void check_riddle_retry(void);
void check_puzzle_wall(void);
void check_puzzle_restore(void);
void check_carrying_capacity_setting(void);
void check_longer_lantern_life(void);
void check_interaction_consistency(void);
void check_opening_credits(void);
void check_room_action_filter(void);
void check_state_refusals_hidden(void);
void check_earthquake_hazard(void);
void check_dead_ends(void);
void check_out_of_reach(void);
void check_boat_inside_itself(void);
void check_vehicle_focus_first(void);
void check_lost_titles(void);
void check_light_meters(void);
void check_longer_light_sources(void);
void check_gentler_thief(void);
void check_keep_belongings(void);

// saves.c
void check_failed_story_turn_recovery(void);
void check_missing_object_replies(void);
void check_lost_run_saves(void);
void check_pause_restore_continues(void);
void check_saved_route_destination(void);
void check_save_replacement_confirm(void);
void check_pause_restore_root_frame(void);
void check_story_restart_resets_port_state(void);
void check_pause_from_room_menus(void);

// hints.c
bool check_next_step_candidates(void);
void check_full_hint_guides(void);
void check_context_ship_visibility(void);
void check_replay_hint(const ReplayHintCheckpoint *checkpoint, bool before);
void check_cross_room_next_steps(void);
void check_hint_word_fingerprints(void);
void check_next_steps_room_first(void);
void check_thief_steps(void);
void check_river_next_steps(void);
void check_one_time_steps(void);
void check_guide_puzzle_solution(void);
void check_hint_nudges(void);
void check_next_steps_spirit(void);
void check_objectives_tracker(void);
void check_objective_stages(void);
void check_objective_gaps(void);
void check_objective_notes(void);
void check_curtain_trip_log(void);

// ride_steps.c
void check_ride_next_steps(void);

// guide_steps.c
void check_guide_next_steps(void);

// layout.c
void check_room_interaction(void);
void check_new_controls(void);
void check_pinned_room_description(void);
void check_light_reveals_room_description(void);
void check_story_log_pagination(void);
void check_long_story_log_entry(void);
void check_last_response_paging(void);
void check_story_text_hangs_verse(void);
void check_path_legend_colors(void);
void check_push_headings(void);
void check_named_replies_and_more(void);
void check_direct_object_globals(void);
void check_more_actions_fit(void);
void check_characters_focus_first(void);
void check_container_icons(void);
void check_varied_icons(void);
void check_zork3_refusals(void);
void check_focus_hint_dims(void);
void check_say_matches_command_buttons(void);
void check_chapter_difficulty_rows(void);
void check_header_origins(void);
void check_say_keyboard(void);
void check_menu_sentence_titles(void);
void check_six_word_command(void);
void check_command_keyboard(void);
void check_content_clipping(void);
void check_crowded_contents(void);
void check_layout_pixels(void);
void check_jewel_cage_pixels(void);
void check_verified_primary_menu(void);
void check_prepared_menus(void);
void check_menu_previews(void);
void check_filter_finishes_while_picker_open(void);
void check_dpad_repeat_across_screen(void);

// audio.c
void check_audio_settings(void);
void check_scene_music(void);
void check_loud_room_audio(void);
void check_story_audio(void);

// achievements.c
void check_achievement_routes(void);
void check_achievement_alternatives(void);
void check_achievement_wrong_moves(void);
void check_achievement_reveals(void);
void check_achievement_persistence(void);
void check_trilogy_achievements(void);

// gallery.c
void run_gallery(const char *plan, const char *examine_path, const char *action_path);

#endif
