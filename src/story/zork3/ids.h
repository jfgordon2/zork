#ifndef ZORK_STORY_ZORK3_IDS_H
#define ZORK_STORY_ZORK3_IDS_H

// Zork III's object, global, property and attribute numbers, as stories/zork3.z3
// numbers them. The comment beside a room or object is its name in the game.

// Rooms: children of the story's ROOMS object.
enum {
    ZORK3_TECHNOLOGY_947 = 5,            // Technology Museum
    ZORK3_BEAM_ROOM = 6,                 // Beam Room
    ZORK3_NARROW_ROOM_8 = 8,             // Narrow Room
    ZORK3_UNDERWATER = 12,               // Underwater
    ZORK3_TIMBER_ROOM = 15,              // Timber Room
    ZORK3_JEWEL_947 = 16,                // Jewel Room
    ZORK3_NORTH_CORRIDOR = 19,           // North Corridor
    ZORK3_LADDER_TOP = 20,               // Ladder Top
    ZORK3_LAND_OF_SHADOW_23 = 23,        // Land of Shadow
    ZORK3_MUSEUM_ENTRANCE = 28,          // Museum Entrance
    ZORK3_LAND_OF_SHADOW_30 = 30,        // Land of Shadow
    ZORK3_PARAPET = 36,                  // Parapet
    ZORK3_KEY_ROOM = 39,                 // Key Room
    ZORK3_TIGHT_SQUEEZE = 40,            // Tight Squeeze
    ZORK3_EAST_CORRIDOR = 43,            // East Corridor
    ZORK3_GUARDIANS_HALL = 44,           // Hallway
    ZORK3_PRISON_CELL = 45,              // Prison Cell
    ZORK3_TREASURY = 46,                 // Treasury of Zork
    ZORK3_NARROW_GUARDIANS_EAST = 48,    // Narrow Room
    ZORK3_NARROW_ROOM_51 = 51,           // Narrow Room
    ZORK3_GUARDIANS_SOUTH = 54,          // Hallway
    ZORK3_CREEPY_CRAWL = 55,             // Creepy Crawl
    ZORK3_LADDER_BOTTOM = 57,            // Ladder Bottom
    ZORK3_NARROW_STATUES_EAST = 58,      // Narrow Room
    ZORK3_LAND_OF_SHADOW_63 = 63,        // Land of Shadow
    ZORK3_FOGGY_ROOM = 64,               // Foggy Room
    ZORK3_TECHNOLOGY_PAST = 66,          // Technology Museum
    ZORK3_LAND_OF_SHADOW_69 = 69,        // Land of Shadow
    ZORK3_CLIFF_BASE = 73,               // Cliff Base
    ZORK3_AQUEDUCT_VIEW = 75,            // Aqueduct View
    ZORK3_HAIRPIN_LOOP = 78,             // Hairpin Loop
    ZORK3_CRYSTAL_GROTTO = 81,           // Crystal Grotto
    ZORK3_PUZZLE_ENTRANCE = 84,          // Royal Puzzle Entrance
    ZORK3_DEAD_END_86 = 86,              // Dead End
    ZORK3_DAMP_PASSAGE = 93,             // Damp Passage
    ZORK3_BUTTON_ROOM = 98,              // Button Room
    ZORK3_NARROW_ROOM_100 = 100,         // Narrow Room
    ZORK3_LAKE_SHORE = 102,              // Lake Shore
    ZORK3_JEWEL_PRESENT = 103,           // Jewel Room
    ZORK3_DUNGEON_ENTRANCE = 105,        // Dungeon Entrance
    ZORK3_CLIFF_TOP = 109,               // Cliff
    ZORK3_BARREN_AREA = 112,             // Barren Area
    ZORK3_HALLWAY_113 = 113,             // Hallway
    ZORK3_ROYAL_HALL = 116,              // Royal Hall
    ZORK3_NARROW_ROOM_119 = 119,         // Narrow Room
    ZORK3_LAND_OF_SHADOW_123 = 123,      // Land of Shadow
    ZORK3_SCENIC_VISTA = 124,            // Scenic Vista
    ZORK3_SIDE_ROOM = 130,               // Side Room
    ZORK3_LAND_OF_SHADOW_134 = 134,      // Land of Shadow
    ZORK3_GREAT_DOOR = 136,              // Great Door
    ZORK3_MINE_DEAD_END = 138,           // Dead End
    ZORK3_WEST_SHORE = 140,              // Western Shore
    ZORK3_PUZZLE_ENTRANCE_ALT = 143,     // Royal Puzzle Entrance
    ZORK3_NARROW_GUARDIANS_WEST = 151,   // Narrow Room
    ZORK3_DARK_PLACE_155 = 155,          // Dark Place
    ZORK3_NARROW_CORRIDOR = 159,         // Narrow Corridor
    ZORK3_MIRROR_INTERIOR = 160,         // Inside Mirror
    ZORK3_NARROW_STATUES_WEST = 161,     // Narrow Room
    ZORK3_WEST_CORRIDOR = 162,           // West Corridor
    ZORK3_WATER_SLIDE = 163,             // Water Slide
    ZORK3_HALLWAY_169 = 169,             // Hallway
    ZORK3_LAND_OF_SHADOW_170 = 170,      // Land of Shadow
    ZORK3_ENGRAVINGS_ROOM = 172,         // Engravings Room
    ZORK3_MUSEUM_ENTRANCE_ALT = 173,     // Museum Entrance
    ZORK3_TECHNOLOGY_PRESENT = 176,      // Technology Museum
    ZORK3_DARK_PLACE_177 = 177,          // Dark Place
    ZORK3_NARROW_ROOM_178 = 178,         // Narrow Room
    ZORK3_JEWEL_PAST = 179,              // Jewel Room
    ZORK3_FLATHEAD_OCEAN_181 = 181,      // Flathead Ocean
    ZORK3_HIGH_ARCH = 182,               // High Arch
    ZORK3_LAKE = 184,                    // On the Lake
    ZORK3_LAND_OF_SHADOW_186 = 186,      // Land of Shadow
    ZORK3_SIDE_ROOM_ALT = 188,           // Side Room
    ZORK3_SOUTH_CORRIDOR = 190,          // South Corridor
    ZORK3_ROOM_8 = 192,                  // Room 8
    ZORK3_ROYAL_PUZZLE_ROOM = 194,       // Room in a Puzzle
    ZORK3_AQUEDUCT = 203,                // Aqueduct
    ZORK3_PRISON_CELL_ALT = 204,         // Prison Cell
    ZORK3_ENDLESS_STAIR = 211,           // Endless Stair
    ZORK3_SOUTH_SHORE = 216,             // Southern Shore
    ZORK3_JUNCTION = 217,                // Junction
    ZORK3_CLIFF_LEDGE = 218,             // Cliff Ledge
    ZORK3_NARROW_ROOM_221 = 221,         // Narrow Room
    ZORK3_GUARDIANS_NORTH = 224,         // Hallway
    ZORK3_PRISON_CELL_ISOLATED = 225,    // Prison Cell
    ZORK3_MUSEUM_ENTRANCE_PRESENT = 227, // Museum Entrance
    ZORK3_DRAFTY_ROOM = 228,             // Drafty Room
};

