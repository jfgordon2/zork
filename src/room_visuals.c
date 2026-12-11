#include "room_visuals.h"
#include "room_art.h"
#include "scenes.h"
#include "story/chapter_rules.h"
#include "visual_state.h"
#include "qa_hooks.h"

#include "scene_art.h"
#include "ui/theme.h"

typedef enum {
    MARK, ITEM, PERSON, KEY_ICON, PAPER_ICON, LAMP, SWORD, DOOR_ICON, BOX_ICON,
    POT, CAKE, GEM, HANDLE_ICON, MATCHBOOK, FOLDED_PAPER, COFFIN, CHALICE, TRIDENT, STAND,
    CYCLOPS, VIAL, WIZARD, DEMON, WAND, GOLD_POT, TROLL, THIEF, BAT, GHOSTS, ROBOT, DRAGON,
    DRAGON_DOWN, CERBERUS, PRINCESS, UNICORN, GNOME, SERPENT, OLD_MAN, HOODED,
    CLIFF_MAN, DUNGEON_MASTER, AXE, HOOD, CLOAK, GARLIC_ICON
} Icon;

// Pixels use a shared outline, shadow, midtone, and highlight. A is a material accent.
static const char icons[][STORY_ICON_SIZE][STORY_ICON_SIZE + 1] = {
    [MARK] = {
        "         ", "         ", "    L    ", "   LGL   ", "  LGAAL  ",
        "   LAL   ", "    L    ", "         ", "         "
    },
    [ITEM] = {
        "         ", "   KKK   ", "  KGALK  ", " KGALLLK ", " KGGALLK ",
        " KGGAAAK ", "  KGGAK  ", "   KKK   ", "         "
    },
    [PERSON] = {
        "   KKK   ", "  KMLMK  ", "  KMMAK  ", "   KKK   ", "  KAKAK  ",
        " KMAAAMK ", " KMAAAAK ", " KAAAAAK ", "  KKKKK  "
    },
    [KEY_ICON] = {
        "     KKK ", "    KGLGK", "    KG KG", "   KGALAK", "  KGGAKK ",
        " KGGAK   ", "KLGAK    ", "KGA K    ", " KK      "
    },
    [PAPER_ICON] = {
        " KKKKK   ", " KLLLKK  ", " KLMLLMK ", " KLLLLLK ", " KLMMMLK ",
        " KLLLLLK ", " KLMMMLK ", " KLLLLLK ", " KKKKKKK "
    },
    [LAMP] = {
        "   KGK   ", "  KG GK  ", "  KKKKK  ", "  KGAGK  ", "  KAAAK  ",
        "  KGAGK  ", "  KGAGK  ", " KGGGGGK ", "  KKKKK  "
    },
    [SWORD] = {
        "      KL ", "     KLM ", "    KLMK ", "   KLMK  ", " KKKMK   ",
        "KGGLKK   ", " KAKGK   ", "KAK KGK  ", " K   K   "
    },
    [DOOR_ICON] = {
        " KKKKKKK ", " KMLLLGK ", " KMGAGGK ", " KMGAGGK ", " KMGALGK ",
        " KMGAGGK ", " KMGAGGK ", " KMGAGGK ", "KKKKKKKKK"
    },
    [BOX_ICON] = {
        "         ", "  KKKKK  ", " KGAGAGK ", "KGGGGGGGK", "KAAALAAAK",
        "KGGGLGGGK", "KAGGGGGAK", " KKKKKKK ", "         "
    },
    [POT] = {
        "    K    ", "  KKLK   ", "K KLLLKK ", "KMKLLLLAK", " KMLLMK K",
        " KMLLLKAK", "  KMMMAK ", "   KKK   ", "         "
    },
    [CAKE] = {
        "         ", "  KKKKK  ", " KLLALAK ", "KLALALALK", "KLLLLLLLK",
        "KGBGBGBGK", " KKKKKKK ", "         ", "         "
    },
    [GEM] = {
        "         ", "  KKKKK  ", " KLGGAMK ", "KGGLLAAAK", " KGAAAAMK",
        "  KAAAMK ", "   KAMK  ", "    K    ", "         "
    },
    [HANDLE_ICON] = {
        "         ", "    KKK  ", "  KKMMLK ", " KMALAMK ", "KMALMAAK ",
        " KAAAMK  ", "  KKKK   ", "    K    ", "         "
    },
    [MATCHBOOK] = {
        "         ", "         ", "  KKKKK  ", " KGGAAAK ", " KAGLLAK ",
        "KAGAABK  ", "KBBBKK   ", " KKK     ", "         "
    },
    [FOLDED_PAPER] = {
        "         ", "         ", " KKKK    ", " KLLLKK  ", " KLLMLLK ",
        " KMLMLLK ", " KLMMAK  ", "  KKKK   ", "         "
    },
    [COFFIN] = {
        "         ", "         ", "  KKKK   ", " KGLGGKK ", " KGAGGLKK",
        " KAGGGAAK", "  KKKKKK ", "         ", "         "
    },
    [CHALICE] = {
        " KKKKKKK ", "KLMLMLMLK", " KMLALMK ", "  KLAMK  ", "   KLK   ",
        "   KMK   ", "  KMLAK  ", " KMLLLMK ", "  KKKKK  "
    },
    [TRIDENT] = {
        " K  K  K ", " KL KL KL", " KL KL KL", " KL KL KL", "  KLLLMK ",
        "    KLK  ", "    KLK  ", "    KMK  ", "    KMK  "
    },
    [STAND] = {
        "         ", "  KKKKK  ", " KAMMAAK ", "  KLLMK  ", "   KAK   ",
        "   KAK   ", "  KAAAK  ", " KMMAMMK ", "  KKKKK  "
    },
    [CYCLOPS] = {
        "   KKK   ", "  KGAGK  ", "  KMLMK  ", "  KAAAK  ", " KBGGBGK ",
        "KBBAABBBK", "KBGAAAGBK", "  KKBKK  ", "  KB KB  "
    },
    [VIAL] = {
        "         ", "   KGK   ", "   KMK   ", "   KLK   ", "  KLMKK  ",
        " KMLLMAK ", " KMLLAAK ", "  KMAAK  ", "   KKK   "
    },
    [WIZARD] = {
        "    K    ", "   KK    ", "   KAK   ", " KKAAMKK ", "  KLBLK  ",
        "  KLLAK  ", " KALLAMK ", " KAAAMAK ", "KKKKKKKKK"
    },
    [DEMON] = {
        " K     K ", " KMKKKMK ", "  KAAAK  ", " KAGAGAK ", " KAMAMAK ",
        "KKKAAAKKK", "KAAKAKAAK", "KAAMAMAAK", " KKKKKKK "
    },
    [WAND] = {
        "        L", "       GG", "      GK ", "     AK  ", "    AK   ",
        "   AK    ", "  BK     ", " KB      ", "KK       "
    },
    [GOLD_POT] = {
        "         ", "     GL  ", "  LGGLGG ", " KGGLLGAK", " KKKKKKKK",
        " KAMMMMAK", " KAMAAAAK", "  KAAAAK ", "   KKKK  "
    },
    [TROLL] = {
        "  K K KML", "  KAK KML", " KGLAK K ", " KAAA K  ", "KBAABKKB ",
        "KAABAAKB ", " KBBBKB  ", " KAKA K  ", " KBKBK   "
    },
    [THIEF] = {
        "    KK   ", "   KAAK  ", "  KKLLKK ", "  KLKKLK ", " KKAAA K ",
        "KBBKAL K ", "KBBKAAKKL", " KKAABK  ", "  KKKKK  "
    },
    [BAT] = {
        "         ", "K       K", "KAK K KAK", "KAABKBBAK", " KBBGGBK ",
        "  KKKKK  ", "    K    ", "         ", "         "
    },
    [GHOSTS] = {
        " KK   KK ", "KMK  KAMK", "KALK KLMK", "KAMK KMAK", "KLMAKLMMK",
        " KAKKAMK ", " KAMKAMK ", "  KAKAK  ", "   K K   "
    },
    [ROBOT] = {
        "    G    ", "  KKMKK  ", "  KMLMK  ", "  KKKKK  ", "KMMAAMMMK",
        "KAKLGKAMK", "K KAMAK K", "  KMKMK  ", " KKK KKK "
    },
    [DRAGON] = {
        " K K     ", "KAAK  K  ", "KGA KAAK ", " KBAAAAK ", "KKAAABAAK",
        "KLBAABBBA", " KAAAABK ", " KAKKAAK ", " KK  KK  "
    },
    [DRAGON_DOWN] = {
        "         ", "         ", "         ", "         ", " K    K  ",
        "KAK  KAAK", "KBAKABBAK", " KKBBBBKK", "  KKKKK  "
    },
    [CERBERUS] = {
        "KK KK KK ", "KAKGAKGAK", "KLKLLKLAK", "KAAKBKAAK", " KABAABK ",
        "  KAAAK K", "  KABAAK ", "  KAKAK  ", "  KK KK  "
    },
    [PRINCESS] = {
        "    G    ", "   KBK   ", "   KLK   ", "  KBLAK  ", " KLAAALK ",
        "  KAAAK  ", " KALAAAK ", " KAAMAAK ", "KKKKKKKKK"
    },
    [UNICORN] = {
        "   G     ", " KKG     ", "KLMAK    ", " KLAKKKK ", "  KLLLAAK",
        "  KLGLLAK", "  KLLAK K", "  KK KK  ", "  KK KK  "
    },
    [GNOME] = {
        "         ", "         ", "  KKKK   ", "  KLMLK  ", "  KLALK  ",
        " KALAKKK ", " KABAKAGK", "  KAAKKKK", "  KKKK   "
    },
    [SERPENT] = {
        "   KKK   ", "  KGAAL  ", "  KABKK  ", "   KAK   ", "   KMK  K",
        "   KAKKKM", "KAKKAAA K", " KAAAABK ", "  KKKKK  "
    },
    [OLD_MAN] = {
        "         ", "         ", "   KKK   ", "  KMLMK  ", "  KLALK  ",
        " KAMLAK  ", "KAAAMABK ", "KAABABBAK", " KKKKKKK "
    },
    [HOODED] = {
        "    K    ", "   KAK   ", "  KAAAK L", "  KKMKK L", " KAABAAKL",
        "KAAAABAAL", " KABAALKL", " KABAAK  ", "KKKKKKKK "
    },
    [CLIFF_MAN] = {
        "   KKK   ", "  KBBAK  ", "  KLLLK  ", "   KBK  B", "  KAAK KB",
        " KAAGKLKB", " KLAAKB K", "  KBBK  B", "  KK KK  "
    },
    [DUNGEON_MASTER] = {
        "    K  G ", "   KAK B ", "  KAAK B ", "  KMLK B ", "  KLLKLB ",
        " KAGAKBB ", " KAAAAMB ", " KAAAMKB ", "KKKKKKKB "
    },
    [AXE] = {
        "      ML ", "     MMLK", "   BMMMK ", "  BKMMK  ", " BK KK   ",
        " BK      ", "BK       ", "K        ", "         "
    },
    [HOOD] = {
        "         ", "    K    ", "   KAK   ", "  KAMAK  ", "  KAKAK  ",
        " KAAKAAK ", " KAKKKAK ", "  KKKKK  ", "         "
    },
    [CLOAK] = {
        "   KKK   ", "  KAGAK  ", "  KAAMK  ", " KAKAAMK ", " KAKAAAK ",
        "KAMKAAAAK", "KAAKAMAAK", " KKKKKKK ", "         "
    },
    [GARLIC_ICON] = {
        "    B    ", "   KAK   ", "  KAAAK  ", " KALAAAK ", "KALAAAALK",
        "KALAAAALK", " KALAAAK ", "  KAAAK  ", "   KKK   "
    },
};

