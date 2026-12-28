// Writes a menu-only winning route from a button route: every command the
// source sends from Enter command is sent from Paths or an object's menu
// instead, so the route can earn Controller in Hand. Run with
//   build/button-replay-test --menu-route GAME SEED SOURCE OUTPUT
// The output is a button route in the same format, checked by run_route.
// `make menu-routes` writes all three.

#include "button_replay.h"
#include "story/attributes.h"
#include "story/zork1/ids.h"

static FILE *menu_out;
static char menu_keys[4096];

static void begin_row(void) {
    expect_screen(EXPLORE);
    menu_keys[0] = 0;
    tap_record = menu_keys;
    tap_record_len = 0;
    tap_record_cap = sizeof menu_keys;
}

static void end_row(void) {
    tap_record = NULL;
    require(status.busy, "the menu route did not submit a command");
    char command[COMMAND_SIZE];
    strcpy(command, pending_command);
    finish_turn();
    fprintf(menu_out, "%u\t%u\t%s\t%s\n", z_global(Z_GLOBAL_LOCATION), z_global(Z_GLOBAL_SCORE), menu_keys, command);
}

static unsigned direction_of(const char *command) {
    static const char *const words[][2] = {
        {"north", "n"}, {"east", "e"}, {"south", "s"}, {"west", "w"}, {"northeast", "ne"}, {"southeast", "se"},
        {"southwest", "sw"}, {"northwest", "nw"}, {"up", "u"}, {"down", "d"}, {"in", "in"}, {"out", "exit"},
    };
    for (unsigned i = 0; i < sizeof words / sizeof *words; i++)
        if (!strcmp(command, words[i][0]) || !strcmp(command, words[i][1])) return i;
    return GRAPH_DIR_OTHER;
}

// Paths lists only exits the story can take, so a refused move has no row.
static bool in_paths(unsigned direction) {
    collect_paths();
    if (direction < sizeof(path_alias) && path_alias[direction] != GRAPH_DIR_OTHER) direction = path_alias[direction];
    for (unsigned row = 0; row < path_count; row++)
        if (path_options[row] == direction) return true;
    return false;
}

static void walk_direction(unsigned direction) {
    begin_row();
    // Enter command starts from Room actions, which clears the focus. Do the
    // same so the room keeps the focus the source route left it with.
    if (focus < here.nearby.count) tap_button('b');
    tap_button('u');
    expect_screen(PATHS);
    if (direction < sizeof(path_alias) && path_alias[direction] != GRAPH_DIR_OTHER) direction = path_alias[direction];
    unsigned row = 0;
    while (row < path_count && path_options[row] != direction) row++;
    if (row == path_count) {
        fprintf(stderr, "%s:%u: %s is not in Paths in room %u\n", fixture, fixture_line,
                direction < GRAPH_DIR_OTHER ? path_names[direction] : "?", here.room_object);
        exit(EXIT_FAILURE);
    }
    select_row(row);
    tap_button('a');
    end_row();
}

static void back_to_explore(void) {
    for (unsigned i = 0; nav.screen != EXPLORE && i < 8; i++) tap_button('b');
    expect_screen(EXPLORE);
}

static bool same_command(Action action, const char *value, const char *target) {
    char line[COMMAND_SIZE];
    return action_command(action, action_object, value, line) && !strcmp(line, target);
}

