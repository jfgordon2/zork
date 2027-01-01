// The explored-rooms map: its layout, labels, vertical exits and the routes it offers.

#include "button_replay.h"
#include "story/zork1/ids.h"
#include "story/zork2/ids.h"
#include "story/zork3/ids.h"
#include "story/screens.h"

void check_temporary_map_passages(void) {
    fixture = "solid and immaterial rainbow guidance";
    restore_checkpoint(0, "qa/mgba-room-gallery/route-data/zork-i-mine-audit/rainbow-solid.sav");
    require(here.room_object == ZORK1_RAINBOW_END, "expected End of Rainbow");
    send_command("east"); finish_turn();
    require(here.room_object == ZORK1_RAINBOW &&
            world_graph_destination(&graph, ZORK1_RAINBOW_END, 8) == ZORK1_RAINBOW,
            "East did not record the canonical Up onto the rainbow");
    walk_to(3, ZORK1_RAINBOW_END);
    route_destination = ZORK1_RAINBOW;
    send_command("wave sceptre"); finish_turn();
    require(route_destination == ZORK1_RAINBOW && !world_route_len,
            "guidance kept the rainbow route after it vanished");
    send_command("wave sceptre"); finish_turn();
    require(world_route_len == 1 && displayed_route_direction() == 8,
            "the solid rainbow did not restore the canonical route");
    walk_to(8, ZORK1_RAINBOW);
    require(!route_destination, "the rainbow mark did not clear on arrival");

    fixture = "independent trapdoor return";
    restore_checkpoint(0, "qa/mgba-room-gallery/route-data/zork-i-mine-audit/hatch-open.sav");
    require(vertical_exit(ZORK1_LIVING_ROOM, 9) == ZORK1_CELLAR,
            "the open trapdoor did not show a descent");
    walk_to(9, ZORK1_CELLAR);
    require(!trapdoor_open() && !vertical_exit(ZORK1_CELLAR, 8) &&
            !known_travel_destination(here.chapter, ZORK1_CELLAR, 8),
            "the descent invented an Up connection after the hatch shut");
    require(!world_graph_direction_is_consistent(&graph, ZORK1_CELLAR, 8, ZORK1_LIVING_ROOM),
            "the barred return was not recorded");
    require(vertical_exit(ZORK1_LIVING_ROOM, 9) == ZORK1_CELLAR,
            "the barred return erased the known descent");
    walk_to(8, ZORK1_CELLAR);
}

void check_world_view(void) {
    fixture = "world view";
    start_story(0, 7);
    send_command("south");
    finish_turn();
    send_command("east");
    finish_turn();
    tap_button('t');
    expect_screen(PAUSE);
    select_row(4);
    tap_button('a');
    expect_screen(MAP);
    render();
    require(world_count > 0, "world map has no discovered rooms");
    bool frontier = false;
    for (unsigned i = 0; i < world_count; i++) frontier = frontier || world_nodes[i].frontier;
    require(frontier, "world map has no frontier stubs for missed rooms");
    update(KEY_RIGHT);
    update(KEY_DOWN);
    render();
    update(KEY_SELECT);
    render();
    tap_button('b');
    expect_screen(PAUSE);
}

void check_map_vertical_navigation(void) {
    fixture = "map vertical navigation";
    start_story(0, 7);
    send_command("south"); finish_turn();
    send_command("east"); finish_turn();
    send_command("open window"); finish_turn();
    send_command("enter window"); finish_turn();
    send_command("west"); finish_turn();
    require(here.room_object == 75, "did not reach the Living Room");
    world_graph_record(&graph, 75, 8, 5);
    world_graph_record(&graph, 75, 9, 33);
    tap_button('t');
    expect_screen(PAUSE);
    select_row(4);
    tap_button('a');
    expect_screen(MAP);
    render();
    unsigned living = world_node_index(75);
    require(living < world_count && (world_node_ports(living) & 0x03) == 0x03,
            "known up/down edges did not draw their shadows");
    // The Kitchen is down and right: West of House holds the spot directly left of it.
    tap_button('>');
    tap_button('d');
    require(world_selected == 27, "D-pad did not move focus to the Kitchen");
    require(audio_take_ui_cue() == AUDIO_CUE_MOVE, "changing the map node did not play a tick");
    tap_button('s');
    require(map_room == 75, "Select did not return to the player's room");
    tap_button('l');
    require(map_room == 5, "L did not load the Up room");
    tap_button('r');
    require(map_room == 75, "R did not return by the inverse direction");
    map_room = 75;
    world_selected = 75;
    world_ready = false;
    tap_button('r');
    require(map_room == 33, "R did not load the Down room");
    tap_button('l');
    require(map_room == 75, "L did not return by the inverse direction");
    tap_button('b');
    expect_screen(PAUSE);
}

void check_map_unvisited_vertical(void) {
    fixture = "map unvisited vertical";
    start_story(0, 7);
    audio_take_ui_cue();
    tap_button('r');
    require(audio_take_ui_cue() == AUDIO_CUE_MOVE, "changing the room target did not play a tick");
    send_command("south"); finish_turn();
    send_command("east"); finish_turn();
    send_command("open window"); finish_turn();
    send_command("enter window"); finish_turn();
    send_command("west"); finish_turn();
    require(here.room_object == 75, "did not reach the Living Room");
    world_graph_record(&graph, 75, 9, 33);
    tap_button('t');
    expect_screen(PAUSE);
    select_row(4);
    tap_button('a');
    expect_screen(MAP);
    render();
    require(footer_key_color(KEY_R, UI_GOLD), "R was dimmed despite a known down exit");
    tap_button('r');
    require(map_room == 33, "R did not load the known unvisited room");
    render();
    require(footer_key_color(KEY_L, UI_GOLD), "return shortcut was dimmed in the unvisited room");
    require(!footer_key_color(KEY_R, UI_GOLD) && footer_key_color(KEY_R, UI_DIM),
            "unavailable down shortcut was not dimmed in the unvisited room");
    unsigned index = world_node_index(33);
    require(index < world_count && world_nodes[index].frontier,
            "a known unvisited room was not shown as ?");
    require(footer_key_color(KEY_A, UI_DIM), "A was enabled for an unvisited room");
    tap_button('a');
    require(map_room == 33 && !route_destination, "A marked or left an unvisited room");
    tap_button('r');
    require(map_room == 33, "a ? room offered another vertical move");
    tap_button('l');
    require(map_room == 75, "L did not return by the inverse direction");
    tap_button('r');
    require(map_room == 33, "R did not reopen the unvisited room");
    tap_button('s');
    require(map_room == 75, "Select did not return from the ? room");
    tap_button('b');
    expect_screen(PAUSE);
    tap_button('t');
    send_command("move rug"); finish_turn();
    send_command("open trap door"); finish_turn();
    send_command("take lamp"); finish_turn();
    send_command("turn on lamp"); finish_turn();
    open_map();
    render();
    tap_button('r');
    render();
    require(world_selected == 33 && !room_seen(33) && footer_key_color(KEY_A, UI_GOLD),
            "opening the trap door did not enable marking the unexplored Cellar");
    tap_button('a');
    require(route_destination == 33 && world_route_len == 1 && world_route_direction == 9,
            "the unexplored Cellar did not become the final destination");
    tap_button('b'); tap_button('t');
    send_command("close trap door"); finish_turn();
    require(route_destination == 33 && !world_route_len,
            "closing the hatch cleared the mark or left a route through it");
    send_command("open trap door"); finish_turn();
    require(world_route_len == 1 && displayed_route_direction() == 9,
            "reopening the hatch did not resume the route");
    walk_to(9, 33);
    require(room_seen(33) && !route_destination, "entering the Cellar did not clear the frontier mark");
}

void check_map_frontier_route(void) {
    fixture = "mark and follow a route to an unexplored room";
    fixture_line = 0;
    start_story(0, 7);
    enum { WEST = 64, SOUTH = 209, BEHIND = 85, CLEARING = 160 };
    walk_to(2, SOUTH);
    walk_to(3, WEST);
    route_destination = CLEARING;
    refresh_route_guidance();
    require(!world_route_len, "guidance used unexplored Behind House as a shortcut to the Clearing");
    route_destination = 0;
    open_map();
    render();
    for (unsigned i = 0; i < 3; i++) tap_button('>');
    render();
    require(world_selected == BEHIND && !room_seen(BEHIND) && footer_key_color(KEY_A, UI_GOLD),
            "the Map did not offer to mark the frontier beyond a visited room");
    tap_button('a');
    render();
    int right = 233 - label_width("Story") - 6 - 5;
    require(route_destination == BEHIND && world_route_len == 2 &&
            world_route_rooms[0] == SOUTH && world_route_rooms[1] == BEHIND &&
            frame_has_label(right - label_width("?"), 4, "?", UI_BACK),
            "the Map did not route via the visited room while concealing the destination name");
    tap_button('a');
    require(!route_destination && !world_route_len, "A did not clear the frontier mark");
    tap_button('a');

    tap_button('b'); tap_button('t');
    require(write_progress(), "could not save a mark for an unvisited room");
    route_destination = 0;
    restore_saved_game(); finish_turn();
    require(route_destination == BEHIND && world_route_len == 2 && !room_seen(BEHIND),
            "restoring the save lost the frontier mark");
    walk_to(world_route_direction, SOUTH);
    tap_button('u');
    expect_screen(PATHS);
    unsigned direction = displayed_route_direction();
    unsigned row = 0;
    while (row < path_count && path_options[row] != direction) row++;
    require(row < path_count, "the route did not show the final direction");
    select_row(row);
    render();
    require(frame_has_label(48, TEXT_Y + 3, "?", UI_PAPER),
            "Paths did not show the marked final destination as ?");
    tap_button('a'); finish_turn();
    require(here.room_object == BEHIND && room_seen(BEHIND) && !route_destination,
            "following the final step did not discover the marked room and clear the mark");
}

