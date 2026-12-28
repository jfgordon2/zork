#ifndef ZORK_STORY_ZORK2_IDS_H
#define ZORK_STORY_ZORK2_IDS_H

// Zork II's object, global, property and attribute numbers, as stories/zork2.z3
// numbers them. The comment beside a room or object is its name in the game.

// Rooms: children of the story's ROOMS object.
enum {
    ZORK2_VAULT = 2,                      // Vault
    ZORK2_TOP_OF_WELL = 8,                // Top of Well
    ZORK2_NARROW_LEDGE = 13,              // Narrow Ledge
    ZORK2_LAVA_ROOM = 15,                 // Lava Room
    ZORK2_GAZEBO_16 = 16,                 // Gazebo
    ZORK2_ANGLED_ENTRY = 19,              // Oddly-angled Room
    ZORK2_FOOT_BRIDGE = 21,               // Foot Bridge
    ZORK2_GUARDED_ROOM = 28,              // Guarded Room
    ZORK2_MARBLE_HALL = 30,               // Marble Hall
    ZORK2_VOLCANO_CORE = 34,              // Volcano Core
    ZORK2_PEARL_ROOM = 38,                // Pearl Room
    ZORK2_WORKSHOP = 45,                  // Wizard's Workshop
    ZORK2_TINY_ROOM = 46,                 // Tiny Room
    ZORK2_CHAIRMANS_OFFICE = 49,          // Chairman's Office
    ZORK2_INSIDE_THE_BARROW = 51,         // Inside the Barrow
    ZORK2_SHALLOW_FORD = 53,              // Shallow Ford
    ZORK2_DINGY_CLOSET = 54,              // Dingy Closet
    ZORK2_DREARY_ROOM = 59,               // Dreary Room
    ZORK2_TROPHY_ROOM = 63,               // Trophy Room
    ZORK2_BANK_SMALL_ROOM = 64,           // Small Room
    ZORK2_WIZARDS_QUARTERS = 69,          // Wizard's Quarters
    ZORK2_ODDLY_ANGLED_ROOM_75 = 75,      // Oddly-angled Room
    ZORK2_STONE_BRIDGE = 80,              // Stone Bridge
    ZORK2_POOL_ROOM = 82,                 // Pool Room
    ZORK2_VOLCANO_BY_VIEWING_LEDGE = 86,  // Volcano by Viewing Ledge
    ZORK2_MACHINE_ROOM = 87,              // Machine Room
    ZORK2_PENTAGRAM_ROOM = 91,            // Pentagram Room
    ZORK2_BANK_ENTRANCE = 92,             // Bank Entrance
    ZORK2_WORKROOM = 94,                  // Wizard's Workroom
    ZORK2_ODDLY_ANGLED_ROOM_95 = 95,      // Oddly-angled Room
    ZORK2_EAST_VIEWING_ROOM = 102,        // East Viewing Room
    ZORK2_GAS_CAGE = 106,                 // Cage
    ZORK2_VOLCANO_NEAR_SMALL_LEDGE = 113, // Volcano Near Small Ledge
    ZORK2_CIRCULAR_ROOM = 119,            // Circular Room
    ZORK2_ODDLY_ANGLED_ROOM_121 = 121,    // Oddly-angled Room
    ZORK2_POSTS_ROOM = 122,               // Posts Room
    ZORK2_LEDGE_IN_RAVINE = 124,          // Ledge in Ravine
    ZORK2_CRYPT = 125,                    // Crypt
    ZORK2_KENNEL = 128,                   // Kennel
    ZORK2_LIBRARY = 136,                  // Library
    ZORK2_ODDLY_ANGLED_ROOM_142 = 142,    // Oddly-angled Room
    ZORK2_WIDE_LEDGE = 143,               // Wide Ledge
    ZORK2_CAROUSEL = 144,                 // Carousel Room
    ZORK2_WEST_TELLER = 152,              // West Teller's Room
    ZORK2_FORMAL_GARDEN = 157,            // Formal Garden
    ZORK2_MENHIR_ROOM = 159,              // Menhir Room
    ZORK2_ICE_ROOM = 161,                 // Ice Room
    ZORK2_CERBERUS_ROOM = 162,            // Cerberus Room
    ZORK2_NARROW_TUNNEL = 168,            // Narrow Tunnel
    ZORK2_COOL_ROOM = 172,                // Cool Room
    ZORK2_VOLCANO_BOTTOM = 176,           // Volcano Bottom
    ZORK2_VOLCANO_NEAR_WIDE_LEDGE = 177,  // Volcano Near Wide Ledge
    ZORK2_DUSTY_ROOM = 182,               // Dusty Room
    ZORK2_GREAT_CAVERN = 183,             // Great Cavern
    ZORK2_LAVA_TUBE = 184,                // Lava Tube
    ZORK2_ODDLY_ANGLED_ROOM_185 = 185,    // Oddly-angled Room
    ZORK2_LOW_ROOM = 187,                 // Low Room
    ZORK2_TEA_ROOM = 190,                 // Tea Room
    ZORK2_CRYPT_ANTEROOM = 194,           // Crypt Anteroom
    ZORK2_DEPOSITORY = 200,               // Safety Depository
    ZORK2_DRAGONS_LAIR = 201,             // Dragon's Lair
    ZORK2_ODDLY_ANGLED_ROOM_202 = 202,    // Oddly-angled Room
    ZORK2_WEST_VIEWING_ROOM = 204,        // West Viewing Room
    ZORK2_COBWEBBY_CORRIDOR = 206,        // Cobwebby Corridor
    ZORK2_PATH_NEAR_STREAM = 212,         // Path Near Stream
    ZORK2_TOPIARY = 218,                  // Topiary
    ZORK2_ROOM_OF_RED_MIST = 224,         // Room of Red Mist
    ZORK2_ODDLY_ANGLED_ROOM_226 = 226,    // Oddly-angled Room
    ZORK2_ROOM_OF_BLUE_MIST = 227,        // Room of Blue Mist
    ZORK2_ROOM_OF_WHITE_MIST = 228,       // Room of White Mist
    ZORK2_LANDING = 230,                  // Landing
    ZORK2_DEEP_FORD = 231,                // Deep Ford
    ZORK2_AQUARIUM_ROOM = 233,            // Aquarium Room
    ZORK2_NORTH_END_OF_GARDEN = 234,      // North End of Garden
    ZORK2_RIDDLE_ROOM = 238,              // Riddle Room
    ZORK2_STAIRWAY_240 = 240,             // Stairway
    ZORK2_ODDLY_ANGLED_ROOM_242 = 242,    // Oddly-angled Room
    ZORK2_EAST_TELLER = 243,              // East Teller's Room
    ZORK2_DRAGON_ROOM = 248,              // Dragon Room
};

