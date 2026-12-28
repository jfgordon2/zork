#ifndef ZORK_STORY_ZORK1_IDS_H
#define ZORK_STORY_ZORK1_IDS_H

// Zork I's object, global, property and attribute numbers, as stories/zork1.z3
// numbers them. The comment beside a room or object is its name in the game.

// Rooms: children of the story's ROOMS object.
enum {
    ZORK1_TEMPLE = 2,                // Temple
    ZORK1_COAL_MINE_3 = 3,           // Coal Mine
    ZORK1_ATLANTIS_ROOM = 4,         // Atlantis Room
    ZORK1_UP_A_TREE = 5,             // Up a Tree
    ZORK1_TIMBER_ROOM = 8,           // Timber Room
    ZORK1_DOME_ROOM = 11,            // Dome Room
    ZORK1_LAND_OF_THE_DEAD = 13,     // Land of the Dead
    ZORK1_ROUND_ROOM = 15,           // Round Room
    ZORK1_LADDER_TOP = 16,           // Ladder Top
    ZORK1_TORCH_ROOM = 18,           // Torch Room
    ZORK1_MAZE_19 = 19,              // Maze
    ZORK1_ROCKY_LEDGE = 21,          // Rocky Ledge
    ZORK1_CANYON_VIEW = 22,          // Canyon View
    ZORK1_DAMP_CAVE = 25,            // Damp Cave
    ZORK1_KITCHEN = 27,              // Kitchen
    ZORK1_SANDY_BEACH = 30,          // Sandy Beach
    ZORK1_SLIDE_ROOM = 31,           // Slide Room
    ZORK1_FOREST_32 = 32,            // Forest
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
    ZORK1_WEST_OF_HOUSE = 64,        // West of House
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
    ZORK1_FOREST_87 = 87,            // Forest
    ZORK1_MACHINE_ROOM = 89,         // Machine Room
    ZORK1_COAL_MINE_90 = 90,         // Coal Mine
    ZORK1_SMELLY_ROOM = 93,          // Smelly Room
    ZORK1_RESERVOIR = 95,            // Reservoir
    ZORK1_TWISTING_PASSAGE = 102,    // Twisting Passage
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
    ZORK1_CLEARING_128 = 128,        // Clearing
    ZORK1_ALTAR = 129,               // Altar
    ZORK1_EAST_WEST_PASSAGE = 130,   // East-West Passage
    ZORK1_MAZE_134 = 134,            // Maze
    ZORK1_NORTH_OF_HOUSE = 137,      // North of House
    ZORK1_COLD_PASSAGE = 139,        // Cold Passage
    ZORK1_DEAD_END_141 = 141,        // Dead End
    ZORK1_DEAD_END_143 = 143,        // Dead End
    ZORK1_WINDING_PASSAGE = 145,     // Winding Passage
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
    ZORK1_SOUTH_OF_HOUSE = 209,      // South of House
    ZORK1_GRATING_ROOM = 216,        // Grating Room
    ZORK1_MAZE_218 = 218,            // Maze
    ZORK1_STUDIO = 220,              // Studio
    ZORK1_FOREST_221 = 221,          // Forest
    ZORK1_MAINTENANCE_ROOM = 224,    // Maintenance Room
    ZORK1_NARROW_PASSAGE = 228,      // Narrow Passage
    ZORK1_BAT_ROOM = 235,            // Bat Room
    ZORK1_FOREST_PATH = 238,         // Forest Path
    ZORK1_EGYPTIAN_ROOM = 241,       // Egyptian Room
    ZORK1_STONE_BARROW_244 = 244,    // Stone Barrow
    ZORK1_SHAFT_ROOM = 245,          // Shaft Room
    ZORK1_EAST_OF_CHASM = 247,       // East of Chasm
    ZORK1_DRAFTY_ROOM = 249,         // Drafty Room
};

