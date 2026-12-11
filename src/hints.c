#include "hints.h"
#include "visual_state.h"

// Hint text and the rules for Next steps. The screens that show them live in
// trilogy.c.

static const RoomHint room_hints[] = {
    {0, ZORK1_CYCLOPS_ROOM, {"The Cyclops pays attention to what you carry.",
             "Offer him lunch, then think about what he asks for.",
             "Give him lunch and then the open bottle of water. He will fall asleep and leave the stairs unguarded."}},
    {0, ZORK1_ALTAR, {"The book on the altar is worth reading closely.",
              "Pay attention to where the original lines of the commandment begin.",
              "Read the first letters of the commandment's lines. They spell a name that frightens the Cyclops."}},
    {0, ZORK1_LOUD_ROOM, {"Try a harmless command and notice what comes back to you.",
              "The sound in this room is part of the puzzle.",
              "Send ECHO from Choose command words, then take the platinum bar."}},
    {1, ZORK2_RIDDLE_ROOM, {"The door expects a spoken answer.",
              "Think of a place where people draw up water.",
              "Use Speak, then Answer, and select WELL."}},
    {1, ZORK2_CIRCULAR_ROOM, {"Look at the bucket, and consider what you can put in it.",
              "The bucket follows the weight of the water.",
              "Enter the bucket and pour water into it. Recover the water with the teapot to come back down."}},
    {1, ZORK2_MENHIR_ROOM, {"The stone can be moved with help from magic.",
              "The white book explains how to direct the Wizard's wand.",
              "Aim or wave the wand at the menhir. Then use Say to cast FLOAT."}},
    {2, ZORK3_FLATHEAD_OCEAN_181, {"Watch the water for someone who might hear you.",
              "When the ship comes in sight, try getting the sailor's attention.",
              "Use Hail sailor while the ship is visible. Take what the sailor throws you."}},
    {2, ZORK3_BEAM_ROOM, {"The light beam is part of a mechanism.",
                          "Leave something solid in the beam, then try the controls nearby.",
                          "Use the sword to interrupt the beam. Press the red button in the Button Room, then go north into the mirror."}},
    {2, ZORK3_ROYAL_PUZZLE_ROOM, {"Look to survey the square around you.",
                                  "Sandstone walls can slide. Marble walls stay put.",
                                  "At the starting square, push the east wall, then use Paths to move south."}}
};

#include "invisiclues.inc"

const HintEntry *hint_guide(unsigned chapter) {
    return invisiclues[chapter];
}

const RoomHint *room_hint(unsigned chapter, unsigned room) {
    for (unsigned i = 0; i < sizeof(room_hints) / sizeof(room_hints[0]); i++)
        if (room_hints[i].chapter == chapter && room_hints[i].room == room) return &room_hints[i];
    return NULL;
}

static bool hint_target_nearby(const Targets *nearby, unsigned target) {
    if (!target) return true;
    for (unsigned i = 0; i < nearby->count; i++)
        if (nearby->id[i] == target) return true;
    return false;
}

const ContextHint *context_hint(unsigned chapter, unsigned room, const Targets *nearby, unsigned row) {
    for (unsigned i = 0; i < sizeof(contextual_hints) / sizeof(contextual_hints[0]); i++) {
        const ContextHint *hint = &contextual_hints[i];
        if (hint->chapter != chapter || hint->room != room || !hint_target_nearby(nearby, hint->target)) continue;
        if (!row) return hint;
        row--;
    }
    return NULL;
}

static bool seen(const NextStepList *list, unsigned room) {
    return visited_has(list->visited, room);
}

static void suggest(NextStepList *list, bool when, unsigned room, const char *text, const char *topic) {
    if (when && list->count < NEXT_STEP_CANDIDATES)
        list->items[list->count++] = (NextStep){(uint8_t)room, text, topic};
}

static bool carried_by(unsigned object, unsigned player) {
    unsigned holder = z_parent(object);
    return holder && (holder == player || z_parent(holder) == player);
}

