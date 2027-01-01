#include "chapter.h"
#include "story/zork1/ids.h"
#include "story/zork2/ids.h"
#include "story/zork3/ids.h"
#include "scenes.h"
#include "story/core.h"

extern const uint8_t story_zork1[], story_zork1_end[], story_zork2[], story_zork2_end[], story_zork3[], story_zork3_end[];

const Chapter chapters[CHAPTERS] = {
    [CHAPTER_ZORK1] = {
        .title = "Zork I", .subtitle = "The Great Underground Empire",
        .objective = "Find the treasures of the Great Underground Empire and put them in the "
                     "trophy case in the living room of the white house. Treasures earn points "
                     "when you find them and more once they are in the case. "
                     "A perfect score is 350.",
        .credits = "ZORK I: The Great Underground Empire\nInfocom interactive fiction - a fantasy story",
        .legal = "Copyright (c) 1981, 1982, 1983, 1984, 1985, 1986 Infocom, Inc. All rights reserved.\n"
                 "ZORK is a registered trademark of Infocom, Inc.\nRelease 119 / Serial number 880429",
        .story = story_zork1, .end = story_zork1_end, .opening = art_west,
        .player = ZORK1_PLAYER, .local_prop = ZORK1_GLOBAL,
        .lit_global = ZORK1_LIT, .load_allowed_global = ZORK1_LOAD_ALLOWED, .item_size_property = ZORK1_SIZE,
        .touched_attr = ZORK1_ATTR_TOUCHED, .invisible_attr = ZORK1_ATTR_INVISIBLE,
        .transparent_attr = ZORK1_ATTR_TRANSPARENT,
    },
    [CHAPTER_ZORK2] = {
        .title = "Zork II", .subtitle = "The Wizard of Frobozz",
        .objective = "Explore the hidden realm of the Wizard of Frobozz. Avoid his tricks, learn "
                     "to master his magic, and gather the treasures you find. Points come from "
                     "treasures, puzzles and new places. A perfect score is 400.",
        .credits = "ZORK II: The Wizard of Frobozz\nInfocom interactive fiction - a fantasy story",
        .legal = "Copyright (c) 1981, 1982, 1983, 1986 Infocom, Inc. All rights reserved.\n"
                 "ZORK is a registered trademark of Infocom, Inc.\nRelease 63 / Serial number 860811",
        .story = story_zork2, .end = story_zork2_end, .opening = art_barrow,
        .player = ZORK2_PLAYER, .local_prop = ZORK2_GLOBAL,
        .lit_global = ZORK2_LIT, .load_allowed_global = ZORK2_LOAD_ALLOWED, .item_size_property = ZORK2_SIZE,
        .worn_attr = ZORK2_ATTR_WORN, .touched_attr = ZORK2_ATTR_TOUCHED,
        .invisible_attr = ZORK2_ATTR_INVISIBLE, .transparent_attr = ZORK2_ATTR_TRANSPARENT,
    },
    [CHAPTER_ZORK3] = {
        .title = "Zork III", .subtitle = "The Dungeon Master",
        .objective = "Descend to the bottom of the Great Underground Empire, where the Dungeon "
                     "Master awaits. Your quest is to discover his secret purpose. Points "
                     "measure your potential, not your progress, so you can hold all 7 long "
                     "before the end.",
        .credits = "ZORK III: The Dungeon Master\nInfocom interactive fiction - a fantasy story",
        .legal = "Copyright 1982, 1983, 1984, 1986 Infocom, Inc. All rights reserved.\n"
                 "ZORK is a registered trademark of Infocom, Inc.\nRelease 25 / Serial number 860811",
        .story = story_zork3, .end = story_zork3_end, .opening = art_stairway,
        .player = ZORK3_PLAYER, .local_prop = ZORK3_GLOBAL,
        .lit_global = ZORK3_LIT, .load_allowed_global = ZORK3_LOAD_ALLOWED, .item_size_property = ZORK3_SIZE,
        .worn_attr = ZORK3_ATTR_WORN, .touched_attr = ZORK3_ATTR_TOUCHED,
        .invisible_attr = ZORK3_ATTR_INVISIBLE, .transparent_attr = ZORK3_ATTR_TRANSPARENT,
    },
};