void check_map_static_vertical_return(void) {
    fixture = "map static vertical return";
    start_story(0, 7);
    send_command("south"); finish_turn();
    send_command("east"); finish_turn();
    send_command("open window"); finish_turn();
    send_command("enter window"); finish_turn();
    send_command("west"); finish_turn();
    send_command("east"); finish_turn();
    require(here.room_object == 27, "did not reach the Kitchen");
    tap_button('t');
    expect_screen(PAUSE);
    select_row(4);
    tap_button('a');
    expect_screen(MAP);
    render();
    unsigned up = 0;
    const uint8_t *exit;
    if (z_property(here.room_object, path_properties[8], &exit) == 1) up = exit[0];
    require(up != 0 && !room_seen(up), "Kitchen did not expose an unvisited static up exit");
    tap_button('l');
    require(map_room == up, "L did not load the static up destination");
    render();
    unsigned index = world_node_index(up);
    require(index < world_count && world_nodes[index].frontier,
            "the static up destination was not shown as ?");
    tap_button('r');
    require(map_room == here.room_object, "R did not return to the Kitchen");
    tap_button('b');
    expect_screen(PAUSE);
}

static bool path_labeled_in(unsigned direction, const char *text, Color color) {
    unsigned row = 0;
    while (row < path_count && path_options[row] != direction) row++;
    require(row < path_count, "a labeled exit was missing from Paths");
    select_row(row);
    render();
    return frame_has_label(165, TEXT_Y + 15 + (int)(row - view_start(path_count)) * 10, text, color);
}

static bool path_labeled(unsigned direction, const char *text) { return path_labeled_in(direction, text, UI_DIM); }

void check_cliff_climb_and_map(void) {
    fixture = "Zork III one-way cliff descent and rope lift";
    restore_checkpoint(2, "qa/mgba-room-gallery/route-data/zork-iii-audit/route-109-lit.sav");
    require(zork3_cliff_rope_lowered() &&
            known_travel_destination(here.chapter, ZORK3_CLIFF_TOP, 9) == ZORK3_CLIFF_LEDGE,
            "the lowered rope did not enable the descent");
    walk_to(9, ZORK3_CLIFF_LEDGE);
    open_pause_row(4);
    expect_screen(MAP);
    render();
    require(footer_has("Above", UI_PAPER), "the cliff map did not label L Above");
    tap_button('l');
    require(world_selected == ZORK3_CLIFF_TOP, "L did not browse to the cliff top");
    tap_button('b');
    tap_button('t');
    tap_button('u');
    require(path_labeled(8, "No way"), "the climb back up was not marked No way");
    tap_button('b');
    send_command("up"); finish_turn();
    require(here.room_object == ZORK3_CLIFF_LEDGE && text_has(response, "slide back down"),
            "the story allowed climbing back up");
    // Before the man comes, the chest's own menu ties it on, and the rope is
    // then drawn across the ledge and round the chest.
    render();
    Color untied = visual_qa_pixel(137, 73);
    open_target(ZORK3_CHEST);
    choose_action("tie", "to");
    choose_argument("rope");
    finish_turn();
    require(zork3_chest_tied() && text_has(response, "The chest is now tied to the rope."),
            "Tie to on the chest did not tie it to the rope");
    render();
    require(visual_qa_pixel(137, 73) != untied, "the rope was not drawn round the tied chest");
    open_target(ZORK3_CHEST);
    for (unsigned i = 0; i < action_count; i++)
        require(!action_list[i].verb || !text_equal(action_list[i].verb, "tie"), "a tied chest still offered Tie to");
    for (unsigned i = 0; i < 6 && nav.screen != EXPLORE; i++) tap_button('b');

    restore_checkpoint(2, "qa/mgba-room-gallery/route-data/zork-iii-audit/cliff-man.sav");
    send_command("tie rope to chest"); finish_turn();
    for (unsigned i = 0; i < 3; i++) {
        send_command("wait"); finish_turn();
    }
    send_command("grab rope"); finish_turn();
    require(here.room_object == ZORK3_CLIFF_TOP &&
            has_recorded_transfer(ZORK3_CLIFF_LEDGE, ZORK3_CLIFF_TOP) &&
            !known_travel_destination(here.chapter, ZORK3_CLIFF_LEDGE, 8),
            "the rope lift was not kept separate from Up");
    open_pause_row(4);
    expect_screen(MAP);
    tap_button('r');
    const char *hint = map_transfer_hint();
    require(world_selected == ZORK3_CLIFF_LEDGE && hint && !strcmp(hint, "Past rope lift"),
            "the cliff map omitted the observed rope lift");
}

void check_one_way_map_above(void) {
    static const struct {
        unsigned game, top, bottom;
        const char *save, *refusal;
    } cases[] = {
        {0, 11, 18, "qa/mgba-room-gallery/route-data/zork-i-mine-audit/dome-tied.sav",
         "cannot reach the rope"},
        {0, ZORK1_ALTAR, ZORK1_CAVE_BELOW_ALTAR,
         "qa/mgba-room-gallery/route-data/zork-i-mine-audit/route-129-lit.sav",
         "can't go that way"},
        {2, 39, ZORK3_AQUEDUCT, "qa/mgba-room-gallery/route-data/zork-iii-audit/route-39-lit.sav",
         "too far above your head"},
    };
    fixture = "one-way descents on the map";
    for (unsigned i = 0; i < sizeof(cases) / sizeof(cases[0]); ++i) {
        restore_checkpoint(cases[i].game, cases[i].save);
        if (cases[i].game == 2) {
            send_command("open manhole");
            finish_turn();
        }
        walk_to(9, cases[i].bottom);
        open_pause_row(4);
        expect_screen(MAP);
        render();
        require(footer_has("Above", UI_PAPER), "one-way descent did not show Above in the footer");
        tap_button('l');
        require(world_selected == cases[i].top, "L did not browse to the upper room");
        tap_button('b');
        tap_button('t');
        expect_screen(EXPLORE);
        send_command("up");
        finish_turn();
        require(here.room_object == cases[i].bottom && text_has(response, cases[i].refusal),
                "the story allowed an upward return");
    }
}

void check_royal_puzzle_world_map(void) {
    static const struct {
        const char *save;
        uint8_t museum, entrance;
    } cases[] = {
        {"qa/mgba-room-gallery/route-data/zork-iii-audit/route-227-lit.sav",
         ZORK3_MUSEUM_ENTRANCE_PRESENT, ZORK3_PUZZLE_ENTRANCE_ALT},
        {"qa/mgba-room-gallery/route-data/zork-iii-audit/route-173-lit.sav",
         ZORK3_MUSEUM_ENTRANCE_ALT, ZORK3_PUZZLE_ENTRANCE},
    };
    fixture = "Royal Puzzle world map layers";
    for (unsigned i = 0; i < sizeof(cases) / sizeof(*cases); i++) {
        unsigned museum = cases[i].museum, entrance = cases[i].entrance;
        enter_gallery_room(2, cases[i].save, museum, museum, "\n");
        open_pause_row(4);
        expect_screen(MAP);
        render();
        require(world_node_index(entrance) == world_count, "the entrance was duplicated on the museum floor");
        tap_button('r');
        render();
        require(world_selected == entrance && map_room == entrance, "R did not browse to the entrance");
        tap_button('l');
        require(map_room == museum, "L did not return from the unvisited entrance");
        tap_button('b'); tap_button('t');
        walk_to(9, entrance);

        // Seed the compass aliases directly, as the map's own fixed-exit edges use them.
        world_graph_record(&graph, museum, 2, entrance);
        world_graph_record(&graph, entrance, 0, museum);
        open_pause_row(4);
        render();
        require(world_node_index(museum) == world_count, "a recorded compass alias joined the two floors");
        tap_button('l');
        render();
        require(world_selected == museum && world_node_index(entrance) == world_count,
                "the recorded aliases displaced the museum's separate floor");
        tap_button('b'); tap_button('t');
    }

    enter_gallery_room(2, cases[0].save, cases[0].museum, cases[0].museum, "\n");
    walk_to(9, cases[0].entrance);
    char name[Z_NAME_MAX];
    world_label(here.room_object, name);
    require(!strcmp(name, "Puzzle Entrance 948"), "the entrance tile did not identify its museum era");
    walk_to(9, ZORK3_ROYAL_PUZZLE_ROOM);
    world_label(here.room_object, name);
    require(!strcmp(name, "Royal Puzzle"), "the interior tile did not identify the puzzle");
    open_pause_row(4);
    render();
    require(world_node_index(cases[0].entrance) == world_count, "the interior shares the entrance floor");
    tap_button('l');
    render();
    require(world_selected == cases[0].entrance, "L did not browse back to the entrance");
    tap_button('a');
    require(route_destination == cases[0].entrance && !world_route_len,
            "map browsing inferred an escape from the initial puzzle position");
    z_set_difficulty(0);

    // A route can cross floors even if both nodes are visible via another connection.
    WorldGraph empty;
    world_graph_reset(&empty);
    WorldNode nodes[] = {
        {.room = ZORK3_MUSEUM_ENTRANCE_PRESENT},
        {.x = 1, .room = ZORK3_PUZZLE_ENTRANCE_ALT},
    };
    uint8_t steps[] = {ZORK3_PUZZLE_ENTRANCE_ALT}, directions[] = {2};
    draw_world_map(&empty, nodes, 2, 0, 0, 0, 0,
                   world_label, map_edge_direction, map_connection_style, nodes[0].room,
                   steps, directions, 1);
    require(visual_qa_pixel(80, 33) != UI_GOLD, "a projected stair drew a route across the floor");
    nodes[1].room = steps[0] = ZORK3_JEWEL_PRESENT;
    directions[0] = 1;
    draw_world_map(&empty, nodes, 2, 0, 0, 0, 0,
                   world_label, map_edge_direction, map_connection_style, nodes[0].room,
                   steps, directions, 1);
    require(visual_qa_pixel(80, 33) == UI_GOLD, "a route on the same floor lost its highlight");
    WorldNode detour[] = {nodes[0], {.x = 1, .room = 176}, nodes[1]};
    detour[2].x = 2;
    draw_world_map(&empty, detour, 3, 0, 0, 0, 0,
                   world_label, map_edge_direction, map_connection_style, detour[0].room,
                   steps, directions, 1);
    require(visual_qa_pixel(80, 33) != UI_GOLD && visual_qa_pixel(120, 53) == UI_GOLD,
            "a long route did not go around the intervening room tile");
}