// Objects.
enum {
    ZORK1_FOREST_1 = 1,              // forest
    ZORK1_WATER_6 = 6,               // water
    ZORK1_CONTROL_PANEL = 9,         // control panel
    ZORK1_JADE_FIGURINE = 10,        // jade figurine
    ZORK1_TORCH = 12,                // torch
    ZORK1_LUNCH = 14,                // lunch
    ZORK1_MATCHBOOK = 17,            // matchbook
    ZORK1_CRYSTAL_TRIDENT = 23,      // crystal trident
    ZORK1_ANCIENT_MAP = 24,          // ancient map
    ZORK1_CANDLES = 26,              // pair of candles
    ZORK1_GRATING = 29,              // grating
    ZORK1_TEMPLE_ALTAR = 35,         // altar
    ZORK1_BLOODY_AXE = 36,           // bloody axe
    ZORK1_OWNERS_MANUAL = 41,        // ZORK owner's manual
    ZORK1_CHIMNEY = 43,              // chimney
    ZORK1_PLAYER = 44,               // the player
    ZORK1_LOCAL_GLOBALS = 48,
    ZORK1_LEAK = 49,                 // leak
    ZORK1_CARPET = 55,               // carpet
    ZORK1_SONGBIRD = 56,             // songbird
    ZORK1_WOODEN_RAILING = 57,       // wooden railing
    ZORK1_ROPE = 58,                 // rope
    ZORK1_RAINBOW_59 = 59,           // rainbow
    ZORK1_COAL = 60,                 // small pile of coal
    ZORK1_YELLOW_BUTTON = 63,        // yellow button
    ZORK1_WHITE_HOUSE = 65,          // white house
    ZORK1_PUNCTURED_BOAT = 68,       // punctured boat
    ZORK1_BAT = 70,                  // bat
    ZORK1_PRAYER = 71,               // prayer
    ZORK1_LEAFLET = 76,              // leaflet
    ZORK1_BOARD = 77,                // board
    ZORK1_PEDESTAL = 79,             // pedestal
    ZORK1_CANARY = 80,               // golden clockwork canary
    ZORK1_BRASS_BELL = 83,           // brass bell
    ZORK1_WALL_WITH_ENGRAVINGS = 84, // wall with engravings
    ZORK1_MINE_LADDER = 88,          // wooden ladder
    ZORK1_BURNED_OUT_LANTERN = 91,   // burned-out lantern
    ZORK1_PAINTING = 92,             // painting
    ZORK1_LARGE_BAG = 94,            // large bag
    ZORK1_SKELETON_KEY = 96,         // skeleton key
    ZORK1_BAG_OF_COINS = 97,         // leather bag of coins
    ZORK1_CLIFF = 98,                // cliff
    ZORK1_BROWN_SACK = 99,           // brown sack
    ZORK1_WOODEN_DOOR = 100,         // wooden door
    ZORK1_SWITCH = 101,              // switch
    ZORK1_WHITE_CLIFFS = 103,        // white cliffs
    ZORK1_EGG = 105,                 // jewel-encrusted egg
    ZORK1_TREE = 107,                // tree
    ZORK1_SHAFT_BASKET = 108,        // basket
    ZORK1_AIR_PUMP = 109,            // hand-held air pump
    ZORK1_STONE_BARROW_113 = 113,    // stone barrow
    ZORK1_SCREWDRIVER = 114,         // screwdriver
    ZORK1_BROKEN_EGG = 115,          // broken jewel-encrusted egg
    ZORK1_MOUNTAIN_RANGE = 118,      // mountain range
    ZORK1_LARGE_EMERALD = 119,       // large emerald
    ZORK1_DOOR = 121,                // door
    ZORK1_SCARAB = 126,              // beautiful jeweled scarab
    ZORK1_SAND = 131,                // sand
    ZORK1_SHOVEL = 132,              // shovel
    ZORK1_BAUBLE = 133,              // beautiful brass bauble
    ZORK1_BIRDS_NEST = 135,          // bird's nest
    ZORK1_VISCOUS_MATERIAL = 136,    // viscous material
    ZORK1_BOTTLE = 138,              // glass bottle
    ZORK1_CRYSTAL_SKULL = 140,       // crystal skull
    ZORK1_SLAG = 142,                // small piece of vitreous slag
    ZORK1_PILE_OF_BODIES = 144,      // pile of bodies
    ZORK1_BRASS_LANTERN = 146,       // brass lantern
    ZORK1_BROKEN_CANARY = 149,       // broken clockwork canary
    ZORK1_TROLL = 150,               // troll
    ZORK1_BROWN_BUTTON = 151,        // brown button
    ZORK1_POT_OF_GOLD = 154,         // pot of gold
    ZORK1_PILE_OF_LEAVES = 157,      // pile of leaves
    ZORK1_BROKEN_LANTERN = 163,      // broken lantern
    ZORK1_THIEF = 164,               // thief
    ZORK1_NASTY_KNIFE = 165,         // nasty knife
    ZORK1_HOT_BELL = 168,            // red hot brass bell
    ZORK1_KITCHEN_TABLE = 169,       // kitchen table
    ZORK1_STAIRS = 177,              // stairs
    ZORK1_COFFIN = 179,              // gold coffin
    ZORK1_TAN_LABEL = 180,           // tan label
    ZORK1_BROKEN_TIMBER = 181,       // broken timber
    ZORK1_MIRROR_183 = 183,          // mirror
    ZORK1_RED_BUOY = 185,            // red buoy
    ZORK1_BOTTLE_WATER = 186,        // quantity of water
    ZORK1_STONE_DOOR = 190,          // stone door
    ZORK1_DIAMOND = 192,             // huge diamond
    ZORK1_TUBE = 195,                // tube
    ZORK1_BLACK_BOOK = 196,          // black book
    ZORK1_TROPHY_CASE = 197,         // trophy case
    ZORK1_CYCLOPS = 199,             // cyclops
    ZORK1_GREEN_BUBBLE = 200,        // green bubble
    ZORK1_PLATINUM_BAR = 201,        // platinum bar
    ZORK1_BASKET_203 = 203,          // basket
    ZORK1_SCEPTRE = 204,             // sceptre
    ZORK1_SKELETON = 206,            // skeleton
    ZORK1_MACHINE = 207,             // machine
    ZORK1_MAGIC_BOAT = 208,          // magic boat
    ZORK1_BOLT = 210,                // bolt
    ZORK1_GHOSTS = 211,              // number of ghosts
    ZORK1_RED_BUTTON = 212,          // red button
    ZORK1_BOARDED_WINDOW = 213,      // boarded window
    ZORK1_BRACELET = 214,            // sapphire-encrusted bracelet
    ZORK1_TOUR_GUIDEBOOK = 215,      // tour guidebook
    ZORK1_GARLIC = 217,              // clove of garlic
    ZORK1_PILE_OF_PLASTIC = 219,     // pile of plastic
    ZORK1_CRACK = 222,               // crack
    ZORK1_DAM_223 = 223,             // dam
    ZORK1_BLUE_BUTTON = 225,         // blue button
    ZORK1_RIVER = 226,               // river
    ZORK1_SWORD = 227,               // sword
    ZORK1_TRUNK_OF_JEWELS = 229,     // trunk of jewels
    ZORK1_MAILBOX = 230,             // small mailbox
    ZORK1_CHUTE = 231,               // chute
    ZORK1_RUSTY_KNIFE = 232,         // rusty knife
    ZORK1_MIRROR_234 = 234,          // mirror
    ZORK1_WRENCH = 236,              // wrench
    ZORK1_TOOL_CHESTS = 237,         // group of tool chests
    ZORK1_TRAP_DOOR = 240,           // trap door
    ZORK1_CHALICE = 242,             // chalice
    ZORK1_KITCHEN_WINDOW = 243,      // kitchen window
    ZORK1_STILETTO = 246,            // stiletto
    ZORK1_TABLE = 250,               // table
};