// Looks through the open action list (and its More actions groups) for a row
// that sends target, and sends it.
static bool choose_matching_action(const char *target, bool groups) {
    for (unsigned row = 0; row < action_count; row++) {
        Action action = action_list[row];
        if ((action.kind == DO_OBJECT || action.kind == DO_LITERAL) && same_command(action, NULL, target)) {
            select_row(row);
            tap_button('a');
            return true;
        }
        if (action.kind == PICK_TARGET || action.kind == PICK_ITEM || action.kind == PICK_SELF) {
            select_row(row);
            tap_button('a');
            if (nav.screen != SECOND_OBJECT) continue;
            for (unsigned choice = 0; choice < second.count; choice++) {
                char noun[Z_NAME_MAX];
                story_parser_noun(second.id[choice], noun);
                if (same_command(action, noun, target)) {
                    select_row(choice);
                    tap_button('a');
                    return true;
                }
            }
            tap_button('b');
        }
    }
    if (!groups) return false;
    Screen list = nav.screen;
    for (unsigned row = 0; row < action_count; row++) {
        if (action_list[row].kind != SHOW_CATEGORIES) continue;
        select_row(row);
        tap_button('a');
        expect_screen(CATEGORIES);
        unsigned count = list_count();
        for (unsigned group = 0; group < count; group++) {
            select_row(group);
            tap_button('a');
            if (nav.screen == GROUP && choose_matching_action(target, false)) return true;
            if (nav.screen != CATEGORIES) tap_button('b');
        }
        tap_button('b');
        require(nav.screen == list, "More actions did not return to its list");
        break;
    }
    return false;
}

static bool open_object_menu(unsigned id) {
    for (unsigned row = 0; row < carried.count; row++) {
        if (carried.id[row] != id) continue;
        tap_button('s');
        expect_screen(BAG);
        select_row(row);
        tap_button('a');
        return nav.screen == VERBS;
    }
    for (unsigned row = 0; row < here.nearby.count; row++) {
        if (here.nearby.id[row] != id) continue;
        open_room_actions();
        room_option("Nearby objects");
        expect_screen(NEARBY);
        select_row(row);
        tap_button('a');
        return nav.screen == VERBS;
    }
    return false;
}

// Sends target from an object's menu: first the objects whose name it uses.
static void menu_command(const char *target) {
    begin_row();
    unsigned ids[2 * TARGET_LIMIT], count = 0;
    for (unsigned pass = 0; pass < 2; pass++) {
        const Targets *lists[] = {&carried, &here.nearby};
        for (unsigned l = 0; l < 2; l++) {
            for (unsigned i = 0; i < lists[l]->count; i++) {
                unsigned id = lists[l]->id[i];
                char noun[Z_NAME_MAX];
                story_parser_noun(id, noun);
                bool named = *noun && strstr(target, noun);
                if (named != (pass == 0)) continue;
                bool seen = false;
                for (unsigned j = 0; j < count; j++) seen |= ids[j] == id;
                if (!seen) ids[count++] = id;
            }
        }
    }
    for (unsigned i = 0; i < count; i++) {
        if (!open_object_menu(ids[i])) {
            back_to_explore();
            continue;
        }
        if (choose_matching_action(target, true)) {
            end_row();
            return;
        }
        back_to_explore();
    }
    fprintf(stderr, "%s:%u: no menu sends '%s' in room %u\n", fixture, fixture_line, target, here.room_object);
    for (unsigned i = 0; i < carried.count; i++) {
        char noun[Z_NAME_MAX];
        story_parser_noun(carried.id[i], noun);
        fprintf(stderr, "  carried %u %s\n", carried.id[i], noun);
    }
    for (unsigned i = 0; i < here.nearby.count; i++) {
        char noun[Z_NAME_MAX];
        story_parser_noun(here.nearby.id[i], noun);
        fprintf(stderr, "  nearby %u %s\n", here.nearby.id[i], noun);
    }
    fprintf(stderr, "  last reply: %.*s\n", (int)response_size, response);
    exit(EXIT_FAILURE);
}

// Walks to room along known passages, one Paths step at a time.
static void travel_to(unsigned room) {
    for (unsigned steps = 0; here.room_object != room; steps++) {
        require(steps < 80, "travel did not reach its room");
        route_destination = (uint8_t)room;
        refresh_route_guidance();
        if (!world_route_len) {
            fprintf(stderr, "%s:%u: no known way from room %u to room %u\n", fixture, fixture_line,
                    here.room_object, room);
            exit(EXIT_FAILURE);
        }
        unsigned direction = world_route_directions[0];
        route_destination = 0;
        refresh_route_guidance();
        walk_direction(direction);
    }
}

