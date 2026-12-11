#ifndef ZORK_STORY_ZORK1_IDS_H
#define ZORK_STORY_ZORK1_IDS_H

// Zork I's object, global, property and attribute numbers, as stories/zork1.z3
// numbers them. The comment beside a room or object is its name in the game.

// Rooms: children of the story's ROOMS object.
enum {
    ZORK1_TEMPLE = 2,                // Temple
    ZORK1_COAL_MINE_3 = 3,           // Coal Mine
    ZORK1_UP_A_TREE = 5,             // Up a Tree
    ZORK1_TIMBER_ROOM = 8,           // Timber Room
    ZORK1_DOME_ROOM = 11,            // Dome Room
    ZORK1_LAND_OF_THE_DEAD = 13,     // Land of the Dead
    ZORK1_ROUND_ROOM = 15,           // Round Room
    ZORK1_LADDER_TOP = 16,           // Ladder Top
    ZORK1_TORCH_ROOM = 18,           // Torch Room
    ZORK1_MAZE_19 = 19,              // Maze
    ZORK1_ROCKY_LEDGE = 21,          // Rocky Ledge
    ZORK1_DAMP_CAVE = 25,            // Damp Cave
    ZORK1_KITCHEN = 27,              // Kitchen
    ZORK1_SANDY_BEACH = 30,          // Sandy Beach
    ZORK1_SLIDE_ROOM = 31,           // Slide Room
    ZORK1_CELLAR = 33,               // Cellar
    ZORK1_MAZE_34 = 34,              // Maze
    ZORK1_FRIGID_RIVER_37 = 37,      // Frigid River
    ZORK1_HADES_GATE = 38,           // Entrance to Hades
    ZORK1_SHORE = 40,                // Shore
    ZORK1_MAZE_42 = 42,              // Maze
    ZORK1_FRIGID_RIVER_45 = 45,      // Frigid River
    ZORK1_GAS_ROOM = 46,             // Gas Room
    ZORK1_FALLS = 47,                // Aragain Falls
    ZORK1_MAZE_50 = 50,              // Maze
    ZORK1_MAZE_51 = 51,              // Maze
    ZORK1_MIRROR_NORTH = 52,         // Mirror Room
    ZORK1_FRIGID_RIVER_53 = 53,      // Frigid River
    ZORK1_MAZE_54 = 54,              // Maze
    ZORK1_TINY_CAVE = 62,            // Cave
    ZORK1_STREAM_VIEW = 67,          // Stream View
    ZORK1_ENGRAVINGS_CAVE = 69,      // Engravings Cave
    ZORK1_LADDER_BOTTOM = 72,        // Ladder Bottom
    ZORK1_CANYON_BOTTOM = 74,        // Canyon Bottom
    ZORK1_LIVING_ROOM = 75,          // Living Room
    ZORK1_CYCLOPS_ROOM = 78,         // Cyclops Room
    ZORK1_MAZE_81 = 81,              // Maze
    ZORK1_TREASURE_ROOM = 82,        // Treasure Room
    ZORK1_BEHIND_HOUSE = 85,         // Behind House
    ZORK1_STREAM = 86,               // Stream
    ZORK1_MACHINE_ROOM = 89,         // Machine Room
    ZORK1_COAL_MINE_90 = 90,         // Coal Mine
    ZORK1_SMELLY_ROOM = 93,          // Smelly Room
    ZORK1_RESERVOIR = 95,            // Reservoir
    ZORK1_MAZE_ENTRANCE = 104,       // Maze
    ZORK1_CHASM = 106,               // Chasm
    ZORK1_MIRROR_SOUTH = 110,        // Mirror Room
    ZORK1_DAM_BASE = 111,            // Dam Base
    ZORK1_COAL_MINE_112 = 112,       // Coal Mine
    ZORK1_STRANGE_PASSAGE = 117,     // Strange Passage
    ZORK1_DAM_LOBBY = 120,           // Dam Lobby
    ZORK1_GALLERY = 122,             // Gallery
    ZORK1_RESERVOIR_SOUTH = 123,     // Reservoir South
    ZORK1_RAINBOW_END = 125,         // End of Rainbow
    ZORK1_TROLL_ROOM = 127,          // The Troll Room
    ZORK1_ALTAR = 129,               // Altar
    ZORK1_EAST_WEST_PASSAGE = 130,   // East-West Passage
    ZORK1_MAZE_134 = 134,            // Maze
    ZORK1_COLD_PASSAGE = 139,        // Cold Passage
    ZORK1_DEAD_END_141 = 141,        // Dead End
    ZORK1_DEAD_END_143 = 143,        // Dead End
    ZORK1_DEAD_END_147 = 147,        // Dead End
    ZORK1_MAZE_152 = 152,            // Maze
    ZORK1_DEAD_END_153 = 153,        // Dead End
    ZORK1_SANDY_CAVE = 155,          // Sandy Cave
    ZORK1_DEAD_END_156 = 156,        // Dead End
    ZORK1_MAZE_158 = 158,            // Maze
    ZORK1_GRATING_CLEARING = 160,    // Clearing
    ZORK1_MAZE_161 = 161,            // Maze
    ZORK1_DEEP_CANYON = 162,         // Deep Canyon
    ZORK1_WHITE_CLIFFS_SHORE = 166,  // White Cliffs Beach
    ZORK1_FOREST_167 = 167,          // Forest
    ZORK1_MAZE_170 = 170,            // Maze
    ZORK1_SQUEAKY_ROOM = 171,        // Squeaky Room
    ZORK1_COAL_MINE_173 = 173,       // Coal Mine
    ZORK1_FRIGID_RIVER_174 = 174,    // Frigid River
    ZORK1_NORTH_SOUTH_PASSAGE = 175, // North-South Passage
    ZORK1_CAVE_BELOW_ALTAR = 176,    // Cave
    ZORK1_DAM = 178,                 // Dam
    ZORK1_FRIGID_RIVER_182 = 182,    // Frigid River
    ZORK1_WHITE_CLIFFS_BEACH = 184,  // White Cliffs Beach
    ZORK1_ATTIC = 187,               // Attic
    ZORK1_MINE_ENTRANCE = 188,       // Mine Entrance
    ZORK1_RESERVOIR_NORTH = 191,     // Reservoir North
    ZORK1_MAZE_193 = 193,            // Maze
    ZORK1_RAINBOW = 202,             // On the Rainbow
    ZORK1_LOUD_ROOM = 205,           // Loud Room
    ZORK1_GRATING_ROOM = 216,        // Grating Room
    ZORK1_MAZE_218 = 218,            // Maze
    ZORK1_STUDIO = 220,              // Studio
    ZORK1_MAINTENANCE_ROOM = 224,    // Maintenance Room
    ZORK1_NARROW_PASSAGE = 228,      // Narrow Passage
    ZORK1_BAT_ROOM = 235,            // Bat Room
    ZORK1_FOREST_PATH = 238,         // Forest Path
    ZORK1_STONE_BARROW_244 = 244,    // Stone Barrow
    ZORK1_SHAFT_ROOM = 245,          // Shaft Room
    ZORK1_EAST_OF_CHASM = 247,       // East of Chasm
    ZORK1_DRAFTY_ROOM = 249,         // Drafty Room
};

