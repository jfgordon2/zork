// Runs every suite, or one of the gallery, map, golden-trace or memory-audit modes.

#include "button_replay.h"
#include "story/zork3/ids.h"

int main(int argc, char **argv) {
    if (argc == 4) {
        run_gallery(argv[1], argv[2], argv[3]);
        return 0;
    }
    if (argc == 3 && !strcmp(argv[1], "--map-dump")) {
        run_map_dump(argv[2]);
        return 0;
    }
    if ((argc == 2 || argc == 3) && !strcmp(argv[1], "--map-bench")) {
        run_map_bench(argc == 3 ? argv[2] : NULL);
        return 0;
    }
    if (argc == 6 && !strcmp(argv[1], "--menu-route")) {
        write_menu_route((unsigned)atoi(argv[2]), (unsigned)atoi(argv[3]), argv[4], argv[5]);
        return 0;
    }
    if (argc == 3 && !strcmp(argv[1], "--golden-trace")) {
        run_golden_trace(argv[2]);
        return 0;
    }
#ifdef Z_MEMORY_AUDIT
    if (argc == 2 && !strcmp(argv[1], "--memory-audit")) {
        run_memory_audit();
        return 0;
    }
#endif
    require(argc == 1, "expected optional gallery plan, Examine report, and action report paths");
    run_route(0, "tests/fixtures/zork1-button-route.tsv", 7, 244, 350, NULL, stdout);
    run_route(1, "tests/fixtures/zork2-button-route.tsv", 4372, 230, 400, NULL, stdout);
    run_route(2, "tests/fixtures/zork3-button-route.tsv", 15, ZORK3_TREASURY, 7, NULL, stdout);
    run_route(0, "tests/fixtures/zork1-alternate-button-route.tsv", 7, 244, 350,
              "unlock grating with skeleton key", stdout);
    run_route(1, "tests/fixtures/zork2-alternate-button-route.tsv", 4372, 230, 400,
              "kick dragon", stdout);
    run_route(2, "tests/fixtures/zork3-alternate-button-route.tsv", 15, ZORK3_TREASURY, 7,
              "drink from vial", stdout);
    // Written by --menu-route from the routes above: no Enter command at all.
    run_route(0, "tests/fixtures/zork1-menu-route.tsv", 7, 244, 350, NULL, stdout);
    run_route(1, "tests/fixtures/zork2-menu-route.tsv", 4372, 230, 400, NULL, stdout);
    run_route(2, "tests/fixtures/zork3-menu-route.tsv", 15, ZORK3_TREASURY, 7, NULL, stdout);
    check_opening_credits();
    check_room_action_filter();
    check_state_refusals_hidden();
    check_earthquake_hazard();
    check_dead_ends();
    check_out_of_reach();
    check_boat_inside_itself();
    check_vehicle_focus_first();
    check_lost_titles();
    check_grating_route();
    check_light_aware_guidance();
    check_fluoresce_route_guidance();
    check_dark_stretch_before_entry();
    check_hades_route_guidance();
    check_reservoir_route_guidance();
    check_maintenance_flood_guidance();
    check_underwater_route_guidance();
    check_route_hazard_restrictions();
    check_scene_transitions();
    check_moving_art();
    check_safe_blast();
    check_collapse_guidance_and_banker_escort();
    check_guardian_revival();
    check_unfinished_jewel_room_pedestal();
    check_guardian_route_guidance();
    check_other_conditional_passages();
    check_workshop_cerberus_and_marble_routes();
    check_menhir_and_revealed_stairs_guidance();
    check_scenic_vista_return_guidance();
    check_cyclops_offerings();
    check_cyclops_stair_guidance();
    check_zscii_decoding();
    check_tour_guidebook_text();
    check_cyclops_clue_visibility();
    check_learned_spells();
    check_riddle_retry();
    check_puzzle_wall();
    check_boat_launch();
    check_white_cliffs_footpaths();
    check_temporary_map_passages();
    check_place_mat_actions();
    check_oak_door_key();
    check_holder_contents_drawn();
    check_cake_flask_reading();
    check_once_typed_actions();
    check_bulk_story_commands();
    check_failed_story_turn_recovery();
    check_missing_object_replies();
    check_lost_run_saves();
    check_bat_routes();
    check_well_bucket();
    check_vessel_pours();
    check_aquarium_sphere();
    check_beam_entry();
    check_mirror_rotation();
    check_hint_word_fingerprints();
    check_story_restart_resets_port_state();
    check_audio_settings();
    check_carrying_capacity_setting();
    check_header_compass_triangles();
    check_typed_travel_forms();
    check_compass_aliases();
    check_lake_return_paths();
    check_default_route_guidance();
    check_longer_lantern_life();
    check_scene_music();
    check_loud_room_audio();
    check_story_audio();
    check_pause_restore_continues();
    check_saved_route_destination();
    check_save_replacement_confirm();
    check_pause_restore_root_frame();
    check_command_keyboard();
    check_six_word_command();
    check_world_graph_capture();
    check_world_view();
    check_map_vertical_navigation();
    check_one_way_map_above();
    check_dome_rope_guidance();
    check_altar_descent_guidance();
    check_ghost_altar_guidance();
    check_engraving_door_guidance();
    check_dungeon_entrance_guidance();
    check_museum_doors_by_era();
    check_low_room_and_crypt_guidance();
    check_squeeze_bank_and_arch_routes();
    check_mirror_volcano_and_cage_routes();
    check_great_door_cleft_guidance();
    check_cliff_climb_and_map();
    check_prison_door_and_rotation_guidance();
    check_map_unvisited_vertical();
    check_map_frontier_route();
    check_map_static_vertical_return();
    check_map_one_way_vertical();
    check_map_white_cliffs_labels();
    check_distinct_map_labels();
    check_gameplay_room_labels();
    check_royal_puzzle_world_map();
    check_maze_map_labels_and_exits();
    check_zork1_loopback_paths();
    check_zork1_maze_descents();
    check_carousel_map_spokes();
    check_path_labels();
    check_path_blockers();
    check_path_refusals();
    check_window_map_routes();
    check_map_areas_stay_apart();
    check_shared_layer_routes();
    check_room_interaction();
    check_new_controls();
    check_pinned_room_description();
    check_light_reveals_room_description();
    check_story_log_pagination();
    check_long_story_log_entry();
    check_last_response_paging();
    check_story_text_hangs_verse();
    check_path_legend_colors();
    check_push_headings();
    check_named_replies_and_more();
    check_direct_object_globals();
    check_more_actions_fit();
    check_characters_focus_first();
    check_container_icons();
    check_varied_icons();
    check_zork3_refusals();
    check_focus_hint_dims();
    check_say_matches_command_buttons();
    check_chapter_difficulty_rows();
    check_header_origins();
    check_say_keyboard();
    check_menu_sentence_titles();
    check_content_clipping();
    check_last_seen_map_items();
    check_crowded_contents();
    check_layout_pixels();
    check_jewel_cage_pixels();
    check_verified_primary_menu();
    check_prepared_menus();
    check_menu_previews();
    check_filter_finishes_while_picker_open();
    check_vertical_route_capacity();
    check_refused_stairs();
    check_puzzle_ladder();
    check_dpad_repeat_across_screen();
    check_full_hint_guides();
    check_context_ship_visibility();
    check_cross_room_next_steps();
    check_next_steps_room_first();
    check_thief_steps();
    check_river_next_steps();
    check_one_time_steps();
    check_guide_puzzle_solution();
    check_light_meters();
    check_longer_light_sources();
    check_gentler_thief();
    check_keep_belongings();
    check_hint_nudges();
    check_next_steps_spirit();
    check_objectives_tracker();
    check_objective_stages();
    check_objective_gaps();
    check_objective_notes();
    check_curtain_trip_log();
    check_ride_next_steps();
    check_guide_next_steps();
    check_pause_from_room_menus();
    check_interaction_consistency();
    require(!footer_overflowed, "a footer needed more than the screen width");
    check_achievement_routes();
    check_achievement_reveals();
    check_achievement_alternatives();
    check_achievement_wrong_moves();
    check_achievement_persistence();
    check_trilogy_achievements();
    unsigned confirmed = 0;
    for (unsigned id = 0; id < AWARD_COUNT; id++) {
        if (award_coverage[id]) confirmed++;
        else printf("Missing achievement coverage: Zork %u / %s\n",
                    id / AWARDS_PER_CHAPTER + 1, awards[id].name);
    }
    printf("Achievement coverage: %u/%u\n", confirmed, AWARD_COUNT);
    require(confirmed == AWARD_COUNT, "some achievement triggers were not exercised");
    return 0;
}
