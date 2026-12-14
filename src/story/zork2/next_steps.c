#include "rules.h"
#include "ids.h"
#include "../next_steps.h"

// Zork II's Next steps: each suggestion appears once its puzzle has been
// found and goes away when the story state shows it solved.

void zork2_next_steps(NextStepList *list, unsigned player) {
    bool full_teapot = z_parent(ZORK2_WATER_186) == ZORK2_TEAPOT && z_parent(ZORK2_TEAPOT) == player;
    bool holding_sphere = z_parent(ZORK2_RUBY_SPHERE) == player || z_parent(ZORK2_DIAMOND_SPHERE) == player ||
        z_parent(ZORK2_SAPPHIRE_SPHERE) == player;

    suggest(list, seen(list, ZORK2_RIDDLE_ROOM) && !z_attr(ZORK2_RIDDLE_DOOR, ATTR_OPEN), ZORK2_RIDDLE_ROOM,
            "Try an answer to the riddle in the Riddle Room.", "What is the solution to the riddle?");
    suggest(list, seen(list, ZORK2_CIRCULAR_ROOM) && z_parent(ZORK2_BUCKET) == ZORK2_CIRCULAR_ROOM &&
        full_teapot, ZORK2_CIRCULAR_ROOM,
            "Find a way up the well in the Circular Room.", "Can I get up the well, and if so, how?");
    suggest(list, seen(list, ZORK2_CIRCULAR_ROOM) && !seen(list, ZORK2_TOP_OF_WELL) && !full_teapot,
            ZORK2_CIRCULAR_ROOM,
            "Find a way up the well in the Circular Room.", "Can I get up the well, and if so, how?");
    suggest(list, seen(list, ZORK2_TEA_ROOM) && !seen(list, ZORK2_POSTS_ROOM), ZORK2_TEA_ROOM,
            "Find out what the cakes in the Tea Room do.", "What do the cakes do?");
    suggest(list, seen(list, ZORK2_POOL_ROOM) && z_parent(ZORK2_POOL_OF_TEARS) == ZORK2_POOL_ROOM, ZORK2_POOL_ROOM,
            "Find a way to deal with the pool in the Pool Room.", "How can I get the object under the water?");
    suggest(list, list->room == ZORK2_GAS_CAGE, ZORK2_GAS_CAGE, "Find a way out of the cage.",
        "How can I take the red sphere?");
    suggest(list, seen(list, ZORK2_DINGY_CLOSET) && z_parent(ZORK2_RUBY_SPHERE) == ZORK2_DINGY_CLOSET &&
        list->room != ZORK2_GAS_CAGE, ZORK2_DINGY_CLOSET,
            "Find a safe way to take the red sphere in the Dingy Closet.", "How can I take the red sphere?");
    suggest(list, seen(list, ZORK2_CAROUSEL) && !z_global(ZORK2_CAROUSEL_STOPPED), ZORK2_CAROUSEL,
            "Find a way to stop the Carousel Room from spinning.",
            "I'm getting tired of the carousel; can it be stopped?");
    suggest(list, z_global(ZORK2_CAROUSEL_STOPPED) &&
        z_parent(ZORK2_VIOLIN) == ZORK2_STEEL_BOX, ZORK2_CAROUSEL,
            "Check the steel box that appeared in the Carousel Room.",
            "What is in the steel box in the Carousel Room?");
    suggest(list, seen(list, ZORK2_TINY_ROOM) && !z_global(ZORK2_OAK_DOOR_UNLOCKED), ZORK2_TINY_ROOM,
            "Find a way through the locked door in the Tiny Room.", "How do I open the door in the Tiny Room?");
    suggest(list, seen(list, ZORK2_DRAGON_ROOM) && !z_global(ZORK2_GLACIER_MELTED), ZORK2_DRAGON_ROOM,
            "Find a way past the dragon in the Dragon Room.", "How do I kill the dragon?");
    suggest(list, seen(list, ZORK2_DRAGONS_LAIR) && z_parent(ZORK2_PRINCESS) == ZORK2_DRAGONS_LAIR &&
        !z_global(ZORK2_PRINCESS_AWAKE), ZORK2_DRAGONS_LAIR,
            "Help the princess in the Dragon's Lair.", "Can I kiss the Princess?");
    suggest(list, z_global(ZORK2_PRINCESS_AWAKE) && z_parent(ZORK2_PRINCESS), 0,
            "Find a way to get the golden key.", "How do I catch the unicorn and get the golden key?");
    suggest(list, seen(list, ZORK2_DRAGONS_LAIR) &&
        z_parent(ZORK2_DRAGON_STATUETTE) == ZORK2_WOODEN_CHEST, ZORK2_DRAGONS_LAIR,
            "Look past the princess in the Dragon's Lair.",
            "Is there anything else in the Dragon's Lair?");
    suggest(list, seen(list, ZORK2_GUARDED_ROOM) && !z_global(ZORK2_LIZARD_ASLEEP) &&
        !z_attr(ZORK2_COBWEB_DOOR, ATTR_OPEN), ZORK2_GUARDED_ROOM,
            "Get past the lizard in the Guarded Room.", "What do I do about the lizard doorkeeper?");
    suggest(list, seen(list, ZORK2_GUARDED_ROOM) && z_parent(ZORK2_GOLD_KEY) == player &&
        !z_attr(ZORK2_COBWEB_DOOR, ATTR_OPEN), ZORK2_GUARDED_ROOM,
            "Find a way through the door in the Guarded Room.",
            "How do I open the door in the Guarded Room?");
    if (seen(list, ZORK2_AQUARIUM_ROOM)) {
        suggest(list, z_parent(ZORK2_SERPENT) == ZORK2_AQUARIUM && z_parent(ZORK2_SWORD) == player, ZORK2_AQUARIUM_ROOM,
                "Find a way past the serpent in the Aquarium Room.", "How do I kill the serpent?");
        suggest(list, z_parent(ZORK2_DIAMOND_SPHERE) == ZORK2_AQUARIUM_ROOM, ZORK2_AQUARIUM_ROOM,
                "Pick through what the broken aquarium spilled.", "What was in the aquarium?");
    }
    suggest(list, seen(list, ZORK2_WORKROOM) && !z_parent(ZORK2_OBSIDIAN_STAND) && holding_sphere, ZORK2_WORKROOM,
            "Find a use for the stands in the Wizard's Workroom.", "What are the stands for?");
    suggest(list, z_parent(ZORK2_OBSIDIAN_SPHERE) == player && !z_parent(ZORK2_DEMON) &&
        seen(list, ZORK2_PENTAGRAM_ROOM), ZORK2_PENTAGRAM_ROOM,
            "Find a use for the black sphere.", "What do I do with the black sphere?");
    suggest(list, z_parent(ZORK2_DEMON) == ZORK2_PENTAGRAM_ROOM &&
        z_parent(ZORK2_WAND) == ZORK2_WIZARD, ZORK2_PENTAGRAM_ROOM,
            "Win the demon's help in the Pentagram Room.", "How do I satisfy the demon?");
    suggest(list, z_parent(ZORK2_WAND) == player && seen(list, ZORK2_MENHIR_ROOM) &&
        !seen(list, ZORK2_KENNEL), ZORK2_MENHIR_ROOM,
            "Find a way to move the menhir in the Menhir Room.", "How do I move the menhir?");
    suggest(list, seen(list, ZORK2_CERBERUS_ROOM) && z_parent(ZORK2_DOG_COLLAR) != ZORK2_CERBERUS, ZORK2_CERBERUS_ROOM,
            "Find a way past the three-headed dog in the Cerberus Room.", "How do I get past Cerberus?");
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

// Graded hints for the room puzzles that Hints offers on the spot.
static const RoomHint zork2_room_hints[] = {
    {ZORK2_RIDDLE_ROOM, {"The door expects a spoken answer.",
        "Think of a place where people draw up water.",
        "Use Speak, then Answer, and select WELL."}},
    {ZORK2_CIRCULAR_ROOM, {"Look at the bucket, and consider what you can put in it.",
        "The bucket follows the weight of the water.",
        "Enter the bucket and pour water into it. Recover the water with the teapot to come back down."}},
    {ZORK2_MENHIR_ROOM, {"The stone can be moved with help from magic.",
        "The white book explains how to direct the Wizard's wand.",
        "Aim or wave the wand at the menhir. Then use Say to cast FLOAT."}},
};

const StoryHints zork2_hints = {zork2_room_hints, sizeof(zork2_room_hints) / sizeof(zork2_room_hints[0])};
