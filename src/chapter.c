#include "chapter.h"
#include "scenes.h"
#include "visual_state.h"

extern const uint8_t story_zork1[], story_zork1_end[], story_zork2[], story_zork2_end[], story_zork3[], story_zork3_end[];

const Chapter chapters[3] = {
    {"Zork I", "The Great Underground Empire", story_zork1, story_zork1_end, 44, 5, art_west},
    {"Zork II", "The Wizard of Frobozz", story_zork2, story_zork2_end, 40, 12, art_barrow},
    {"Zork III", "The Dungeon Master", story_zork3, story_zork3_end, 35, 10, art_stairway},
};

const char *const path_names[12] = {"North", "East", "South", "West", "Northeast", "Southeast", "Southwest", "Northwest",
                                  "Up", "Down", "In", "Out"};
const char *const path_commands[12] = {"n", "e", "s", "w", "ne", "se", "sw", "nw", "up", "down", "in", "out"};
const uint8_t path_properties[12] = {31, 30, 28, 29, 27, 25, 24, 26, 23, 22, 21, 20};

bool story_dark(unsigned chapter) {
    // LIT is at a different global index in each of the bundled releases.
    static const uint8_t globals[] = {51, 52, 62};
    return z_global(globals[chapter]) == 0;
}

static unsigned item_tree_weight(unsigned object, unsigned size_property, unsigned depth) {
    const uint8_t *size;
    unsigned length = z_property(object, size_property, &size);
    // The default SIZE property is 5 in all three bundled story files.
    unsigned weight = length == 1 ? size[0] : length == 2 ? (size[0] << 8) | size[1] : 5;
    if (!depth) return weight;
    for (unsigned child = z_child(object), remaining = z_object_count();
         child && remaining; child = z_sibling(child), remaining--)
        weight += item_tree_weight(child, size_property, depth - 1);
    return weight;
}

unsigned story_item_weight(unsigned chapter, unsigned object) {
    static const uint8_t size_properties[] = {15, 14, 13};
    static const uint8_t worn_attributes[] = {0, ZORK2_ATTR_WORN, ZORK3_ATTR_WORN}; // Zork I has nothing to wear
    if (z_parent(object) == chapters[chapter].player && z_attr(object, worn_attributes[chapter]))
        return 1;
    return item_tree_weight(object, size_properties[chapter], 16);
}

unsigned story_carried_weight(unsigned chapter) {
    unsigned weight = 0;
    for (unsigned item = z_child(chapters[chapter].player), remaining = z_object_count();
         item && remaining; item = z_sibling(item), remaining--)
        weight += story_item_weight(chapter, item);
    return weight;
}

bool story_drafty_squeeze_fits(void) {
    // The squeeze checks each item, including its contents, against SIZE 4.
    enum { SIZE_PROPERTY = 15, ITEM_LIMIT = 4 };
    for (unsigned item = z_child(chapters[0].player), remaining = z_object_count();
         item && remaining; item = z_sibling(item), remaining--)
        if (item_tree_weight(item, SIZE_PROPERTY, 16) > ITEM_LIMIT) return false;
    return true;
}

unsigned story_carrying_capacity(unsigned chapter) {
    static const uint8_t load_allowed_globals[] = {70, 67, 83};
    // The story includes the player's fixed SIZE in its limit. The Bag shows
    // only the portion available for carried items.
    enum { PLAYER_BASE_WEIGHT = 5 };
    unsigned limit = z_global(load_allowed_globals[chapter]) + z_carrying_capacity_bonus();
    return limit > PLAYER_BASE_WEIGHT ? limit - PLAYER_BASE_WEIGHT : 0;
}

bool story_touched(unsigned chapter, unsigned object) {
    static const uint8_t touched[] = {ZORK1_ATTR_TOUCHED, ZORK2_ATTR_TOUCHED, ZORK3_ATTR_TOUCHED};
    return z_attr(object, touched[chapter]);
}

bool story_invisible(unsigned chapter, unsigned object) {
    static const uint8_t invisible[] = {ZORK1_ATTR_INVISIBLE, ZORK2_ATTR_INVISIBLE, ZORK3_ATTR_INVISIBLE};
    return z_attr(object, invisible[chapter]);
}

bool story_transparent(unsigned chapter, unsigned object) {
    static const uint8_t transparent[] = {ZORK1_ATTR_TRANSPARENT, ZORK2_ATTR_TRANSPARENT, ZORK3_ATTR_TRANSPARENT};
    return z_attr(object, transparent[chapter]);
}