static void sprite(Icon kind, int x, int y, int scale, Color accent) {
    const Color colors[] = {SCENE_SHADOW, SCENE_STEEL, SCENE_CREAM, SCENE_GOLD, SCENE_BROWN, accent};
    const char keys[] = "KMLGBA";
    for (int row = 0; row < STORY_ICON_SIZE; row++) {
        for (int col = 0; col < STORY_ICON_SIZE; col++) {
            char ch = icons[kind][row][col];
            if (ch == ' ') continue;
            for (unsigned i = 0; i < sizeof(colors) / sizeof(colors[0]); i++) {
                if (keys[i] == ch) {
                    fill(x + col * scale, y + row * scale, scale, scale, colors[i]);
                    break;
                }
            }
        }
    }
}

typedef enum { FACE_PLAYER, FACE_LEFT, FACE_RIGHT } Facing;
typedef enum { ENCOUNTER_GROUNDED, ENCOUNTER_FLOATING, ENCOUNTER_HANGING, ENCOUNTER_SWIMMING } EncounterMotion;

typedef struct {
    uint8_t chapter, object, home_room;
    ScenePoint at;
    Facing facing;
    EncounterMotion motion;
    uint8_t hover;
    bool floor_shadow;
    Icon icon;
    Color accent;
    const SceneSprite *art;
} Encounter;

// `at` is the floor contact for grounded figures and the projected floor point
// for floaters. Use a non-grounded motion only when the story puts the figure
// in the air, on a ceiling, or in water; seated and resting figures stay grounded.
// Hanging and swimming poses use their own attachment/waterline.
// The object IDs refer to the three exact story releases bundled in the ROM.
#define GROUNDED(ch, obj, room, x, y, face, icon, color, pose) \
    {ch, obj, room, {x, y}, face, ENCOUNTER_GROUNDED, 0, true, icon, color, pose}
#define FLOATING(ch, obj, room, x, y, face, height, shadow, icon, color, pose) \
    {ch, obj, room, {x, y}, face, ENCOUNTER_FLOATING, height, shadow, icon, color, pose}
#define HANGING(ch, obj, room, x, y, face, icon, color, pose) \
    {ch, obj, room, {x, y}, face, ENCOUNTER_HANGING, 0, false, icon, color, pose}
#define SWIMMING(ch, obj, room, x, y, face, icon, color, pose) \
    {ch, obj, room, {x, y}, face, ENCOUNTER_SWIMMING, 0, false, icon, color, pose}
static const Encounter encounters[] = {
    GROUNDED(0, ZORK1_TROLL, ZORK1_TROLL_ROOM, 124, 82, FACE_LEFT, TROLL, RGB(130, 165, 91), &ArtTrollArmed),
    GROUNDED(0, ZORK1_THIEF, ZORK1_TREASURE_ROOM, 153, 87, FACE_RIGHT, THIEF, RGB(102, 127, 121), &ArtThiefEncounter),
    HANGING(0, ZORK1_BAT, ZORK1_BAT_ROOM, 50, 26, FACE_PLAYER, BAT, RGB(127, 102, 125), &ArtBatEncounter), // clings to cave ceiling
    // Keep the Cyclops clear of the stair flight at the room's right edge.
    GROUNDED(0, ZORK1_CYCLOPS, ZORK1_CYCLOPS_ROOM, 145, 85, FACE_PLAYER, CYCLOPS, RGB(172, 126, 85), &ArtCyclopsAwake),
    FLOATING(0, ZORK1_GHOSTS, ZORK1_HADES_GATE, 120, 83, FACE_PLAYER, 10, false, GHOSTS, RGB(155, 191, 190), &ArtGhostsEncounter), // incorporeal

    FLOATING(1, ZORK2_WIZARD, 0, 171, 83, FACE_RIGHT, 13, true, WIZARD, RGB(117, 126, 190), &ArtWizardEncounter), // described floating
    GROUNDED(1, ZORK2_UNICORN_26, 0, 155, 82, FACE_RIGHT, UNICORN, RGB(166, 182, 184), &ArtUnicornEncounter),
    SWIMMING(1, ZORK2_SERPENT, ZORK2_AQUARIUM_ROOM, 98, 53, FACE_LEFT, SERPENT, RGB(110, 164, 147), &ArtSerpentSwimming), // swims in aquarium
    GROUNDED(1, ZORK2_DEAD_DRAGON, ZORK2_DEEP_FORD, 111, 85, FACE_LEFT, DRAGON_DOWN, RGB(146, 103, 80), &ArtDragonFallen),
    GROUNDED(1, ZORK2_CERBERUS, ZORK2_CERBERUS_ROOM, 145, 86, FACE_PLAYER, CERBERUS, RGB(138, 107, 94), &ArtCerberusEncounter),
    GROUNDED(1, ZORK2_ROBOT, ZORK2_MACHINE_ROOM, 112, 82, FACE_PLAYER, ROBOT, RGB(129, 148, 160), &ArtRobotEncounter),
    GROUNDED(1, ZORK2_GNOME_OF_ZURICH, ZORK2_BANK_SMALL_ROOM, 122, 84, FACE_RIGHT, GNOME, RGB(110, 152, 125), &ArtBankerEncounter),
    GROUNDED(1, ZORK2_PRINCESS, ZORK2_DRAGONS_LAIR, 156, 85, FACE_RIGHT, PRINCESS, RGB(173, 113, 147), &ArtPrincessEncounter),
    GROUNDED(1, ZORK2_DRAGON, ZORK2_DRAGON_ROOM, 184, 73, FACE_LEFT, DRAGON, RGB(185, 77, 60), &ArtDragonStanding),
    FLOATING(1, ZORK2_DEMON, ZORK2_PENTAGRAM_ROOM, 119, 83, FACE_PLAYER, 10, true, DEMON, RGB(149, 83, 123), &ArtDemonEncounter), // appears in the air
    GROUNDED(1, ZORK2_VOLCANO_GNOME, 0, 59, 80, FACE_RIGHT, GNOME, RGB(162, 110, 70), &ArtVolcanoGnomeEncounter),

    GROUNDED(2, ZORK3_DUNGEON_MASTER_1, 0, 91, 84, FACE_LEFT, DUNGEON_MASTER, RGB(157, 128, 90), &ArtMasterEncounter),
    GROUNDED(2, ZORK3_DUNGEON_MASTER_11, 0, 91, 84, FACE_LEFT, DUNGEON_MASTER, RGB(157, 128, 90), &ArtMasterEncounter),
    GROUNDED(2, ZORK3_OLD_MAN, ZORK3_ENGRAVINGS_ROOM, 68, 86, FACE_RIGHT, OLD_MAN, RGB(170, 133, 97), &ArtOldManAwake),
    GROUNDED(2, ZORK3_HOODED_FIGURE, 0, 75, 84, FACE_RIGHT, HOODED, RGB(115, 123, 167), &ArtHoodedStanding),
    GROUNDED(2, ZORK3_CLIFF_TOP_MAN, ZORK3_CLIFF_TOP, 132, 84, FACE_RIGHT, CLIFF_MAN, RGB(169, 123, 79), &ArtCliffManEncounter),
    // Story places him at the cliff edge above the player's lower ledge. This
    // small pose stands on the distinct upper shelf and looks down toward them.
    GROUNDED(2, ZORK3_CLIFF_MAN, ZORK3_CLIFF_LEDGE, 205, 34, FACE_RIGHT, CLIFF_MAN, RGB(169, 123, 79), &ArtCliffManLookingDown),
};
#undef GROUNDED
#undef FLOATING
#undef HANGING
#undef SWIMMING

// The figure's pose for the story's current state: asleep, wounded, seated.
static const SceneSprite *encounter_pose(const Encounter *figure, unsigned room) {
    const RoomArt *art = chapter_rules[figure->chapter].art;
    const SceneSprite *pose = art->figure_pose ? art->figure_pose(figure->object, room) : NULL;
    return pose ? pose : figure->art;
}

const SceneSprite *encounter_art(unsigned chapter, unsigned object) {
    for (unsigned i = 0; i < sizeof(encounters) / sizeof(encounters[0]); i++)
        if (encounters[i].chapter == chapter && encounters[i].object == object) return encounters[i].art;
    return NULL;
}

void draw_story_icon(unsigned chapter, unsigned object, int x, int y) {
    for (unsigned i = 0; i < sizeof(encounters) / sizeof(encounters[0]); i++) {
        if (encounters[i].chapter != chapter || encounters[i].object != object) continue;
        sprite(encounters[i].icon, x, y, 1, encounters[i].accent);
        return;
    }
    char name[Z_NAME_MAX];
    story_noun(object, name);
    Icon kind = MARK;
    Color accent = SCENE_TEAL;
    if (text_has(name, "garlic")) {
        kind = GARLIC_ICON;
        accent = RGB(225, 211, 170);
    } else if (text_has(name, "cake")) {
        kind = CAKE;
        if (text_has(name, "red")) accent = RGB(201, 105, 88);
        else if (text_has(name, "blue")) accent = RGB(96, 155, 198);
        else if (text_has(name, "orange")) accent = RGB(218, 144, 89);
    } else if (text_has(name, "teapot")) kind = POT;
    else if (text_equal(name, "vial")) kind = VIAL;
    else if (text_equal(name, "pot of gold")) kind = GOLD_POT;
    else if (text_equal(name, "wand")) kind = WAND;
    else if (text_equal(name, "bloody axe")) kind = AXE;
    else if (text_equal(name, "hood")) kind = HOOD;
    else if (text_equal(name, "cloak")) kind = CLOAK;
    else if (text_equal(name, "match")) {
        kind = MATCHBOOK;
        accent = RGB(161, 78, 60);
    }
    else if (text_has(name, "lamp") || text_has(name, "lantern") || text_has(name, "torch") ||
             z_attr(object, ATTR_LIGHT)) {
        kind = LAMP;
        accent = z_attr(object, ATTR_LIT) ? SCENE_CREAM : SCENE_BROWN;
    } else if (z_attr(object, ATTR_ACTOR)) kind = PERSON;
    else if (text_has(name, "key") && !text_has(name, "keyhole")) kind = KEY_ICON;
    else if (text_has(name, "door") || text_has(name, "window")) kind = DOOR_ICON;
    else if (text_has(name, "chalice")) kind = CHALICE;
    else if (text_has(name, "trident")) kind = TRIDENT;
    else if (z_attr(object, ATTR_WEAPON)) kind = SWORD;
    else if (text_has(name, "ring") || text_has(name, "jewel") || text_has(name, "sphere") || text_has(name, "gem")) kind = GEM;
    else if (z_attr(object, ATTR_CONTAINER)) kind = BOX_ICON;
    else if (z_attr(object, ATTR_READABLE)) kind = PAPER_ICON;
    else if (z_attr(object, ATTR_PORTABLE)) kind = ITEM;
    sprite(kind, x, y, 1, accent);
}

typedef enum {
    ITEM_DEFAULT, ITEM_WHEN_LIT, ITEM_WHEN_OPEN,
    ITEM_WHEN_STORY // the story's alternate_item hook decides
} ItemState;

typedef struct {
    uint8_t chapter, object;
    const SceneSprite *art, *alternate;
    ItemState state;
} RoomItem;