// Objects.
enum {
    ZORK2_ROUND_BUTTON = 1,             // round button
    ZORK2_DRAGON_STATUETTE = 3,         // golden dragon statuette
    ZORK2_TRIANGULAR_BUTTON = 4,        // triangular button
    ZORK2_WATER_5 = 5,                  // water
    ZORK2_WELL = 6,                     // well
    ZORK2_RIDDLE_DOOR = 7,              // stone door
    ZORK2_WALL_WITH_ETCHINGS_9 = 9,     // wall with etchings
    ZORK2_NICKED_SWORDS = 10,           // nicked swords
    ZORK2_STEEL_CAGE = 11,              // solid steel cage
    ZORK2_RUSTY_IRON_KEY = 14,          // rusty iron key
    ZORK2_DEAD_SERPENT = 17,            // dead sea serpent
    ZORK2_WIZARD = 18,                  // Wizard of Frobozz
    ZORK2_CURTAIN_OF_LIGHT = 20,        // shimmering curtain of light
    ZORK2_STEEL_BOX = 22,               // steel box
    ZORK2_MATCHBOOK = 23,               // matchbook
    ZORK2_WAND = 24,                    // Wizard's magic wand
    ZORK2_UNICORN_26 = 26,              // unicorn
    ZORK2_SQUARE_BUTTON = 27,           // square button
    ZORK2_RUBY_SPHERE = 29,             // red crystal sphere
    ZORK2_DIAMOND_SPHERE = 31,          // clear crystal sphere
    ZORK2_SERPENT = 32,                 // baby sea serpent
    ZORK2_SAPPHIRE_SPHERE = 33,         // blue crystal sphere
    ZORK2_ORANGE_CAKE = 35,             // cake frosted with orange letters
    ZORK2_OBSIDIAN_SPHERE = 36,         // black crystal sphere
    ZORK2_POOL_OF_TEARS = 39,           // pool of tears
    ZORK2_PLAYER = 40,                  // cretin
    ZORK2_GREEN_BOOK = 41,              // green book
    ZORK2_FLASK = 42,                   // stoppered glass flask filled with liquid
    ZORK2_COBWEB_DOOR = 43,             // door partly covered in cobwebs
    ZORK2_LEAK = 47,                    // leak
    ZORK2_ROSES = 48,                   // roses
    ZORK2_NORTH_WALL_50 = 50,           // north wall
    ZORK2_BUCKET = 52,                  // wooden bucket
    ZORK2_CARD = 55,                    // card
    ZORK2_BANK_PORTRAIT = 56,           // portrait of J. Pierpont Flathead
    ZORK2_DEAD_DRAGON = 57,             // huge dead dragon
    ZORK2_CERBERUS = 58,                // three-headed dog
    ZORK2_BLUE_BOOK = 61,               // blue book
    ZORK2_HOOK_65 = 65,                 // hook
    ZORK2_WOODEN_CLUB = 68,             // wooden club
    ZORK2_DOG_COLLAR = 72,              // gigantic dog collar
    ZORK2_RIBBON = 73,                  // ribbon
    ZORK2_BRIDGE = 74,                  // bridge
    ZORK2_WORKBENCH = 76,               // Wizard's workbench
    ZORK2_NARROW_CRACK = 77,            // narrow crack
    ZORK2_FLATHEAD_STAMP = 78,          // Flathead stamp
    ZORK2_LIZARD = 79,                  // lizard
    ZORK2_WOODEN_CHEST = 81,            // rotten wooden chest
    ZORK2_GREEN_CAKE = 83,              // cake frosted with green letters
    ZORK2_MENHIR_84 = 84,               // enormous menhir
    ZORK2_SMALL_BOTTLES = 85,           // small bottles
    ZORK2_HOOK_88 = 88,                 // hook
    ZORK2_RUBY_STAND = 89,              // ruby stand
    ZORK2_CLOTH_BAG = 93,               // cloth bag
    ZORK2_USED_WANDS = 96,              // set of used wands
    ZORK2_RUBY = 97,                    // ruby
    ZORK2_ROBOT = 98,                   // robot
    ZORK2_DIAMOND_STAND = 99,           // diamond stand
    ZORK2_PLACE_MAT = 100,              // place mat
    ZORK2_EXPLOSION_DEBRIS = 101,       // debris from an explosion
    ZORK2_BLUE_CAKE = 103,              // cake frosted with blue letters
    ZORK2_STREAM = 104,                 // stream
    ZORK2_CHASM = 105,                  // chasm
    ZORK2_TEAPOT = 107,                 // china teapot
    ZORK2_KEYHOLE_108 = 108,            // keyhole
    ZORK2_METAL_LID_109 = 109,          // metal lid
    ZORK2_PERFECT_ROSE = 110,           // perfect rose
    ZORK2_GLACIER = 111,                // glacier
    ZORK2_METAL_LID_112 = 112,          // metal lid
    ZORK2_SAFETY_DEPOSIT_BOX = 115,     // safety deposit box
    ZORK2_MARBLE_CRYPT = 116,           // marble crypt
    ZORK2_POLED_HEADS = 118,            // set of poled heads
    ZORK2_HEDGE = 120,                  // hedge
    ZORK2_RECEPTACLE = 126,             // receptacle
    ZORK2_GOLD_KEY = 127,               // delicate gold key
    ZORK2_TROPHY_CABINET = 129,         // Wizard's trophy cabinet
    ZORK2_KEYHOLE_130 = 130,            // keyhole
    ZORK2_CANDY = 131,                  // package of candy
    ZORK2_BOX = 132,                    // box
    ZORK2_GNOME_OF_ZURICH = 133,        // Gnome of Zurich
    ZORK2_PEARL_NECKLACE = 134,         // pearl necklace
    ZORK2_OAK_DOOR = 137,               // door made of oak
    ZORK2_BLUE_LABEL = 138,             // blue label
    ZORK2_VIOLIN = 140,                 // fancy violin
    ZORK2_EAST_WALL_145 = 145,          // east wall
    ZORK2_GAUDY_CROWN = 146,            // gaudy crown
    ZORK2_RED_CAKE = 147,               // cake frosted with red letters
    ZORK2_LAMP = 149,                   // lamp
    ZORK2_PRINCESS = 150,               // beautiful princess
    ZORK2_CRYPT_SECRET_DOOR = 151,      // secret door
    ZORK2_UNICORN_154 = 154,            // unicorn
    ZORK2_OBLONG_TABLE = 155,           // large oblong table
    ZORK2_LARGE_STONE_CUBE = 160,       // large stone cube
    ZORK2_HOLE = 163,                   // hole
    ZORK2_MENHIR_166 = 166,             // enormous menhir
    ZORK2_BROKEN_BRASS_LANTERN = 167,   // broken brass lantern
    ZORK2_BALLOON = 169,                // basket
    ZORK2_BRAIDED_WIRE = 170,           // braided wire
    ZORK2_BARRED_WINDOW = 173,          // barred window
    ZORK2_DEGREE = 175,                 // degree
    ZORK2_TABLE_178 = 178,              // table
    ZORK2_BANK_BILLS = 179,             // stack of zorkmid bills
    ZORK2_STAIRS = 180,                 // stairs
    ZORK2_NEWSPAPER = 181,              // newspaper
    ZORK2_WATER_186 = 186,              // quantity of water
    ZORK2_SPHERE = 188,                 // sphere
    ZORK2_WALL_WITH_ETCHINGS_191 = 191, // wall with etchings
    ZORK2_DRAGON = 192,                 // huge red dragon
    ZORK2_WOODEN_POSTS = 195,           // group of wooden posts
    ZORK2_OBSIDIAN_STAND = 197,         // black obsidian stand
    ZORK2_PURPLE_BOOK = 198,            // purple book
    ZORK2_SOUTH_WALL_199 = 199,         // south wall
    ZORK2_ARCANE_ITEM = 203,            // arcane item
    ZORK2_CERBERUS_208 = 208,           // three-headed dog
    ZORK2_PENTAGRAM = 209,              // pentagram
    ZORK2_WEST_WALL_211 = 211,          // west wall
    ZORK2_BLACK_STRING = 213,           // black string
    ZORK2_GRUE_REPELLENT = 214,         // Frobozz Magic Grue Repellent
    ZORK2_SALTY_WATER = 215,            // quantity of salty water
    ZORK2_DIAMOND_SHAPED_WINDOW = 216,  // diamond shaped window
    ZORK2_MOSSES = 217,                 // mosses
    ZORK2_SAPPHIRE_STAND = 219,         // sapphire stand
    ZORK2_BANK_BROCHURE = 220,          // bank brochure
    ZORK2_TROPHY_CABINET_222 = 222,     // Wizard's trophy cabinet
    ZORK2_SWORD = 223,                  // elvish sword
    ZORK2_BRICK = 225,                  // brick
    ZORK2_DEMON = 229,                  // demon
    ZORK2_WHITE_BOOK = 232,             // white book
    ZORK2_GAZEBO_235 = 235,             // gazebo
    ZORK2_WARNING_LABEL = 236,          // warning label
    ZORK2_VOLCANO_GNOME = 239,          // Volcano Gnome
    ZORK2_STAIRWAY = 240,               // Stairway
    ZORK2_MANGLED_CAGE = 241,           // mangled cage
    ZORK2_GREEN_PIECE_OF_PAPER = 244,   // green piece of paper
    ZORK2_CRYPT_DOOR = 245,             // crypt door
    ZORK2_ZORKMID_COIN = 246,           // priceless zorkmid
    ZORK2_LETTER_OPENER = 247,          // letter opener
    ZORK2_AQUARIUM = 250,               // aquarium
    ZORK2_TABLE_251 = 251,              // table
};