void check_zork1_maze_descents(void) {
    static const struct {
        const char *save;
        uint8_t from, to;
    } cases[] = {
        {"qa/mgba-room-gallery/checkpoints/zork-1-room-19.sav", 19, 193},
        {"qa/mgba-room-gallery/checkpoints/zork-1-room-42.sav", 42, 218},
        {"qa/mgba-room-gallery/checkpoints/zork-1-room-81.sav", 81, 152},
        {"qa/mgba-room-gallery/route-data/zork-i-mine-audit/route-158-lit.sav", 158, 147},
    };
    fixture = "Zork I one-way maze descents";
    fixture_line = 0;
    for (unsigned i = 0; i < sizeof(cases) / sizeof(*cases); i++) {
        restore_checkpoint(0, cases[i].save);
        unsigned from = cases[i].from, to = cases[i].to;
        require(here.room_object == from && available_travel_destination(from, 9) == to &&
                available_travel_destination(to, 8) != from,
                "the maze descent did not predict the story destination or invented a return");
        walk_to(9, to);
        require(text_has(response, "You won't be able to get back up") &&
                world_graph_destination(&graph, from, 9) == to,
                "the descent did not record the story's one-way move");
    }

    // Return to Maze 11 after seeing Dead End 3 through the descent.
    walk_to(2, 193);
    walk_to(3, 54);
    walk_to(8, 218);
    walk_to(6, 134);
    walk_to(1, 158);
    route_destination = 147;
    refresh_route_guidance();
    require(world_route_len == 1 && displayed_route_direction() == 9,
            "guidance omitted the observed descent from Maze 11");
    tap_button('u');
    expect_screen(PATHS);
    unsigned row = 0;
    while (row < path_count && path_options[row] != 9) row++;
    require(row < path_count, "Down missing from Maze 11 Paths");
    select_row(row);
    render();
    require(frame_has_label(48, TEXT_Y + 3, "Dead End 3", UI_PAPER) &&
            frame_has_label(165, TEXT_Y + 15 + (row - view_start(path_count)) * 10,
                            "One-way descent", UI_DIM),
            "Paths omitted the descent destination or one-way cue");
    puts("Zork I maze descents passed.");
}

void check_zork1_loopback_paths(void) {
    fixture = "Zork I loopback paths";
    fixture_line = 0;
    restore_checkpoint(0, "qa/mgba-room-gallery/route-data/zork-i-mine-audit/route-134-lit.sav");
    require(here.room_object == 134 && fixed_exit_destination(134, 3) == 134,
            "Maze 9 did not have the expected West loop");
    tap_button('u');
    expect_screen(PATHS);
    for (unsigned i = 0; i < path_count; i++)
        require(path_options[i] != 3, "Maze 9 advertised West as a path");
    require(!available_travel_destination(134, 3), "the West loop remained routable");
    tap_button('b');
    send_command("west"); finish_turn();
    require(here.room_object == 134, "typed West stopped following the original story");
    walk_to(1, 158);

    unsigned current_room = here.room_object;
    for (unsigned room = 1; room <= z_object_count(); room++) {
        here.room_object = room;
        collect_paths();
        for (unsigned i = 0; i < path_count; i++)
            require(fixed_exit_destination(room, path_options[i]) != room,
                    "a fixed loopback appeared in Zork I Paths");
    }
    here.room_object = current_room;
    collect_paths();
    puts("Zork I loopback paths passed.");
}

void check_maze_map_labels_and_exits(void) {
    char name[Z_NAME_MAX];
    fixture = "maze map navigation";
    enter_gallery_room(0, "qa/mgba-room-gallery/checkpoints/zork-1-room-51.sav", 51, 51, "\n");
    world_label(51, name);
    require(!strcmp(name, "Maze 5"), "the first Zork I maze tile has the wrong label");
    walk_to(2, 158);
    world_label(158, name);
    require(!strcmp(name, "Maze 11"), "a different Zork I maze room has the wrong label");
    world_label(51, name);
    require(!strcmp(name, "Maze 5"), "exploring changed a previously labeled maze room");
    walk_to(1, 50);
    world_selected = 158;
    char cue[32];
    require(map_maze_directions(cue) && !strcmp(cue, "Go NE  Back E"),
            "Maze 4 did not show the Northeast move and East return");
    walk_to(4, 158);
    world_selected = 50;
    require(map_maze_directions(cue) && !strcmp(cue, "Go E  Back NE"),
            "Maze 11 did not show the East move and Northeast return");

    fixture = "Oddly-angled Room map connections";
    const char *maze_save = "qa/mgba-room-gallery/route-data/zork-ii-finish/re-audit/route-19-lit.sav";
    enter_gallery_room(1, maze_save, 19, 19, "\n");
    require(!vertical_exit(19, 9), "the angular maze exposed an unwalked Down exit");
    walk_to(0, 202);
    walk_to(8, 19);
    map_select_room(19);
    build_world_view();
    unsigned first = world_node_index(19), second = world_node_index(202);
    require(first < world_count && second < world_count, "walked maze rooms were not on the same layer");
    require(world_nodes[first].x == 0 && world_nodes[first].y == 0 &&
            world_nodes[second].x == 0 && world_nodes[second].y == 2,
            "the angular maze tiles did not use their numbered slots");
    require(world_node_index(121) == world_count, "an unwalked maze connection appeared on the map");
    require(!vertical_exit(202, 8), "the map treated a move inside the maze as a layer change");
    world_label(19, name);
    require(!strcmp(name, "Angled 1"), "the first angular maze tile has the wrong label");
    world_label(202, name);
    require(!strcmp(name, "Angled 7"), "a different angular maze room has the wrong label");
    require(label_width(name) < 51, "the compact angled maze label does not fit a map tile");
    walk_to(8, 240);
    walk_to(9, 19);
    require(vertical_exit(19, 8) == 240, "the map lost the walked Stairway link");

    enter_gallery_room(1, maze_save, 19, 19, "\n");
    walk_to(1, 202);
    map_select_room(202);
    build_world_view();
    first = world_node_index(19);
    second = world_node_index(202);
    require(first < world_count && second < world_count &&
            world_nodes[first].x == 0 && world_nodes[first].y == 0 &&
            world_nodes[second].x == 0 && world_nodes[second].y == 2,
            "using East and recentering changed the same angular maze slots");

    enter_gallery_room(1, maze_save, 19, 19, "\n");
    walk_to(0, 202);
    walk_to(5, 121);
    route_destination = 19;
    refresh_route_guidance();
    require(!world_route_len, "routing inferred an unwalked angular maze exit");
    walk_to(2, 19);
    require(!route_destination, "the angular maze route did not clear on arrival");
    uint8_t direction;
    require(world_graph_path(&graph, 121, 19, &direction, NULL, 1,
                             false, NULL, route_path_destination, 0) == 1 && direction == 2,
            "routing ignored the walked angular maze exit");
    route_destination = 202;
    refresh_route_guidance();
    require(route_destination == 202 && !world_route_len,
            "guidance treated a past maze movement as repeatable");
    GraphEdge observation = {19, 0, 202};
    require(map_connection_style(&observation) == MAP_STYLE_CONDITIONAL,
            "the maze rendered a variable movement as a confirmed passage");
}