static const uint8_t zork1_treasures[] = {
    105, 115, 80, 149, 133, 97, 229, 23, 242, 92, 201, 154, 179, 204, 140, 12, 10, 214, 192, 119, 126
};

static void zork1_next_steps(NextStepList *list, unsigned player) {
    // A spirit can do nothing else until it returns to life.
    if (z_zork1_player_is_ghost()) {
        suggest(list, true, ZORK1_ALTAR, "Find a way to resurrect yourself.", "What happens when you die in Zork I?");
        return;
    }
    bool carrying_treasure = false;
    for (unsigned i = 0; i < sizeof zork1_treasures; i++)
        if (carried_by(zork1_treasures[i], player)) carrying_treasure = true;
    unsigned book = z_parent(ZORK1_BLACK_BOOK);
    bool book_unread = seen(list, ZORK1_ALTAR) && !visual_state_cyclops_clue_read();

    suggest(list, !seen(list, ZORK1_KITCHEN) && !seen(list, ZORK1_LIVING_ROOM), 0,
            "Find a way into the white house.", "How do I get into the house?");
    suggest(list, seen(list, ZORK1_LIVING_ROOM) && !seen(list, ZORK1_CELLAR), ZORK1_LIVING_ROOM,
            "Search the Living Room for a way down.", "How do I get into the dungeons?");
    suggest(list, carrying_treasure && seen(list, ZORK1_LIVING_ROOM), ZORK1_LIVING_ROOM,
            "Bring your treasures to the trophy case in the Living Room.", NULL);
    suggest(list, seen(list, ZORK1_TROLL_ROOM) && z_parent(ZORK1_TROLL) == ZORK1_TROLL_ROOM, ZORK1_TROLL_ROOM,
            "Get past the troll in the Troll Room.", "How do I negotiate with the Troll?");
    suggest(list, seen(list, ZORK1_DOME_ROOM) && !z_global(ZORK1_DOME_ROPE_TIED) &&
        !seen(list, ZORK1_TORCH_ROOM), ZORK1_DOME_ROOM,
            "Find a way down from the Dome Room.", "Can I get anywhere from the Dome Room?");
    suggest(list, book_unread && book == player, 0,
            "Read the black book in your bag.", "How do I get past the Cyclops?");
    suggest(list, book_unread && (book == ZORK1_ALTAR || (book == ZORK1_TEMPLE_ALTAR &&
        z_parent(ZORK1_TEMPLE_ALTAR) == ZORK1_ALTAR)), ZORK1_ALTAR,
            "Read the black book at the Altar.", "How do I get past the Cyclops?");
    suggest(list, seen(list, ZORK1_CYCLOPS_ROOM) && z_parent(ZORK1_CYCLOPS) == ZORK1_CYCLOPS_ROOM &&
        !seen(list, ZORK1_TREASURE_ROOM) && !seen(list, ZORK1_STRANGE_PASSAGE), ZORK1_CYCLOPS_ROOM,
            "Get past the cyclops in the Cyclops Room.", "How do I get past the Cyclops?");
    suggest(list, z_parent(ZORK1_EGG) == player && !z_attr(ZORK1_EGG, ATTR_OPEN) && z_parent(ZORK1_THIEF), 0,
            "Find someone skilled enough to open the jeweled egg.", "How do I open the egg without damaging it?");
    suggest(list, seen(list, ZORK1_TREASURE_ROOM) && z_parent(ZORK1_THIEF), ZORK1_TREASURE_ROOM,
            "Defeat the thief in the Treasure Room when you're ready.", "How do I kill the Thief?");
    suggest(list, seen(list, ZORK1_GRATING_ROOM) && z_parent(ZORK1_SKELETON_KEY) == player &&
        !z_attr(ZORK1_GRATING, ATTR_OPEN), ZORK1_GRATING_ROOM,
            "Revisit the Grating Room with the skeleton key.", "How do I open the grating?");
    suggest(list, seen(list, ZORK1_DAM) && !z_global(ZORK1_SLUICES_OPEN), ZORK1_DAM,
            "Find a way to open the gates of the dam.", "How is the control panel operated?");
    suggest(list, seen(list, ZORK1_LOUD_ROOM) && z_parent(ZORK1_PLATINUM_BAR) == ZORK1_LOUD_ROOM &&
        !z_global(ZORK1_LOUD_ROOM_QUIET), ZORK1_LOUD_ROOM,
            "Quiet the Loud Room to claim the platinum bar.", "How do I get the platinum bar?");
    suggest(list, z_parent(ZORK1_CANARY) == player && !z_parent(ZORK1_BAUBLE), 0,
            "Wind the golden canary somewhere in the forest.",
            "Once I have the canary in an undamaged state, what do I do with it?");
    suggest(list, seen(list, ZORK1_HADES_GATE) && !z_global(ZORK1_HADES_CLEARED), ZORK1_HADES_GATE,
            "Find a way past the spirits at the Entrance to Hades.", "How do I enter Hades?");
    suggest(list, (seen(list, ZORK1_RAINBOW_END) || seen(list, ZORK1_FALLS)) &&
        !z_global(ZORK1_RAINBOW_SOLID), ZORK1_RAINBOW_END,
            "Find a way to make the rainbow solid.", "What is the significance of the rainbow?");
    suggest(list, seen(list, ZORK1_TIMBER_ROOM) && !seen(list, ZORK1_DRAFTY_ROOM), ZORK1_TIMBER_ROOM,
            "Find a way through the narrow passage in the Timber Room.",
            "How do I get through the narrow passage from the Timber Room?");
    suggest(list, seen(list, ZORK1_MACHINE_ROOM) && !z_parent(ZORK1_DIAMOND), ZORK1_MACHINE_ROOM,
            "Figure out the machine in the Machine Room.", "How do I use the machine?");
    suggest(list, seen(list, ZORK1_DAM_BASE) && z_parent(ZORK1_PILE_OF_PLASTIC) == ZORK1_DAM_BASE, ZORK1_DAM_BASE,
            "Find a way to inflate the pile of plastic at Dam Base.", "What is the pile of plastic good for?");
    suggest(list, seen(list, ZORK1_DAM_BASE) && z_parent(ZORK1_MAGIC_BOAT) == ZORK1_DAM_BASE &&
        z_parent(player) != ZORK1_MAGIC_BOAT, ZORK1_DAM_BASE,
            "Board the boat at Dam Base.", "How do I control the boat?");
    suggest(list, z_parent(ZORK1_RED_BUOY) == player &&
        !z_attr(ZORK1_RED_BUOY, ATTR_OPEN), 0, "Open the red buoy.", NULL);
    suggest(list, seen(list, ZORK1_SANDY_CAVE) && z_attr(ZORK1_SCARAB, ZORK1_ATTR_INVISIBLE), ZORK1_SANDY_CAVE,
            "Search the sand in the Sandy Cave.", "Where can I use the shovel?");
    suggest(list, z_global(ZORK1_ALL_TREASURES_IN_CASE) &&
        z_parent(ZORK1_ANCIENT_MAP) == ZORK1_TROPHY_CASE, ZORK1_LIVING_ROOM,
            "Take the ancient map from the trophy case.", "How do I get into the Stone Barrow?");
    suggest(list, z_global(ZORK1_ALL_TREASURES_IN_CASE) && z_parent(ZORK1_ANCIENT_MAP) == player &&
        !seen(list, ZORK1_STONE_BARROW_244), 0,
            "Follow the ancient map.", "How do I get into the Stone Barrow?");
}