static bool is_letter(char ch) { return (ch >= 'a' && ch <= 'z') || (ch >= 'A' && ch <= 'Z'); }

// True when `word` appears in `text` as a whole word (case-insensitive), optionally plural.
static bool has_word(const char *text, const char *word) {
    for (const char *p = text; *p; p++) {
        if (p != text && is_letter(p[-1])) continue;
        unsigned i = 0;
        while (word[i] && p[i] && text_lower(word[i]) == text_lower(p[i])) i++;
        if (word[i]) continue;
        if (text_lower(p[i]) == 's') i++;
        if (!is_letter(p[i])) return true;
    }
    return false;
}

static bool name_has_any(const char *text, const char *const *words, unsigned count) {
    for (unsigned i = 0; i < count; i++)
        if (has_word(text, words[i])) return true;
    return false;
}

const Color *story_scene(unsigned chapter, const char *room) {
    static const Color *(*const scenes[])(const char *room) = {zork1_scene, zork2_scene, zork3_scene};
    const Color *art = chapter < sizeof(scenes) / sizeof(*scenes) ? scenes[chapter](room) : NULL;
    if (art) return art;
    // Generic art for rooms without dedicated scenes, chosen by whole words in the room name
    // (an optional plural "s" allowed), so "Damp Cave" is a cave rather than a dam.
    static const char *const forest[] = {"forest", "clearing", "tree"};
    static const char *const water[] = {"river", "water", "lake", "shore", "ford", "reservoir", "bridge", "stream"};
    static const char *const cave[] = {"cave", "crawl", "tunnel", "maze", "mine", "cavern", "chasm", "ledge",
                                       "passage", "ravine", "canyon"};
    if (name_has_any(room, forest, sizeof(forest) / sizeof(*forest))) return art_forest;
    if (name_has_any(room, water, sizeof(water) / sizeof(*water))) return art_water;
    if (name_has_any(room, cave, sizeof(cave) / sizeof(*cave))) return art_cavern;
    return art_hall;
}

static void raw_noun(unsigned id, char buffer[Z_NAME_MAX]) {
    static const char *const extra[] = {"me", "north wall", "east wall", "south wall", "west wall"};
    if (id >= TARGET_SELF && id <= TARGET_WEST_WALL) {
        buffer[0] = 0;
        append_text(buffer, Z_NAME_MAX, extra[id - TARGET_SELF]);
    } else z_name(id, buffer, Z_NAME_MAX);
}

void story_noun(unsigned id, char buffer[Z_NAME_MAX]) {
    static const struct { const char *name, *noun; } aliases[] = {
        {"matchbook", "match"}, {"pair of candles", "candles"},
        {"quantity of water", "water"}, {"quantity of salty water", "salty water"},
        {"china teapot", "teapot"}, {"wooden bucket", "bucket"}, {"pool of tears", "pool"},
        {"shiny object", "object"}, {"pile of plastic", "plastic"}, {"hand-held air pump", "pump"},
        {"Wizard's magic wand", "wand"}, {"Wizard of Frobozz", "wizard"}, {"enormous menhir", "menhir"},
        {"Frobozz Magic Grue Repellent", "repellent"}, {"red hot brass bell", "bell"},
        {"jewel-encrusted egg", "egg"}, {"very ancient book", "book"},
        {"cake frosted with green letters", "green cake"}, {"cake frosted with blue letters", "blue cake"},
        {"cake frosted with orange letters", "orange cake"}, {"cake frosted with red letters", "red cake"},
        {"red crystal sphere", "red sphere"}, {"blue crystal sphere", "blue sphere"},
        {"clear crystal sphere", "clear sphere"}, {"black crystal sphere", "black sphere"},
        {"door made of oak", "door"}, {"door partly covered in cobwebs", "door"},
        {"Entrance to Hades", "gate"},
        {"golden dragon statuette", "statuette"}, {"portrait of J. Pierpont Flathead", "portrait"},
        {"gigantic dog collar", "collar"}, {"three-headed dog", "cerberus"},
        {"priceless zorkmid", "coin"}, {"heavy but invisible liquid", "potion"},
        {"huge red dragon", "dragon"},
        {"number of ghosts", "ghosts"}, {"Gnome of Zurich", "gnome"},
        {"Guardians of Zork", "guardians"}, {"rock structure", "crystal"}
    };
    raw_noun(id, buffer);
    for (unsigned i = 0; i < sizeof(aliases) / sizeof(aliases[0]); i++) {
        if (!text_equal(buffer, aliases[i].name)) continue;
        buffer[0] = 0;
        append_text(buffer, Z_NAME_MAX, aliases[i].noun);
        return;
    }
}