void check_carousel_map_spokes(void) {
    fixture = "Carousel map bearings";
    enter_gallery_room(1, "qa/mgba-room-gallery/route-data/zork-ii-finish/re-audit/route-144-lit.sav",
                       ZORK2_CAROUSEL, ZORK2_CAROUSEL, "\n");
    walk_to(11, 238);
    walk_to(7, ZORK2_CAROUSEL);
    walk_to(11, 30);
    walk_to(2, ZORK2_CAROUSEL);
    walk_to(11, 218);
    map_select_room(218);
    build_world_view();
    unsigned hub = world_node_index(ZORK2_CAROUSEL);
    unsigned riddle = world_node_index(238), marble = world_node_index(30), topiary = world_node_index(218);
    require(hub < world_count && riddle < world_count && marble < world_count && topiary < world_count,
            "a visited Carousel spoke is absent");
    require(world_nodes[riddle].x == world_nodes[hub].x + 1 &&
            world_nodes[riddle].y == world_nodes[hub].y + 1 &&
            world_nodes[marble].x == world_nodes[hub].x &&
            world_nodes[marble].y == world_nodes[hub].y - 1 &&
            world_nodes[topiary].x == world_nodes[hub].x + 1 &&
            world_nodes[topiary].y == world_nodes[hub].y,
            "random Out moves placed rooms away from their story bearings");
    require(world_graph_destination(&graph, ZORK2_CAROUSEL, 11) == 218 &&
            !world_graph_destination(&graph, ZORK2_CAROUSEL, 1),
            "the graph confused an Out outcome with an East command");
    GraphEdge alternate = {ZORK2_CAROUSEL, 0, 238};
    require(map_edge_direction(&alternate) == 5 && map_connection_style(&alternate) == MAP_STYLE_CONDITIONAL,
            "a different attempted command changed the spoke or made it safe for guidance");

    enter_gallery_room(1, "qa/mgba-room-gallery/route-data/zork-ii-art/re-audit/machine-before.sav",
                       87, 87, "\n");
    require(!carousel_stopped(here.chapter) && !known_travel_destination(here.chapter, ZORK2_CAROUSEL, 1),
            "the spinning Carousel promised a compass destination");
    send_command("robot, push triangular button"); finish_turn();
    require(carousel_stopped(here.chapter) && known_travel_destination(here.chapter, ZORK2_CAROUSEL, 1) == 218 &&
            !known_travel_destination(here.chapter, ZORK2_CAROUSEL, 11),
            "stopping the Carousel did not enable just the predictable routes");
    send_command("robot, push triangular button"); finish_turn();
    require(!carousel_stopped(here.chapter) && !known_travel_destination(here.chapter, ZORK2_CAROUSEL, 1),
            "restarting the Carousel left a predictable compass route active");
}

// Whichever explored room is viewed, the map keeps one arrangement, unconnected
// areas stay off each other's screens, and the D-pad can still reach every room.
static void require_steady_map(void) {
    static int16_t x[256], y[256];
    static bool placed[256], reached[256];
    memset(placed, 0, sizeof placed);
    nav.screen = MAP;
    unsigned largest = 0;
    for (unsigned view = 1; view < 256; view++) {
        if (!room_seen(view)) continue;
        map_select_room(view);
        render();
        require(world_selected == view, "the map did not open on the requested room");
        if (world_count < 2 || angled_room_number(here.chapter, view)) continue;
        if (world_count > largest) largest = world_count;
        for (unsigned i = 0; i < world_count; i++) {
            const WorldNode *a = &world_nodes[i];
            require(!placed[a->room] || (x[a->room] == a->x && y[a->room] == a->y),
                    "viewing another room rearranged the map");
            placed[a->room] = true; x[a->room] = a->x; y[a->room] = a->y;
            for (unsigned j = 0; j < i; j++) {
                int gap = a->x - world_nodes[j].x;
                require(a->area == world_nodes[j].area || gap > WORLD_AREA_GAP || -gap > WORLD_AREA_GAP,
                        "two unconnected areas share a screen");
            }
        }
    }
    require(largest > 1, "no connected rooms were mapped");

    // Try every cursor position the D-pad can lead to from the current room.
    enum { SPAN = 256, HALF = SPAN / 2 };
    static bool been[SPAN][SPAN];
    static struct { int16_t x, y; uint8_t selected; } queue[SPAN * SPAN];
    memset(been, 0, sizeof been);
    memset(reached, 0, sizeof reached);
    unsigned head = 0, tail = 0;
    for (unsigned i = 0; i < 256 && !tail; i++) {
        if (!placed[i] || !room_seen(i)) continue;
        map_select_room(i);
        render();
        queue[tail].x = world_cx; queue[tail].y = world_cy; queue[tail++].selected = world_selected;
        been[world_cy + HALF][world_cx + HALF] = true;
    }
    while (head < tail) {
        unsigned at = head++;
        reached[queue[at].selected] = true;
        for (unsigned d = 0; d < 4; d++) {
            static const int8_t steps[4][2] = {{0, -1}, {1, 0}, {0, 1}, {-1, 0}};
            world_cx = queue[at].x; world_cy = queue[at].y; world_selected = queue[at].selected;
            map_move_cursor(steps[d][0], steps[d][1]);
            require(world_cx >= -HALF && world_cx < HALF && world_cy >= -HALF && world_cy < HALF,
                    "the map cursor ran off into empty space");
            if (been[world_cy + HALF][world_cx + HALF]) continue;
            been[world_cy + HALF][world_cx + HALF] = true;
            queue[tail].x = world_cx; queue[tail].y = world_cy; queue[tail++].selected = world_selected;
        }
    }
    for (unsigned i = 0; i < world_count; i++)
        require(reached[world_nodes[i].room], "the D-pad could not reach a room on the map");
}

// Every room of a pattern on the map keeps its place beside the others.
static void require_map_patterns(unsigned least) {
    WorldPatterns patterns = map_patterns();
    unsigned pairs = 0;
    open_map();
    render();
    for (unsigned a = 0; a < patterns.count; a++)
        for (unsigned b = 0; b < a; b++) {
            const WorldPatternRoom *one = &patterns.rooms[a], *two = &patterns.rooms[b];
            unsigned i = world_node_index(one->room), j = world_node_index(two->room);
            if (one->group != two->group || i == world_count || j == world_count ||
                world_nodes[i].area != world_nodes[j].area) continue;
            pairs++;
            require(world_nodes[i].x - world_nodes[j].x == one->x - two->x &&
                    world_nodes[i].y - world_nodes[j].y == one->y - two->y,
                    "a room left its place in a map pattern");
        }
    require(pairs >= least, "the map was missing rooms from a pattern");
}

// A map with every fixed exit in the story already walked, and Zork I's window.
static void check_fully_walked_map(unsigned game, unsigned least) {
    start_story(game, 7);
    unsigned rooms = z_parent(here.room_object);
    for (unsigned room = 1; room < 256; room++) {
        if (z_parent(room) != rooms) continue;
        world.visited[room >> 3] |= 1u << (room & 7);
        for (unsigned direction = 0; direction < GRAPH_DIR_OTHER; direction++) {
            unsigned to = fixed_exit_destination(room, direction);
            if (to && to != room && z_parent(to) == rooms) world_graph_record(&graph, room, direction, to);
        }
    }
    if (game == 0) {
        world_graph_record(&graph, 85, 10, 27);
        world_graph_record(&graph, 27, 11, 85);
    }
    require_map_patterns(least);
    require_steady_map();
}

void check_map_areas_stay_apart(void) {
    fixture = "unconnected areas on the map";
    fixture_line = 0;
    start_story(0, 7);
    enum { HOUSE_SOUTH = 209, BEHIND = 85, CANYON_VIEW = 22, LEDGE = 21, BOTTOM = 74, RAINBOW_END = 125 };
    static const char *const walk[] = {
        "north", "north", "up", "down", "north", "east", "west", "west", "south", "north",
        "west", "south", "south", "south", "north", "east", "down", "down", "north"
    };
    for (unsigned i = 0; i < sizeof walk / sizeof *walk; i++) { send_command(walk[i]); finish_turn(); }
    require(here.room_object == RAINBOW_END, "the walk did not end at End of Rainbow");
    open_map();
    render();
    tap_button('d');
    render();
    require(world_selected == BOTTOM, "Down did not reach Canyon Bottom");
    int16_t x = world_cx, y = world_cy;
    require(visual_qa_pixel(84, 70) == UI_DIM, "Canyon Bottom had no mark for the room above");
    tap_button('d');
    render();
    require(world_cx == x && world_cy == y && world_selected == BOTTOM &&
            visual_qa_pixel(84, 70) == UI_DIM,
            "Down scrolled past Canyon Bottom and hid the room above it");
    tap_button('l'); render(); tap_button('l'); render();
    require(map_room == CANYON_VIEW, "L, L did not reach Canyon View");
    tap_button('r'); render(); tap_button('r'); render();
    require(world_selected == BOTTOM && world_cx == x && world_cy == y,
            "Canyon Bottom moved after visiting the level above");
    require_steady_map();
    require_map_patterns(60); // The house and the forest.
    replay_route_commands(0, "tests/fixtures/zork1-button-route.tsv", 7, "enter stone barrow", 1);
    require_steady_map();
    require_map_patterns(15);
    replay_route_commands(1, "tests/fixtures/zork2-button-route.tsv", 4372, "open secret door", 1);
    require_steady_map();
    require_map_patterns(15);
    replay_route_commands(2, "tests/fixtures/zork3-button-route.tsv", 15, "open bronze door", 1);
    require_steady_map();
    require_map_patterns(15);
    fixture = "fully walked maps";
    check_fully_walked_map(0, 91); // All 14 rooms.
    check_fully_walked_map(1, 21);
    check_fully_walked_map(2, 120);
    puts("Unconnected map areas stayed apart.");
}