// Whether Paths lists command as the room's command exit, such as entering Zork I's barrow.
static bool paths_command_row(const char *command) {
    const char *exit_command = NULL;
    return command_exit(here.chapter, here.room_object, NULL, &exit_command) && !strcmp(exit_command, command);
}

static bool room_option_row(const char *command) {
    for (unsigned option = 0; option < ROOM_OPTION_COUNT; option++)
        if (room_options[option].command && !strcmp(room_options[option].command, command)) return true;
    return false;
}

static bool row_fields(char *line, unsigned *room, unsigned *score, char **keys, char **command) {
    if (line[0] == '#' || line[0] == '\n' || line[0] == '\r') return false;
    char *fields[4];
    fields[0] = line;
    for (unsigned i = 1; i < 4; i++) {
        fields[i] = strchr(fields[i - 1], '\t');
        require(fields[i] != NULL, "malformed button route row");
        *fields[i]++ = 0;
    }
    fields[3][strcspn(fields[3], "\r\n")] = 0;
    *room = (unsigned)atoi(fields[0]);
    *score = (unsigned)atoi(fields[1]);
    *keys = fields[2];
    *command = fields[3];
    return true;
}

// Zork I's route has two spoken words, and this one speaks neither. The cyclops sleeps
// after the lunch and a drink of water instead of fleeing from ULYSSES, which
// leaves his strange passage shut, so the route walks home through the
// grating. Closing the dam's gates after draining the reservoir quiets the
// Loud Room instead of ECHO.
static bool sword_dropped, thief_fought, wrench_carried;

static bool zork1_substitute(unsigned room, const char *command, bool *skip_next) {
    // The lunch and the bottle are too heavy to carry with everything else,
    // so the sword stays in the Troll Room once the troll is dead rather than
    // going home to the Living Room.
    if (!strcmp(command, "drop sword") && sword_dropped) return true;
    // The thief fight turns on the story's dice, which this route's extra
    // moves shift. Keep attacking until he falls, however many blows it takes.
    if (!strcmp(command, "attack thief with nasty knife")) {
        if (thief_fought) return true;
        thief_fought = true;
        for (unsigned blow = 0; z_parent(ZORK1_THIEF) == here.room_object; blow++) {
            require(blow < 20, "the thief outlasted twenty blows");
            menu_command(command);
            if (text_has(response, "You have died")) {
                fprintf(stderr, "%s:%u: the thief won the fight\n", fixture, fixture_line);
                exit(3);
            }
        }
        return true;
    }
    if (!strcmp(command, "ulysses")) {
        menu_command("give lunch to cyclops");
        menu_command("give water to cyclops");
        return true;
    }
    if (room == ZORK1_STRANGE_PASSAGE) {
        travel_to(ZORK1_LIVING_ROOM);
        *skip_next = true;
        return true;
    }
    if (!strcmp(command, "echo")) {
        travel_to(ZORK1_DAM);
        menu_command("take wrench");
        menu_command("turn bolt with wrench");
        // The reservoir refills a few moves after the gates close, so the
        // wrench comes along to the Loud Room.
        travel_to(ZORK1_LOUD_ROOM);
        wrench_carried = true;
        return true;
    }
    return false;
}

// Whether a source row opens something open or takes something held. The menus
// leave out an action like that, so the route has to spend its turn another way.
static bool already_done(const char *command) {
    bool opens = !strncmp(command, "open ", 5), takes = !strncmp(command, "take ", 5);
    if (!opens && !takes) return false;
    const Targets *list = takes ? &carried : &here.nearby;
    for (unsigned i = 0; i < list->count; i++) {
        char noun[Z_NAME_MAX];
        story_parser_noun(list->id[i], noun);
        if (strcmp(noun, command + 5)) continue;
        return opens ? z_attr(list->id[i], ATTR_OPEN)
                     : z_parent(list->id[i]) == chapters[here.chapter].player;
    }
    return false;
}

