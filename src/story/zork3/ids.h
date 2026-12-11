#ifndef ZORK_STORY_ZORK3_IDS_H
#define ZORK_STORY_ZORK3_IDS_H

// Zork III's object, global, property and attribute numbers, as stories/zork3.z3
// numbers them. The comment beside a room or object is its name in the game.

// Rooms: children of the story's ROOMS object.
enum {
    ZORK3_TECHNOLOGY_947 = 5,            // Technology Museum
    ZORK3_BEAM_ROOM = 6,                 // Beam Room
    ZORK3_UNDERWATER = 12,               // Underwater
    ZORK3_TIMBER_ROOM = 15,              // Timber Room
    ZORK3_JEWEL_947 = 16,                // Jewel Room
    ZORK3_NORTH_CORRIDOR = 19,           // North Corridor
    ZORK3_LADDER_TOP = 20,               // Ladder Top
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
    ZORK3_AQUEDUCT_VIEW = 75,            // Aqueduct View
    ZORK3_HAIRPIN_LOOP = 78,             // Hairpin Loop
    ZORK3_CRYSTAL_GROTTO = 81,           // Crystal Grotto
    ZORK3_PUZZLE_ENTRANCE = 84,          // Royal Puzzle Entrance
    ZORK3_DEAD_END_86 = 86,              // Dead End
    ZORK3_DAMP_PASSAGE = 93,             // Damp Passage
    ZORK3_BUTTON_ROOM = 98,              // Button Room
    ZORK3_LAKE_SHORE = 102,              // Lake Shore
    ZORK3_JEWEL_PRESENT = 103,           // Jewel Room
    ZORK3_DUNGEON_ENTRANCE = 105,        // Dungeon Entrance
    ZORK3_CLIFF_TOP = 109,               // Cliff
    ZORK3_BARREN_AREA = 112,             // Barren Area
    ZORK3_HALLWAY_113 = 113,             // Hallway
    ZORK3_ROYAL_HALL = 116,              // Royal Hall
    ZORK3_LAND_OF_SHADOW_123 = 123,      // Land of Shadow
    ZORK3_SCENIC_VISTA = 124,            // Scenic Vista
    ZORK3_SIDE_ROOM = 130,               // Side Room
    ZORK3_GREAT_DOOR = 136,              // Great Door
    ZORK3_MINE_DEAD_END = 138,           // Dead End
    ZORK3_WEST_SHORE = 140,              // Western Shore
    ZORK3_PUZZLE_ENTRANCE_ALT = 143,     // Royal Puzzle Entrance
    ZORK3_NARROW_GUARDIANS_WEST = 151,   // Narrow Room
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
    ZORK3_JEWEL_PAST = 179,              // Jewel Room
    ZORK3_HIGH_ARCH = 182,               // High Arch
    ZORK3_LAKE = 184,                    // On the Lake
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
};

// Objects.
enum {
    ZORK3_DUNGEON_MASTER_1 = 1,         // dungeon master
    ZORK3_DUNGEON_MASTER_11 = 11,       // dungeon master
    ZORK3_MACHINE_SEAT = 25,            // seat
    ZORK3_PANEL_29 = 29,                // panel
    ZORK3_EASTERN_WALL_42 = 42,         // eastern wall
    ZORK3_ROCK_STRUCTURE = 50,          // rock structure
    ZORK3_DIAL = 76,                    // dial
    ZORK3_LADDER = 85,                  // ladder
    ZORK3_SUNDIAL = 88,                 // sundial
    ZORK3_GREY_MACHINE = 92,            // grey machine
    ZORK3_OLD_MAN = 97,                 // old man
    ZORK3_WESTERN_WALL_104 = 104,       // western wall
    ZORK3_MIRROR = 106,                 // mirror
    ZORK3_HOODED_FIGURE = 110,          // hooded figure
    ZORK3_SOUTHERN_WALL_115 = 115,      // southern wall
    ZORK3_SEAT_121 = 121,               // seat
    ZORK3_GOLD_MACHINE = 122,           // gold machine
    ZORK3_SHINY_OBJECT = 129,           // shiny object
    ZORK3_BLACK_MACHINE = 132,          // black machine
    ZORK3_SWORD_ROCK = 146,             // great rock
    ZORK3_HOOD = 148,                   // hood
    ZORK3_GUARDIANS = 152,              // Guardians of Zork
    ZORK3_STAIRS = 154,                 // stairs
    ZORK3_CELL_DOOR = 183,              // cell door
    ZORK3_NORTHERN_WALL_187 = 187,      // northern wall
    ZORK3_CLIFF_MAN = 189,              // man
    ZORK3_SWORD = 202,                  // sword
    ZORK3_STONE_DOOR = 205,             // stone door
    ZORK3_DUNGEON_DOOR = 207,           // wooden door
    ZORK3_VIKING_SHIP = 214,            // Viking Ship
    ZORK3_CLIFF_220 = 220,              // cliff
    ZORK3_ENGRAVINGS_SECRET_DOOR = 222, // secret door
};

// Globals, read with z_global.
enum {
    ZORK3_EARTHQUAKE_DONE = 5,
    ZORK3_FIGURE_STRENGTH = 16,        // S-STRENGTH
    ZORK3_ACTIVE_MUSEUM_YEAR = 43,
    ZORK3_HOOD_ENCOUNTER_ROOM = 53,
    ZORK3_AQUEDUCT_LINK_OPEN = 66,
    ZORK3_CLIFF_MAN_HERE = 79,         // MAN-FLAG
    ZORK3_CLIFF_ROPE_LOWERED = 85,
    ZORK3_MIRROR_PANEL_OPEN = 107,     // the Hallway 169 panel
    ZORK3_HOOD_BLOCKED_PROPERTY = 128,
};

// Attributes this story alone uses. The shared ones are in story/attributes.h.
enum {
    ZORK3_KEY_TAKEN = 9,
    ZORK3_SHIP_HIDDEN = 10,
};

#endif