void check_path_labels(void) {
    fixture = "Paths labels";
    fixture_line = 0;
    enum { FLAG_RAINBOW = 108 };
    for (unsigned game = 0; game < CHAPTERS; game++) {
        start_story(game, 7);
        static const uint8_t worth_reading[CHAPTERS] = {10, 6, 8};
        unsigned rooms = z_parent(here.room_object), start = here.room_object, refused = 0;
        for (unsigned room = 1; room < 256; room++) {
            if (z_parent(room) != rooms || (game == 1 && angled_room_number(here.chapter, room))) continue;
            here.room_object = room;
            collect_paths();
            for (unsigned i = 0; i < path_count; i++) {
                if (!always_refused(here.chapter, room, path_options[i])) continue;
                refused++;
                require(refusal_worth_reading(here.chapter, room, path_options[i]),
                        "Paths offered an exit the story always refuses");
            }
        }
        require(refused == worth_reading[game], "Paths lost a refusal worth reading");
        here.room_object = start;
        collect_paths();
    }

    start_story(0, 7);
    tap_button('u');
    expect_screen(PATHS);
    require(path_labeled(1, "No way"), "the boarded front door was not marked No way");
    require(path_labeled(6, "Uncertain") && !path_labeled(4, "Uncertain"),
            "only the sealed barrow path should be Uncertain");
    tap_button('b');
    static const char *const walk[] = {"south", "east", "east", "east", "down", "down", "north"};
    for (unsigned i = 0; i < sizeof walk / sizeof *walk; i++) { send_command(walk[i]); finish_turn(); }
    require(here.room_object == ZORK1_RAINBOW_END && !z_global(FLAG_RAINBOW), "did not reach the rainbow");
    tap_button('u');
    require(path_labeled(8, "Uncertain"), "the insubstantial rainbow was not Uncertain");
    tap_button('b');
    replay_route_commands(0, "tests/fixtures/zork1-button-route.tsv", 7, "move carpet", 1);
    send_command("move carpet");
    finish_turn();
    send_command("open trap door");
    finish_turn();
    send_command("down");
    finish_turn();
    tap_button('u');
    require(here.room_object == ZORK1_CELLAR && path_labeled(3, "No way"), "the Cellar ramp was not marked No way");
    tap_button('b');
    replay_route_commands(0, "tests/fixtures/zork1-button-route.tsv", 7, "sw", 10);
    tap_button('u');
    require(here.room_object == 64 && !path_labeled(6, "Uncertain"), "the open barrow path stayed Uncertain");
    tap_button('b');
    puts("Paths labels passed.");
}

// Paths names what blocks an exit only when the player can see it, and drops
// the name once the way is open.
void check_path_blockers(void) {
    static const struct { unsigned game; const char *save; unsigned direction; const char *label; } blocked[] = {
        {0, "zork-i-mine-audit/troll-armed.sav", GRAPH_DIR_EAST, "Troll"},
        {0, "zork-i-mine-audit/troll-armed.sav", GRAPH_DIR_WEST, "Troll"},
        {0, "zork-i-mine-audit/troll-defeated.sav", GRAPH_DIR_EAST, NULL},
        {1, "zork-ii-art/re-audit/dragon-resting.sav", GRAPH_DIR_NORTH, "Dragon"},
        {2, "zork-iii-audit/route-5-lit.sav", GRAPH_DIR_SOUTH, "Closed"},
        // A door the story has not shown yet is not given away.
        {2, "zork-iii-audit/route-172-lit.sav", GRAPH_DIR_NORTH, "Uncertain"},
    };
    fixture = "named path blockers";
    for (unsigned i = 0; i < sizeof blocked / sizeof *blocked; i++) {
        char save[160];
        snprintf(save, sizeof save, "qa/mgba-room-gallery/route-data/%s", blocked[i].save);
        restore_checkpoint(blocked[i].game, save);
        tap_button('u');
        expect_screen(PATHS);
        unsigned direction = blocked[i].direction;
        if (!blocked[i].label)
            require(!path_labeled_in(direction, "Troll", UI_WARNING) && !path_labeled(direction, "Uncertain"),
                    "an open path still named a blocker");
        else if (!strcmp(blocked[i].label, "Uncertain"))
            require(path_labeled(direction, "Uncertain") && !path_labeled_in(direction, "Closed", UI_WARNING),
                    "Paths gave away a hidden door");
        else require(path_labeled_in(direction, blocked[i].label, UI_WARNING), "a path did not name what blocks it");
        tap_button('b');
    }
    puts("Path blockers passed.");
}

// Takes the labeled exit too: the story has to refuse it for the reason given.
static void expect_refusal(unsigned direction, const char *text, const char *command, const char *reply) {
    tap_button('u');
    expect_screen(PATHS);
    require(path_labeled_in(direction, text, UI_WARNING), "a path did not say why the story refuses it");
    tap_button('b');
    send_command(command); finish_turn();
    require(text_has(response, reply), "the story did not refuse the exit as labeled");
}

static void expect_no_refusal(unsigned direction, const char *text) {
    tap_button('u');
    expect_screen(PATHS);
    require(!path_labeled_in(direction, text, UI_WARNING), "a path named a refusal the story would not give");
    tap_button('b');
}

// Refusals that depend on the player's load, the balloon's mooring, the mirror
// box or the puzzle's blocks rather than on one object being in the way.
void check_path_refusals(void) {
    static const struct { const char *save; unsigned direction; const char *label, *command, *reply; } refused[] = {
        {"route-54-lit.sav", GRAPH_DIR_SOUTH, "Wall", "south", "wooden wall blocking your way"},
        {"route-169-lit.sav", GRAPH_DIR_NORTH, "Mirror", "north", "large mirror blocking your way"},
        {"route-169-lit.sav", GRAPH_DIR_NORTHEAST, "Mirror", "ne", "large mirror blocking your way"},
        {"route-169-lit.sav", GRAPH_DIR_NORTHWEST, "Mirror", "nw", "large mirror blocking your way"},
        {"route-84-lit.sav", GRAPH_DIR_DOWN, "Sandstone", "down", "blocked by sandstone"},
        {"route-15-lit.sav", GRAPH_DIR_WEST, "Too bulky", "west", "with that load"},
    };
    fixture = "path refusals";
    char save[160];
    for (unsigned i = 0; i < sizeof refused / sizeof *refused; i++) {
        snprintf(save, sizeof save, "qa/mgba-room-gallery/route-data/zork-iii-audit/%s", refused[i].save);
        restore_checkpoint(2, save);
        expect_refusal(refused[i].direction, refused[i].label, refused[i].command, refused[i].reply);
    }
    // Empty-handed, the Timber Room's squeeze opens and Paths names the Drafty Room.
    start_story(2, 15);
    stage_object(ZORK3_PLAYER, ZORK3_TIMBER_ROOM);
    stage_global(Z_GLOBAL_LOCATION, ZORK3_TIMBER_ROOM);
    send_command("look"); finish_turn();
    require(!chapter_rules[2].screens->path_refusal(ZORK3_TIMBER_ROOM, GRAPH_DIR_WEST) &&
            known_travel_destination(here.chapter, ZORK3_TIMBER_ROOM, GRAPH_DIR_WEST) == ZORK3_DRAFTY_ROOM,
            "the empty-handed squeeze was refused or left the Drafty Room unnamed");
    stage_object(ZORK3_LAMP_126, ZORK3_PLAYER);
    send_command("look"); finish_turn();
    const char *bulky = chapter_rules[2].screens->path_refusal(ZORK3_TIMBER_ROOM, GRAPH_DIR_WEST);
    require(bulky && !strcmp(bulky, "Too bulky") &&
            !known_travel_destination(here.chapter, ZORK3_TIMBER_ROOM, GRAPH_DIR_WEST),
            "the squeeze stayed open with the lamp in hand");
    // The box can be pushed along the hallways, and blocks whichever it stands in.
    restore_checkpoint(2, "qa/mgba-room-gallery/route-data/zork-iii-audit/route-160-lit.sav");
    static const char *const push[] = {"lift short pole", "push black panel", "push black panel", "lower short pole",
                                       "push mahogany panel", "push pine panel", "out"};
    for (unsigned i = 0; i < sizeof push / sizeof *push; i++) { send_command(push[i]); finish_turn(); }
    require(here.room_object == ZORK3_HALLWAY_113, "the mirror box did not let the player out behind it");
    expect_no_refusal(GRAPH_DIR_NORTH, "Wall");
    expect_no_refusal(GRAPH_DIR_SOUTHEAST, "Mirror");
    expect_refusal(GRAPH_DIR_SOUTH, "Wall", "south", "wooden wall blocking your way");
    // The hole is clear in the present, until the puzzle's blocks are moved.
    restore_checkpoint(2, "qa/mgba-room-gallery/route-data/zork-iii-audit/route-143-lit.sav");
    expect_no_refusal(GRAPH_DIR_DOWN, "Sandstone");

    static const char *const ledges[] = {"route-13-lit.sav", "route-143-lit.sav"};
    for (unsigned i = 0; i < 2; i++) {
        snprintf(save, sizeof save, "qa/mgba-room-gallery/route-data/zork-ii-finish/re-audit/%s", ledges[i]);
        restore_checkpoint(1, save);
        expect_no_refusal(GRAPH_DIR_WEST, "Tied");
        send_command("tie braided wire to hook"); finish_turn();
        expect_refusal(GRAPH_DIR_WEST, "Tied", "west", "tied to the ledge");
        if (i == 1) expect_refusal(GRAPH_DIR_SOUTH, "Tied", "south", "tied to the ledge");
        send_command("leave basket"); finish_turn();
        expect_no_refusal(GRAPH_DIR_WEST, "Tied");
    }

    restore_checkpoint(0, "qa/mgba-room-gallery/route-data/zork-i-mine-audit/troll-defeated.sav");
    static const char *const walk[] = {"south", "south", "east", "north"};
    for (unsigned i = 0; i < sizeof walk / sizeof *walk; i++) { send_command(walk[i]); finish_turn(); }
    require(here.room_object == ZORK1_STUDIO, "did not reach the Studio");
    expect_refusal(GRAPH_DIR_UP, "Too bulky", "up", "what you're carrying");
    send_command("drop all except lantern"); finish_turn();
    expect_no_refusal(GRAPH_DIR_UP, "Too bulky");
    send_command("drop lantern"); finish_turn();
    expect_no_refusal(GRAPH_DIR_UP, "Too bulky"); // Refused, but for being empty-handed.
    send_command("take manual"); finish_turn();
    expect_refusal(GRAPH_DIR_UP, "Too bulky", "up", "what you're carrying");
    send_command("take lantern"); finish_turn();
    expect_no_refusal(GRAPH_DIR_UP, "Too bulky");
    send_command("up"); finish_turn();
    require(here.room_object == ZORK1_KITCHEN, "the chimney refused a light load");
    puts("Path refusals passed.");
}