// A token the dictionary can't match makes the story print "I don't know the
// word ...". Ask the VM's tokenizer directly so its six-Z-character limit and
// punctuation separators stay in sync with the parser.
typedef struct { char token[Z_NAME_MAX]; bool known; } DictionaryToken;
static DictionaryToken dictionary_tokens[16];
static unsigned dictionary_token_generation;

static bool dictionary_has(const char *token) {
    unsigned generation = z_story_generation();
    if (generation != dictionary_token_generation) {
        dictionary_token_generation = generation;
        for (unsigned i = 0; i < sizeof(dictionary_tokens) / sizeof(*dictionary_tokens); i++) {
            dictionary_tokens[i].token[0] = 0;
            dictionary_tokens[i].known = false;
        }
    }
    unsigned slot = 0;
    for (const char *p = token; *p; p++) slot = (slot * 31u + (uint8_t)text_lower(*p)) & 15u;
    DictionaryToken *entry = &dictionary_tokens[slot];
    if (entry->token[0] && text_equal(entry->token, token)) return entry->known;
    bool known = z_dictionary_phrase_known(token);
    entry->token[0] = 0;
    append_text(entry->token, sizeof(entry->token), token);
    entry->known = known;
    return known;
}

void story_parser_noun(unsigned id, char buffer[Z_NAME_MAX]) {
    buffer[0] = 0;
    char source[Z_NAME_MAX];
    story_noun(id, source);
    char kept[Z_NAME_MAX] = {0};
    unsigned used = 0;
    bool first = true;
    const char *cursor = source;
    while (*cursor) {
        while (*cursor == ' ') cursor++;
        if (!*cursor) break;
        const char *start = cursor;
        while (*cursor && *cursor != ' ') cursor++;
        char token[Z_NAME_MAX] = {0};
        unsigned len = (unsigned)(cursor - start);
        if (len >= sizeof(token)) len = sizeof(token) - 1;
        for (unsigned i = 0; i < len; i++) token[i] = start[i];
        if (dictionary_has(token)) {
            if (!first && used + 1 < sizeof(kept)) kept[used++] = ' ';
            for (unsigned i = 0; i < len && used + 1 < sizeof(kept); i++) kept[used++] = token[i];
            kept[used] = 0;
            first = false;
        }
    }
    // An object with no known noun cannot be addressed by the story parser.
    // Leave it out of focus rather than offering an action that will fail at
    // tokenization.
    if (used) append_text(buffer, Z_NAME_MAX, kept);
}

void story_name(unsigned chapter, unsigned id, char buffer[Z_NAME_MAX]) {
    raw_noun(id, buffer);
    if (id == TARGET_SELF) {
        buffer[0] = 0;
        append_text(buffer, Z_NAME_MAX, "Yourself");
    } else if (chapter && text_equal(buffer, "lamp")) {
        buffer[0] = 0;
        append_text(buffer, Z_NAME_MAX, "Brass lantern");
    } else if (buffer[0] >= 'a' && buffer[0] <= 'z') {
        buffer[0] -= 'a' - 'A';
    }
}

bool story_parser_rejected(const char *reply) {
    return text_has(reply, "I don't know the word") ||
           text_has(reply, "You used the word") ||
           text_has(reply, "You can't use multiple direct objects with") ||
           text_has(reply, "I don't understand that sentence") ||
           text_has(reply, "That sentence isn't one I recognize") ||
           text_has(reply, "That sentence is not one I recognize");
}

static bool parser_cannot_find_target(const char *reply) {
    return text_has(reply, "You can't see any") || text_has(reply, "I don't see any") ||
           text_has(reply, "You're not at") || text_has(reply, "You are not at") ||
           text_has(reply, "There is no ");
}

// A display name can contain words that the story parser doesn't accept as a
// noun phrase. Check the full name, then its individual words, so focus only
// lands on a target the player's action menus can actually address.
static bool target_noun_resolves(const char *noun) {
    bool multiword = false;
    for (const char *p = noun; *p; p++) if (*p == ' ') multiword = true;
    if (!multiword) return true;
    char line[Z_NAME_MAX + 8] = "examine ", reply[96];
    if (!append_text(line, sizeof(line), noun)) return false;
    if (!z_probe_menu(line, reply, sizeof(reply), 20000)) return false;
    if (!story_parser_rejected(reply) && !parser_cannot_find_target(reply)) return true;

    const char *word = noun;
    while (*word) {
        while (*word == ' ') word++;
        if (!*word) break;
        const char *end = word;
        while (*end && *end != ' ') end++;
        char candidate[Z_NAME_MAX] = {0};
        unsigned length = (unsigned)(end - word);
        if (length >= sizeof(candidate)) length = sizeof(candidate) - 1;
        for (unsigned i = 0; i < length; i++) candidate[i] = word[i];
        line[0] = 0;
        append_text(line, sizeof(line), "examine ");
        append_text(line, sizeof(line), candidate);
        if (z_probe_menu(line, reply, sizeof(reply), 20000) &&
            !story_parser_rejected(reply) && !parser_cannot_find_target(reply)) return true;
        word = end;
    }
    return false;
}