// Objects.
enum {
    ZORK3_DUNGEON_MASTER_1 = 1,         // dungeon master
    ZORK3_SHORT_POLE = 2,               // short pole
    ZORK3_INDICATOR = 3,                // indicator
    ZORK3_FLAMING_PIT = 4,              // flaming pit
    ZORK3_STEEL_CAGE = 10,              // steel cage
    ZORK3_DUNGEON_MASTER_11 = 11,       // dungeon master
    ZORK3_STRANGE_KEY = 13,             // strange key
    ZORK3_RUBBLE = 14,                  // rubble
    ZORK3_VIEWING_TABLE = 17,           // viewing table
    ZORK3_TORCH = 18,                   // torch
    ZORK3_VIAL = 22,                    // vial
    ZORK3_MACHINE_SEAT = 25,            // seat
    ZORK3_VALUABLES = 26,               // pile of assorted valuables
    ZORK3_RED_BEAM_OF_LIGHT = 27,       // red beam of light
    ZORK3_PANEL_29 = 29,                // panel
    ZORK3_LEDGE = 31,                   // ledge
    ZORK3_RUNES = 32,                   // runes
    ZORK3_PLAYER = 35,                  // the player
    ZORK3_MAHOGANY_PANEL = 37,          // mahogany panel
    ZORK3_ROYAL_SEAL = 38,              // Royal Seal of Dimwit Flathead
    ZORK3_EASTERN_WALL_42 = 42,         // eastern wall
    ZORK3_ROPE_47 = 47,                 // rope
    ZORK3_ROCK_STRUCTURE = 50,          // rock structure
    ZORK3_WHITE_PANEL = 52,             // white panel
    ZORK3_CLOAK = 59,                   // cloak
    ZORK3_LARGE_BUTTON = 60,            // large button
    ZORK3_PEDESTAL = 61,                // pedestal
    ZORK3_PINE_PANEL = 62,              // pine panel
    ZORK3_CHEST = 65,                   // chest
    ZORK3_REEDS = 67,                   // reeds
    ZORK3_WOODEN_LADDER = 68,           // wooden ladder
    ZORK3_CHANNEL = 71,                 // channel
    ZORK3_CELL_DOOR_ISOLATED = 72,      // cell door
    ZORK3_DIAL = 76,                    // dial
    ZORK3_ANCIENT_BOOK = 77,            // very ancient book
    ZORK3_ROBOT = 79,                   // robot
    ZORK3_WOODEN_WALL = 80,             // wooden wall
    ZORK3_WOODEN_DOOR_82 = 82,          // wooden door
    ZORK3_BROKEN_STAFF = 83,            // broken staff
    ZORK3_LADDER = 85,                  // ladder
    ZORK3_BLACK_PANEL = 87,             // black panel
    ZORK3_SUNDIAL = 88,                 // sundial
    ZORK3_CLEFT = 89,                   // cleft
    ZORK3_GOLDEN_AMULET = 90,           // golden amulet
    ZORK3_GREY_MACHINE = 92,            // grey machine
    ZORK3_FISH = 94,                    // fish
    ZORK3_TREE = 95,                    // tree
    ZORK3_COMPASS_ROSE = 96,            // compass rose
    ZORK3_OLD_MAN = 97,                 // old man
    ZORK3_WAYBREAD = 99,                // piece of waybread
    ZORK3_WESTERN_WALL_104 = 104,       // western wall
    ZORK3_MIRROR = 106,                 // mirror
    ZORK3_STONE_CHANNEL = 107,          // stone channel
    ZORK3_HOODED_FIGURE = 110,          // hooded figure
    ZORK3_GOLDEN_RING = 111,            // golden ring
    ZORK3_SAND = 114,                   // sand
    ZORK3_SOUTHERN_WALL_115 = 115,      // southern wall
    ZORK3_STEEL_DOOR = 117,             // steel door
    ZORK3_BUTTON = 120,                 // button
    ZORK3_SEAT_121 = 121,               // seat
    ZORK3_GOLD_MACHINE = 122,           // gold machine
    ZORK3_LAMP_126 = 126,               // lamp
    ZORK3_COMPASS_ARROW = 127,          // compass arrow
    ZORK3_SHINY_OBJECT = 129,           // shiny object
    ZORK3_BRONZE_PLAQUE = 131,          // bronze plaque
    ZORK3_BLACK_MACHINE = 132,          // black machine
    ZORK3_MANHOLE_COVER = 135,          // manhole cover
    ZORK3_ROPE_137 = 137,               // rope
    ZORK3_CLIFF_TOP_MAN = 139,          // man
    ZORK3_PLANTS_AND_ALGAE = 144,       // plants and algae
    ZORK3_BROKEN_LANTERN = 145,         // broken lantern
    ZORK3_SWORD_ROCK = 146,             // great rock
    ZORK3_PANEL_147 = 147,              // panel
    ZORK3_HOOD = 148,                   // hood
    ZORK3_GUARDIANS = 152,              // Guardians of Zork
    ZORK3_CELL_DOOR_ALT = 153,          // cell door
    ZORK3_STAIRS = 154,                 // stairs
    ZORK3_AQUEDUCT_156 = 156,           // aqueduct
    ZORK3_WOODEN_BAR = 157,             // wooden bar
    ZORK3_BROKEN_TIMBER = 158,          // broken timber
    ZORK3_WATER_164 = 164,              // quantity of water
    ZORK3_BURNED_OUT_TORCH = 168,       // burned-out torch
    ZORK3_WARNING_NOTE = 171,           // warning note
    ZORK3_KNIFE = 174,                  // jewelled knife
    ZORK3_T_BAR = 175,                  // T-bar
    ZORK3_SCEPTRE = 180,                // sceptre
    ZORK3_CELL_DOOR = 183,              // cell door
    ZORK3_LAMP_185 = 185,               // lamp
    ZORK3_NORTHERN_WALL_187 = 187,      // northern wall
    ZORK3_CLIFF_MAN = 189,              // man
    ZORK3_RED_BUTTON = 191,             // red button
    ZORK3_STONE_WALL = 193,             // stone wall
    ZORK3_GRUE_REPELLENT = 195,         // Frobozz Magic Grue Repellent
    ZORK3_LONG_POLE = 196,              // long pole
    ZORK3_RED_PANEL = 197,              // red panel
    ZORK3_MOSS_AND_LICHEN = 198,        // moss and lichen
    ZORK3_IRON_DOOR = 199,              // iron door
    ZORK3_INVISIBLE_LIQUID = 201,       // heavy but invisible liquid
    ZORK3_SWORD = 202,                  // sword
    ZORK3_STONE_DOOR = 205,             // stone door
    ZORK3_PARAPET_206 = 206,            // parapet
    ZORK3_DUNGEON_DOOR = 207,           // wooden door
    ZORK3_BRONZE_DOOR = 209,            // bronze door
    ZORK3_YELLOW_PANEL = 212,           // yellow panel
    ZORK3_WOODEN_STAFF = 213,           // wooden staff
    ZORK3_VIKING_SHIP = 214,            // Viking Ship
    ZORK3_HOLE = 215,                   // hole
    ZORK3_PLAQUE = 219,                 // plaque
    ZORK3_CLIFF_220 = 220,              // cliff
    ZORK3_ENGRAVINGS_SECRET_DOOR = 222, // secret door
    ZORK3_LAKE_223 = 223,               // lake
};