void check_window_map_routes(void) {
    fixture = "map routes through the kitchen window";
    start_story(0, 7);
    walk_to(5, 209);
    walk_to(4, 85);
    open_pause_row(4);
    render();
    require(!world_node_present(27), "the closed window showed a way into the Kitchen");
    tap_button('b'); tap_button('t');
    send_command("open window"); finish_turn();
    open_pause_row(4);
    render();
    unsigned behind = world_node_index(85), inside = world_node_index(27);
    require(inside < world_count && world_nodes[inside].frontier,
            "the open window did not show the unvisited Kitchen as ?");
    require(world_nodes[inside].x == world_nodes[behind].x - 1 &&
            world_nodes[inside].y == world_nodes[behind].y,
            "the Kitchen's ? was not directly left of Behind House");
    tap_button('<');
    require(world_selected == 27, "the Kitchen's ? was not selectable to the left");
    tap_button('a');
    require(route_destination == 27 && world_route_len == 1 && world_route_direction == 10,
            "the Kitchen's ? did not offer a guided In route");
    tap_button('b'); tap_button('t');
    walk_to(10, 27);
    require(!route_destination, "entering the Kitchen did not clear its mark");
    require(!world_graph_destination(&graph, 27, 11), "the test had already walked Out");

    open_pause_row(4);
    expect_screen(MAP);
    render();
    unsigned kitchen = world_node_index(27), outside = world_node_index(85);
    require(kitchen < world_count && outside < world_count &&
            world_nodes[outside].x == world_nodes[kitchen].x + 1 &&
            world_nodes[outside].y == world_nodes[kitchen].y,
            "the kitchen window did not connect the map rooms on one layer");
    require(!(world_node_ports(kitchen) & (1 << 3)) && !(world_node_ports(outside) & (1 << 2)),
            "the window still appeared as a layer change");
    tap_button('l');
    require(map_room == 187, "L stopped opening the Attic layer");
    render();
    tap_button('r');
    require(map_room == 27, "R stopped returning from the Attic layer");
    render();
    tap_button('>');
    require(world_selected == 85, "Behind House was not selectable to the right of the Kitchen");
    tap_button('a');
    require(route_destination == 85 && world_route_len == 1 && world_route_direction == 11,
            "the open window did not offer a guided Out route");
    tap_button('b'); tap_button('t');
    walk_to(11, 85);
    require(!route_destination && !world_route_len, "the Out route did not clear on arrival");

    open_pause_row(4);
    render();
    tap_button('<');
    require(world_selected == 27, "Kitchen was not selectable to the left of Behind House");
    tap_button('a');
    require(route_destination == 27 && world_route_len == 1 && world_route_direction == 10,
            "the window did not offer a guided In route");
    tap_button('b'); tap_button('t');
    send_command("close window"); finish_turn();
    require(route_destination == 27 && !world_route_len &&
            !available_travel_destination(85, 10),
            "closing the window left a route or preview through it");
    walk_to(10, 85);
    send_command("open window"); finish_turn();
    require(world_route_len == 1 && world_route_direction == 10,
            "reopening the window did not reconnect the marked route");
    walk_to(10, 27);
    require(!route_destination && !world_route_len, "the In route did not clear on arrival");
    z_set_difficulty(0);
}

static void walk_same_layer_route(unsigned destination, char pan, char shoulder,
                                  unsigned other_layer, unsigned direction) {
    unsigned origin = here.room_object;
    open_pause_row(4);
    expect_screen(MAP);
    render();
    if (other_layer) {
        tap_button(shoulder);
        require(map_room == other_layer, "the shoulder button selected the wrong layer");
        render();
        tap_button('s');
        require(map_room == origin, "Select did not return to the current room");
        render();
    }
    tap_button(pan);
    require(world_selected == destination, "the doorway destination was not selectable on the same layer");
    tap_button('a');
    require(route_destination == destination && world_route_len == 1 && world_route_direction == direction,
            "the map did not provide a route through the doorway");
    tap_button('b'); tap_button('t');
    walk_to(direction, destination);
    require(!route_destination && !world_route_len, "the doorway route did not clear on arrival");
    z_set_difficulty(0);
}

void check_shared_layer_routes(void) {
    fixture = "map routes through Strange Passage";
    enter_gallery_room(0, "qa/mgba-room-gallery/route-data/zork-i-mine-audit/strange-east.sav", 117, 117, "\n");
    walk_to(10, 78);
    walk_to(8, 82);
    walk_to(9, 78);
    walk_same_layer_route(117, '>', 'l', 82, 1);

    fixture = "map routes through the Tiny Room door";
    enter_gallery_room(1, "qa/mgba-room-gallery/route-data/zork-ii-art/re-audit/wooden-door-open.sav", 46, 46, "\n");
    walk_to(10, 59);
    walk_same_layer_route(46, 'd', 0, 0, 11);
    walk_same_layer_route(59, 'u', 'r', 124, 10);

    fixture = "map routes through the Lava Tube";
    enter_gallery_room(1, "qa/mgba-room-gallery/route-data/zork-ii-finish/re-audit/route-206-lit.sav", 206, 206, "\n");
    walk_to(10, 184);
    walk_same_layer_route(206, 'd', 'l', 117, 2);

    fixture = "map routes through the museum doors";
    enter_gallery_room(2, "qa/mgba-room-gallery/route-data/zork-iii-audit/route-103-lit.sav", 103, 103, "\n");
    walk_to(11, 227);
    walk_same_layer_route(103, '>', 'r', 143, 1);
    enter_gallery_room(2, "qa/mgba-room-gallery/route-data/zork-iii-audit/route-176-lit.sav", 176, 176, "\n");
    walk_to(11, 227);
    walk_same_layer_route(176, 'u', 'r', 143, 0);
}

void check_world_graph_capture(void) {
    fixture = "world graph capture";
    start_story(0, 7);
    send_command("south");
    finish_turn();
    require(world_graph_destination(&graph, 64, 5) == 209, "South did not record the Southeast alias");
    bool unreturned = false;
    for (unsigned i = 0; i < graph.count; i++)
        if (graph.edges[i].from == 64 && graph.edges[i].to == 209)
            unreturned = (graph.edges[i].dir_flags & GRAPH_UNRETURNED) != 0;
    require(unreturned, "first traversal was not marked unreturned");
    send_command("east");
    finish_turn();
    send_command("open window");
    finish_turn();
    send_command("enter window");
    finish_turn();
    send_command("west");
    finish_turn();
    send_command("east");
    finish_turn();
    require(world_graph_destination(&graph, 27, 3) == 75, "west did not graph the return");
    require(world_graph_destination(&graph, 75, 1) == 27, "east did not graph the return");
    for (unsigned i = 0; i < graph.count; i++)
        if ((graph.edges[i].from == 75 && graph.edges[i].to == 27) ||
            (graph.edges[i].from == 27 && graph.edges[i].to == 75))
            require(!(graph.edges[i].dir_flags & GRAPH_UNRETURNED),
                    "two-way edge stayed unreturned");

    start_story(0, 7);
    send_command("south");
    finish_turn();
    send_command("east");
    finish_turn();
    send_command("open window");
    finish_turn();
    send_command("enter window");
    finish_turn();
    require(world_graph_destination(&graph, 85, 10) == 27 ||
            world_graph_destination(&graph, 85, GRAPH_DIR_OTHER) == 27,
            "enter window did not graph a portal or inferred direction");

    start_story(0, 7);
    send_command("south");
    finish_turn();
    send_command("north");
    finish_turn();
    bool marker = false, one_way = false;
    for (unsigned i = 0; i < graph.count; i++) {
        if (graph.edges[i].from == 209 && graph.edges[i].to == 0) marker = true;
        if (graph.edges[i].from == 64 && graph.edges[i].to == 209)
            one_way = (graph.edges[i].dir_flags & GRAPH_ONE_WAY) != 0;
    }
    require(marker && !one_way, "blocked North incorrectly made the Southeast passage one-way");
    send_command("northwest");
    finish_turn();
    require(here.room_object == 64 && world_graph_destination(&graph, 209, 7) == 64,
            "Northwest did not record the matching return");

    start_story(0, 7); // lamp is off: the cellar is dark
    send_command("south"); finish_turn();
    send_command("east"); finish_turn();
    send_command("open window"); finish_turn();
    send_command("enter window"); finish_turn();
    send_command("west"); finish_turn();
    require(!path_movement_cue(9), "Paths revealed the covered trap door");
    send_command("move rug"); finish_turn();
    require(path_movement_cue(9) && !strcmp(path_movement_cue(9), "Trap door"),
            "Paths did not name the uncovered trap door");
    send_command("open trap door"); finish_turn();
    send_command("down"); finish_turn();
    require(world_graph_destination(&graph, 75, 9) == 33,
            "a move into a dark room was not graphed");
}