// Objects.
enum {
    ZORK1_MATCHBOOK = 17,       // matchbook
    ZORK1_CANDLES = 26,         // pair of candles
    ZORK1_GRATING = 29,         // grating
    ZORK1_ROPE = 58,            // rope
    ZORK1_WHITE_HOUSE = 65,     // white house
    ZORK1_MINE_LADDER = 88,     // wooden ladder
    ZORK1_TROLL = 150,          // troll
    ZORK1_PILE_OF_LEAVES = 157, // pile of leaves
    ZORK1_THIEF = 164,          // thief
    ZORK1_STAIRS = 177,         // stairs
    ZORK1_COFFIN = 179,         // gold coffin
    ZORK1_BOTTLE_WATER = 186,   // quantity of water
    ZORK1_TROPHY_CASE = 197,    // trophy case
    ZORK1_CYCLOPS = 199,        // cyclops
    ZORK1_PLATINUM_BAR = 201,   // platinum bar
    ZORK1_MAGIC_BOAT = 208,     // magic boat
    ZORK1_BRACELET = 214,       // sapphire-encrusted bracelet
    ZORK1_GARLIC = 217,         // clove of garlic
    ZORK1_TRAP_DOOR = 240,      // trap door
    ZORK1_KITCHEN_WINDOW = 243, // kitchen window
};

// Globals, read with z_global.
enum {
    ZORK1_CYCLOPS_PASSABLE = 10,        // CYCLOPS-FLAG is set when asleep or fled.
    ZORK1_RESERVOIR_DRAINED = 14,
    ZORK1_TROLL_PASSAGE_CLEAR = 21,
    ZORK1_SLUICES_OPEN = 56,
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
    ZORK1_STRENGTH = 7,    // STRENGTH, a signed word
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