// Globals, read with z_global.
enum {
    ZORK2_CAROUSEL_STOPPED = 6,       // the Machine Room's field switch
    ZORK2_DIAMOND_SOLVED = 13,
    ZORK2_OAK_DOOR_UNLOCKED = 19,
    ZORK2_ON_PLACE_MAT = 139,         // what fell onto the place mat under the oak door
    ZORK2_CLOCK_TABLE = 27,           // C-TABLE: forty 6-byte clock records
    ZORK2_MENHIR_POSITION = 45,
    ZORK2_BALLOON_TIED = 51,
    ZORK2_LIT = 52,                   // LIT: 0 when the player's room is dark
    ZORK2_DIAMOND_GLOW = 58,          // 0 to 4, dark to glowing brightly
    ZORK2_MENHIR_ENCHANTED = 63,      // -1 after waving the wand at it
    ZORK2_LOAD_ALLOWED = 67,          // LOAD-ALLOWED: how much the player can carry
    ZORK2_DIRECT_OBJECT = 70,         // PRSO: the last command's direct object
    ZORK2_VOLCANO_ESCAPE_OPEN = 72,
    ZORK2_MATCH_COUNT = 79,
    ZORK2_PRINCESS_AWAKE = 82,
    ZORK2_GLACIER_MELTED = 90,        // also opens the Dragon's Lair
    ZORK2_TOPIARY_MOVED = 100,        // Release 63 hedge warnings at 0xee1e and 0xee69
    ZORK2_TOPIARY_CLOSING = 158,
    ZORK2_DEATHS = 106,               // the fourth is final
    ZORK2_DEMON_PAID = 81,            // he grants one wish now
    ZORK2_DEMON_GIFTS = 92,           // treasures given to the demon
    ZORK2_CERBERUS_COLLARED = 118,
    ZORK2_DRAGON_ANGER = 121,         // 2 or more: the dragon stands
    ZORK2_BALLOON_INFLATED = 133,
    ZORK2_LIZARD_ASLEEP = 142,
    ZORK2_MACHINE_SPEED = 149,        // 1 after the square button
    ZORK2_MARBLE_SHORTCUT_OPEN = 163,
};

// Properties.
enum {
    ZORK2_GLOBAL = 12, // GLOBAL: the shared scenery objects a room can see
    ZORK2_SIZE = 14,   // SIZE: an object's weight
};

// Attributes numbered differently in each story. The shared ones are in story/attributes.h.
enum {
    ZORK2_ATTR_TOUCHED = 2,         // TOUCHBIT: taken or handled at least once
    ZORK2_ATTR_WORN = 3,            // WEARBIT
    ZORK2_ATTR_TRANSPARENT = 7,     // TRANSBIT: contents show through
    ZORK2_ATTR_INVISIBLE = 9,       // INVISIBLE
    ZORK2_ATTR_SURFACE = 8,      // SURFACEBIT: a container that holds things on top
};

// Notes saved with the game (WorldKnowledge.notes).
enum {
    ZORK2_NOTE_WHITE_BOOK_READ = 1u << 0,
    ZORK2_NOTE_PURPLE_BOOK_READ = 1u << 1,
    ZORK2_NOTE_BLUE_BOOK_READ = 1u << 2,
    ZORK2_NOTE_GREEN_BOOK_READ = 1u << 3,
};

#endif