static void relocate_fixture_item(unsigned item, unsigned destination) {
    unsigned source = z_parent(item);
    uint8_t *dynamic, *stack;
    z_scratch(&dynamic, &stack);
    ZResume state = z_resume();
    memcpy(dynamic, z_dynamic(), z_dynamic_size());
    memcpy(stack, z_stack_bytes(), state.sp * 2);
    uint8_t *objects = dynamic + ((unsigned)dynamic[10] << 8 | dynamic[11]) + 62;
    uint8_t *link = objects + 9 * (source - 1) + 6;
    while (*link && *link != item) link = objects + 9 * (*link - 1) + 5;
    require(*link == item, "fixture item was missing from its source room");
    uint8_t *entry = objects + 9 * (item - 1);
    uint8_t *first = objects + 9 * (destination - 1) + 6;
    *link = entry[5];
    entry[5] = *first;
    *first = item;
    set_fixture_parent(dynamic, item, destination);
    z_load(&state, dynamic, stack);
}

void check_last_seen_map_items(void) {
    fixture = "last-seen items on the map";
    fixture_line = 0;
    start_story(0, 7);
    enum { WEST = 64, SOUTH = 209, BEHIND = 85 };
    open_map();
    render();
    unsigned west = world_node_index(WEST);
    require(west < world_count && !(world_nodes[west].flags & WORLD_NODE_ITEMS),
            "a closed mailbox or scenery revealed an item marker");
    tap_button('b'); tap_button('t');
    send_command("open mailbox"); finish_turn();
    unsigned leaflet = 0;
    for (unsigned i = 0; i < here.nearby.count; i++) {
        char name[Z_NAME_MAX];
        story_name(0, here.nearby.id[i], name);
        if (text_has(name, "leaflet")) leaflet = here.nearby.id[i];
    }
    require(leaflet && world.last_seen_item_room[leaflet] == WEST, "opening the mailbox did not record the leaflet");
    open_map();
    render();
    west = world_node_index(WEST);
    require(west < world_count && (world_nodes[west].flags & WORLD_NODE_ITEMS),
            "the observed leaflet did not put a bag on the map");
    tap_button('b'); tap_button('t');
    send_command("close mailbox"); finish_turn();
    require(!world.last_seen_item_room[leaflet], "a closed container kept its contents marked");
    send_command("open mailbox"); finish_turn();
    send_command("take leaflet"); finish_turn();
    require(!world.last_seen_item_room[leaflet], "taking the leaflet did not remove its map location");
    walk_to(2, SOUTH);
    send_command("drop leaflet"); finish_turn();
    require(world.last_seen_item_room[leaflet] == SOUTH, "dropping the leaflet did not mark its new location");
    walk_to(3, WEST);

    // Simulate the thief relocating an item while the player is elsewhere.
    relocate_fixture_item(leaflet, BEHIND);
    send_command("look"); finish_turn();
    require(world.last_seen_item_room[leaflet] == SOUTH, "an unseen relocation leaked its destination");
    require(write_progress(), "could not save the last-seen location");
    world.last_seen_item_room[leaflet] = 0;
    restore_saved_game(); finish_turn();
    require(world.last_seen_item_room[leaflet] == SOUTH, "Restore lost the saved item location");
    open_map();
    render();
    unsigned south = world_node_index(SOUTH), behind = world_node_index(BEHIND);
    require(south < world_count && behind < world_count && world_nodes[behind].frontier &&
            (world_nodes[south].flags & WORLD_NODE_ITEMS) && !(world_nodes[behind].flags & WORLD_NODE_ITEMS),
            "the Map revealed an item's new location before discovery");
    tap_button('b'); tap_button('t');
    walk_to(2, SOUTH);
    require(!world.last_seen_item_room[leaflet], "returning to the empty room left its last-seen marker");
    walk_to(1, BEHIND);
    require(world.last_seen_item_room[leaflet] == BEHIND, "finding the relocated item did not mark its new room");
    puts("Last-seen item map markers passed.");
}

// Zork I's Maze 11 (room 158) has a one-way Up exit to Maze 5 (room 51). On the
// map, L from Maze 11 follows that exit; Maze 5 must then show the lower level
// and R must lead back, whether or not the player has walked the exit.
void check_map_one_way_vertical(void) {
    enum { MAZE_11 = 158, MAZE_5 = 51 };
    for (unsigned walked = 0; walked < 2; walked++) {
        replay_route_commands(0, "tests/fixtures/zork1-button-route.tsv", 7, "south", 5);
        fixture = walked ? "map one-way vertical (walked)" : "map one-way vertical (unwalked)";
        require(here.room_object == MAZE_11 && available_travel_destination(MAZE_11, 8) == MAZE_5 &&
                !available_travel_destination(MAZE_5, 9), "the maze no longer has a one-way Up exit");
        if (walked) {
            award_command("up");
            require(here.room_object == MAZE_5, "going up from Maze 11 did not reach Maze 5");
        } else {
            // Reached some other way: explored, but the Up exit was never taken.
            world.visited[MAZE_5 >> 3] |= 1u << (MAZE_5 & 7);
        }
        open_map();
        render();
        map_select_room(MAZE_11);
        render();
        require(map_vertical_destination(KEY_L) == MAZE_5, "L from Maze 11 did not lead to Maze 5");
        update(KEY_L);
        render();
        require(map_room == MAZE_5, "L did not load Maze 5");
        require(world_node_ports(world_node_index(MAZE_5)) & (1u << 1),
                "Maze 5 did not show the lower level it was reached from");
        require(map_vertical_destination(KEY_R) == MAZE_11, "R from Maze 5 did not lead back to Maze 11");
        update(KEY_R);
        render();
        require(map_room == MAZE_11, "R did not return to Maze 11");
    }
    puts("Map one-way vertical links passed walked and unwalked Maze 11 to Maze 5.");
}

// Zork I keeps the bundled story's shared name for both cliff landings.
void check_map_white_cliffs_labels(void) {
    fixture = "White Cliffs map labels";
    fixture_line = 0;
    start_story(0, 7);
    char label[Z_NAME_MAX];
    world_label(ZORK1_WHITE_CLIFFS_BEACH, label);
    require(!strcmp(label, "White Cliffs North"), "the northern landing was not labeled North");
    world_label(ZORK1_WHITE_CLIFFS_SHORE, label);
    require(!strcmp(label, "White Cliffs South"), "the southern landing was not labeled South");
    z_name(ZORK1_WHITE_CLIFFS_SHORE, label, sizeof(label));
    require(!strcmp(label, "White Cliffs Beach"), "the story's name for the landing changed");
    puts("White Cliffs map labels passed.");
}

void check_distinct_map_labels(void) {
    fixture = "Distinct map labels";
    fixture_line = 0;
    static const struct {
        uint8_t chapter, room;
        const char *label, *raw_name;
    } cases[] = {
        {0, 221, "Forest 4", "Forest"}, {0, 87, "Forest 2", "Forest"},
        {0, 32, "Forest 1", "Forest"}, {0, 167, "Forest 3", "Forest"},
        {0, 238, "Forest Path", "Forest Path"},
        {0, 3, "Coal Mine 1", "Coal Mine"}, {0, 173, "Coal Mine 4", "Coal Mine"},
        {0, 37, "Frigid River 1", "Frigid River"}, {0, 182, "Frigid River 5", "Frigid River"},
        {0, 52, "Mirror North", "Mirror Room"}, {0, 110, "Mirror South", "Mirror Room"},
        {0, 62, "Cave 1", "Cave"}, {0, 176, "Cave 2", "Cave"},
        {0, 128, "Clearing 1", "Clearing"}, {0, 160, "Clearing 2", "Clearing"},
        {0, 141, "Dead End 1", "Dead End"}, {0, 156, "Dead End 5", "Dead End"},
        {2, 44, "Hallway 1", "Hallway"}, {2, 224, "Hallway 5", "Hallway"},
        {2, 8, "Narrow Room 1", "Narrow Room"}, {2, 221, "Narrow Room 10", "Narrow Room"},
        {2, 23, "Land of Shadow 1", "Land of Shadow"}, {2, 186, "Land of Shadow 8", "Land of Shadow"},
        {2, 45, "Prison Cell 1", "Prison Cell"}, {2, 204, "Prison Cell 2", "Prison Cell"},
        {2, 225, "Prison Cell 3", "Prison Cell"},
        {2, 86, "Dead End 1", "Dead End"}, {2, 138, "Dead End 2", "Dead End"},
        {2, 155, "Dark Place 1", "Dark Place"}, {2, 177, "Dark Place 2", "Dark Place"},
        {2, 28, "Museum Entrance 776", "Museum Entrance"},
        {2, 173, "Museum Entrance 947", "Museum Entrance"},
        {2, 227, "Museum Entrance 948", "Museum Entrance"},
        {2, 84, "Puzzle Entrance 947", "Royal Puzzle Entrance"},
        {2, 143, "Puzzle Entrance 948", "Royal Puzzle Entrance"},
        {2, 130, "Side Room 947", "Side Room"}, {2, 188, "Side Room 948", "Side Room"},
        {2, 66, "Museum 776", "Technology Museum"}, {2, 103, "Jewel 948", "Jewel Room"},
    };
    char label[Z_NAME_MAX];
    start_story(0, 7);
    for (unsigned i = 0; i < sizeof(cases) / sizeof(*cases); i++) {
        if (cases[i].chapter != here.chapter) start_story(cases[i].chapter, 15);
        world_label(cases[i].room, label);
        require(!strcmp(label, cases[i].label), "room label did not match its stable name");
        z_name(cases[i].room, label, sizeof(label));
        require(!strcmp(label, cases[i].raw_name), "the bundled room name changed");
    }

    for (unsigned game = 0; game < CHAPTERS; game++) {
        start_story(game, 7);
        unsigned rooms = z_parent(here.room_object);
        char labels[256][Z_NAME_MAX] = {{0}};
        for (unsigned room = 1; room <= z_object_count(); room++) {
            if (z_parent(room) != rooms) continue;
            world_label((uint8_t)room, labels[room]);
            require(labels[room][0], "a room has an empty map label");
            for (unsigned earlier = 1; earlier < room; earlier++) {
                if (strcmp(labels[earlier], labels[room])) continue;
                fprintf(stderr, "Zork %u rooms %u and %u share map label %s\n",
                        game + 1, earlier, room, labels[room]);
                require(false, "two rooms share a map label");
            }
        }
    }
    puts("Distinct map labels passed for all story rooms.");
}

