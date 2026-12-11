#ifndef ZORK_STORY_ZORK2_IDS_H
#define ZORK_STORY_ZORK2_IDS_H

// Zork II's object, global, property and attribute numbers, as stories/zork2.z3
// numbers them. The comment beside a room or object is its name in the game.

// Rooms: children of the story's ROOMS object.
enum {
    ZORK2_TOP_OF_WELL = 8,             // Top of Well
    ZORK2_NARROW_LEDGE = 13,           // Narrow Ledge
    ZORK2_LAVA_ROOM = 15,              // Lava Room
    ZORK2_GAZEBO_16 = 16,              // Gazebo
    ZORK2_ANGLED_ENTRY = 19,           // Oddly-angled Room
    ZORK2_GUARDED_ROOM = 28,           // Guarded Room
    ZORK2_MARBLE_HALL = 30,            // Marble Hall
    ZORK2_PEARL_ROOM = 38,             // Pearl Room
    ZORK2_WORKSHOP = 45,               // Wizard's Workshop
    ZORK2_TINY_ROOM = 46,              // Tiny Room
    ZORK2_DINGY_CLOSET = 54,           // Dingy Closet
    ZORK2_DREARY_ROOM = 59,            // Dreary Room
    ZORK2_BANK_SMALL_ROOM = 64,        // Small Room
    ZORK2_WIZARDS_QUARTERS = 69,       // Wizard's Quarters
    ZORK2_STONE_BRIDGE = 80,           // Stone Bridge
    ZORK2_POOL_ROOM = 82,              // Pool Room
    ZORK2_MACHINE_ROOM = 87,           // Machine Room
    ZORK2_PENTAGRAM_ROOM = 91,         // Pentagram Room
    ZORK2_BANK_ENTRANCE = 92,          // Bank Entrance
    ZORK2_WORKROOM = 94,               // Wizard's Workroom
    ZORK2_ODDLY_ANGLED_ROOM_95 = 95,   // Oddly-angled Room
    ZORK2_GAS_CAGE = 106,              // Cage
    ZORK2_CRYPT = 125,                 // Crypt
    ZORK2_KENNEL = 128,                // Kennel
    ZORK2_ODDLY_ANGLED_ROOM_142 = 142, // Oddly-angled Room
    ZORK2_WIDE_LEDGE = 143,            // Wide Ledge
    ZORK2_CAROUSEL = 144,              // Carousel Room
    ZORK2_WEST_TELLER = 152,           // West Teller's Room
    ZORK2_FORMAL_GARDEN = 157,         // Formal Garden
    ZORK2_MENHIR_ROOM = 159,           // Menhir Room
    ZORK2_ICE_ROOM = 161,              // Ice Room
    ZORK2_CERBERUS_ROOM = 162,         // Cerberus Room
    ZORK2_VOLCANO_BOTTOM = 176,        // Volcano Bottom
    ZORK2_DUSTY_ROOM = 182,            // Dusty Room
    ZORK2_ODDLY_ANGLED_ROOM_185 = 185, // Oddly-angled Room
    ZORK2_LOW_ROOM = 187,              // Low Room
    ZORK2_TEA_ROOM = 190,              // Tea Room
    ZORK2_CRYPT_ANTEROOM = 194,        // Crypt Anteroom
    ZORK2_DEPOSITORY = 200,            // Safety Depository
    ZORK2_DRAGONS_LAIR = 201,          // Dragon's Lair
    ZORK2_PATH_NEAR_STREAM = 212,      // Path Near Stream
    ZORK2_ROOM_OF_RED_MIST = 224,      // Room of Red Mist
    ZORK2_ODDLY_ANGLED_ROOM_226 = 226, // Oddly-angled Room
    ZORK2_AQUARIUM_ROOM = 233,         // Aquarium Room
    ZORK2_NORTH_END_OF_GARDEN = 234,   // North End of Garden
    ZORK2_RIDDLE_ROOM = 238,           // Riddle Room
    ZORK2_EAST_TELLER = 243,           // East Teller's Room
    ZORK2_DRAGON_ROOM = 248,           // Dragon Room
};