static bool add_object(Targets *list, unsigned id, unsigned chapter) {
    unsigned player = chapters[chapter].player;
    if (list->count == TARGET_LIMIT || !id || id > z_object_count() || id == player) return false;
    // Object 154 is the static, unicorn-shaped hedge. The live unicorn is
    // object 26 and appears in the North End only after leaving the gazebo.
    // Don't offer the hedge proxy in the Gazebo, central garden, or North End
    // where no such topiary is drawn; the live actor is selectable in the
    // North End when the story state places it there.
    if (chapter == 1 && id == ZORK2_UNICORN_154 &&
        (z_global(Z_GLOBAL_LOCATION) == ZORK2_GAZEBO_16 || z_global(Z_GLOBAL_LOCATION) == ZORK2_FORMAL_GARDEN ||
            z_global(Z_GLOBAL_LOCATION) == ZORK2_NORTH_END_OF_GARDEN)) return false;
    // The Kennel's local list cites the Menhir Room's stone; the Kennel text
    // and art show only bones and the dog collar.
    if (chapter == 1 && id == ZORK2_MENHIR_84 && z_global(Z_GLOBAL_LOCATION) == ZORK2_KENNEL) return false;
    // These remote demon-order targets are elsewhere in the dungeon.
    if (chapter == 1 && z_global(Z_GLOBAL_LOCATION) == ZORK2_PENTAGRAM_ROOM && (id == ZORK2_MENHIR_166 ||
        id == ZORK2_CERBERUS_208 || id == ZORK2_TROPHY_CABINET_222))
        return false;
    // The Zork I staircase is only exposed after the living-room trap door is
    // opened. Before that, the rug or closed hatch covers the stairs entirely.
    if (chapter == 0 && id == ZORK1_STAIRS && z_global(Z_GLOBAL_LOCATION) == ZORK1_LIVING_ROOM &&
        !z_attr(ZORK1_TRAP_DOOR, ATTR_OPEN)) return false;
    // The Chasm description has a crack and paths, but no stairs. Reservoir
    // North's view faces south across the basin while its stairs leave north,
    // behind the camera. Keep both routes in Paths without a false scene target.
    if (chapter == 0 && id == ZORK1_STAIRS &&
        (z_global(Z_GLOBAL_LOCATION) == ZORK1_CHASM ||
            z_global(Z_GLOBAL_LOCATION) == ZORK1_RESERVOIR_NORTH)) return false;
    // In the Engravings Room, the staircase exists only after the secret door
    // opens; before that, the target belongs to the carved wall and is misleading.
    if (chapter == 2 && id == ZORK3_STAIRS && z_global(Z_GLOBAL_LOCATION) == ZORK3_ENGRAVINGS_ROOM &&
        !z_attr(ZORK3_ENGRAVINGS_SECRET_DOOR, ATTR_OPEN)) return false;
    // From the Button Room, the secret door is out of view at the top of the stairs.
    if (chapter == 2 && id == ZORK3_ENGRAVINGS_SECRET_DOOR && z_global(Z_GLOBAL_LOCATION) == ZORK3_BUTTON_ROOM)
        return false;
    // In the Jewel Room, the time machine's seat is visually part of the
    // machine but the story parser explicitly says no seat is visible there.
    if (chapter == 2 && id == ZORK3_MACHINE_SEAT && z_global(Z_GLOBAL_LOCATION) == ZORK3_JEWEL_PRESENT) return false;
    if (chapter == 0 && id == ZORK1_TROLL && visual_state_troll_disappeared()) return false;
    if (story_invisible(chapter, id)) return false;
    if (chapter == 2 && id == ZORK3_CLIFF_MAN && !story_cliff_man_visible()) return false;
    if (chapter == 2 && id == ZORK3_DUNGEON_MASTER_11 && z_global(Z_GLOBAL_LOCATION) == ZORK3_DUNGEON_ENTRANCE)
        return false;
    // The Inside Mirror view lists the guardians locally but does not show them.
    if (chapter == 2 && id == ZORK3_GUARDIANS && z_global(Z_GLOBAL_LOCATION) == ZORK3_MIRROR_INTERIOR) return false;
    // The North Corridor and Parapet local lists mention the prison-cell Master,
    // but the actor (object 1) is the only real presence there. When the actor is
    // absent the proxy is a stale mention, so don't offer "Dungeon Master" at all.
    // The cell views keep the proxy because he is outside the shut door there.
    if (chapter == 2 && id == ZORK3_DUNGEON_MASTER_11 &&
        (z_global(Z_GLOBAL_LOCATION) == ZORK3_NORTH_CORRIDOR || z_global(Z_GLOBAL_LOCATION) == ZORK3_PARAPET) &&
        z_parent(ZORK3_DUNGEON_MASTER_1) != z_global(Z_GLOBAL_LOCATION)) return false;
    char name[Z_NAME_MAX];
    z_name(id, name, sizeof(name));
    if (!*name) return false;
    for (unsigned i = 0; i < list->count; i++) {
        if (list->id[i] == id) return false;
        // Zork III has both an actor and a room-local proxy for the Dungeon Master.
        if (chapter == 2 && ((id == 1 && list->id[i] == 11) || (id == ZORK3_DUNGEON_MASTER_11 && list->id[i] == 1)))
            return false;
    }
    char noun[Z_NAME_MAX];
    story_parser_noun(id, noun);
    if (!*noun) return true; // Don't focus it, but still allow visible contents through it.
    if (!target_noun_resolves(noun)) return false;
    list->id[list->count++] = id;
    return true;
}