void check_gameplay_room_labels(void) {
    fixture = "Room labels in gameplay";
    fixture_line = 0;
    restore_checkpoint(0, "qa/mgba-room-gallery/route-data/zork-i-mine-audit/route-238-lit.sav");
    walk_to(3, 87);
    render();
    require(frame_has_label(12, 4, "Forest 2", UI_PAPER) && !strcmp(here.room_name, "Forest"),
            "the gameplay header did not show Forest 2 alongside the original story name");
    walk_to(1, 238);
    tap_button('u');
    expect_screen(PATHS);
    unsigned row = 0;
    while (row < path_count && path_options[row] != 3) row++;
    require(row < path_count, "West missing from Forest Path");
    select_row(row);
    render();
    require(frame_has_label(48, TEXT_Y + 3, "Forest 2", UI_PAPER),
            "the Paths destination did not match the gameplay header");

    restore_checkpoint(2, "qa/mgba-room-gallery/route-data/zork-iii-audit/route-227-lit.sav");
    render();
    require(frame_has_label(12, 4, "Museum Entrance 948", UI_PAPER),
            "the room header clipped or omitted the museum year");
    restore_checkpoint(2, "qa/mgba-room-gallery/route-data/zork-iii-audit/route-177-dark.sav");
    render();
    require(frame_has_label(12, 4, "Darkness", UI_PAPER) &&
            !frame_has_label(12, 4, "Dark Place 2", UI_PAPER),
            "the game exposed a distinct room label in darkness");
    puts("Gameplay room labels passed.");
}

// Times the explored-rooms map on a late-game story: full rebuilds (opening the
// map or changing level with L/R) and cursor moves. Run with --map-bench.
static double bench_now_ms(void) {
    // C11 timespec_get, unlike POSIX clock_gettime, is declared under -std=c11 on glibc too.
    struct timespec now;
    timespec_get(&now, TIME_UTC);
    return now.tv_sec * 1000.0 + now.tv_nsec / 1e6;
}

static void bench_map(unsigned game, const char *route, unsigned seed, const char *stop, const char *save_dir) {
    replay_route_commands(game, route, seed, stop, 1);
    if (save_dir) {
        // Save the late-game story (with its explored map) for timing on the GBA.
        require(write_progress(), "could not save the late-game story");
        char path[512];
        snprintf(path, sizeof path, "%s/zork%u-late.sav", save_dir, game + 1);
        FILE *file = fopen(path, "wb");
        require(file && fwrite(qa_sram, 1, sizeof qa_sram, file) == sizeof qa_sram && !fclose(file),
                "could not write the late-game save");
    }
    open_map();
    render();
    enum { REBUILDS = 40, MOVES = 200 };
    double start = bench_now_ms();
    for (unsigned i = 0; i < REBUILDS; i++) {
        world_ready = false;
        render();
    }
    double rebuild = (bench_now_ms() - start) / REBUILDS;
    static const uint16_t pan[] = {KEY_RIGHT, KEY_DOWN, KEY_LEFT, KEY_UP};
    start = bench_now_ms();
    for (unsigned i = 0; i < MOVES; i++) {
        update(pan[(i / 3) % 4]);
        render();
    }
    double move = (bench_now_ms() - start) / MOVES;
    start = bench_now_ms();
    for (unsigned i = 0; i < REBUILDS; i++) build_world_view();
    double build = (bench_now_ms() - start) / REBUILDS;
    start = bench_now_ms();
    for (unsigned i = 0; i < REBUILDS; i++)
        draw_world_map(&graph, world_nodes, world_count, (int16_t)(world_cx - 1), (int16_t)(world_cy - 1),
                       world_selected, (uint8_t)here.room_object, world_label, map_edge_direction,
                       map_connection_style, (uint8_t)here.room_object, world_route_rooms, world_route_directions, 0);
    double draw = (bench_now_ms() - start) / REBUILDS;
    start = bench_now_ms();
    for (unsigned i = 0; i < REBUILDS; i++) { map_vertical_destination(KEY_L); map_vertical_destination(KEY_R); }
    double vertical = (bench_now_ms() - start) / REBUILDS;
    unsigned root = map_room ? map_room : here.room_object;
    start = bench_now_ms();
    for (unsigned i = 0; i < REBUILDS; i++)
        world_count = world_map_layout(&graph, root, map_patterns(), world_nodes, WORLD_NODE_CAP, map_edge_direction);
    double layout = (bench_now_ms() - start) / REBUILDS;
    build_world_view();
    start = bench_now_ms();
    for (unsigned i = 0; i < REBUILDS; i++)
        for (unsigned n = 0; n < world_count; n++)
            for (unsigned bit = 0; bit < 4; bit++) vertical_exit(world_nodes[n].room, 8 + bit);
    double ports = (bench_now_ms() - start) / REBUILDS;
    printf("  build parts: layout %.3f ms, up/down ports %.3f ms\n", layout, ports);
    printf("  parts: build %.3f ms, draw %.3f ms, up/down hints %.3f ms\n", build, draw, vertical);
    require(nav.screen == MAP, "the map benchmark left the map");
    printf("Zork %u map: %u rooms placed, %u graph edges; rebuild %.3f ms, cursor move %.3f ms (host)\n",
           game + 1, world_count, graph.count, rebuild, move);
}

// Writes the map screen after opening it and after each of a fixed run of
// presses (pans in every direction, recenter, and L/R level changes) to
// DIR/zorkN-map.bin, so two builds can be compared byte for byte.
static void dump_map_frames(unsigned game, const char *route, unsigned seed, const char *stop,
                            const char *dir) {
    replay_route_commands(game, route, seed, stop, 1);
    char path[512];
    snprintf(path, sizeof path, "%s/zork%u-map.bin", dir, game + 1);
    FILE *file = fopen(path, "wb");
    require(file != NULL, "could not write the map dump");
    open_map();
    static const uint16_t presses[] = {
        0, KEY_RIGHT, KEY_RIGHT, KEY_RIGHT, KEY_DOWN, KEY_DOWN, KEY_LEFT, KEY_LEFT, KEY_LEFT, KEY_LEFT,
        KEY_UP, KEY_UP, KEY_UP, KEY_SELECT, KEY_L, KEY_RIGHT, KEY_R, KEY_R, KEY_DOWN, KEY_L, KEY_SELECT,
        KEY_DOWN, KEY_DOWN, KEY_DOWN, KEY_RIGHT, KEY_RIGHT, KEY_UP, KEY_SELECT
    };
    for (unsigned i = 0; i < sizeof presses / sizeof *presses; i++) {
        if (presses[i]) update(presses[i]);
        require(nav.screen == MAP, "the map dump left the map");
        render();
        for (int y = 0; y < SCREEN_H; y++)
            for (int x = 0; x < SCREEN_W; x++) {
                Color pixel = visual_qa_pixel(x, y);
                fwrite(&pixel, sizeof pixel, 1, file);
            }
    }
    require(!fclose(file), "could not finish the map dump");
}

void run_map_dump(const char *dir) {
    dump_map_frames(0, "tests/fixtures/zork1-button-route.tsv", 7, "enter stone barrow", dir);
    dump_map_frames(1, "tests/fixtures/zork2-button-route.tsv", 4372, "open secret door", dir);
    dump_map_frames(2, "tests/fixtures/zork3-button-route.tsv", 15, "open bronze door", dir);
}

// With a directory, also writes zork1-late.sav ... zork3-late.sav there.
void run_map_bench(const char *save_dir) {
    bench_map(0, "tests/fixtures/zork1-button-route.tsv", 7, "enter stone barrow", save_dir);
    bench_map(1, "tests/fixtures/zork2-button-route.tsv", 4372, "open secret door", save_dir);
    bench_map(2, "tests/fixtures/zork3-button-route.tsv", 15, "open bronze door", save_dir);
}