static void zork2_next_steps(NextStepList *list, unsigned player) {
    bool full_teapot = z_parent(ZORK2_WATER_186) == ZORK2_TEAPOT && z_parent(ZORK2_TEAPOT) == player;
    bool holding_sphere = z_parent(ZORK2_RUBY_SPHERE) == player || z_parent(ZORK2_DIAMOND_SPHERE) == player ||
        z_parent(ZORK2_SAPPHIRE_SPHERE) == player;

    suggest(list, seen(list, ZORK2_RIDDLE_ROOM) && !z_attr(ZORK2_RIDDLE_DOOR, ATTR_OPEN), ZORK2_RIDDLE_ROOM,
            "Try an answer to the riddle in the Riddle Room.", "What is the solution to the riddle?");
    suggest(list, seen(list, ZORK2_CIRCULAR_ROOM) && z_parent(ZORK2_BUCKET) == ZORK2_CIRCULAR_ROOM &&
        full_teapot, ZORK2_CIRCULAR_ROOM,
            "Return to the Circular Room with the full teapot.", "Can I get up the well, and if so, how?");
    suggest(list, seen(list, ZORK2_CIRCULAR_ROOM) && !seen(list, ZORK2_TOP_OF_WELL) && !full_teapot,
            ZORK2_CIRCULAR_ROOM,
            "Find a way up the well in the Circular Room.", "Can I get up the well, and if so, how?");
    suggest(list, seen(list, ZORK2_TEA_ROOM) && !seen(list, ZORK2_POSTS_ROOM), ZORK2_TEA_ROOM,
            "Sample the cakes in the Tea Room.", "What do the cakes do?");
    suggest(list, seen(list, ZORK2_POOL_ROOM) && z_parent(ZORK2_POOL_OF_TEARS) == ZORK2_POOL_ROOM, ZORK2_POOL_ROOM,
            "Find a way to deal with the pool in the Pool Room.", "How can I get the object under the water?");
    suggest(list, list->room == ZORK2_GAS_CAGE, ZORK2_GAS_CAGE, "Get someone to lift the cage.",
        "How can I take the red sphere?");
    suggest(list, seen(list, ZORK2_DINGY_CLOSET) && z_parent(ZORK2_RUBY_SPHERE) == ZORK2_DINGY_CLOSET &&
        list->room != ZORK2_GAS_CAGE, ZORK2_DINGY_CLOSET,
            "Find a safe way to take the red sphere in the Dingy Closet.", "How can I take the red sphere?");
    suggest(list, seen(list, ZORK2_CAROUSEL) && !z_global(ZORK2_CAROUSEL_STOPPED), ZORK2_CAROUSEL,
            "Find a way to stop the Carousel Room from spinning.",
            "I'm getting tired of the carousel; can it be stopped?");
    suggest(list, z_global(ZORK2_CAROUSEL_STOPPED) &&
        z_parent(ZORK2_VIOLIN) == ZORK2_STEEL_BOX, ZORK2_CAROUSEL, "Open the steel box in the Carousel Room.", NULL);
    suggest(list, seen(list, ZORK2_TINY_ROOM) && !z_global(ZORK2_OAK_DOOR_UNLOCKED), ZORK2_TINY_ROOM,
            "Find a way through the locked door in the Tiny Room.", "How do I open the door in the Tiny Room?");
    suggest(list, seen(list, ZORK2_DRAGON_ROOM) && !z_global(ZORK2_GLACIER_MELTED), ZORK2_DRAGON_ROOM,
            "Find a way past the dragon in the Dragon Room.", "How do I kill the dragon?");
    suggest(list, seen(list, ZORK2_DRAGONS_LAIR) && z_parent(ZORK2_PRINCESS) == ZORK2_DRAGONS_LAIR &&
        !z_global(ZORK2_PRINCESS_AWAKE), ZORK2_DRAGONS_LAIR,
            "Help the princess in the Dragon's Lair.", "Can I kiss the Princess?");
    suggest(list, z_global(ZORK2_PRINCESS_AWAKE) && z_parent(ZORK2_PRINCESS), 0,
            "Follow the princess.", "How do I catch the unicorn and get the golden key?");
    suggest(list, seen(list, ZORK2_DRAGONS_LAIR) &&
        z_parent(ZORK2_DRAGON_STATUETTE) == ZORK2_WOODEN_CHEST, ZORK2_DRAGONS_LAIR, "Search the Dragon's Lair.", NULL);
    suggest(list, seen(list, ZORK2_GUARDED_ROOM) && !z_global(ZORK2_LIZARD_ASLEEP) &&
        !z_attr(ZORK2_COBWEB_DOOR, ATTR_OPEN), ZORK2_GUARDED_ROOM,
            "Get past the lizard in the Guarded Room.", "What do I do about the lizard doorkeeper?");
    suggest(list, seen(list, ZORK2_GUARDED_ROOM) && z_parent(ZORK2_GOLD_KEY) == player &&
        !z_attr(ZORK2_COBWEB_DOOR, ATTR_OPEN), ZORK2_GUARDED_ROOM,
            "Try the delicate gold key on the door in the Guarded Room.",
            "How do I open the door in the Guarded Room?");
    if (seen(list, ZORK2_AQUARIUM_ROOM)) {
        suggest(list, z_parent(ZORK2_SERPENT) == ZORK2_AQUARIUM && z_parent(ZORK2_SWORD) == player, ZORK2_AQUARIUM_ROOM,
                "Bring the sword to the Aquarium Room.", "How do I kill the serpent?");
        suggest(list, z_parent(ZORK2_DIAMOND_SPHERE) == ZORK2_AQUARIUM_ROOM, ZORK2_AQUARIUM_ROOM,
                "Collect the exposed sphere in the Aquarium Room.", NULL);
    }
    suggest(list, seen(list, ZORK2_WORKROOM) && !z_parent(ZORK2_OBSIDIAN_STAND) && holding_sphere, ZORK2_WORKROOM,
            "Set the crystal spheres on the stands in the Wizard's Workroom.", "What are the stands for?");
    suggest(list, z_parent(ZORK2_OBSIDIAN_SPHERE) == player && !z_parent(ZORK2_DEMON) &&
        seen(list, ZORK2_PENTAGRAM_ROOM), ZORK2_PENTAGRAM_ROOM,
            "Try the black sphere in the Pentagram Room.", "What do I do with the black sphere?");
    suggest(list, z_parent(ZORK2_DEMON) == ZORK2_PENTAGRAM_ROOM &&
        z_parent(ZORK2_WAND) == ZORK2_WIZARD, ZORK2_PENTAGRAM_ROOM,
            "Win the demon's help in the Pentagram Room.", "How do I satisfy the demon?");
    suggest(list, z_parent(ZORK2_WAND) == player && seen(list, ZORK2_MENHIR_ROOM) &&
        !seen(list, ZORK2_KENNEL), ZORK2_MENHIR_ROOM,
            "Use the wand on the menhir in the Menhir Room.", "How do I move the menhir?");
    suggest(list, seen(list, ZORK2_CERBERUS_ROOM) && z_parent(ZORK2_DOG_COLLAR) != ZORK2_CERBERUS, ZORK2_CERBERUS_ROOM,
            "Calm the three-headed dog in the Cerberus Room.", "How do I get past Cerberus?");
    suggest(list, seen(list, ZORK2_CRYPT) && !z_attr(ZORK2_CRYPT_SECRET_DOOR, ATTR_OPEN), ZORK2_CRYPT,
            "Search the Crypt for a way onward.",
            "I have all the points but somehow don't feel finished.  What do I do?");
    suggest(list, seen(list, ZORK2_VOLCANO_BOTTOM) && !seen(list, ZORK2_NARROW_LEDGE) &&
        !seen(list, ZORK2_WIDE_LEDGE), ZORK2_VOLCANO_BOTTOM,
            "Find a way up the volcano.", "What are the basket and canvas for?");
    suggest(list, seen(list, ZORK2_DUSTY_ROOM) && z_parent(ZORK2_GAUDY_CROWN) == ZORK2_BOX, ZORK2_DUSTY_ROOM,
            "Find a way to open the box in the Dusty Room.", "How can I open or remove the rusty old box?");
    suggest(list, (seen(list, ZORK2_DEPOSITORY) || seen(list, ZORK2_BANK_SMALL_ROOM)) &&
        z_parent(ZORK2_BANK_BILLS) == ZORK2_VAULT, 0,
            "Find a way into the bank's vault.", "How do I get into the vault?");
}