// Globals, read with z_global.
enum {
    ZORK1_CYCLOPS_PASSABLE = 10,        // CYCLOPS-FLAG is set when asleep or fled.
    ZORK1_RESERVOIR_DRAINED = 14,
    ZORK1_TROLL_PASSAGE_CLEAR = 21,
    ZORK1_GRATE_UNLOCKED = 26,
    ZORK1_LIT = 51,                     // LIT: 0 when the player's room is dark
    ZORK1_MIRROR_BROKEN = 35,           // the Mirror Room's mirror is smashed
    ZORK1_DIG_DEPTH = 62,               // -1 before digging, 0 through 3 on successive digs
    ZORK1_HADES_BELL_RUNG = 63,         // XB: the bell has rung at the Entrance to Hades
    ZORK1_SLUICES_OPEN = 56,
    ZORK1_LOAD_ALLOWED = 70,            // LOAD-ALLOWED: how much the player can carry
    ZORK1_DIRECT_OBJECT = 72,           // PRSO: the last command's direct object
    ZORK1_MATCH_COUNT = 77,
    ZORK1_CYCLOPS_FLED = 87,            // MAGIC-FLAG opens both ends of the shortcut.
    ZORK1_DAM_BUTTON_ON = 88,           // the yellow button lights the green bubble
    ZORK1_LOUD_ROOM_QUIET = 93,
    ZORK1_MAINTENANCE_WATER_LEVEL = 94,
    ZORK1_DOME_ROPE_TIED = 99,
    ZORK1_ALL_TREASURES_IN_CASE = 107,  // the ancient map appears in the case
    ZORK1_RAINBOW_SOLID = 108,
    ZORK1_HADES_CLEARED = 111,
    ZORK1_HADES_CANDLES_LIT = 141,      // XC: the candles are lit at the Entrance to Hades
};

// Values the story compares its globals against.
enum {
    ZORK1_FLOOD_CHEST_HIGH = 11, // MAINTENANCE_WATER_LEVEL once the flood is chest high
};

// Properties.
enum {
    ZORK1_GLOBAL = 5,      // GLOBAL: the shared scenery objects a room can see
    ZORK1_STRENGTH = 7,    // STRENGTH, a signed word
    ZORK1_CASE_VALUE = 12, // TVALUE: points for putting it in the trophy case
    ZORK1_TAKE_VALUE = 13, // VALUE: points for first taking it
    ZORK1_SIZE = 15,       // SIZE: an object's weight
};

// Attributes numbered differently in each story. The shared ones are in story/attributes.h.
enum {
    ZORK1_ATTR_TOUCHED = 3,      // TOUCHBIT: taken or handled at least once
    ZORK1_ATTR_INVISIBLE = 7,    // INVISIBLE
    ZORK1_ATTR_SURFACE = 10,     // SURFACEBIT: a container that holds things on top
    ZORK1_ATTR_TRANSPARENT = 12, // TRANSBIT: contents show through
};

// Addresses of instructions in the story code.
enum {
    ZORK1_STEAL_JUNK_SACRED = 0x10a7b, // STEAL-JUNK's SACREDBIT test
    ZORK1_ROB_SACRED = 0x10ae6,        // ROB's SACREDBIT test
};

// How many turns a fresh pair of candles burns.
enum { ZORK1_CANDLE_TURNS = 75 };

// Notes saved with the game (WorldKnowledge.notes).
enum { ZORK1_NOTE_MANUAL_READ = 1u << 0 };

#endif