// Globals, read with z_global.
enum {
    ZORK3_EARTHQUAKE_DONE = 5,
    ZORK3_FIGURE_STRENGTH = 16,        // S-STRENGTH
    ZORK3_MANHOLE_OPEN = 35,
    ZORK3_ACTIVE_MUSEUM_YEAR = 43,
    ZORK3_HOOD_ENCOUNTER_ROOM = 53,
    ZORK3_RING_HIDDEN = 60,
    ZORK3_LIT = 62,                    // LIT: 0 when the player's room is dark
    ZORK3_AQUEDUCT_LINK_OPEN = 66,
    ZORK3_CLIFF_MAN_HERE = 79,         // MAN-FLAG
    ZORK3_LOAD_ALLOWED = 83,           // LOAD-ALLOWED: how much the player can carry
    ZORK3_PUZZLE_HOLE_BLOCKED = 87,    // a sandstone block stands under the entrance
    ZORK3_ACTIVE_CELL = 88,            // the cell the Parapet's button last brought up
    ZORK3_DIRECT_OBJECT = 92,          // PRSO: the last command's direct object
    ZORK3_CLIFF_ROPE_LOWERED = 85,
    ZORK3_CHEST_TIED = 76,             // the rope is tied to the chest on the ledge
    ZORK3_CLIFF_MAN_CAME = 184,        // he comes once
    ZORK3_PUZZLE_BLOCKS = 94,          // CPUVEC: the Royal Puzzle's squares, a table of words
    ZORK3_PUZZLE_SQUARE = 106,         // CPHERE: the player's square there
    ZORK3_PUZZLE_ITEMS = 176,          // the items left on each square there, in lists of words
    ZORK3_DEATHS = 137,                // the fourth is final
    ZORK3_MIRROR_PANEL_OPEN = 107,     // the Hallway 169 panel
    ZORK3_MIRROR_HEADING = 191,        // which way the mirror box points, in degrees
    ZORK3_MIRROR_HALLWAY = 139,        // the Hallway the mirror stands in
    ZORK3_OLD_MAN_AWAKE = 116,
    ZORK3_REPELLENT_USED = 134,        // the grue repellent's one spray is gone
    ZORK3_HOOD_BLOCKED_PROPERTY = 128,
    ZORK3_MIRROR_ANGLE = 191,          // degrees; 0 or 180 is lengthwise in the hallway
    ZORK3_EMPTY_HANDED = 155,          // lets the player through the Timber Room's passage
    ZORK3_SAILOR_DONE = 164,           // set once the sailor is hailed or his ship sails away
};