static void add_contents(Targets *list, unsigned parent, unsigned chapter, unsigned depth) {
    unsigned vessel = z_parent(chapters[chapter].player);
    unsigned item = z_child(parent);
    for (unsigned i = 0; item && i < z_object_count(); i++, item = z_sibling(item)) {
        bool visible = add_object(list, item, chapter);
        if (visible && depth &&
            (z_attr(item, ATTR_OPEN) || story_transparent(chapter, item) || item == vessel))
            add_contents(list, item, chapter, depth - 1);
    }
}

// A room's local globals are scenery it mentions, not things that are always
// there: Zork I's forest lists the songbird you only hear and the house you can
// only see from afar, and Zork III's lake lists a fish that comes and goes.
// Ask the story itself, then rewind, so only scenery it will discuss is offered.
static bool story_rejects(unsigned id) {
    char noun[Z_NAME_MAX], line[Z_NAME_MAX + 8] = "examine ", reply[32];
    story_parser_noun(id, noun);
    append_text(line, sizeof(line), noun);
    if (!z_probe_menu(line, reply, sizeof(reply), 20000)) return false;
    return story_parser_rejected(reply) || parser_cannot_find_target(reply);
}

void story_targets(unsigned chapter, Targets *room, Targets *bag) {
    unsigned here = z_global(Z_GLOBAL_LOCATION), player = chapters[chapter].player;
    room->count = bag->count = 0;
    add_contents(bag, player, chapter, 4);
    if (story_dark(chapter)) {
        // The outline of the crypt door is visible by its glow.
        if (chapter == 1 && here == ZORK2_CRYPT) add_object(room, 151, chapter);
        return;
    }
    add_contents(room, here, chapter, 4);
    const uint8_t *locals;
    unsigned n = z_property(here, chapters[chapter].local_prop, &locals);
    bool puzzle = chapter == 2 && here == ZORK3_ROYAL_PUZZLE_ROOM;
    for (unsigned i = 0; i < n; i++) {
        unsigned id = locals[i];
        if (puzzle && (id == ZORK3_EASTERN_WALL_42 || id == ZORK3_WESTERN_WALL_104 || id == ZORK3_SOUTHERN_WALL_115 ||
            id == ZORK3_NORTHERN_WALL_187))
            continue;
        unsigned before = room->count;
        add_object(room, id, chapter);
        if (room->count != before && story_rejects(id)) room->count--;
    }
    if (puzzle) {
        for (unsigned id = TARGET_NORTH_WALL; id <= TARGET_WEST_WALL && room->count < TARGET_LIMIT; id++)
            room->id[room->count++] = id;
    }
}

unsigned story_focus_dropped_item(const Targets *previous_bag, unsigned room, const Targets *current_room) {
    for (unsigned i = 0; i < previous_bag->count; i++) {
        unsigned object = previous_bag->id[i];
        if (z_parent(object) != room) continue;
        for (unsigned j = 0; j < current_room->count; j++)
            if (current_room->id[j] == object) return j;
    }
    return current_room->count;
}