const char *const path_names[12] = {"North", "East", "South", "West", "Northeast", "Southeast", "Southwest", "Northwest",
                                  "Up", "Down", "In", "Out"};
const char *const path_commands[12] = {"n", "e", "s", "w", "ne", "se", "sw", "nw", "up", "down", "in", "out"};
const uint8_t path_properties[12] = {PROP_NORTH,     PROP_EAST,      PROP_SOUTH,     PROP_WEST,
                                      PROP_NORTHEAST, PROP_SOUTHEAST, PROP_SOUTHWEST, PROP_NORTHWEST,
                                      PROP_UP,        PROP_DOWN,      PROP_IN,        PROP_OUT};

bool story_dark(unsigned chapter) {
    // LIT is at a different global index in each of the bundled releases.
    return z_global(chapters[chapter].lit_global) == 0;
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
    const Chapter *story = &chapters[chapter];
    if (story->worn_attr && z_parent(object) == story->player && z_attr(object, story->worn_attr))
        return 1;
    return item_tree_weight(object, story->item_size_property, 16);
}

unsigned story_carried_weight(unsigned chapter) {
    unsigned weight = 0;
    for (unsigned item = z_child(chapters[chapter].player), remaining = z_object_count();
         item && remaining; item = z_sibling(item), remaining--)
        weight += story_item_weight(chapter, item);
    return weight;
}

unsigned story_carrying_capacity(unsigned chapter) {
    // The story includes the player's fixed SIZE in its limit. The Bag shows
    // only the portion available for carried items.
    enum { PLAYER_BASE_WEIGHT = 5 };
    unsigned limit = z_global(chapters[chapter].load_allowed_global) + z_carrying_capacity_bonus();
    return limit > PLAYER_BASE_WEIGHT ? limit - PLAYER_BASE_WEIGHT : 0;
}

bool story_touched(unsigned chapter, unsigned object) {
    return z_attr(object, chapters[chapter].touched_attr);
}

static bool story_invisible(unsigned chapter, unsigned object) {
    return z_attr(object, chapters[chapter].invisible_attr);
}