// Properties.
enum {
    ZORK3_GLOBAL = 10, // GLOBAL: the shared scenery objects a room can see
    ZORK3_SIZE = 13,   // SIZE: an object's weight
};

// Attributes numbered differently in each story. The shared ones are in story/attributes.h.
enum {
    ZORK3_ATTR_WORN = 3,         // WEARBIT
    ZORK3_ATTR_TRANSPARENT = 6,  // TRANSBIT: contents show through
    ZORK3_ATTR_TOUCHED = 9,      // TOUCHBIT: taken or handled at least once
    ZORK3_ATTR_INVISIBLE = 10,   // INVISIBLE
    ZORK3_ATTR_SURFACE = 8,      // SURFACEBIT: a container that holds things on top
};

// Addresses of instructions in the story code.
enum {
    ZORK3_PEDESTAL_CAGE_TEST = 0xf9af, // PEDESTAL-F's test that the cage is gone
    ZORK3_JEWELS_PUT_TEST = 0xf21b,    // CROWN-JEWELS-F's test that the verb is PUT
};

// Verb numbers, as the parser leaves them in PRSA.
enum {
    ZORK3_VERB_PUT = 21,
    ZORK3_VERB_PUT_ON = 53,
};

// Notes saved with the game (WorldKnowledge.notes).
enum {
    ZORK3_NOTE_BOOK_READ = 1u << 0,
    ZORK3_NOTE_OLD_MAN_MET = 1u << 1,  // keeps A Helping Hand revealed after leaving him
};

#endif