static void zork3_next_steps(NextStepList *list, unsigned player) {
    bool mirror_reached = seen(list, ZORK3_MIRROR_INTERIOR);
    suggest(list, seen(list, ZORK3_LAKE_SHORE) && !z_parent(ZORK3_GOLDEN_AMULET), ZORK3_LAKE_SHORE,
            "Search beneath the surface of the lake.", "How can I get the shiny object?");
    suggest(list, seen(list, ZORK3_CLIFF_LEDGE) && z_parent(ZORK3_CHEST) == ZORK3_CLIFF_LEDGE, ZORK3_CLIFF_LEDGE,
            "Find a way to get the chest off the Cliff Ledge.", "How do I open the chest?");
    suggest(list, seen(list, ZORK3_JEWEL_PRESENT) && z_parent(ZORK3_GOLDEN_RING) == ZORK3_PEDESTAL, ZORK3_JEWEL_PRESENT,
            "Recover the treasure stolen from the Jewel Room.", "How do I take the royal jewels?");
    suggest(list, z_parent(ZORK3_GOLDEN_RING) == player && z_global(ZORK3_ACTIVE_MUSEUM_YEAR) == 776, 0,
            "Bring the golden ring back to your own time.", "How do I take the royal jewels?");
    suggest(list, !z_parent(ZORK3_GOLDEN_RING) && z_global(ZORK3_RING_HIDDEN) &&
        z_global(ZORK3_ACTIVE_MUSEUM_YEAR) == 948, ZORK3_TECHNOLOGY_PRESENT,
            "Retrieve the golden ring from where you hid it.", "How do I take the royal jewels?");
    suggest(list, seen(list, ZORK3_ROYAL_PUZZLE_ROOM) && (!z_parent(ZORK3_ANCIENT_BOOK) ||
        z_parent(ZORK3_ANCIENT_BOOK) == ZORK3_ROYAL_PUZZLE_ROOM),
            ZORK3_ROYAL_PUZZLE_ROOM, "Find the book hidden in the Royal Puzzle.",
            "Is there anything I can do when I'm trapped in the small square room with marble and sandstone walls?");
    suggest(list, z_parent(ZORK3_ANCIENT_BOOK) == player &&
        list->room == ZORK3_ROYAL_PUZZLE_ROOM, ZORK3_ROYAL_PUZZLE_ROOM,
            "Find your way out of the Royal Puzzle.", "I'm lost in the puzzle. How do I get out?");
    suggest(list, seen(list, ZORK3_LAND_OF_SHADOW_30) &&
        z_parent(ZORK3_CLOAK) == ZORK3_HOODED_FIGURE, ZORK3_LAND_OF_SHADOW_30,
            "Unmask the hooded figure in the Land of Shadow.", "What do I do about the hooded figure?");
    suggest(list, z_parent(ZORK3_CLOAK) == ZORK3_LAND_OF_SHADOW_30, ZORK3_LAND_OF_SHADOW_30,
        "Take the cloak in the Land of Shadow.", NULL);
    suggest(list, seen(list, ZORK3_ENGRAVINGS_ROOM) &&
        !z_attr(ZORK3_ENGRAVINGS_SECRET_DOOR, ATTR_OPEN), ZORK3_ENGRAVINGS_ROOM,
            "Uncover the secret of the Engravings Room.", "What do I do about the old and wizened man?");
    suggest(list, !mirror_reached && seen(list, ZORK3_BEAM_ROOM) && z_parent(ZORK3_SWORD) == player, ZORK3_BEAM_ROOM,
            "Bring the sword to the Beam Room.", "What do I do about the red beam of light?");
    suggest(list, !mirror_reached && seen(list, ZORK3_BUTTON_ROOM) && z_parent(ZORK3_SWORD) == ZORK3_BEAM_ROOM &&
            !zork3_mirror_panel_open(), ZORK3_BUTTON_ROOM,
            "Check the controls in the Button Room.", "What does the red button do?");
    suggest(list, mirror_reached && !seen(list, ZORK3_DUNGEON_ENTRANCE), ZORK3_MIRROR_INTERIOR,
            "Work the controls to move the mirror.", "What is the significance of the different colored walls?");
    suggest(list, seen(list, ZORK3_DUNGEON_ENTRANCE) && !seen(list, ZORK3_NARROW_CORRIDOR), ZORK3_DUNGEON_ENTRANCE,
            "Find a way through the door at the Dungeon Entrance.",
            "How do I open the large wooden door with the barred panel?");
    suggest(list, seen(list, ZORK3_PARAPET) && !seen(list, ZORK3_PRISON_CELL), ZORK3_PARAPET,
            "Work out the dial and button on the Parapet.", "What are the sundial and button for?");
    suggest(list, seen(list, ZORK3_PRISON_CELL) && !seen(list, ZORK3_PRISON_CELL_ALT), ZORK3_PRISON_CELL,
            "Find a way out of the Prison Cell.", "How do I get out of the cell?");
    suggest(list, seen(list, ZORK3_PRISON_CELL_ALT) && z_parent(ZORK3_STRANGE_KEY) == player &&
        !z_attr(ZORK3_BRONZE_DOOR, ATTR_OPEN),
            ZORK3_PRISON_CELL_ALT,
            "Revisit the bronze door in the Prison Cell with the strange key.", "How do I unlock the bronze door?");
}