bool story_transparent(unsigned chapter, unsigned object) {
    return z_attr(object, chapters[chapter].transparent_attr);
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
    const Color *art = chapter < CHAPTERS ? story_core[chapter].scene(room) : NULL;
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

static bool apply_alias(const NounAlias *aliases, unsigned count, char buffer[Z_NAME_MAX]) {
    for (unsigned i = 0; i < count; i++) {
        if (!text_equal(buffer, aliases[i].name)) continue;
        buffer[0] = 0;
        append_text(buffer, Z_NAME_MAX, aliases[i].noun);
        return true;
    }
    return false;
}

// Short nouns for objects more than one story has; each story lists its own.
static const NounAlias shared_nouns[] = {
    {"matchbook", "match"}, {"quantity of water", "water"}, {"Frobozz Magic Grue Repellent", "repellent"},
};

void story_noun(unsigned id, char buffer[Z_NAME_MAX]) {
    raw_noun(id, buffer);
    if (apply_alias(shared_nouns, sizeof(shared_nouns) / sizeof(*shared_nouns), buffer)) return;
    unsigned story = z_bundled_story();
    if (story < CHAPTERS)
        apply_alias(story_core[story].actions->nouns, story_core[story].actions->noun_count, buffer);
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

unsigned object_room(unsigned object) {
    unsigned rooms = z_parent(z_global(Z_GLOBAL_LOCATION));
    for (unsigned depth = 0; object && depth < 16; depth++) {
        unsigned parent = z_parent(object);
        if (parent == rooms) return object;
        object = parent;
    }
    return 0;
}

bool object_buried(unsigned object) {
    unsigned room = object_room(object);
    return room && z_attr(room, ATTR_RUINED);
}

bool object_in_play(unsigned object) {
    unsigned room = z_global(Z_GLOBAL_LOCATION), rooms = z_parent(room);
    if (object_buried(object)) return false;
    for (unsigned depth = 0; object && depth < 16; depth++) {
        unsigned parent = z_parent(object);
        if (!parent) return object == rooms && rooms;
        object = parent;
    }
    return false;
}

bool lost_since_seen(unsigned object, uint64_t *seen, uint64_t bit) {
    if (object_in_play(object)) {
        *seen |= bit;
        return false;
    }
    return (*seen & bit) != 0;
}

const char *lost_for_good(unsigned chapter, unsigned object) {
    static char reason[48];
    char name[Z_NAME_MAX];
    story_name(chapter, object, name);
    reason[0] = 0;
    append_text(reason, sizeof reason, "Lost for good: ");
    append_text(reason, sizeof reason, name);
    return reason;
}

void story_name(unsigned chapter, unsigned id, char buffer[Z_NAME_MAX]) {
    raw_noun(id, buffer);
    if (id == TARGET_SELF) {
        buffer[0] = 0;
        append_text(buffer, Z_NAME_MAX, "Yourself");
        return;
    }
    if (chapter < CHAPTERS &&
        apply_alias(story_core[chapter].actions->titles, story_core[chapter].actions->title_count, buffer)) return;
    if (buffer[0] >= 'a' && buffer[0] <= 'z') buffer[0] -= 'a' - 'A';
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
// lands on a target the player's action menus can actually address. Sets
// *full_name when the story was asked about the full name and took it.
static bool target_noun_resolves(const char *noun, bool *full_name) {
    *full_name = false;
    bool multiword = false;
    for (const char *p = noun; *p; p++) if (*p == ' ') multiword = true;
    if (!multiword) return true;
    char line[Z_NAME_MAX + 8] = "examine ", reply[96];
    if (!append_text(line, sizeof(line), noun)) return false;
    if (!z_probe_menu(line, reply, sizeof(reply), 20000)) return false;
    if (!story_parser_rejected(reply) && !parser_cannot_find_target(reply)) {
        *full_name = true;
        return true;
    }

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

// Whether the object is there to be seen, listed or not. *full_name is set when
// the story took its full name (target_noun_resolves).
static bool add_object(Targets *list, unsigned id, unsigned chapter, bool *full_name) {
    *full_name = false;
    unsigned player = chapters[chapter].player;
    if (list->count == TARGET_LIMIT || !id || id > z_object_count() || id == player) return false;
    const StoryTargetRules *rules = story_core[chapter].targets;
    if (rules->hidden(id, z_global(Z_GLOBAL_LOCATION))) return false;
    if (story_invisible(chapter, id)) return false;
    char name[Z_NAME_MAX];
    z_name(id, name, sizeof(name));
    if (!*name) return false;
    for (unsigned i = 0; i < list->count; i++) {
        if (list->id[i] == id) return false;
        const uint8_t *twin = rules->twin;
        if (twin[0] && ((id == twin[0] && list->id[i] == twin[1]) || (id == twin[1] && list->id[i] == twin[0])))
            return false;
    }
    char noun[Z_NAME_MAX];
    story_parser_noun(id, noun);
    if (!*noun) return true; // Don't focus it, but still allow visible contents through it.
    if (!target_noun_resolves(noun, full_name)) return false;
    list->id[list->count++] = id;
    return true;
}

static void add_contents(Targets *list, unsigned parent, unsigned chapter, unsigned depth) {
    unsigned vessel = z_parent(chapters[chapter].player);
    unsigned item = z_child(parent);
    for (unsigned i = 0; item && i < z_object_count(); i++, item = z_sibling(item)) {
        bool full_name, visible = add_object(list, item, chapter, &full_name);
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
    const StoryTargetRules *rules = story_core[chapter].targets;
    bool full_name;
    room->count = bag->count = 0;
    add_contents(bag, player, chapter, 4);
    if (story_dark(chapter)) {
        if (rules->dark_glow && here == rules->dark_room) add_object(room, rules->dark_glow, chapter, &full_name);
        return;
    }
    add_contents(room, here, chapter, 4);
    if (rules->kept) add_object(room, rules->kept(here), chapter, &full_name);
    const uint8_t *locals;
    unsigned n = z_property(here, chapters[chapter].local_prop, &locals);
    bool walls = rules->wall_room && here == rules->wall_room;
    for (unsigned i = 0; i < n; i++) {
        unsigned id = locals[i];
        if (walls && (id == rules->walls[0] || id == rules->walls[1] || id == rules->walls[2] || id == rules->walls[3]))
            continue;
        unsigned before = room->count;
        add_object(room, id, chapter, &full_name);
        // Asking about the full name again would get the same reply.
        if (room->count != before && !full_name && story_rejects(id)) room->count--;
    }
    if (walls) {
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