static void spend_turn_looking(void) {
    begin_row();
    open_room_actions();
    room_option("Look");
    end_row();
}

// How many moves each source row took, by line, from a plain replay of it.
enum { SOURCE_LINES = 2048 };
static uint16_t source_moves[SOURCE_LINES];

static void measure_source(unsigned game, unsigned seed, const char *source) {
    fixture = source;
    fixture_line = 0;
    memset(award_ledger, 0, sizeof award_ledger);
    start_story(game, seed);
    FILE *in = fopen(source, "r");
    require(in != NULL, "could not open the source route");
    char line[1024];
    while (fgets(line, sizeof line, in)) {
        fixture_line++;
        unsigned room, score;
        char *keys, *command;
        if (!row_fields(line, &room, &score, &keys, &command)) continue;
        unsigned before = z_global(Z_GLOBAL_MOVES);
        for (const char *key = keys; *key; key++) tap_button(*key);
        finish_turn();
        if (fixture_line < SOURCE_LINES) source_moves[fixture_line] = (uint16_t)(z_global(Z_GLOBAL_MOVES) - before);
    }
    fclose(in);
}

void write_menu_route(unsigned game, unsigned seed, const char *source, const char *output) {
    measure_source(game, seed, source);
    fixture = source;
    fixture_line = 0;
    memset(award_ledger, 0, sizeof award_ledger);
    start_story(game, seed);
    FILE *in = fopen(source, "r");
    menu_out = fopen(output, "w");
    require(in && menu_out, "could not open the menu route files");
    fprintf(menu_out, "# Room and score after command, button taps, and expected submitted command.\n"
                      "# a/b = A/B, u/d = Up/Down, </> = Left/Right, l/r = L/R, s/t = Select/Start.\n"
                      "# Written by build/button-replay-test --menu-route from %s: no Enter command.\n",
            strrchr(source, '/') ? strrchr(source, '/') + 1 : source);
    char line[1024];
    bool skip_next = false, pack_lunch = false, lunch_packed = false;
    unsigned skip_room = 0;
    sword_dropped = thief_fought = wrench_carried = false;
    while (fgets(line, sizeof line, in)) {
        fixture_line++;
        unsigned room, score;
        char *keys, *command;
        if (!row_fields(line, &room, &score, &keys, &command)) continue;
        // MENU_EXTRA_WAITS=LINE:COUNT,... waits COUNT times before a source line,
        // to shift the story's dice ahead of a fight. In Zork I, one wait early
        // on (source line 20) lets the sword beat the troll, and one in the
        // Living Room (line 165) before the walk back to the thief lets the
        // knife win.
        const char *extra = getenv("MENU_EXTRA_WAITS");
        if (!extra && game == 0) extra = "20:1,165:1";
        for (; extra && *extra; extra = strchr(extra, ',') ? strchr(extra, ',') + 1 : "") {
            unsigned at = 0, count = 0;
            if (sscanf(extra, "%u:%u", &at, &count) != 2 || at != fixture_line) continue;
            for (unsigned i = 0; i < count; i++) {
                begin_row();
                open_room_actions();
                room_option("Wait");
                end_row();
            }
        }
        if (skip_next) {
            skip_next = false;
            if (room == ZORK1_LIVING_ROOM && !strcmp(command, "east")) continue;
        }
        if (skip_room) {
            bool skip = room == skip_room;
            skip_room = 0;
            if (skip) continue;
        }
        if (game == 0) {
            if (zork1_substitute(room, command, &skip_next)) continue;
            // The lunch and the bottle are packed on the first visit to the kitchen.
            pack_lunch = !lunch_packed && room == ZORK1_KITCHEN;
            lunch_packed |= pack_lunch;
        }
        unsigned direction = direction_of(command);
        if (direction != GRAPH_DIR_OTHER && (keys[0] != 'u' || game == 0)) {
            if (!in_paths(direction)) {
                // Paths leaves out a move the story refuses. A refusal still takes
                // a turn, so Look stands in for it and keeps the story's clocks in step.
                require(room == here.room_object, "a move the menu route needs is missing from Paths");
                fprintf(stderr, "%s:%u: Look stands in for the refused move '%s' in room %u\n", fixture,
                        fixture_line, command, room);
                spend_turn_looking();
                continue;
            }
            walk_direction(direction);
        } else if (already_done(command)) {
            spend_turn_looking();
        } else if (game == 0 && room_option_row(command)) {
            // A wait stops early when a clock speaks up, and the sleeping cyclops
            // ends it sooner than the fleeing one did, so wait until the source's
            // moves have passed.
            unsigned target = z_global(Z_GLOBAL_MOVES) + (fixture_line < SOURCE_LINES ? source_moves[fixture_line] : 0);
            do {
                begin_row();
                open_room_actions();
                unsigned option = 0;
                while (strcmp(room_options[option].command ? room_options[option].command : "", command)) option++;
                room_option(room_options[option].name);
                end_row();
            } while (!strcmp(command, "wait") && z_global(Z_GLOBAL_MOVES) < target);
        } else if (game == 0 && paths_command_row(command)) {
            walk_direction(PATH_COMMAND);
        } else if (game == 0 && strncmp(command, "say ", 4) && strncmp(command, "answer ", 7) &&
                   strncmp(command, "hello ", 6) && !strchr(command, ',')) {
            // Zork I carries the lunch and the bottle for a while, which moves
            // rows in the bag and in the lists of things to use, so each command
            // is found again in its object's menu rather than replayed.
            menu_command(command);
        } else {
            begin_row();
            for (const char *key = keys; *key; key++) tap_button(*key);
            if (!status.busy || strcmp(pending_command, command)) {
                fprintf(stderr, "%s:%u: replayed keys sent '%s', not '%s'\n", fixture, fixture_line,
                        status.busy ? pending_command : "(nothing)", command);
                exit(EXIT_FAILURE);
            }
            end_row();
        }
        if (here.room_object != room) {
            fprintf(stderr, "%s:%u: after '%s' the menu route is in room %u, the source in %u\n  reply: %.*s\n",
                    fixture, fixture_line, command, here.room_object, room, (int)response_size, response);
            exit(EXIT_FAILURE);
        }
        if (game == 0 && !sword_dropped && room == ZORK1_TROLL_ROOM && !strcmp(command, "look") &&
            z_parent(ZORK1_TROLL) != ZORK1_TROLL_ROOM) {
            sword_dropped = true;
            menu_command("drop sword");
        }
        if (wrench_carried && !strcmp(command, "take platinum bar")) {
            // The route crosses the reservoir bed later, so open the gates again
            // and leave the wrench at the dam, then rejoin the route at the Round Room.
            wrench_carried = false;
            travel_to(ZORK1_DAM);
            menu_command("turn bolt with wrench");
            menu_command("drop wrench");
            travel_to(ZORK1_ROUND_ROOM);
            skip_room = ZORK1_ROUND_ROOM;
        }
        if (pack_lunch) {
            pack_lunch = false;
            menu_command("open brown sack");
            menu_command("take lunch");
            menu_command("close brown sack");
            menu_command("take glass bottle");
        }
    }
    fclose(in);
    fclose(menu_out);
    require(!(award_attempt & ATTEMPT_TYPED_COMMAND), "the menu route used Enter command");
    printf("Zork %u menu route written to %s.\n", game + 1, output);
}