#define ART(chapter, object, name) {chapter, object, &Art##name, NULL, ITEM_DEFAULT}
#define VARIANT(chapter, object, name, alternate, state) \
    {chapter, object, &Art##name, &Art##alternate, state}

static const RoomItem items[] = {
    ART(0, ZORK1_JADE_FIGURINE, NewPropsJadeIdol),
    ART(0, ZORK1_TORCH, TorchFlame),
    ART(0, ZORK1_LUNCH, LunchFloor),
    ART(0, ZORK1_MATCHBOOK, MatchbookFolded),
    ART(0, ZORK1_CRYSTAL_TRIDENT, TridentFloor),
    ART(0, ZORK1_ANCIENT_MAP, NewPropsMap),
    VARIANT(0, ZORK1_CANDLES, CandlesOff, CandlesOn, ITEM_WHEN_LIT),
    ART(0, ZORK1_BLOODY_AXE, AxeFloor),
    ART(0, ZORK1_OWNERS_MANUAL, BookWhiteClosed),
    ART(0, ZORK1_ROPE, RopeCoiled),
    ART(0, ZORK1_COAL, CoalPile),
    ART(0, ZORK1_PUNCTURED_BOAT, BoatPunctured),
    ART(0, ZORK1_LEAFLET, LeafletFolded),
    ART(0, ZORK1_CANARY, NewPropsCanary),
    ART(0, ZORK1_BRASS_BELL, BellBrass),
    ART(0, ZORK1_BURNED_OUT_LANTERN, LanternOff),
    ART(0, ZORK1_PAINTING, NewPropsPainting),
    ART(0, ZORK1_SKELETON_KEY, RustyKeyIron),
    ART(0, ZORK1_BAG_OF_COINS, CoinsBag),
    ART(0, ZORK1_BROWN_SACK, SackTied),
    VARIANT(0, ZORK1_EGG, EggJewelled, EggBrokenOpen, ITEM_WHEN_OPEN),
    ART(0, ZORK1_SHAFT_BASKET, BasketWicker),
    ART(0, ZORK1_AIR_PUMP, PumpHandheld),
    ART(0, ZORK1_SCREWDRIVER, ScrewdriverFloor),
    ART(0, ZORK1_BROKEN_EGG, EggBrokenOpen),
    ART(0, ZORK1_LARGE_EMERALD, NewPropsEmerald),
    ART(0, ZORK1_SCARAB, NewPropsScarab),
    ART(0, ZORK1_SHOVEL, ShovelFloor),
    ART(0, ZORK1_BAUBLE, NewPropsBauble),
    ART(0, ZORK1_BIRDS_NEST, NestWoven),
    ART(0, ZORK1_VISCOUS_MATERIAL, NewPropsViscous),
    VARIANT(0, ZORK1_BOTTLE, BottleEmpty, BottleFull, ITEM_WHEN_STORY),
    ART(0, ZORK1_CRYSTAL_SKULL, SkullCrystal),
    ART(0, ZORK1_SLAG, NewPropsSlag),
    ART(0, ZORK1_PILE_OF_BODIES, PileBodiesPile),
    VARIANT(0, ZORK1_BRASS_LANTERN, LanternOff, LanternOn, ITEM_WHEN_LIT),
    ART(0, ZORK1_BROKEN_CANARY, NewPropsBrokenCanary),
    ART(0, ZORK1_POT_OF_GOLD, PotOfGoldFull),
    ART(0, ZORK1_PILE_OF_LEAVES, LeavesPile),
    ART(0, ZORK1_BROKEN_LANTERN, BrokenLanternFloor),
    ART(0, ZORK1_NASTY_KNIFE, KnifeNastyFloor),
    ART(0, ZORK1_HOT_BELL, BellHotRed),
    VARIANT(0, ZORK1_COFFIN, CoffinClosed, CoffinOpen, ITEM_WHEN_OPEN),
    ART(0, ZORK1_TAN_LABEL, BoatLabelTan),
    ART(0, ZORK1_BROKEN_TIMBER, BrokenTimberFloor),
    ART(0, ZORK1_RED_BUOY, BuoyRed),
    ART(0, ZORK1_BOTTLE_WATER, NewPropsWater),
    ART(0, ZORK1_DIAMOND, NewPropsDiamond),
    ART(0, ZORK1_PLATINUM_BAR, NewPropsPlatinumBar),
    ART(0, ZORK1_TUBE, TubeFolded),
    ART(0, ZORK1_BLACK_BOOK, RitualBookClosed),
    ART(0, ZORK1_SCEPTRE, SceptreFloor),
    ART(0, ZORK1_SKELETON, SkeletonSeated),
    ART(0, ZORK1_MAGIC_BOAT, BoatInflated),
    ART(0, ZORK1_BOLT, BoltMounted),
    ART(0, ZORK1_BRACELET, BraceletSapphire),
    ART(0, ZORK1_TOUR_GUIDEBOOK, BrochureDam),
    ART(0, ZORK1_GARLIC, NewPropsGarlic),
    ART(0, ZORK1_PILE_OF_PLASTIC, BoatFolded),
    ART(0, ZORK1_SWORD, SwordFloor),
    ART(0, ZORK1_TRUNK_OF_JEWELS, TrunkJewels),
    VARIANT(0, ZORK1_MAILBOX, MailboxClosed, MailboxOpen, ITEM_WHEN_OPEN),
    ART(0, ZORK1_RUSTY_KNIFE, KnifeOld),
    ART(0, ZORK1_WRENCH, WrenchSteel),
    ART(0, ZORK1_TOOL_CHESTS, ToolChestsCorroded),
    ART(0, ZORK1_CHALICE, ChaliceSilver),
    ART(0, ZORK1_STILETTO, NewPropsStiletto),

    ART(1, ZORK2_DRAGON_STATUETTE, StatuetteGold),
    ART(1, ZORK2_RUSTY_IRON_KEY, RustyKeyIron),
    ART(1, ZORK2_DEAD_SERPENT, DeadSerpentFloor),
    VARIANT(1, ZORK2_STEEL_BOX, SteelBoxClosedRest, SteelBoxOpenRest, ITEM_WHEN_OPEN),
    ART(1, ZORK2_MATCHBOOK, MatchbookFolded),
    ART(1, ZORK2_WAND, WandFloor),
    ART(1, ZORK2_RUBY_SPHERE, SphereRed),
    ART(1, ZORK2_DIAMOND_SPHERE, SphereClear),
    ART(1, ZORK2_SAPPHIRE_SPHERE, SphereBlue),
    ART(1, ZORK2_ORANGE_CAKE, CakeOrange),
    ART(1, ZORK2_OBSIDIAN_SPHERE, SphereBlack),
    VARIANT(1, ZORK2_GREEN_BOOK, BookGreenClosed, BookOpenPages, ITEM_WHEN_OPEN),
    ART(1, ZORK2_FLASK, VialClear),
    ART(1, ZORK2_CARD, LeafletFolded),
    ART(1, ZORK2_BANK_PORTRAIT, PortraitFloorRest),
    VARIANT(1, ZORK2_BLUE_BOOK, BookBlueClosed, BookOpenPages, ITEM_WHEN_OPEN),
    ART(1, ZORK2_WOODEN_CLUB, ClubWooden),
    ART(1, ZORK2_DOG_COLLAR, CollarLeather),
    ART(1, ZORK2_FLATHEAD_STAMP, StampFlathead),
    VARIANT(1, ZORK2_LIZARD, LizardHeadAwakeEmbedded, LizardHeadAsleepEmbedded, ITEM_WHEN_STORY),
    VARIANT(1, ZORK2_WOODEN_CHEST, ChestClosed, ChestOpen, ITEM_WHEN_OPEN),
    ART(1, ZORK2_GREEN_CAKE, CakeGreen),
    ART(1, ZORK2_RUBY_STAND, StandRuby),
    ART(1, ZORK2_DIAMOND_STAND, StandDiamond),
    ART(1, ZORK2_RUBY, RubyGem),
    ART(1, ZORK2_PLACE_MAT, PlaceMatWoven),
    ART(1, ZORK2_BLUE_CAKE, CakeBlue),
    ART(1, ZORK2_TEAPOT, TeapotChina),
    ART(1, ZORK2_PERFECT_ROSE, RoseFresh),
    VARIANT(1, ZORK2_SAFETY_DEPOSIT_BOX, SteelBoxClosedRest, SteelBoxOpenRest, ITEM_WHEN_OPEN),
    ART(1, ZORK2_GOLD_KEY, KeyGold),
    ART(1, ZORK2_CANDY, CandyPackage),
    ART(1, ZORK2_PEARL_NECKLACE, NecklacePearl),
    ART(1, ZORK2_BLUE_LABEL, BlueLabelFloor),
    ART(1, ZORK2_VIOLIN, ViolinStradivarius),
    ART(1, ZORK2_GAUDY_CROWN, CrownGaudy),
    ART(1, ZORK2_RED_CAKE, CakeRed),
    VARIANT(1, ZORK2_LAMP, LanternOff, LanternOn, ITEM_WHEN_LIT),
    ART(1, ZORK2_BROKEN_BRASS_LANTERN, BrokenLanternFloor),
    ART(1, ZORK2_BANK_BILLS, BillsStack),
    ART(1, ZORK2_NEWSPAPER, NewspaperFolded),
    ART(1, ZORK2_WATER_186, NewPropsWater),
    ART(1, ZORK2_OBSIDIAN_STAND, StandObsidian),
    VARIANT(1, ZORK2_PURPLE_BOOK, BookPurpleClosed, BookOpenPages, ITEM_WHEN_OPEN),
    ART(1, ZORK2_BLACK_STRING, FuseCoiled),
    ART(1, ZORK2_GRUE_REPELLENT, RepellentCan),
    ART(1, ZORK2_SAPPHIRE_STAND, StandSapphire),
    ART(1, ZORK2_BANK_BROCHURE, LeafletFolded),
    ART(1, ZORK2_SWORD, SwordFloor),
    ART(1, ZORK2_BRICK, BrickClay),
    VARIANT(1, ZORK2_WHITE_BOOK, BookWhiteClosed, BookOpenPages, ITEM_WHEN_OPEN),
    ART(1, ZORK2_MANGLED_CAGE, CageMangled),
    ART(1, ZORK2_GREEN_PIECE_OF_PAPER, GreenNotePaper),
    ART(1, ZORK2_ZORKMID_COIN, CoinZorkmid),
    ART(1, ZORK2_LETTER_OPENER, LetterOpenerSteel),
    ART(1, ZORK2_SALTY_WATER, NewPropsWater),

    ART(2, ZORK3_TORCH, TorchFlame),
    ART(2, ZORK3_VIAL, VialClear),
    ART(2, ZORK3_STRANGE_KEY, StrangeKeyOld),
    ART(2, ZORK3_CLOAK, CloakDiscarded),
    ART(2, ZORK3_VALUABLES, NewPropsValuables),
    VARIANT(2, ZORK3_CHEST, ChestClosed, ChestOpen, ITEM_WHEN_OPEN),
    ART(2, ZORK3_ANCIENT_BOOK, BookWhiteClosed),
    ART(2, ZORK3_BROKEN_STAFF, BrokenStaffFloor),
    ART(2, ZORK3_GOLDEN_AMULET, Z3AmuletPendant),
    ART(2, ZORK3_WAYBREAD, WaybreadPiece),
    ART(2, ZORK3_GOLDEN_RING, Z3GoldenRingGold),
    ART(2, ZORK3_SHINY_OBJECT, Z3AmuletPendant),
    ART(2, ZORK3_GOLD_MACHINE, MachineGold),
    VARIANT(2, ZORK3_LAMP_126, LanternOff, LanternOn, ITEM_WHEN_LIT),
    ART(2, ZORK3_HOOD, HoodFloor),
    ART(2, ZORK3_BROKEN_TIMBER, BrokenTimberFloor),
    ART(2, ZORK3_BROKEN_LANTERN, BrokenLanternFloor),
    ART(2, ZORK3_WATER_164, NewPropsWater),
    ART(2, ZORK3_BURNED_OUT_TORCH, BurnedTorchFloor),
    ART(2, ZORK3_WARNING_NOTE, GreenNotePaper),
    ART(2, ZORK3_KNIFE, KnifeJewelledFloor),
    ART(2, ZORK3_SCEPTRE, SceptreFloor),
    ART(2, ZORK3_LAMP_185, OilLampFloor),
    VARIANT(2, ZORK3_SWORD_ROCK, SwordRockEmpty, SwordRockEmbedded, ITEM_WHEN_STORY),
    ART(2, ZORK3_SWORD, SwordFloor),
    ART(2, ZORK3_WOODEN_STAFF, StaffFloor),
    ART(2, ZORK3_GRUE_REPELLENT, RepellentCan),
};
#undef ART
#undef VARIANT

typedef struct {
    uint8_t chapter, room, object, parent;
    ScenePoint at;
    bool shadow;
    const SceneSprite *special_art;
} ItemPlacement;

// An item placed with this parent is drawn whichever object holds it, for an
// item that more than one room shows (Hades' pile of bodies).
#define ANY_PARENT 0

// Coordinates are contact points in the room's visible crop. Parent keeps
// table, stand, or container placement separate from an item dropped nearby.
static const ItemPlacement item_placements[] = {
    {0, ZORK1_WEST_OF_HOUSE, ZORK1_MAILBOX, ZORK1_WEST_OF_HOUSE, {57, 80}, true, NULL},
    {0, ZORK1_WEST_OF_HOUSE, ZORK1_LEAFLET, ZORK1_MAILBOX, {54, 64}, false, &ArtLeafletInside},
    {0, ZORK1_LIVING_ROOM, ZORK1_ANCIENT_MAP, ZORK1_TROPHY_CASE, {181, 61}, false, NULL},
    {0, ZORK1_KITCHEN, ZORK1_BOTTLE, ZORK1_KITCHEN_TABLE, {111, 65}, true, NULL},
    {0, ZORK1_KITCHEN, ZORK1_BROWN_SACK, ZORK1_KITCHEN_TABLE, {140, 67}, true, NULL},
    {0, ZORK1_UP_A_TREE, ZORK1_BIRDS_NEST, ZORK1_UP_A_TREE, {110, 78}, true, NULL},
    {0, ZORK1_UP_A_TREE, ZORK1_EGG, ZORK1_BIRDS_NEST, {110, 74}, false, NULL},
    {0, ZORK1_UP_A_TREE, ZORK1_BROKEN_EGG, ZORK1_BIRDS_NEST, {110, 74}, false, NULL},
    {0, ZORK1_DOME_ROOM, ZORK1_ROPE, ZORK1_DOME_ROOM, {113, 86}, false, &ArtRopeHanging},
    {0, ZORK1_TORCH_ROOM, ZORK1_TORCH, ZORK1_PEDESTAL, {123, 59}, false, NULL},
    {0, ZORK1_SANDY_BEACH, ZORK1_MAGIC_BOAT, ZORK1_SANDY_BEACH, {145, 85}, true, NULL},
    {0, ZORK1_SANDY_BEACH, ZORK1_SHOVEL, ZORK1_SANDY_BEACH, {185, 73}, true, NULL},
    {0, ZORK1_FRIGID_RIVER_37, ZORK1_MAGIC_BOAT, ZORK1_FRIGID_RIVER_37, {153, 86}, false, NULL},
    {0, ZORK1_HADES_GATE, ZORK1_BRASS_BELL, ZORK1_HADES_GATE, {86, 82}, true, NULL},
    {0, ZORK1_HADES_GATE, ZORK1_HOT_BELL, ZORK1_HADES_GATE, {86, 82}, true, NULL},
    {0, ZORK1_HADES_GATE, ZORK1_CANDLES, ZORK1_HADES_GATE, {105, 85}, true, NULL},
    {0, ZORK1_HADES_GATE, ZORK1_BLACK_BOOK, ZORK1_HADES_GATE, {153, 82}, true, NULL},
    // The shared remains are small and distant through the open Hades gate,
    // then appear in the left corner once the player reaches the Land of the Dead.
    {0, ZORK1_HADES_GATE, ZORK1_PILE_OF_BODIES, ANY_PARENT, {92, 78}, true, &ArtPileBodiesDistant},
    {0, ZORK1_LAND_OF_THE_DEAD, ZORK1_PILE_OF_BODIES, ANY_PARENT, {46, 76}, false, NULL},
    {0, ZORK1_FRIGID_RIVER_45, ZORK1_MAGIC_BOAT, ZORK1_FRIGID_RIVER_45, {123, 86}, false, NULL},
    {0, ZORK1_GAS_ROOM, ZORK1_BRACELET, ZORK1_GAS_ROOM, {146, 82}, true, NULL},
    {0, ZORK1_FRIGID_RIVER_53, ZORK1_MAGIC_BOAT, ZORK1_FRIGID_RIVER_53, {125, 86}, false, NULL},
    {0, ZORK1_LIVING_ROOM, ZORK1_BRASS_LANTERN, ZORK1_LIVING_ROOM, {169, 47}, true, NULL},
    {0, ZORK1_LIVING_ROOM, ZORK1_SWORD, ZORK1_LIVING_ROOM, {179, 30}, false, NULL},
    {0, ZORK1_TREASURE_ROOM, ZORK1_CHALICE, ZORK1_TREASURE_ROOM, {120, 80}, true, NULL},
    // Place the painting over the pale portrait-shaped patch on the right side
    // of the Gallery's far wall.
    {0, ZORK1_GALLERY, ZORK1_PAINTING, ZORK1_GALLERY, {193, 53}, false, NULL},
    {0, ZORK1_RESERVOIR, ZORK1_TRUNK_OF_JEWELS, ZORK1_RESERVOIR, {131, 82}, true, NULL},
    {0, ZORK1_RESERVOIR, ZORK1_MAGIC_BOAT, ZORK1_RESERVOIR, {167, 86}, false, NULL},
    {0, ZORK1_DAM_BASE, ZORK1_MAGIC_BOAT, ZORK1_DAM_BASE, {74, 85}, true, NULL},
    {0, ZORK1_DAM_BASE, ZORK1_PUNCTURED_BOAT, ZORK1_DAM_BASE, {74, 85}, true, NULL},
    {0, ZORK1_DAM_BASE, ZORK1_PILE_OF_PLASTIC, ZORK1_DAM_BASE, {72, 83}, true, NULL},
    {0, ZORK1_DAM_BASE, ZORK1_AIR_PUMP, ZORK1_DAM_BASE, {24, 69}, true, NULL},
    {0, ZORK1_DAM_LOBBY, ZORK1_TOUR_GUIDEBOOK, ZORK1_DAM_LOBBY, {83, 47}, false, NULL},
    {0, ZORK1_DAM_LOBBY, ZORK1_MATCHBOOK, ZORK1_DAM_LOBBY, {126, 47}, false, NULL},
    {0, ZORK1_ALTAR, ZORK1_CANDLES, ZORK1_ALTAR, {93, 70}, false, NULL},
    {0, ZORK1_ALTAR, ZORK1_BLACK_BOOK, ZORK1_TEMPLE_ALTAR, {135, 70}, false, &ArtRitualBookOpen},
    {0, ZORK1_DEAD_END_156, ZORK1_COAL, ZORK1_DEAD_END_156, {129, 84}, true, NULL},
    {0, ZORK1_GRATING_CLEARING, ZORK1_PILE_OF_LEAVES, ZORK1_GRATING_CLEARING, {120, 76}, true, NULL},
    {0, ZORK1_GRATING_ROOM, ZORK1_PILE_OF_LEAVES, ZORK1_GRATING_ROOM, {120, 84}, true, NULL},
    {0, ZORK1_WHITE_CLIFFS_SHORE, ZORK1_MAGIC_BOAT, ZORK1_WHITE_CLIFFS_SHORE, {135, 86}, true, NULL},
    {0, ZORK1_FRIGID_RIVER_174, ZORK1_MAGIC_BOAT, ZORK1_FRIGID_RIVER_174, {132, 87}, false, NULL},
    {0, ZORK1_FRIGID_RIVER_182, ZORK1_MAGIC_BOAT, ZORK1_FRIGID_RIVER_182, {147, 86}, false, NULL},
    {0, ZORK1_FRIGID_RIVER_182, ZORK1_RED_BUOY, ZORK1_FRIGID_RIVER_182, {82, 72}, false, NULL},
    {0, ZORK1_WHITE_CLIFFS_BEACH, ZORK1_MAGIC_BOAT, ZORK1_WHITE_CLIFFS_BEACH, {168, 85}, true, NULL},
    {0, ZORK1_ATTIC, ZORK1_ROPE, ZORK1_ATTIC, {67, 85}, true, NULL}, // rope lies in the floor corner beside the stairs
    {0, ZORK1_ATTIC, ZORK1_NASTY_KNIFE, ZORK1_TABLE, {171, 72}, true, NULL}, // knife lies on the attic table
    {0, ZORK1_ATTIC, ZORK1_STAIRS, ZORK1_LOCAL_GLOBALS, {21, 86}, false, &ArtAtticRailingRail}, // stairs are global scenery
    {0, ZORK1_RESERVOIR_NORTH, ZORK1_AIR_PUMP, ZORK1_RESERVOIR_NORTH, {176, 84}, true, NULL},
    {0, ZORK1_MAZE_218, ZORK1_SKELETON, ZORK1_MAZE_218, {96, 77}, true, NULL},
    {0, ZORK1_MAZE_218, ZORK1_SKELETON_KEY, ZORK1_MAZE_218, {130, 77}, false, NULL},
    {0, ZORK1_MAZE_218, ZORK1_BAG_OF_COINS, ZORK1_MAZE_218, {143, 82}, true, NULL},
    {0, ZORK1_MAZE_218, ZORK1_RUSTY_KNIFE, ZORK1_MAZE_218, {74, 83}, false, NULL},
    // The Studio's manual is loosely attached to the wall. Keep it fully on
    // the painted wall panel, clear of the doorway edge so it reads as affixed.
    {0, ZORK1_STUDIO, ZORK1_OWNERS_MANUAL, ZORK1_STUDIO, {47, 49}, false, &ArtLeafletFolded},
    {0, ZORK1_MAINTENANCE_ROOM, ZORK1_WRENCH, ZORK1_MAINTENANCE_ROOM, {115, 81}, false, NULL},
    {0, ZORK1_MAINTENANCE_ROOM, ZORK1_SCREWDRIVER, ZORK1_MAINTENANCE_ROOM, {144, 83}, false, NULL},
    {0, ZORK1_MAINTENANCE_ROOM, ZORK1_TUBE, ZORK1_MAINTENANCE_ROOM, {163, 79}, false, NULL},
    {0, ZORK1_MAINTENANCE_ROOM, ZORK1_TOOL_CHESTS, ZORK1_MAINTENANCE_ROOM, {35, 75}, true, NULL},
    {0, ZORK1_EGYPTIAN_ROOM, ZORK1_COFFIN, ZORK1_EGYPTIAN_ROOM, {120, 78}, true, NULL},
    {0, ZORK1_SHAFT_ROOM, ZORK1_SHAFT_BASKET, ZORK1_SHAFT_ROOM, {80, 73}, false, NULL},
    {0, ZORK1_SHAFT_ROOM, ZORK1_TORCH, ZORK1_SHAFT_BASKET, {84, 66}, false, NULL},
    {0, ZORK1_SHAFT_ROOM, ZORK1_SCREWDRIVER, ZORK1_SHAFT_BASKET, {75, 63}, false, NULL},
    {0, ZORK1_DRAFTY_ROOM, ZORK1_SHAFT_BASKET, ZORK1_DRAFTY_ROOM, {119, 82}, true, NULL},
    {0, ZORK1_DRAFTY_ROOM, ZORK1_TORCH, ZORK1_SHAFT_BASKET, {124, 74}, false, NULL},
    {0, ZORK1_DRAFTY_ROOM, ZORK1_SCREWDRIVER, ZORK1_SHAFT_BASKET, {113, 71}, false, NULL},
    {0, ZORK1_DAM, ZORK1_BOLT, ZORK1_DAM, {120, 70}, false, NULL},
    {0, ZORK1_ATLANTIS_ROOM, ZORK1_CRYSTAL_TRIDENT, ZORK1_ATLANTIS_ROOM, {57, 88}, true, NULL},
    {0, ZORK1_RAINBOW_END, ZORK1_POT_OF_GOLD, ZORK1_RAINBOW_END, {95, 82}, true, NULL},
    {0, ZORK1_TROLL_ROOM, ZORK1_BLOODY_AXE, ZORK1_TROLL_ROOM, {97, 84}, true, NULL},

    {1, ZORK2_INSIDE_THE_BARROW, ZORK2_LAMP, ZORK2_INSIDE_THE_BARROW, {80, 82}, true, NULL},
    {1, ZORK2_INSIDE_THE_BARROW, ZORK2_SWORD, ZORK2_INSIDE_THE_BARROW, {146, 85}, true, NULL},
    {1, ZORK2_DREARY_ROOM, ZORK2_RUSTY_IRON_KEY, ZORK2_KEYHOLE_108, {52, 49}, false, NULL},
    {1, ZORK2_GAZEBO_16, ZORK2_GOLD_KEY, ZORK2_UNICORN_26, {158, 48}, false, NULL},
    {1, ZORK2_NARROW_LEDGE, ZORK2_ZORKMID_COIN, ZORK2_NARROW_LEDGE, {53, 66}, true, NULL},
    {1, ZORK2_BANK_SMALL_ROOM, ZORK2_SAFETY_DEPOSIT_BOX, ZORK2_GNOME_OF_ZURICH, {153, 82}, true, NULL},
    {1, ZORK2_GAZEBO_16, ZORK2_PLACE_MAT, ZORK2_TABLE_178, {63, 63}, false, &ArtPlaceMatTable},
    {1, ZORK2_GAZEBO_16, ZORK2_LETTER_OPENER, ZORK2_TABLE_178, {55, 64}, false, &ArtLetterOpenerTable},
    {1, ZORK2_GAZEBO_16, ZORK2_NEWSPAPER, ZORK2_TABLE_178, {68, 61}, false, &ArtNewspaperTable},
    {1, ZORK2_GAZEBO_16, ZORK2_MATCHBOOK, ZORK2_TABLE_178, {38, 63}, false, &ArtMatchbookTable},
    {1, ZORK2_GAZEBO_16, ZORK2_TEAPOT, ZORK2_TABLE_178, {48, 61}, true, &ArtTeapotTable},
    {1, ZORK2_GUARDED_ROOM, ZORK2_LIZARD, ZORK2_GUARDED_ROOM, {175, 59}, false, NULL},
    {1, ZORK2_TINY_ROOM, ZORK2_PLACE_MAT, ZORK2_TINY_ROOM, {160, 84}, false, NULL},
    {1, ZORK2_TINY_ROOM, ZORK2_LETTER_OPENER, ZORK2_KEYHOLE_130, {133, 55}, false, &ArtLetterOpenerInserted},
    {1, ZORK2_CHAIRMANS_OFFICE, ZORK2_BANK_PORTRAIT, ZORK2_CHAIRMANS_OFFICE, {125, 59}, false, &ArtPortraitBanker},
    {1, ZORK2_DREARY_ROOM, ZORK2_SAPPHIRE_SPHERE, ZORK2_DREARY_ROOM, {143, 66}, false, NULL},
    {1, ZORK2_LIBRARY, ZORK2_PURPLE_BOOK, ZORK2_LIBRARY, {67, 82}, true, NULL},
    {1, ZORK2_LIBRARY, ZORK2_WHITE_BOOK, ZORK2_LIBRARY, {95, 82}, true, NULL},
    {1, ZORK2_LIBRARY, ZORK2_GREEN_BOOK, ZORK2_LIBRARY, {135, 84}, true, NULL},
    {1, ZORK2_LIBRARY, ZORK2_BLUE_BOOK, ZORK2_LIBRARY, {192, 82}, true, NULL},
    {1, ZORK2_DUSTY_ROOM, ZORK2_GAUDY_CROWN, ZORK2_BOX, {170, 59}, false, &ArtCrownSafe},
    {1, ZORK2_DUSTY_ROOM, ZORK2_CARD, ZORK2_BOX, {186, 59}, false, &ArtCardSafe},
    {1, ZORK2_AQUARIUM_ROOM, ZORK2_DEAD_SERPENT, ZORK2_AQUARIUM_ROOM, {105, 85}, true, NULL},
    {1, ZORK2_DINGY_CLOSET, ZORK2_MANGLED_CAGE, ZORK2_DINGY_CLOSET, {124, 84}, true, NULL},
    {1, ZORK2_TEA_ROOM, ZORK2_GREEN_CAKE, ZORK2_OBLONG_TABLE, {81, 59}, true, NULL},
    {1, ZORK2_TEA_ROOM, ZORK2_BLUE_CAKE, ZORK2_OBLONG_TABLE, {107, 61}, true, NULL},
    {1, ZORK2_POOL_ROOM, ZORK2_RED_CAKE, ZORK2_POOL_ROOM, {74, 86}, true, NULL},
    {1, ZORK2_POOL_ROOM, ZORK2_ORANGE_CAKE, ZORK2_POOL_ROOM, {174, 86}, true, NULL},
    {1, ZORK2_TEA_ROOM, ZORK2_ORANGE_CAKE, ZORK2_OBLONG_TABLE, {134, 61}, true, NULL},
    {1, ZORK2_TEA_ROOM, ZORK2_RED_CAKE, ZORK2_OBLONG_TABLE, {158, 59}, true, NULL},
    {1, ZORK2_WORKROOM, ZORK2_RUBY_STAND, ZORK2_WORKBENCH, {78, 63}, true, NULL},
    {1, ZORK2_WORKROOM, ZORK2_SAPPHIRE_STAND, ZORK2_WORKBENCH, {143, 63}, true, NULL},
    {1, ZORK2_WORKROOM, ZORK2_OBSIDIAN_STAND, ZORK2_WORKBENCH, {116, 67}, true, NULL},
    {1, ZORK2_WORKROOM, ZORK2_DIAMOND_STAND, ZORK2_WORKBENCH, {102, 77}, true, NULL},
    {1, ZORK2_PENTAGRAM_ROOM, ZORK2_WAND, ZORK2_PENTAGRAM_ROOM, {148, 81}, true, NULL},
    {1, ZORK2_DRAGONS_LAIR, ZORK2_WOODEN_CHEST, ZORK2_DRAGONS_LAIR, {77, 82}, true, NULL},

    {2, ZORK3_ENDLESS_STAIR, ZORK3_LAMP_126, ZORK3_ENDLESS_STAIR, {138, 83}, true, NULL},
    {2, ZORK3_CLIFF_LEDGE, ZORK3_CHEST, ZORK3_CLIFF_LEDGE, {138, 82}, true, NULL},
    {2, ZORK3_CLIFF_TOP, ZORK3_CHEST, ZORK3_CLIFF_TOP, {101, 83}, true, NULL},
    {2, ZORK3_CLIFF_TOP, ZORK3_VALUABLES, ZORK3_CLIFF_TOP_MAN, {164, 83}, true, NULL},
    {2, ZORK3_TECHNOLOGY_PRESENT, ZORK3_GOLD_MACHINE, ZORK3_TECHNOLOGY_PRESENT, {120, 86}, true, NULL},
    {2, ZORK3_MUSEUM_ENTRANCE_PRESENT, ZORK3_GOLD_MACHINE, ZORK3_MUSEUM_ENTRANCE_PRESENT, {142, 84}, true, NULL},
    {2, ZORK3_JEWEL_PRESENT, ZORK3_GOLD_MACHINE, ZORK3_JEWEL_PRESENT, {200, 86}, true, NULL},
    {2, ZORK3_JUNCTION, ZORK3_SWORD_ROCK, ZORK3_JUNCTION, {145, 86}, true, NULL},
    {2, ZORK3_FLATHEAD_OCEAN_181, ZORK3_VIAL, ZORK3_FLATHEAD_OCEAN_181, {174, 85}, true, NULL},
    {2, ZORK3_CLIFF_TOP, ZORK3_WAYBREAD, ZORK3_CLIFF_TOP, {92, 78}, true, NULL},
    {2, ZORK3_KEY_ROOM, ZORK3_STRANGE_KEY, ZORK3_KEY_ROOM, {120, 73}, true, NULL}, // key lies in the lit dust
    {2, ZORK3_LAND_OF_SHADOW_30, ZORK3_CLOAK, ZORK3_LAND_OF_SHADOW_30, {111, 83}, true, NULL},
    {2, ZORK3_UNDERWATER, ZORK3_SHINY_OBJECT, ZORK3_UNDERWATER, {122, 82}, true, NULL},
    {2, ZORK3_PUZZLE_ENTRANCE_ALT, ZORK3_WARNING_NOTE, ZORK3_PUZZLE_ENTRANCE_ALT, {214, 59}, false, NULL},
    {2, ZORK3_SCENIC_VISTA, ZORK3_TORCH, ZORK3_SCENIC_VISTA, {204, 46}, false, &ArtVistaTorchMounted},
    {2, ZORK3_BEAM_ROOM, ZORK3_SWORD, ZORK3_BEAM_ROOM, {120, 67}, false, NULL},
};

// The first box queued wins, giving sprites and special cases priority over
// background anchors. Paint it after scenery and foreground overlays.
static bool focus_box_pending;
static bool measuring_focus;
static int focus_box[4];
static int focus_box_length;
static unsigned current_focused;

static bool focus_measured(void) {
    return measuring_focus && focus_box_pending;
}

// The focused sprite's actual drawn rect, reported independently of the gold
// box so the replay audit can prove the box surrounds the right thing.
void report_focused(unsigned object, int x, int y, int width, int height) {
#ifdef VISUAL_QA
    if (measuring_focus) return;
    visual_qa_focused_visual(object, 0, x, y, width, height);
#else
    (void)object; (void)x; (void)y; (void)width; (void)height;
#endif
}

void report_focused_feature(unsigned object, int x, int y, int width, int height) {
#ifdef VISUAL_QA
    if (measuring_focus) return;
    visual_qa_focused_visual(object, 1, x, y, width, height);
#else
    (void)object; (void)x; (void)y; (void)width; (void)height;
#endif
}

void corners(unsigned object, int x, int y, int width, int height, int length) {
    if (object != current_focused) return;
    // A border around an edge-of-band sprite can spill above row 15 or below
    // row 90; keep the whole box inside the art band.
    if (y < 15) { height -= 15 - y; y = 15; }
    if (y + height > 91) height = 91 - y;
    if (x < 0) { width += x; x = 0; }
    if (x + width > SCREEN_W) width = SCREEN_W - x;
    if (width <= 0 || height <= 0) return;
#ifdef VISUAL_QA
    if (!measuring_focus) {
        visual_qa_marker(x, y, width, height);
        if (!focus_box_pending) visual_qa_focused_box(object, x, y, width, height);
    }
#endif
    if (focus_box_pending) return;
    focus_box_pending = true;
    focus_box[0] = x, focus_box[1] = y, focus_box[2] = width, focus_box[3] = height;
    focus_box_length = length;
}

static void draw_scene_focus_box(void) {
    if (!focus_box_pending || measuring_focus) return;
    int x = focus_box[0], y = focus_box[1], width = focus_box[2], height = focus_box[3];
    int length = focus_box_length;
    if (length > width) length = width;
    if (length > height) length = height;
    fill(x, y, length, 1, SCENE_GOLD);
    fill(x + width - length, y, length, 1, SCENE_GOLD);
    fill(x, y + height - 1, length, 1, SCENE_GOLD);
    fill(x + width - length, y + height - 1, length, 1, SCENE_GOLD);
    fill(x, y, 1, length, SCENE_GOLD);
    fill(x + width - 1, y, 1, length, SCENE_GOLD);
    fill(x, y + height - length, 1, length, SCENE_GOLD);
    fill(x + width - 1, y + height - length, 1, length, SCENE_GOLD);
}

void focus_feature_box(unsigned object, int x, int y, int width, int height, int length) {
    if (object != current_focused) return;
    report_focused_feature(object, x, y, width, height);
    corners(object, x, y, width, height, length);
}

void draw_target_focus_box(bool visible) {
    if (!visible) return;
    const int x = 2, y = 92, width = 236, height = 11, length = 4;
    // Scene-only concepts can be selectable without having a separate sprite
    // footprint. Frame the selected name row so every L/R target stays explicit.
    fill(x, y, length, 1, SCENE_GOLD);
    fill(x + width - length, y, length, 1, SCENE_GOLD);
    fill(x, y + height - 1, length, 1, SCENE_GOLD);
    fill(x + width - length, y + height - 1, length, 1, SCENE_GOLD);
    fill(x, y, 1, length, SCENE_GOLD);
    fill(x + width - 1, y, 1, length, SCENE_GOLD);
    fill(x, y + height - length, 1, length, SCENE_GOLD);
    fill(x + width - 1, y + height - length, 1, length, SCENE_GOLD);
}

static unsigned visual_frame, finale_age, finale_stage, animation_room;

unsigned room_art_frame(void) { return visual_frame; }
unsigned room_art_finale_age(void) { return finale_age; }
unsigned room_art_finale_stage(void) { return finale_stage; }
bool room_art_measuring(void) { return measuring_focus; }

bool room_visuals_animate(unsigned chapter, unsigned room, unsigned story_stage) {
    visual_frame++;
    bool changed = animation_room != room || finale_stage != story_stage;
    if (animation_room != room) { animation_room = room; finale_age = 0; finale_stage = story_stage; }
    if (finale_stage != story_stage) { finale_stage = story_stage; finale_age = 0; }
    unsigned previous_age = finale_age;
    if (finale_age < 64) finale_age++;
    const RoomArt *art = chapter_rules[chapter].art;
    if (!art->animates) return false;
    return changed || art->animates(room, story_stage, previous_age);
}

void draw_fuse_spark(int x, int y) {
    unsigned phase = (visual_frame >> 2) & 3;
    fill(x, y - 3, 2, 4, RGB(230, 124, 37));
    fill(x, y - 2, 1, 3, RGB(255, 225, 132));
    pixel(x + (phase & 1), y - 4 - (int)(phase >> 1), SCENE_CREAM);
}

bool in_scene(const Targets *targets, unsigned object) {
    for (unsigned i = 0; i < targets->count; i++) {
        if (targets->id[i] == object) return true;
    }
    return false;
}

typedef struct {
    const Color *background;
    ScenePoint left, right;
} RoomFloor;

static const RoomFloor room_floors[] = {
#define SCENE_FLOOR(name, lx, ly, rx, ry) {art_##name, {lx, ly}, {rx, ry}},
#include "scenes.def"
};

static const RoomFloor *room_floor(const Color *background) {
    for (unsigned i = 0; i < sizeof(room_floors) / sizeof(room_floors[0]); i++) {
        if (room_floors[i].background == background) return &room_floors[i];
    }
    return NULL;
}

static ScenePoint encounter_position(const Encounter *figure, unsigned room, const Color *background) {
    const RoomArt *art = chapter_rules[figure->chapter].art;
    bool at_home = figure->home_room == room;
    ScenePoint at;
    if (art->figure_spot && art->figure_spot(figure->object, room, at_home, &at)) return at;
    if (at_home) return figure->at;
    const RoomFloor *floor = room_floor(background);
    if (floor && floor->left.y) return figure->at.x < SCREEN_W / 2 ? floor->left : floor->right;
    return figure->at;
}

static void draw_encounter(const Encounter *figure, unsigned room, const Color *background, unsigned focused) {
    const RoomArt *art = chapter_rules[figure->chapter].art;
    const SceneSprite *pose = encounter_pose(figure, room);
    ScenePoint at = encounter_position(figure, room, background);
    int baseline = at.y;
    switch (figure->motion) {
        case ENCOUNTER_FLOATING:
            baseline -= figure->hover;
            break;
        case ENCOUNTER_HANGING:
            // The hanging pose's anchor is the ceiling attachment point.
            baseline += pose->height;
            break;
        case ENCOUNTER_GROUNDED:
        case ENCOUNTER_SWIMMING:
            break;
    }
    if (figure->motion == ENCOUNTER_FLOATING && figure->icon == WIZARD) {
        if (baseline - pose->height < 17) baseline = pose->height + 17;
    }
    int x = at.x - pose->width / 2, y = baseline - pose->height;
    // Keep the whole sprite inside the visible art band so its focus box is
    // always on screen (Zork II's garden unicorn otherwise frames above row 15).
    if (y < 15) y = 15;
    if (y + pose->height > 90) y = 90 - pose->height;
    int feet = y + pose->height; // follow the clamped sprite, not the raw anchor
    if (figure->floor_shadow) {
        ground_shadow(x + pose->width / 8, feet - 3, pose->width * 3 / 4);
        if (art->dark_shadow && art->dark_shadow(figure->object, room))
            ground_shadow(x + pose->width / 8, feet - 3, pose->width * 3 / 4);
    }
    bool mirrored = (figure->facing == FACE_LEFT && at.x < 111) ||
                    (figure->facing == FACE_RIGHT && at.x > 129);
    draw_masked_pixels(x, y, pose->width, pose->height, pose->pixels, mirrored);
    if (focused == figure->object) {
        report_focused(figure->object, x, y, pose->width, pose->height);
        corners(figure->object, x - 2, y - 2, pose->width + 4, pose->height + 4, 4);
    } else if (art->figure_focus) {
        art->figure_focus(figure->object, pose, (ScenePoint){x, y}, mirrored, focused);
    }
}

const SceneSprite *item_pose(unsigned chapter, unsigned object) {
    for (unsigned i = 0; i < sizeof(items) / sizeof(items[0]); i++) {
        const RoomItem *item = &items[i];
        if (item->chapter != chapter || item->object != object) continue;
        if (item->state == ITEM_WHEN_LIT && z_attr(object, ATTR_LIT)) return item->alternate;
        if (item->state == ITEM_WHEN_OPEN && z_attr(object, ATTR_OPEN)) return item->alternate;
        if (item->state == ITEM_WHEN_STORY && chapter_rules[chapter].art->alternate_item(object))
            return item->alternate;
        return item->art;
    }
    return NULL;
}

ItemBounds item_bounds(const SceneSprite *art, ScenePoint at) {
    return (ItemBounds){at.x - art->width / 2, at.y - art->height, art->width, art->height};
}

void draw_room_item(unsigned focused_object, const SceneSprite *art,
                    ItemBounds bounds, bool shadow, bool selected) {
    int x = bounds.x, y = bounds.y, width = bounds.width, height = bounds.height;
    if (shadow && width >= 10) ground_shadow(x + width / 8, y + height - 3, width * 3 / 4);
    draw_masked_pixels(x, y, width, height, art->pixels, false);
    if (selected) {
        report_focused(focused_object, x, y, width, height);
        corners(focused_object, x - 1, y - 1, width + 2, height + 2, 3);
    }
}

void content_pixel(int x, int y, Color color) {
    if ((unsigned)x < SCREEN_W && (unsigned)y < SCREEN_H) pixel(x, y, color);
}

void draw_boat_cargo(unsigned focused_object, const SceneSprite *art, ScenePoint at, bool selected) {
    unsigned largest = art->width > art->height ? art->width : art->height;
    unsigned shift = largest > 28 ? 2 : largest > 14;
    unsigned step = 1u << shift;
    int width = (art->width + step - 1) >> shift, height = (art->height + step - 1) >> shift;
    int x = at.x - width / 2, y = at.y - height;
    for (int row = 0; !measuring_focus && row < height; row++) {
        const Color *source = art->pixels + row * step * art->width;
        for (int col = 0; col < width; col++) {
            Color sample = source[col * step];
            if (sample & 0x8000) content_pixel(x + col, y + row, sample & 0x7fff);
        }
    }
    if (selected) {
        report_focused(focused_object, x, y, width, height);
        corners(focused_object, x - 1, y - 1, width + 2, height + 2, 2);
    }
}

void draw_contents_sprite(unsigned object, const SceneSprite *art, ScenePoint at,
                          unsigned max_width, unsigned max_height, bool selected) {
    unsigned step = 1, shift = 0;
    while (((art->width + step - 1) >> shift) > max_width ||
           ((art->height + step - 1) >> shift) > max_height) { step <<= 1; shift++; }
    int width = (art->width + step - 1) >> shift, height = (art->height + step - 1) >> shift;
    int x = at.x - width / 2, y = at.y - height;
    for (int row = 0; !measuring_focus && row < height; row++) {
        for (int col = 0; col < width; col++) {
            Color sample = art->pixels[row * step * art->width + col * step];
            if (sample & 0x8000) content_pixel(x + col, y + row, sample & 0x7fff);
        }
    }
    if (selected) {
        report_focused(object, x, y, width, height);
        corners(object, x - 1, y - 1, width + 2, height + 2, 2);
    }
}

#ifdef VISUAL_QA
// Host-test hooks: draw one opaque pixel through the content paths at a chosen
// anchor so the replay tests can prove they clip instead of touching memory.
static const Color qa_content_pixel = 0x8000u | RGB(255, 255, 255);
static const SceneSprite qa_content_sprite = {1, 1, &qa_content_pixel};
void visual_qa_draw_contents_at(int x, int y) {
    draw_contents_sprite(0, &qa_content_sprite, (ScenePoint){(uint8_t)x, (uint8_t)y}, 5, 5, false);
}
void visual_qa_draw_boat_at(int x, int y) {
    draw_boat_cargo(0, &qa_content_sprite, (ScenePoint){(uint8_t)x, (uint8_t)y}, false);
}
#endif

static ItemBounds contents_bounds(const SceneSprite *art, ScenePoint at,
                                  unsigned max_width, unsigned max_height) {    unsigned step = 1, shift = 0;
    while (((art->width + step - 1) >> shift) > max_width ||
           ((art->height + step - 1) >> shift) > max_height) { step <<= 1; shift++; }
    int width = (art->width + step - 1) >> shift, height = (art->height + step - 1) >> shift;
    return (ItemBounds){at.x - width / 2, at.y - height, width, height};
}

void draw_contents_marker(unsigned object, const SceneSprite *art, ScenePoint at,
                          unsigned max_width, unsigned max_height) {
    ItemBounds bounds = contents_bounds(art, at, max_width, max_height);
    report_focused(object, bounds.x, bounds.y, bounds.width, bounds.height);
    corners(object, bounds.x - 1, bounds.y - 1, bounds.width + 2, bounds.height + 2, 2);
}

static bool open_item_place(ItemBounds bound, const ItemBounds *occupied, unsigned count) {
    if (bound.x < 2 || bound.x + bound.width > SCREEN_W - 2 ||
        bound.y < 17 || bound.y + bound.height > 89) return false;
    for (unsigned i = 0; i < count; i++) {
        const ItemBounds *prev = &occupied[i];
        if (bound.x < prev->x + prev->width + 2 && prev->x < bound.x + bound.width + 2 &&
            bound.y < prev->y + prev->height + 2 && prev->y < bound.y + bound.height + 2)
            return false;
    }
    return true;
}

static bool choose_item_place(const SceneSprite *art, const RoomFloor *floor, const ItemBounds *occupied,
                              unsigned count, ItemBounds *out) {
    static const int8_t shifts[] = {0, -18, 18, -31, 31};
    for (unsigned j = 0; j < sizeof(shifts) / sizeof(shifts[0]); j++) {
        ScenePoint spots[] = {floor->right, floor->left};
        for (unsigned i = 0; i < sizeof(spots) / sizeof(spots[0]); i++) {
            int x = spots[i].x + shifts[j];
            if (x < 2 || x >= SCREEN_W - 2) continue;
            *out = item_bounds(art, (ScenePoint){x, spots[i].y});
            if (floor->background == art_z2_volcano_view &&
                (out->x < 168 || out->x + out->width > 239)) continue;
            if (open_item_place(*out, occupied, count)) return true;
        }
    }
    return false;
}

static void draw_room_items(unsigned chapter, unsigned room, const Color *background,
                            const Targets *targets, unsigned focused) {
    bool drawn[256] = {false};
    ItemBounds occupied[TARGET_LIMIT];
    unsigned count = 0;
    unsigned overflow = 0;
    const SceneSprite *focused_art = NULL;
    const SceneSprite *focused_compact = NULL;
    ScenePoint focused_compact_at = {0, 0};
    ItemBounds focused_bounds = {0, 0, 0, 0};
    const RoomArt *story_art = chapter_rules[chapter].art;
    if (story_art->keeps_floor) {
        for (unsigned i = 0; i < sizeof(encounters) / sizeof(*encounters); i++) {
            const Encounter *figure = &encounters[i];
            if (figure->chapter != chapter || !story_art->keeps_floor(figure->object) ||
                !in_scene(targets, figure->object) || z_parent(figure->object) != room) continue;
            const SceneSprite *pose = encounter_pose(figure, room);
            ScenePoint at = encounter_position(figure, room, background);
            occupied[count++] = (ItemBounds){at.x - pose->width / 2 - 2, at.y - 12, pose->width + 4, 14};
        }
    }
    for (unsigned i = 0; i < sizeof(item_placements) / sizeof(item_placements[0]); i++) {
        const ItemPlacement *place = &item_placements[i];
        unsigned object = place->object;
        if (chapter != place->chapter || room != place->room || drawn[object] || !in_scene(targets, object) ||
            (place->parent != ANY_PARENT && z_parent(object) != place->parent)) continue;
        ItemBounds reserved = {0, 0, 0, 0};
        ItemPlace story_place =
            story_art->place_item ? story_art->place_item(room, object, targets, &reserved) : PLACE_DRAW;
        if (story_place == PLACE_ELSEWHERE) continue;
        if (story_place == PLACE_IN_SCENE) {
            if (reserved.width) occupied[count++] = reserved;
            drawn[object] = true;
            continue;
        }
        const SceneSprite *art = place->special_art ? place->special_art : item_pose(chapter, object);
        if (!art) continue;
        ScenePoint at = place->at;
        if (story_art->place_pose) story_art->place_pose(room, object, targets, &art, &at);
        ItemBounds bounds = item_bounds(art, at);
        bool selected = object == focused;
        if (!story_art->draw_placed ||
            !story_art->draw_placed(room, object, art, at, place->shadow, focused, &bounds))
            draw_room_item(selected ? focused : object, art, bounds, place->shadow, selected);
        if (story_art->item_contents) story_art->item_contents(object, bounds, targets, focused);
        if (focus_measured()) return;
        occupied[count++] = bounds;
        drawn[object] = true;
        if (story_art->placed_items)
            count += story_art->placed_items(room, object, place->at, targets, focused, occupied + count, drawn);
        if (focus_measured()) return;
    }
    const RoomFloor *floor = room_floor(background);
    if (!floor || !floor->left.y) return;
    // Assign floor slots in target order so cycling focus cannot move items.
    for (unsigned i = 0; i < targets->count; i++) {
        unsigned object = targets->id[i];
        unsigned loose = story_art->loose_item ? story_art->loose_item(room, object) : 0;
        if (object >= sizeof(drawn) / sizeof(drawn[0]) || drawn[object] ||
            (!(loose & LOOSE_EXTRA) && (z_parent(object) != room ||
             (!z_attr(object, ATTR_PORTABLE) && !(loose & LOOSE_FIXTURE))))) continue;
        if (loose & LOOSE_HIDDEN) {
            drawn[object] = true;
            continue;
        }
        const SceneSprite *art = item_pose(chapter, object);
        ItemBounds bounds;
        if (!art) continue;
        if (!choose_item_place(art, floor, occupied, count, &bounds)) {
            // Densely piled items stay visible even when a room has no free floor slot.
            unsigned slot = overflow++ % 96;
            ScenePoint at = {floor->right.x + (int)(slot % 12) * 4 - 22,
                             floor->right.y - (int)(slot / 12) * 4};
            draw_contents_sprite(object, art, at, object == focused ? 20 : 5,
                                 object == focused ? 18 : 4,
                                 object == focused);
            if (focus_measured()) return;
            if (object == focused) {
                ItemBounds compact = contents_bounds(art, at, 20, 18);
                report_focused(object, compact.x, compact.y, compact.width, compact.height);
                focused_compact = art; focused_compact_at = at;
            }
            continue;
        }
        draw_room_item(object, art, bounds, true, object == focused);
        if (story_art->item_contents) story_art->item_contents(object, bounds, targets, focused);
        if (focus_measured()) return;
        occupied[count++] = bounds;
        if (object == focused) {
            focused_art = art;
            focused_bounds = bounds;
        }
    }
    if (focused_art) {
        // Keep the inspected object legible in front of compact overflow piles.
        draw_room_item(focused, focused_art, focused_bounds, false, true);
        if (story_art->focused_contents) story_art->focused_contents(focused, focused_bounds, targets, focused);
    }
    if (focused_compact) draw_contents_sprite(focused, focused_compact, focused_compact_at, 20, 18, true);
}

void draw_hanging_rope(int x, int top, int end) {
    for (int y = top; y <= end; y++) {
        pixel(x - 1, y, RGB(75, 49, 31));
        pixel(x, y, y % 5 == 0 ? RGB(151, 103, 63) : RGB(224, 177, 116));
    }
}

void scene_segment(ScenePoint a, ScenePoint b, Color color) {
    if (measuring_focus) return;
    int dx = b.x > a.x ? b.x - a.x : a.x - b.x;
    int dy = b.y > a.y ? a.y - b.y : b.y - a.y;
    int sx = a.x < b.x ? 1 : -1, sy = a.y < b.y ? 1 : -1;
    int error = dx + dy;
    for (;;) {
        pixel(a.x, a.y, color);
        if (a.x == b.x && a.y == b.y) break;
        int twice = error * 2;
        if (twice >= dy) { error += dy; a.x += sx; }
        if (twice <= dx) { error += dx; a.y += sy; }
    }
}

void draw_scaled_scene_sprite(const SceneSprite *art, int x, int y, int width, int height) {
    if (measuring_focus) return;
    int source_y = 0, y_error = 0;
    for (int row = 0; row < height; row++) {
        int source_x = 0, x_error = 0;
        for (int col = 0; col < width; col++) {
            Color color = art->pixels[source_y * art->width + source_x];
            if (color & 0x8000) pixel(x + col, y + row, color & 0x7fff);
            x_error += art->width;
            while (x_error >= width) {
                source_x++;
                x_error -= width;
            }
        }
        y_error += art->height;
        while (y_error >= height) {
            source_y++;
            y_error -= height;
        }
    }
}

static void draw_room_target_anchor(unsigned chapter, unsigned room, const Targets *targets, unsigned focused) {
    const RoomArt *art = chapter_rules[chapter].art;
    if (art->target_anchor && art->target_anchor(room, targets, focused)) return;
    for (unsigned i = 0; i < art->anchor_count; i++) {
        const RoomAnchor *anchor = &art->anchors[i];
        if (anchor->room == room && anchor->object == focused && in_scene(targets, focused)) {
            report_focused_feature(focused, anchor->x, anchor->y, anchor->width, anchor->height);
            corners(focused, anchor->x - 2, anchor->y - 2, anchor->width + 4, anchor->height + 4, 4);
        }
    }
}

void draw_room_details(unsigned chapter, unsigned room, const Color *background,
                       const Targets *targets, unsigned focused) {
    focus_box_pending = false;
    current_focused = focused;
    const RoomArt *art = chapter_rules[chapter].art;
    if (art->scenery && art->scenery(room, background, targets, focused)) {
        draw_room_target_anchor(chapter, room, targets, focused);
        draw_scene_focus_box();
        return;
    }
    for (unsigned i = 0; i < sizeof(encounters) / sizeof(encounters[0]); i++) {
        const Encounter *figure = &encounters[i];
        if (figure->chapter != chapter || !in_scene(targets, figure->object)) continue;
        unsigned parent = z_parent(figure->object);
        FigureView view = art->figure_view ? art->figure_view(figure->object, room, parent) : FIGURE_IF_PRESENT;
        if (view == FIGURE_HIDDEN) continue;
        if (parent == room || view == FIGURE_SHOWN)
            draw_encounter(figure, room, background, focused);
        if (art->figure_gear && parent == room)
            art->figure_gear(figure->object, encounter_position(figure, room, background), targets, focused);
    }
    if (art->figures) art->figures(room, targets, focused);
    if (focus_measured()) return;
    draw_room_items(chapter, room, background, targets, focused);
    if (focus_measured()) return;
    if (art->props) art->props(room, background, targets, focused);
    draw_room_target_anchor(chapter, room, targets, focused);
    draw_scene_focus_box();
}

void draw_puzzle_exit_ladder(void) {
    // The wall-mounted ladder is below the rim on the right side of the shaft.
    Color shadow = RGB(42, 27, 21);
    scene_segment((ScenePoint){127, 56}, (ScenePoint){124, 88}, shadow);
    scene_segment((ScenePoint){145, 62}, (ScenePoint){141, 90}, shadow);
    for (int rung = 0; rung < 4; rung++) {
        int y = 61 + rung * 8;
        Color wood = RGB(157 - rung * 19, 111 - rung * 14, 68 - rung * 8);
        scene_segment((ScenePoint){126 - rung, y + 1}, (ScenePoint){144 - rung, y + 5}, shadow);
        scene_segment((ScenePoint){126 - rung, y}, (ScenePoint){144 - rung, y + 4}, wood);
    }
    scene_segment((ScenePoint){126, 55}, (ScenePoint){123, 87}, RGB(135, 90, 56));
    scene_segment((ScenePoint){144, 61}, (ScenePoint){140, 90}, RGB(111, 73, 48));
}

void draw_z3_ending_cue(unsigned stage) {
    if (!stage) return;

    const SceneSprite *mage = &ArtMasterEncounter;
    if (stage == 1) {
        // The narration briefly shows the old Master and his identical successor.
        static const int8_t lefts[] = {84, 132};
        for (unsigned i = 0; i < sizeof(lefts); i++) {
            int x = lefts[i], y = 85 - mage->height;
            ground_shadow(x + 3, 82, mage->width - 6);
            draw_masked_pixels(x, y, mage->width, mage->height, mage->pixels, false);
        }
        return;
    }

    // Once the counterpart vanishes, the transformed player remains as Master.
    int x = 108, y = 85 - mage->height;
    ground_shadow(x + 3, 82, mage->width - 6);
    draw_masked_pixels(x, y, mage->width, mage->height, mage->pixels, false);
    Color mist = RGB(176, 194, 171), edge = RGB(118, 151, 132);
    scene_segment((ScenePoint){145, 75}, (ScenePoint){150, 70}, edge);
    scene_segment((ScenePoint){150, 70}, (ScenePoint){156, 74}, mist);
    scene_segment((ScenePoint){146, 79}, (ScenePoint){153, 76}, mist);
    pixel(153, 67, mist);
    pixel(158, 72, edge);
}

static const Color tile_bg[] = {
    RGB(43, 58, 53), RGB(117, 139, 141), RGB(167, 110, 57), RGB(21, 30, 29), RGB(45, 70, 62)
};
static const Color tile_edge[] = {
    RGB(65, 79, 67), RGB(183, 196, 178), RGB(227, 172, 101), RGB(52, 65, 58), RGB(121, 171, 139)
};

static void map_tile(int x, int y, int size, PuzzleTile tile) {
    box(x, y, size, size, tile_bg[tile], tile_edge[tile]);
    if (tile == PUZZLE_MARBLE || tile == PUZZLE_SANDSTONE) {
        fill(x + 2, y + 2, size - 4, 1, tile_edge[tile]);
        fill(x + 2, y + size / 2, size - 4, 1, tile_edge[tile]);
    } else if (tile == PUZZLE_PLAYER) {
        int cx = x + size / 2, cy = y + size / 2;
        for (int row = -3; row <= 3; row++) {
            int radius = 3 - (row < 0 ? -row : row);
            fill(cx - radius, cy + row, radius * 2 + 1, 1, SCENE_GOLD);
        }
    }
}

static void draw_puzzle_floor_items(const Targets *targets, unsigned focused) {
    fill(0, 75, SCREEN_W, 16, RGB(32, 45, 41));
    fill(0, 75, SCREEN_W, 1, SCENE_EDGE);
    label(7, 80, "Floor", SCENE_CREAM);

    enum { FIRST_X = 44, SLOT_STEP = 17, MAX_VISIBLE = 10 };
    unsigned visible = 0;
    unsigned floor_items[TARGET_LIMIT];
    for (unsigned i = 0; i < targets->count; i++) {
        unsigned object = targets->id[i];
        if (object >= 256 || z_parent(object) != ZORK3_ROYAL_PUZZLE_ROOM ||
            !z_attr(object, ATTR_PORTABLE) || !item_pose(2, object)) continue;
        floor_items[visible++] = object;
    }

    unsigned first = 0;
    if (visible > MAX_VISIBLE && focused) {
        for (unsigned i = 0; i < visible; i++) {
            if (floor_items[i] != focused) continue;
            first = i > MAX_VISIBLE / 2 ? i - MAX_VISIBLE / 2 : 0;
            if (first > visible - MAX_VISIBLE) first = visible - MAX_VISIBLE;
            break;
        }
    }

    unsigned count = visible - first;
    if (count > MAX_VISIBLE) count = MAX_VISIBLE;
    for (unsigned i = 0; i < count; i++) {
        unsigned object = floor_items[first + i];
        const SceneSprite *art = item_pose(2, object);
        if (art) draw_contents_sprite(object, art, (ScenePoint){FIRST_X + (int)i * SLOT_STEP, 88}, 13, 9,
                                      object == focused);
    }
    if (visible > count) {
        unsigned extra = visible - count;
        char overflow[4] = {'+', '0', '0', 0};
        if (extra > 9) {
            overflow[1] = (char)('0' + extra / 10);
            overflow[2] = (char)('0' + extra % 10);
        } else {
            overflow[1] = (char)('0' + extra);
            overflow[2] = 0;
        }
        label(220, 80, overflow, SCENE_TEAL);
    }
}

static void draw_puzzle_directions(unsigned focused) {
    static const unsigned ids[] = {TARGET_NORTH_WALL, TARGET_EAST_WALL,
                                   TARGET_SOUTH_WALL, TARGET_WEST_WALL};
    static const int dx[] = {0, 19, 0, -19};
    static const int dy[] = {-19, 0, 19, 0};
    static const char *const labels[] = {"N", "E", "S", "W"};
    const int center_x = 54, center_y = 46;
    box(center_x - 34, center_y - 27, 69, 55, RGB(32, 45, 41), SCENE_EDGE);
    box(center_x - 9, center_y - 6, 19, 13, RGB(51, 69, 60), RGB(103, 128, 107));
    label(center_x - label_width("?") / 2, center_y - 3, "?", SCENE_CREAM);
    for (unsigned i = 0; i < 4; i++) {
        int x = center_x + dx[i], y = center_y + dy[i];
        label(x - label_width(labels[i]) / 2, y - 3, labels[i], focused == ids[i] ? SCENE_GOLD : SCENE_TEAL);
        if (focused == ids[i]) focus_feature_box(ids[i], x - 5, y - 5, 11, 11, 3);
    }
}

static void draw_puzzle_special_targets(const Targets *targets, unsigned focused) {
    static const struct { unsigned id; int x, y; const char *name; } features[] = {
        {85, 96, 62, "Ladder"}, {117, 139, 62, "Door"}
    };
    for (unsigned i = 0; i < sizeof(features) / sizeof(features[0]); i++) {
        bool available = false;
        for (unsigned j = 0; j < targets->count; j++)
            if (targets->id[j] == features[i].id) available = true;
        if (!available) continue;
        label(features[i].x, features[i].y, features[i].name, SCENE_CREAM);
        if (focused == features[i].id)
            focus_feature_box(features[i].id, features[i].x - 3, features[i].y - 3,
                              i ? 40 : 36, 14, 3);
    }
}

void draw_puzzle_map(const PuzzleMap *map, const Targets *targets, unsigned focused) {
    focus_box_pending = false;
    current_focused = focused;
    fill(0, 15, SCREEN_W, 76, RGB(32, 45, 41));
    if (!map->valid) {
        draw_puzzle_directions(focused);
        label(99, 35, "Press B to", SCENE_CREAM);
        label(99, 45, "survey puzzle.", SCENE_CREAM);
        draw_puzzle_special_targets(targets, focused);
        draw_puzzle_floor_items(targets, focused);
        draw_scene_focus_box();
        return;
    }

    box(6, 17, 228, 57, SCENE_INK, SCENE_EDGE);
    const unsigned walls[] = {TARGET_NORTH_WALL, TARGET_EAST_WALL, TARGET_SOUTH_WALL, TARGET_WEST_WALL};
    const unsigned cells[] = {1, 5, 7, 3};
    unsigned selected = 9;
    for (unsigned i = 0; i < 4; i++) {
        if (focused == walls[i]) selected = cells[i];
    }
    const int north_x = 76, legend_x = 166;
    label(north_x, 23, "N", SCENE_TEAL);
    fill(north_x + 2, 32, 1, 7, SCENE_TEAL);
    fill(north_x + 1, 33, 3, 1, SCENE_TEAL);
    fill(north_x, 34, 5, 1, SCENE_TEAL);
    const char *heading = "Royal Puzzle";
    int title_left = north_x + 5;
    label(title_left + (legend_x - title_left - label_width(heading)) / 2, 38, heading, SCENE_CREAM);
    for (unsigned i = 0; i < 9; i++) {
        int x = 14 + (i % 3) * 18, y = 19 + (i / 3) * 18;
        map_tile(x, y, 16, map->tiles[i]);
        if (i == selected) focus_feature_box(focused, x - 1, y - 1, 18, 18, 5);
    }
    const PuzzleTile legend[] = {PUZZLE_MARBLE, PUZZLE_SANDSTONE, PUZZLE_FLOOR, PUZZLE_UNKNOWN, PUZZLE_PLAYER};
    const char *const names[] = {"Marble", "Sandstone", "Open floor", "Unseen", "You"};
    for (unsigned i = 0; i < 5; i++) {
        int y = 21 + i * 10;
        map_tile(legend_x, y, 9, legend[i]);
        label(legend_x + 14, y + 1, names[i], SCENE_CREAM);
    }
    draw_puzzle_special_targets(targets, focused);
    draw_puzzle_floor_items(targets, focused);
    draw_scene_focus_box();
}

void room_focus_order(unsigned chapter, unsigned room, const Color *background,
                      const PuzzleMap *map, const Targets *targets, uint8_t order[TARGET_LIMIT]) {
    uint32_t positions[TARGET_LIMIT];
    measuring_focus = true;
    video_suppress_drawing(true);
    for (unsigned i = 0; i < targets->count; i++) {
        focus_box_pending = false;
        if (map) draw_puzzle_map(map, targets, targets->id[i]);
        else if (background) draw_room_details(chapter, room, background, targets, targets->id[i]);
        // Put broad scenery behind smaller, actionable props. Keep doors, people,
        // and portable objects in the foreground group even when their box is
        // large. Room concepts without a visible box remain last. Within each
        // group, move left-to-right, then top-to-bottom, preserving story order
        // for exact ties.
        unsigned center_x = focus_box[0] + focus_box[2] / 2;
        unsigned center_y = focus_box[1] + focus_box[3] / 2;
        if (!focus_box_pending) positions[i] = UINT16_MAX;
        else {
            unsigned layer = room_focus_is_background(chapter, targets->id[i],
                                                      focus_box[2], focus_box[3]);
            positions[i] = layer * 32768 + center_x * 128 + center_y;
        }
        unsigned j = i;
        while (j && positions[order[j - 1]] > positions[i]) {
            order[j] = order[j - 1];
            j--;
        }
        order[j] = i;
    }
    video_suppress_drawing(false);
    measuring_focus = false;
}

bool room_focus_is_background(unsigned chapter, unsigned object, unsigned width, unsigned height) {
    // Large scene anchors are usually broad landmarks (the house, forest,
    // mountain range, river, and similar scenery). Keep small props ahead of
    // them, but don't demote readable/portable props, people, or doors just
    // because their artwork occupies more of the scene.
    if (object <= z_object_count()) {
        char name[Z_NAME_MAX];
        story_name(chapter, object, name);
        // Large landmarks go behind the props that explain or unlock them.
        // Keep named interactables in front even when a scene gives them a
        // generous target box.
        if (text_has(name, "door") || text_has(name, "window") ||
            text_has(name, "mailbox") || text_has(name, "letter") ||
            text_has(name, "envelope")) return false;
        if (text_has(name, "house") || text_has(name, "forest") ||
            text_has(name, "tree") || text_has(name, "mountain range") ||
            text_has(name, "river") || text_has(name, "stream")) return true;
        if (z_attr(object, ATTR_PORTABLE) || z_attr(object, ATTR_READABLE) ||
            z_attr(object, ATTR_ACTOR) || z_attr(object, ATTR_DOOR)) return false;
    }
    return width >= 112 || height >= 64 || width * height >= 5500;
}
