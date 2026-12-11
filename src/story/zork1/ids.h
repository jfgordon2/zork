#ifndef ZORK_STORY_ZORK1_IDS_H
#define ZORK_STORY_ZORK1_IDS_H

// Zork I's object, global, property and attribute numbers, as stories/zork1.z3
// numbers them. The comment beside a room or object is its name in the game.

// Rooms: children of the story's ROOMS object.
enum {
    ZORK1_TIMBER_ROOM = 8,          // Timber Room
    ZORK1_DOME_ROOM = 11,           // Dome Room
    ZORK1_LAND_OF_THE_DEAD = 13,    // Land of the Dead
    ZORK1_LADDER_TOP = 16,          // Ladder Top
    ZORK1_TORCH_ROOM = 18,          // Torch Room
    ZORK1_DAMP_CAVE = 25,           // Damp Cave
    ZORK1_CELLAR = 33,              // Cellar
    ZORK1_HADES_GATE = 38,          // Entrance to Hades
    ZORK1_GAS_ROOM = 46,            // Gas Room
    ZORK1_FALLS = 47,               // Aragain Falls
    ZORK1_MIRROR_NORTH = 52,        // Mirror Room
    ZORK1_LADDER_BOTTOM = 72,       // Ladder Bottom
    ZORK1_LIVING_ROOM = 75,         // Living Room
    ZORK1_CYCLOPS_ROOM = 78,        // Cyclops Room
    ZORK1_TREASURE_ROOM = 82,       // Treasure Room
    ZORK1_STREAM = 86,              // Stream
    ZORK1_RESERVOIR = 95,           // Reservoir
    ZORK1_MAZE_ENTRANCE = 104,      // Maze
    ZORK1_CHASM = 106,              // Chasm
    ZORK1_MIRROR_SOUTH = 110,       // Mirror Room
    ZORK1_DAM_BASE = 111,           // Dam Base
    ZORK1_STRANGE_PASSAGE = 117,    // Strange Passage
    ZORK1_RESERVOIR_SOUTH = 123,    // Reservoir South
    ZORK1_RAINBOW_END = 125,        // End of Rainbow
    ZORK1_TROLL_ROOM = 127,         // The Troll Room
    ZORK1_ALTAR = 129,              // Altar
    ZORK1_EAST_WEST_PASSAGE = 130,  // East-West Passage
    ZORK1_GRATING_CLEARING = 160,   // Clearing
    ZORK1_WHITE_CLIFFS_SHORE = 166, // White Cliffs Beach
    ZORK1_CAVE_BELOW_ALTAR = 176,   // Cave
    ZORK1_DAM = 178,                // Dam
    ZORK1_WHITE_CLIFFS_BEACH = 184, // White Cliffs Beach
    ZORK1_RESERVOIR_NORTH = 191,    // Reservoir North
    ZORK1_RAINBOW = 202,            // On the Rainbow
    ZORK1_LOUD_ROOM = 205,          // Loud Room
    ZORK1_GRATING_ROOM = 216,       // Grating Room
    ZORK1_MAINTENANCE_ROOM = 224,   // Maintenance Room
    ZORK1_BAT_ROOM = 235,           // Bat Room
    ZORK1_DRAFTY_ROOM = 249,        // Drafty Room
};

// Objects.
enum {
    ZORK1_MATCHBOOK = 17,     // matchbook
    ZORK1_CANDLES = 26,       // pair of candles
    ZORK1_GRATING = 29,       // grating
    ZORK1_ROPE = 58,          // rope
    ZORK1_MINE_LADDER = 88,   // wooden ladder
    ZORK1_TROLL = 150,        // troll
    ZORK1_THIEF = 164,        // thief
    ZORK1_STAIRS = 177,       // stairs
    ZORK1_COFFIN = 179,       // gold coffin
    ZORK1_BOTTLE_WATER = 186, // quantity of water
    ZORK1_TROPHY_CASE = 197,  // trophy case
    ZORK1_CYCLOPS = 199,      // cyclops
    ZORK1_PLATINUM_BAR = 201, // platinum bar
    ZORK1_MAGIC_BOAT = 208,   // magic boat
    ZORK1_BRACELET = 214,     // sapphire-encrusted bracelet
    ZORK1_GARLIC = 217,       // clove of garlic
    ZORK1_TRAP_DOOR = 240,    // trap door
};

// Globals, read with z_global.
enum {
    ZORK1_CYCLOPS_PASSABLE = 10,        // CYCLOPS-FLAG is set when asleep or fled.
    ZORK1_RESERVOIR_DRAINED = 14,
    ZORK1_TROLL_PASSAGE_CLEAR = 21,
    ZORK1_MATCH_COUNT = 77,
    ZORK1_CYCLOPS_FLED = 87,            // MAGIC-FLAG opens both ends of the shortcut.
    ZORK1_MAINTENANCE_WATER_LEVEL = 94,
    ZORK1_DOME_ROPE_TIED = 99,
    ZORK1_HADES_CLEARED = 111,
};

// Values the story compares its globals against.
enum {
    ZORK1_FLOOD_CHEST_HIGH = 11, // MAINTENANCE_WATER_LEVEL once the flood is chest high
};

// Properties.
enum {
    ZORK1_CASE_VALUE = 12, // TVALUE: points for putting it in the trophy case
    ZORK1_TAKE_VALUE = 13, // VALUE: points for first taking it
};

// Attributes this story alone uses. The shared ones are in story/attributes.h.
enum {
    ZORK1_TOUCHED = 3,
};

// Addresses of instructions in the story code.
enum {
    ZORK1_STEAL_JUNK_SACRED = 0x10a7b, // STEAL-JUNK's SACREDBIT test
    ZORK1_ROB_SACRED = 0x10ae6,        // ROB's SACREDBIT test
};

#endif