// Objects.
enum {
    ZORK2_RIDDLE_DOOR = 7,              // stone door
    ZORK2_CURTAIN_OF_LIGHT = 20,        // shimmering curtain of light
    ZORK2_WAND = 24,                    // Wizard's magic wand
    ZORK2_RUBY_SPHERE = 29,             // red crystal sphere
    ZORK2_DIAMOND_SPHERE = 31,          // clear crystal sphere
    ZORK2_SERPENT = 32,                 // baby sea serpent
    ZORK2_SAPPHIRE_SPHERE = 33,         // blue crystal sphere
    ZORK2_OBSIDIAN_SPHERE = 36,         // black crystal sphere
    ZORK2_POOL_OF_TEARS = 39,           // pool of tears
    ZORK2_PLAYER = 40,                  // cretin
    ZORK2_COBWEB_DOOR = 43,             // door partly covered in cobwebs
    ZORK2_BUCKET = 52,                  // wooden bucket
    ZORK2_BANK_PORTRAIT = 56,           // portrait of J. Pierpont Flathead
    ZORK2_CERBERUS = 58,                // three-headed dog
    ZORK2_MENHIR_84 = 84,               // enormous menhir
    ZORK2_RUBY_STAND = 89,              // ruby stand
    ZORK2_ROBOT = 98,                   // robot
    ZORK2_DIAMOND_STAND = 99,           // diamond stand
    ZORK2_EXPLOSION_DEBRIS = 101,       // debris from an explosion
    ZORK2_METAL_LID_109 = 109,          // metal lid
    ZORK2_GLACIER = 111,                // glacier
    ZORK2_METAL_LID_112 = 112,          // metal lid
    ZORK2_SAFETY_DEPOSIT_BOX = 115,     // safety deposit box
    ZORK2_CANDY = 131,                  // package of candy
    ZORK2_GNOME_OF_ZURICH = 133,        // Gnome of Zurich
    ZORK2_OAK_DOOR = 137,               // door made of oak
    ZORK2_BEAUTIFUL_PRINCESS_150 = 150, // beautiful princess
    ZORK2_CRYPT_SECRET_DOOR = 151,      // secret door
    ZORK2_UNICORN_154 = 154,            // unicorn
    ZORK2_MENHIR_166 = 166,             // enormous menhir
    ZORK2_BALLOON = 169,                // basket
    ZORK2_TABLE_178 = 178,              // table
    ZORK2_BANK_BILLS = 179,             // stack of zorkmid bills
    ZORK2_DRAGON = 192,                 // huge red dragon
    ZORK2_OBSIDIAN_STAND = 197,         // black obsidian stand
    ZORK2_THREE_HEADED_DOG_208 = 208,   // three-headed dog
    ZORK2_SAPPHIRE_STAND = 219,         // sapphire stand
    ZORK2_TROPHY_CABINET_222 = 222,     // Wizard's trophy cabinet
    ZORK2_VOLCANO_GNOME = 239,          // Volcano Gnome
    ZORK2_CRYPT_DOOR = 245,             // crypt door
    ZORK2_AQUARIUM = 250,               // aquarium
};

// Globals, read with z_global.
enum {
    ZORK2_DIAMOND_SOLVED = 13,
    ZORK2_CLOCK_TABLE = 27,           // C-TABLE: forty 6-byte clock records
    ZORK2_MENHIR_POSITION = 45,
    ZORK2_VOLCANO_ESCAPE_OPEN = 72,
    ZORK2_MATCH_COUNT = 79,
    ZORK2_GLACIER_MELTED = 90,
    ZORK2_CERBERUS_COLLARED = 118,
    ZORK2_MARBLE_SHORTCUT_OPEN = 163,
};

// Attributes this story alone uses. The shared ones are in story/attributes.h.
enum {
    ZORK2_ATTR_ROOM_COLLAPSED = 24,
};

#endif