void next_steps_collect(NextStepList *list, unsigned chapter, unsigned room,
                        const uint8_t visited[VISITED_BYTES]) {
    list->count = 0;
    list->room = room;
    list->visited = visited;
    unsigned player = chapters[chapter].player;
    if (chapter == 0) zork1_next_steps(list, player);
    else if (chapter == 1) zork2_next_steps(list, player);
    else zork3_next_steps(list, player);
}

unsigned next_steps_ranked(unsigned chapter, unsigned room, const uint8_t visited[VISITED_BYTES],
                           NextStep steps[NEXT_STEP_LIMIT]) {
    NextStepList list;
    next_steps_collect(&list, chapter, room, visited);
    unsigned count = 0;
    for (unsigned pass = 0; pass < 2; pass++)
        for (unsigned i = 0; i < list.count && count < NEXT_STEP_LIMIT; i++)
            if ((list.items[i].room == room) == (pass == 0)) steps[count++] = list.items[i];
    return count;
}

static const HintEntry *find_hint_topic_in(const HintEntry *guide, unsigned menu, const char *title) {
    for (unsigned i = guide[menu].first; i < guide[menu].first + guide[menu].count; i++) {
        const HintEntry *found = guide[i].clues ? (text_equal(guide[i].title, title) ? &guide[i] : NULL) :
                                 find_hint_topic_in(guide, i, title);
        if (found) return found;
    }
    return NULL;
}

const HintEntry *hint_find_topic(unsigned chapter, const char *title) {
    return find_hint_topic_in(invisiclues[chapter], 0, title);
}

const HintEntry *next_step_hint(unsigned chapter, const NextStep *step) {
    return step->topic ? hint_find_topic(chapter, step->topic) : NULL;
}

bool next_steps_nudge(unsigned chapter, unsigned room, const uint8_t visited[VISITED_BYTES]) {
    NextStepList list;
    next_steps_collect(&list, chapter, room, visited);
    bool nudge = false;
    for (unsigned i = 0; i < list.count && !nudge; i++)
        nudge = list.items[i].room == room && next_step_hint(chapter, &list.items[i]);
    return nudge;
}
