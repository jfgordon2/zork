#include "room_visuals.h"
#include "zork1_scenes.h"
#include "zork2_scenes.h"
#include "visual_state.h"

typedef struct {
    uint8_t width, height;
    const Color *pixels;
} SceneSprite;

#include "encounter_art.h"
#include "item_art.h"
#include "ui/theme.h"


#define Z3_OPAQUE(color) ((Color)(0x8000 | (color)))
static const Color ArtZ3HoodFloorPixels[] = {
    0,0,0,0,Z3_OPAQUE(RGB(92,76,122)),Z3_OPAQUE(RGB(117,96,149)),Z3_OPAQUE(RGB(117,96,149)),Z3_OPAQUE(RGB(92,76,122)),0,0,0,0,
    0,0,0,Z3_OPAQUE(RGB(92,76,122)),Z3_OPAQUE(RGB(143,119,177)),Z3_OPAQUE(RGB(166,143,196)),Z3_OPAQUE(RGB(166,143,196)),Z3_OPAQUE(RGB(143,119,177)),Z3_OPAQUE(RGB(92,76,122)),0,0,0,
    0,0,Z3_OPAQUE(RGB(92,76,122)),Z3_OPAQUE(RGB(143,119,177)),0,0,0,0,Z3_OPAQUE(RGB(143,119,177)),Z3_OPAQUE(RGB(92,76,122)),0,0,
    0,Z3_OPAQUE(RGB(92,76,122)),Z3_OPAQUE(RGB(143,119,177)),0,0,0,0,0,0,Z3_OPAQUE(RGB(143,119,177)),Z3_OPAQUE(RGB(92,76,122)),0,
    0,Z3_OPAQUE(RGB(92,76,122)),Z3_OPAQUE(RGB(143,119,177)),0,0,0,0,0,0,Z3_OPAQUE(RGB(143,119,177)),Z3_OPAQUE(RGB(92,76,122)),0,
    Z3_OPAQUE(RGB(71,62,96)),Z3_OPAQUE(RGB(104,87,137)),Z3_OPAQUE(RGB(143,119,177)),Z3_OPAQUE(RGB(143,119,177)),Z3_OPAQUE(RGB(166,143,196)),Z3_OPAQUE(RGB(166,143,196)),Z3_OPAQUE(RGB(166,143,196)),Z3_OPAQUE(RGB(143,119,177)),Z3_OPAQUE(RGB(143,119,177)),Z3_OPAQUE(RGB(104,87,137)),Z3_OPAQUE(RGB(71,62,96)),0,
    0,Z3_OPAQUE(RGB(71,62,96)),Z3_OPAQUE(RGB(92,76,122)),Z3_OPAQUE(RGB(143,119,177)),Z3_OPAQUE(RGB(143,119,177)),Z3_OPAQUE(RGB(166,143,196)),Z3_OPAQUE(RGB(166,143,196)),Z3_OPAQUE(RGB(143,119,177)),Z3_OPAQUE(RGB(143,119,177)),Z3_OPAQUE(RGB(92,76,122)),Z3_OPAQUE(RGB(71,62,96)),0,
    0,0,Z3_OPAQUE(RGB(71,62,96)),Z3_OPAQUE(RGB(92,76,122)),Z3_OPAQUE(RGB(117,96,149)),Z3_OPAQUE(RGB(143,119,177)),Z3_OPAQUE(RGB(143,119,177)),Z3_OPAQUE(RGB(117,96,149)),Z3_OPAQUE(RGB(92,76,122)),Z3_OPAQUE(RGB(71,62,96)),0,0,
    0,0,0,Z3_OPAQUE(RGB(71,62,96)),Z3_OPAQUE(RGB(92,76,122)),Z3_OPAQUE(RGB(117,96,149)),Z3_OPAQUE(RGB(117,96,149)),Z3_OPAQUE(RGB(92,76,122)),Z3_OPAQUE(RGB(71,62,96)),0,0,0,
    0,0,0,0,Z3_OPAQUE(RGB(71,62,96)),Z3_OPAQUE(RGB(92,76,122)),Z3_OPAQUE(RGB(92,76,122)),Z3_OPAQUE(RGB(71,62,96)),0,0,0,0,
    0,0,0,0,0,Z3_OPAQUE(RGB(71,62,96)),Z3_OPAQUE(RGB(71,62,96)),0,0,0,0,0,
    0,0,0,0,0,0,0,0,0,0,0,0,
};
static const SceneSprite ArtZ3HoodFloor = {12, 12, ArtZ3HoodFloorPixels};
_Static_assert(sizeof(ArtZ3HoodFloorPixels) / sizeof(Color) == 12 * 12, "ArtZ3HoodFloor rows must match its size");

static const Color ArtZ3BrokenTimberPixels[] = {
    0,0,0,Z3_OPAQUE(RGB(110,69,43)),Z3_OPAQUE(RGB(150,94,55)),Z3_OPAQUE(RGB(176,113,63)),Z3_OPAQUE(RGB(154,91,51)),Z3_OPAQUE(RGB(115,72,43)),0,0,0,0,0,0,0,0,0,0,
    0,0,Z3_OPAQUE(RGB(104,65,41)),Z3_OPAQUE(RGB(147,92,53)),Z3_OPAQUE(RGB(188,125,70)),Z3_OPAQUE(RGB(170,103,56)),Z3_OPAQUE(RGB(141,84,48)),Z3_OPAQUE(RGB(111,68,41)),Z3_OPAQUE(RGB(88,54,36)),0,0,0,0,0,0,0,0,0,
    0,0,0,Z3_OPAQUE(RGB(93,57,37)),Z3_OPAQUE(RGB(145,88,49)),Z3_OPAQUE(RGB(165,101,56)),Z3_OPAQUE(RGB(132,77,46)),Z3_OPAQUE(RGB(95,58,38)),Z3_OPAQUE(RGB(72,47,34)),Z3_OPAQUE(RGB(147,91,50)),Z3_OPAQUE(RGB(184,119,65)),Z3_OPAQUE(RGB(148,89,50)),Z3_OPAQUE(RGB(109,67,40)),0,0,0,0,0,
    0,0,0,0,Z3_OPAQUE(RGB(86,53,36)),Z3_OPAQUE(RGB(117,71,42)),Z3_OPAQUE(RGB(78,49,34)),Z3_OPAQUE(RGB(122,73,42)),Z3_OPAQUE(RGB(171,105,58)),Z3_OPAQUE(RGB(193,130,71)),Z3_OPAQUE(RGB(163,98,53)),Z3_OPAQUE(RGB(117,69,42)),Z3_OPAQUE(RGB(81,51,35)),0,0,0,0,0,
    0,0,0,0,0,Z3_OPAQUE(RGB(82,51,34)),Z3_OPAQUE(RGB(96,58,37)),Z3_OPAQUE(RGB(153,94,51)),Z3_OPAQUE(RGB(183,116,62)),Z3_OPAQUE(RGB(143,85,46)),Z3_OPAQUE(RGB(102,61,37)),Z3_OPAQUE(RGB(78,49,34)),Z3_OPAQUE(RGB(143,88,49)),Z3_OPAQUE(RGB(114,69,42)),0,0,0,0,
    0,0,0,0,Z3_OPAQUE(RGB(86,54,36)),Z3_OPAQUE(RGB(124,77,45)),Z3_OPAQUE(RGB(170,108,59)),Z3_OPAQUE(RGB(187,125,69)),Z3_OPAQUE(RGB(157,94,51)),Z3_OPAQUE(RGB(106,63,38)),Z3_OPAQUE(RGB(81,50,34)),Z3_OPAQUE(RGB(100,60,38)),Z3_OPAQUE(RGB(155,95,51)),Z3_OPAQUE(RGB(130,77,43)),0,0,0,0,
    0,0,0,0,0,Z3_OPAQUE(RGB(92,56,37)),Z3_OPAQUE(RGB(140,84,47)),Z3_OPAQUE(RGB(159,96,53)),Z3_OPAQUE(RGB(124,74,43)),Z3_OPAQUE(RGB(87,53,36)),0,0,Z3_OPAQUE(RGB(112,68,41)),Z3_OPAQUE(RGB(136,81,45)),0,0,0,0,
    0,0,0,0,0,0,Z3_OPAQUE(RGB(94,57,37)),Z3_OPAQUE(RGB(114,68,41)),Z3_OPAQUE(RGB(85,52,35)),0,0,0,0,Z3_OPAQUE(RGB(91,55,36)),0,0,0,0,
};
static const SceneSprite ArtZ3BrokenTimber = {18, 8, ArtZ3BrokenTimberPixels};
_Static_assert(sizeof(ArtZ3BrokenTimberPixels) / sizeof(Color) == 18 * 8, "ArtZ3BrokenTimber rows must match its size");

static const Color ArtCoalPilePixels[] = {
    0,0,0,0,0,0,Z3_OPAQUE(RGB(67,64,63)),Z3_OPAQUE(RGB(81,77,74)),0,0,0,0,0,0,0,0,
    0,0,0,0,Z3_OPAQUE(RGB(55,53,53)),Z3_OPAQUE(RGB(92,87,82)),Z3_OPAQUE(RGB(111,105,99)),Z3_OPAQUE(RGB(67,64,63)),0,0,0,0,0,0,0,0,
    0,0,0,Z3_OPAQUE(RGB(57,55,54)),Z3_OPAQUE(RGB(86,81,77)),Z3_OPAQUE(RGB(117,109,101)),Z3_OPAQUE(RGB(94,88,82)),Z3_OPAQUE(RGB(60,57,56)),Z3_OPAQUE(RGB(80,75,72)),0,0,0,0,0,0,0,
    0,0,Z3_OPAQUE(RGB(48,47,48)),Z3_OPAQUE(RGB(80,76,72)),Z3_OPAQUE(RGB(99,93,86)),Z3_OPAQUE(RGB(59,56,56)),Z3_OPAQUE(RGB(50,49,50)),Z3_OPAQUE(RGB(102,96,88)),Z3_OPAQUE(RGB(85,80,75)),Z3_OPAQUE(RGB(48,47,48)),0,0,0,0,0,0,
    0,Z3_OPAQUE(RGB(46,45,46)),Z3_OPAQUE(RGB(73,70,68)),Z3_OPAQUE(RGB(88,83,78)),Z3_OPAQUE(RGB(52,50,50)),Z3_OPAQUE(RGB(47,46,47)),Z3_OPAQUE(RGB(73,69,66)),Z3_OPAQUE(RGB(92,86,79)),Z3_OPAQUE(RGB(60,57,56)),Z3_OPAQUE(RGB(43,43,44)),0,0,0,0,0,0,
    0,Z3_OPAQUE(RGB(43,42,43)),Z3_OPAQUE(RGB(57,55,54)),Z3_OPAQUE(RGB(48,47,48)),Z3_OPAQUE(RGB(42,42,43)),Z3_OPAQUE(RGB(43,42,43)),Z3_OPAQUE(RGB(55,52,51)),Z3_OPAQUE(RGB(64,60,58)),Z3_OPAQUE(RGB(47,46,47)),Z3_OPAQUE(RGB(39,39,40)),0,0,0,0,0,0,
    0,0,Z3_OPAQUE(RGB(43,42,43)),Z3_OPAQUE(RGB(41,40,41)),Z3_OPAQUE(RGB(39,39,40)),Z3_OPAQUE(RGB(40,40,41)),Z3_OPAQUE(RGB(45,43,43)),Z3_OPAQUE(RGB(47,46,47)),Z3_OPAQUE(RGB(39,39,40)),0,0,0,0,0,0,0,
    0,0,0,Z3_OPAQUE(RGB(38,38,39)),Z3_OPAQUE(RGB(39,39,40)),Z3_OPAQUE(RGB(40,39,40)),Z3_OPAQUE(RGB(39,39,40)),Z3_OPAQUE(RGB(37,37,38)),0,0,0,0,0,0,0,0,
};
static const SceneSprite ArtCoalPile = {16, 8, ArtCoalPilePixels};
_Static_assert(sizeof(ArtCoalPilePixels) / sizeof(Color) == 16 * 8, "ArtCoalPile rows must match its size");

static const Color ArtBrokenStaffPixels[] = {
    0,0,0,0,0,Z3_OPAQUE(RGB(99,62,39)),Z3_OPAQUE(RGB(151,94,54)),Z3_OPAQUE(RGB(165,103,57)),Z3_OPAQUE(RGB(130,77,45)),0,0,0,0,0,
    0,0,0,0,Z3_OPAQUE(RGB(92,55,36)),Z3_OPAQUE(RGB(146,89,51)),Z3_OPAQUE(RGB(178,112,62)),Z3_OPAQUE(RGB(144,84,47)),Z3_OPAQUE(RGB(81,49,34)),0,0,0,0,0,
    0,0,0,Z3_OPAQUE(RGB(75,46,33)),Z3_OPAQUE(RGB(125,73,42)),Z3_OPAQUE(RGB(152,91,51)),Z3_OPAQUE(RGB(98,58,36)),0,0,0,0,0,0,0,
    0,0,Z3_OPAQUE(RGB(77,48,34)),Z3_OPAQUE(RGB(128,77,45)),Z3_OPAQUE(RGB(161,98,54)),Z3_OPAQUE(RGB(116,68,40)),Z3_OPAQUE(RGB(76,46,33)),0,0,0,0,0,0,0,
    0,Z3_OPAQUE(RGB(75,47,34)),Z3_OPAQUE(RGB(127,75,43)),Z3_OPAQUE(RGB(163,97,52)),Z3_OPAQUE(RGB(131,76,43)),Z3_OPAQUE(RGB(83,50,34)),0,0,0,0,0,0,0,0,
    Z3_OPAQUE(RGB(75,47,34)),Z3_OPAQUE(RGB(125,74,43)),Z3_OPAQUE(RGB(143,84,47)),Z3_OPAQUE(RGB(94,57,37)),Z3_OPAQUE(RGB(73,46,33)),0,0,0,0,0,0,0,0,0,
};
static const SceneSprite ArtBrokenStaff = {14, 6, ArtBrokenStaffPixels};
_Static_assert(sizeof(ArtBrokenStaffPixels) / sizeof(Color) == 14 * 6, "ArtBrokenStaff rows must match its size");

static const Color ArtBurnedTorchPixels[] = {
    0,0,0,0,0,0,0,0,0,0,Z3_OPAQUE(RGB(61,48,39)),0,0,0,0,0,0,0,0,0,
    0,0,0,0,0,0,0,0,0,Z3_OPAQUE(RGB(74,53,38)),Z3_OPAQUE(RGB(54,43,36)),Z3_OPAQUE(RGB(92,65,43)),0,0,0,0,0,0,0,0,
    0,0,0,0,0,0,0,0,Z3_OPAQUE(RGB(101,70,44)),Z3_OPAQUE(RGB(166,108,59)),Z3_OPAQUE(RGB(117,73,44)),Z3_OPAQUE(RGB(82,54,38)),Z3_OPAQUE(RGB(117,79,46)),0,0,0,0,0,0,0,
    0,0,0,0,0,0,0,Z3_OPAQUE(RGB(110,75,47)),Z3_OPAQUE(RGB(165,106,57)),Z3_OPAQUE(RGB(125,78,45)),Z3_OPAQUE(RGB(91,58,38)),Z3_OPAQUE(RGB(137,90,51)),Z3_OPAQUE(RGB(151,100,57)),0,0,0,0,0,0,0,
    0,0,0,0,0,0,Z3_OPAQUE(RGB(113,76,47)),Z3_OPAQUE(RGB(161,104,57)),Z3_OPAQUE(RGB(132,81,46)),Z3_OPAQUE(RGB(104,64,39)),Z3_OPAQUE(RGB(151,97,54)),Z3_OPAQUE(RGB(162,107,59)),Z3_OPAQUE(RGB(116,73,44)),0,0,0,0,0,0,0,
    0,0,0,0,0,Z3_OPAQUE(RGB(106,70,44)),Z3_OPAQUE(RGB(151,96,54)),Z3_OPAQUE(RGB(125,76,43)),Z3_OPAQUE(RGB(98,61,39)),Z3_OPAQUE(RGB(141,89,50)),Z3_OPAQUE(RGB(153,99,56)),Z3_OPAQUE(RGB(108,67,41)),0,0,0,0,0,0,0,0,
    0,0,0,0,Z3_OPAQUE(RGB(96,63,41)),Z3_OPAQUE(RGB(138,87,49)),Z3_OPAQUE(RGB(115,70,41)),Z3_OPAQUE(RGB(88,56,38)),Z3_OPAQUE(RGB(126,78,45)),Z3_OPAQUE(RGB(133,83,47)),Z3_OPAQUE(RGB(92,58,38)),0,0,0,0,0,0,0,0,0,
    0,0,0,Z3_OPAQUE(RGB(84,56,38)),Z3_OPAQUE(RGB(119,75,44)),Z3_OPAQUE(RGB(95,60,38)),Z3_OPAQUE(RGB(77,51,36)),Z3_OPAQUE(RGB(104,65,40)),Z3_OPAQUE(RGB(110,69,41)),Z3_OPAQUE(RGB(78,51,36)),0,0,0,0,0,0,0,0,0,0,
    0,0,Z3_OPAQUE(RGB(72,50,37)),Z3_OPAQUE(RGB(97,63,39)),Z3_OPAQUE(RGB(79,52,36)),Z3_OPAQUE(RGB(67,47,36)),Z3_OPAQUE(RGB(84,55,37)),Z3_OPAQUE(RGB(88,57,38)),Z3_OPAQUE(RGB(66,46,35)),0,0,0,0,0,0,0,0,0,0,0,
    0,0,0,Z3_OPAQUE(RGB(67,47,35)),Z3_OPAQUE(RGB(77,52,36)),Z3_OPAQUE(RGB(66,47,35)),Z3_OPAQUE(RGB(61,44,34)),Z3_OPAQUE(RGB(68,48,35)),Z3_OPAQUE(RGB(71,50,36)),Z3_OPAQUE(RGB(59,43,33)),0,0,0,0,0,0,0,0,0,0,
};
static const SceneSprite ArtBurnedTorch = {20, 10, ArtBurnedTorchPixels};
_Static_assert(sizeof(ArtBurnedTorchPixels) / sizeof(Color) == 20 * 10, "ArtBurnedTorch rows must match its size");

static const Color ArtLunchPixels[] = {
    0,0,Z3_OPAQUE(RGB(119,75,46)),Z3_OPAQUE(RGB(153,99,61)),Z3_OPAQUE(RGB(166,111,71)),Z3_OPAQUE(RGB(139,88,52)),0,0,0,0,0,0,
    0,Z3_OPAQUE(RGB(112,69,43)),Z3_OPAQUE(RGB(166,108,66)),Z3_OPAQUE(RGB(183,124,76)),Z3_OPAQUE(RGB(159,98,56)),Z3_OPAQUE(RGB(118,72,43)),Z3_OPAQUE(RGB(97,59,38)),0,0,0,0,0,
    Z3_OPAQUE(RGB(104,64,41)),Z3_OPAQUE(RGB(154,96,58)),Z3_OPAQUE(RGB(175,116,71)),Z3_OPAQUE(RGB(149,91,54)),Z3_OPAQUE(RGB(115,69,43)),Z3_OPAQUE(RGB(141,88,53)),Z3_OPAQUE(RGB(155,98,59)),Z3_OPAQUE(RGB(110,67,42)),0,0,0,0,
    Z3_OPAQUE(RGB(95,58,38)),Z3_OPAQUE(RGB(136,83,50)),Z3_OPAQUE(RGB(158,99,60)),Z3_OPAQUE(RGB(137,82,49)),Z3_OPAQUE(RGB(102,62,40)),Z3_OPAQUE(RGB(126,76,47)),Z3_OPAQUE(RGB(143,88,53)),Z3_OPAQUE(RGB(98,60,39)),0,0,0,0,
    0,Z3_OPAQUE(RGB(83,52,37)),Z3_OPAQUE(RGB(122,75,46)),Z3_OPAQUE(RGB(139,85,51)),Z3_OPAQUE(RGB(106,65,41)),Z3_OPAQUE(RGB(91,56,38)),Z3_OPAQUE(RGB(108,66,41)),Z3_OPAQUE(RGB(91,56,38)),0,0,0,0,
};
static const SceneSprite ArtLunch = {12, 5, ArtLunchPixels};
_Static_assert(sizeof(ArtLunchPixels) / sizeof(Color) == 12 * 5, "ArtLunch rows must match its size");

static const Color ArtOilLampPixels[] = {
    0,0,0,0,0,0,0,0,0,Z3_OPAQUE(RGB(146,96,47)),0,0,0,0,0,0,
    0,0,0,0,0,0,0,0,Z3_OPAQUE(RGB(118,76,40)),Z3_OPAQUE(RGB(190,134,66)),Z3_OPAQUE(RGB(126,80,42)),0,0,0,0,0,
    0,0,0,0,0,0,0,Z3_OPAQUE(RGB(121,79,42)),Z3_OPAQUE(RGB(202,149,75)),Z3_OPAQUE(RGB(181,119,57)),Z3_OPAQUE(RGB(119,74,40)),Z3_OPAQUE(RGB(110,73,44)),0,0,0,0,
    0,0,Z3_OPAQUE(RGB(93,63,39)),Z3_OPAQUE(RGB(144,94,49)),Z3_OPAQUE(RGB(197,138,66)),Z3_OPAQUE(RGB(178,115,53)),Z3_OPAQUE(RGB(115,73,39)),Z3_OPAQUE(RGB(92,61,39)),0,0,Z3_OPAQUE(RGB(125,82,43)),0,0,0,0,0,
    0,Z3_OPAQUE(RGB(91,61,39)),Z3_OPAQUE(RGB(152,101,54)),Z3_OPAQUE(RGB(187,126,62)),Z3_OPAQUE(RGB(142,87,42)),Z3_OPAQUE(RGB(104,66,39)),Z3_OPAQUE(RGB(119,79,44)),Z3_OPAQUE(RGB(88,59,39)),0,Z3_OPAQUE(RGB(125,82,43)),0,0,0,0,0,0,
    Z3_OPAQUE(RGB(91,61,40)),Z3_OPAQUE(RGB(158,108,58)),Z3_OPAQUE(RGB(173,116,56)),Z3_OPAQUE(RGB(118,73,39)),Z3_OPAQUE(RGB(91,60,39)),Z3_OPAQUE(RGB(106,70,42)),Z3_OPAQUE(RGB(91,61,40)),Z3_OPAQUE(RGB(125,82,43)),0,Z3_OPAQUE(RGB(125,82,43)),0,0,0,0,0,0,
    0,Z3_OPAQUE(RGB(80,54,38)),Z3_OPAQUE(RGB(129,86,47)),Z3_OPAQUE(RGB(143,93,46)),Z3_OPAQUE(RGB(103,66,39)),Z3_OPAQUE(RGB(88,59,39)),Z3_OPAQUE(RGB(99,67,41)),Z3_OPAQUE(RGB(78,53,38)),0,Z3_OPAQUE(RGB(113,74,40)),0,0,0,0,0,0,
    0,0,Z3_OPAQUE(RGB(79,54,39)),Z3_OPAQUE(RGB(105,71,42)),Z3_OPAQUE(RGB(87,59,39)),Z3_OPAQUE(RGB(78,54,39)),Z3_OPAQUE(RGB(82,57,40)),0,0,0,0,0,0,0,0,0,
};
static const SceneSprite ArtOilLamp = {16, 8, ArtOilLampPixels};
_Static_assert(sizeof(ArtOilLampPixels) / sizeof(Color) == 16 * 8, "ArtOilLamp rows must match its size");

#undef Z3_OPAQUE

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

typedef struct {
    uint8_t x, y;
} ScenePoint;

static void scene_segment(ScenePoint a, ScenePoint b, Color color);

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

static const SceneSprite *encounter_pose(const Encounter *figure, unsigned room) {
    switch (figure->icon) {
        case TROLL: {
            if (zork1_villain_unconscious(figure->object)) return &ArtTrollDown;
            if (z_parent(ZORK1_BLOODY_AXE) != figure->object) return &ArtTrollUnarmed;
            break;
        }
        case CYCLOPS:
            if (z_global(ZORK1_CYCLOPS_PASSABLE)) return &ArtCyclopsAsleep;
            break;
        case BAT:
            if (room == ZORK1_BAT_ROOM) return &ArtBatHanging;
            break;
        case DRAGON:
            if (room == ZORK2_DRAGON_ROOM)
                return z_global(ZORK2_DRAGON_ANGER) >= 2 ? &ArtDragonStanding : &ArtDragonResting;
            break;
        case PRINCESS:
            // Release 63 sets this flag when the princess comes out of her trance.
            if (room == ZORK2_DRAGONS_LAIR && !z_global(ZORK2_PRINCESS_AWAKE)) return &ArtPrincessSeated;
            break;
        case CERBERUS:
            if (z_parent(ZORK2_DOG_COLLAR) == ZORK2_CERBERUS) return &ArtCerberusFriendlyEncounter;
            break;
        case UNICORN:
            if (room == ZORK2_GAZEBO_16) return &ArtUnicornGarden;
            break;
        case OLD_MAN:
            if (!z_global(ZORK3_OLD_MAN_AWAKE)) return &ArtOldManAsleep;
            break;
        case HOODED:
            if (story_figure_defenseless()) return &ArtHoodedKneeling;
            break;
        default: break;
    }
    return figure->art;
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

typedef struct {
    uint8_t chapter, room, object, x, y, width, height;
} RoomAnchor;

static const RoomAnchor anchors[] = {
    {0, ZORK1_DOME_ROOM, ZORK1_WOODEN_RAILING, 25, 48, 185, 15},
    {0, ZORK1_LADDER_TOP, ZORK1_MINE_LADDER, 163, 45, 47, 43},
    {0, ZORK1_LADDER_TOP, ZORK1_STAIRS, 10, 18, 57, 50},
    {0, ZORK1_TORCH_ROOM, ZORK1_PEDESTAL, 87, 57, 73, 22},
    {0, ZORK1_CELLAR, ZORK1_TRAP_DOOR, 90, 15, 61, 15}, // Ceiling hatch, seen from below.
    {0, ZORK1_GAS_ROOM, ZORK1_STAIRS, 7, 23, 57, 47},
    {0, ZORK1_MIRROR_NORTH, ZORK1_MIRROR_183, 39, 22, 159, 40},
    {0, ZORK1_MIRROR_NORTH, ZORK1_MIRROR_234, 39, 22, 159, 40},
    {0, ZORK1_LADDER_BOTTOM, ZORK1_MINE_LADDER, 164, 17, 24, 65},
    {0, ZORK1_MACHINE_ROOM, ZORK1_SWITCH, 198, 40, 8, 9},
    {0, ZORK1_LIVING_ROOM, ZORK1_WOODEN_DOOR, 7, 17, 34, 43},
    {0, ZORK1_BEHIND_HOUSE, ZORK1_KITCHEN_WINDOW, 80, 15, 53, 61}, // Rear kitchen window frame, open or closed.
    {0, ZORK1_CHASM, ZORK1_CRACK, 207, 35, 25, 23},
    {0, ZORK1_MIRROR_SOUTH, ZORK1_MIRROR_234, 39, 22, 159, 40},
    {0, ZORK1_MIRROR_SOUTH, ZORK1_MIRROR_183, 39, 22, 159, 40},
    {0, ZORK1_RESERVOIR_SOUTH, ZORK1_WATER_6, 8, 51, 224, 20},
    {0, ZORK1_ALTAR, ZORK1_TEMPLE_ALTAR, 74, 64, 91, 17},
    {0, ZORK1_SHAFT_ROOM, ZORK1_BASKET_203, 60, 27, 54, 47},
    {0, ZORK1_DRAFTY_ROOM, ZORK1_BASKET_203, 94, 48, 49, 31},
    {1, ZORK2_RIDDLE_ROOM, ZORK2_RIDDLE_DOOR, 90, 29, 118, 59},
    {1, ZORK2_MACHINE_ROOM, ZORK2_ROUND_BUTTON, 202, 26, 8, 10},
    {1, ZORK2_MACHINE_ROOM, ZORK2_TRIANGULAR_BUTTON, 211, 26, 8, 10},
    {1, ZORK2_MACHINE_ROOM, ZORK2_SQUARE_BUTTON, 220, 26, 8, 10},
    {1, ZORK2_TROPHY_ROOM, ZORK2_TROPHY_CABINET, 174, 18, 50, 55},
    {1, ZORK2_TROPHY_ROOM, ZORK2_WARNING_LABEL, 161, 54, 11, 7},
    {1, ZORK2_TROPHY_ROOM, ZORK2_DEGREE, 71, 20, 31, 23},
    {1, ZORK2_TROPHY_ROOM, ZORK2_USED_WANDS, 70, 43, 36, 20},
    {1, ZORK2_TROPHY_ROOM, ZORK2_SMALL_BOTTLES, 112, 47, 39, 15},
    {1, ZORK2_TROPHY_ROOM, ZORK2_NICKED_SWORDS, 113, 25, 40, 15},
    {1, ZORK2_WEST_VIEWING_ROOM, ZORK2_NORTH_WALL_50, 23, 27, 91, 24},
    {1, ZORK2_WEST_VIEWING_ROOM, ZORK2_EAST_WALL_145, 150, 15, 90, 50}, // east wall
    {1, ZORK2_WEST_VIEWING_ROOM, ZORK2_WEST_WALL_211, 0, 15, 25, 50},   // west wall edge
    {1, ZORK2_STAIRWAY_240, ZORK2_STAIRWAY, 168, 53, 68, 37},
    {2, ZORK3_PARAPET, ZORK3_LARGE_BUTTON, 110, 65, 24, 10},
    {2, ZORK3_JEWEL_PRESENT, ZORK3_STEEL_CAGE, 70, 24, 100, 46},
    {2, ZORK3_FLATHEAD_OCEAN_181, ZORK3_VIKING_SHIP, 26, 32, 45, 31},
    {2, ZORK3_GUARDIANS_HALL, ZORK3_GUARDIANS, 25, 23, 190, 59},
    {2, ZORK3_GUARDIANS_SOUTH, ZORK3_GUARDIANS, 50, 27, 141, 39},
    {2, ZORK3_GUARDIANS_NORTH, ZORK3_GUARDIANS, 46, 28, 149, 44},
    {2, ZORK3_NARROW_GUARDIANS_EAST, ZORK3_GUARDIANS, 70, 20, 99, 47},
    {2, ZORK3_NARROW_GUARDIANS_WEST, ZORK3_GUARDIANS, 70, 20, 99, 47},
    {2, ZORK3_NARROW_STATUES_EAST, ZORK3_GUARDIANS, 103, 34, 34, 22},
    {2, ZORK3_NARROW_STATUES_WEST, ZORK3_GUARDIANS, 103, 34, 34, 22},
    {2, ZORK3_PUZZLE_ENTRANCE, ZORK3_STAIRS, 85, 15, 70, 26},
    {2, ZORK3_NARROW_GUARDIANS_EAST, ZORK3_MIRROR, 145, 15, 82, 52},
    {2, ZORK3_NARROW_GUARDIANS_EAST, ZORK3_PANEL_29, 145, 15, 82, 52},
    {2, ZORK3_NARROW_GUARDIANS_WEST, ZORK3_MIRROR, 13, 15, 82, 52},
    {2, ZORK3_NARROW_GUARDIANS_WEST, ZORK3_PANEL_29, 13, 15, 82, 52},
    {2, ZORK3_NARROW_STATUES_EAST, ZORK3_MIRROR, 145, 15, 82, 52},
    {2, ZORK3_NARROW_STATUES_EAST, ZORK3_PANEL_29, 145, 15, 82, 52},
    {2, ZORK3_NARROW_STATUES_WEST, ZORK3_MIRROR, 13, 15, 82, 52},
    {2, ZORK3_NARROW_STATUES_WEST, ZORK3_PANEL_29, 13, 15, 82, 52},
    {2, ZORK3_NARROW_ROOM_8, ZORK3_MIRROR, 145, 15, 82, 52}, {2, ZORK3_NARROW_ROOM_8, ZORK3_PANEL_29, 145, 15, 82, 52},
    {2, ZORK3_NARROW_ROOM_51, ZORK3_MIRROR, 13, 15, 82, 52}, {2, ZORK3_NARROW_ROOM_51, ZORK3_PANEL_29, 13, 15, 82, 52},
    {2, ZORK3_NARROW_ROOM_100, ZORK3_MIRROR, 145, 15, 82, 52}, {2, ZORK3_NARROW_ROOM_100, ZORK3_PANEL_29, 145, 15, 82, 52},
    {2, ZORK3_NARROW_ROOM_178, ZORK3_MIRROR, 145, 15, 82, 52}, {2, ZORK3_NARROW_ROOM_178, ZORK3_PANEL_29, 145, 15, 82, 52},
    {2, ZORK3_NARROW_ROOM_119, ZORK3_MIRROR, 145, 15, 82, 52}, {2, ZORK3_NARROW_ROOM_119, ZORK3_PANEL_29, 145, 15, 82, 52},
    {2, ZORK3_NARROW_ROOM_221, ZORK3_MIRROR, 13, 15, 82, 52}, {2, ZORK3_NARROW_ROOM_221, ZORK3_PANEL_29, 13, 15, 82, 52},
    {2, ZORK3_DUNGEON_ENTRANCE, ZORK3_DUNGEON_DOOR, 46, 24, 68, 52},
    {2, ZORK3_SCENIC_VISTA, ZORK3_VIEWING_TABLE, 19, 51, 49, 37},
    {2, ZORK3_SCENIC_VISTA, ZORK3_INDICATOR, 28, 26, 22, 18},
    {2, ZORK3_BUTTON_ROOM, ZORK3_RED_BUTTON, 171, 45, 12, 12},
    {2, ZORK3_PARAPET, ZORK3_SUNDIAL, 68, 44, 130, 43},
    {2, ZORK3_NORTH_CORRIDOR, ZORK3_CELL_DOOR, 42, 20, 36, 44},
    {2, ZORK3_NORTH_CORRIDOR, ZORK3_PARAPET_206, 84, 42, 108, 12},
    {2, ZORK3_NORTH_CORRIDOR, ZORK3_FLAMING_PIT, 84, 17, 108, 29},
    {2, ZORK3_PUZZLE_ENTRANCE_ALT, ZORK3_HOLE, 60, 50, 100, 41},
    {2, ZORK3_PUZZLE_ENTRANCE_ALT, ZORK3_STAIRS, 85, 15, 70, 26},
    {2, ZORK3_PRISON_CELL_ALT, ZORK3_CELL_DOOR_ALT, 193, 15, 38, 52},
    // Zork III room 113: the shallow channel and the compass rose around its hole.
    {2, ZORK3_HALLWAY_113, ZORK3_COMPASS_ROSE, 92, 75, 55, 15},
    {2, ZORK3_HALLWAY_113, ZORK3_STONE_CHANNEL, 118, 48, 6, 22},
    // The other guardian hallways show the same floor features. 44/224 use the
    // long guardian-hallway art; 54 uses the mirror-hall view.
    {2, ZORK3_GUARDIANS_HALL, ZORK3_COMPASS_ROSE, 70, 72, 104, 19},
    {2, ZORK3_GUARDIANS_HALL, ZORK3_STONE_CHANNEL, 118, 48, 6, 22},
    {2, ZORK3_GUARDIANS_SOUTH, ZORK3_COMPASS_ROSE, 92, 76, 55, 15},
    {2, ZORK3_GUARDIANS_SOUTH, ZORK3_STONE_CHANNEL, 117, 66, 6, 11},
    {2, ZORK3_GUARDIANS_NORTH, ZORK3_COMPASS_ROSE, 70, 72, 104, 19},
    {2, ZORK3_GUARDIANS_NORTH, ZORK3_STONE_CHANNEL, 118, 48, 6, 22},
    {2, ZORK3_PRISON_CELL_ALT, ZORK3_BRONZE_DOOR, 108, 15, 42, 39},
    {2, ZORK3_LADDER_TOP, ZORK3_WOODEN_LADDER, 158, 59, 37, 31},
    {2, ZORK3_LADDER_TOP, ZORK3_STAIRS, 5, 19, 66, 59},
    {2, ZORK3_LADDER_BOTTOM, ZORK3_WOODEN_LADDER, 137, 23, 39, 63},
    {2, ZORK3_SIDE_ROOM, ZORK3_STEEL_DOOR, 179, 23, 39, 57},
    {2, ZORK3_SIDE_ROOM, ZORK3_STAIRS, 49, 35, 65, 52},
    {2, ZORK3_SIDE_ROOM_ALT, ZORK3_STEEL_DOOR, 179, 23, 39, 57},
    {2, ZORK3_SIDE_ROOM_ALT, ZORK3_STAIRS, 49, 35, 65, 52},

    // Selectable scenery drawn directly into the Zork III backgrounds.
    {2, ZORK3_BEAM_ROOM, ZORK3_RED_BEAM_OF_LIGHT, 101, 57, 38, 2},
    {2, ZORK3_UNDERWATER, ZORK3_FISH, 126, 75, 12, 8},
    {2, ZORK3_UNDERWATER, ZORK3_SAND, 9, 62, 222, 27},
    {2, ZORK3_UNDERWATER, ZORK3_PLANTS_AND_ALGAE, 5, 48, 230, 35},
    {2, ZORK3_UNDERWATER, ZORK3_LAKE_223, 10, 35, 220, 38},
    {2, ZORK3_MUSEUM_ENTRANCE, ZORK3_ROBOT, 183, 47, 27, 30},
    {2, ZORK3_MUSEUM_ENTRANCE, ZORK3_WOODEN_DOOR_82, 88, 22, 62, 43},
    {2, ZORK3_MUSEUM_ENTRANCE, ZORK3_IRON_DOOR, 28, 23, 29, 42},
    {2, ZORK3_MUSEUM_ENTRANCE, ZORK3_STONE_DOOR, 195, 23, 27, 41},
    {2, ZORK3_PARAPET, ZORK3_FLAMING_PIT, 8, 27, 224, 29},
    {2, ZORK3_PARAPET, ZORK3_PARAPET_206, 4, 65, 232, 20},
    {2, ZORK3_PRISON_CELL, ZORK3_BRONZE_DOOR, 108, 15, 42, 39},
    {2, ZORK3_BUTTON_ROOM, ZORK3_STAIRS, 84, 57, 72, 27},
    {2, ZORK3_JEWEL_PRESENT, ZORK3_MACHINE_SEAT, 112, 59, 26, 16},
    {2, ZORK3_JEWEL_PRESENT, ZORK3_BRONZE_PLAQUE, 100, 24, 26, 15},
    {2, ZORK3_DUNGEON_ENTRANCE, ZORK3_WOODEN_WALL, 8, 34, 57, 44},
    {2, ZORK3_DUNGEON_ENTRANCE, ZORK3_PANEL_147, 71, 42, 18, 19},
    {2, ZORK3_CRYSTAL_GROTTO, ZORK3_ROCK_STRUCTURE, 10, 30, 67, 46},
    {2, ZORK3_CRYSTAL_GROTTO, ZORK3_MOSS_AND_LICHEN, 140, 51, 34, 19},
    {2, ZORK3_DAMP_PASSAGE, ZORK3_RUBBLE, 80, 24, 69, 39},
    {2, ZORK3_DAMP_PASSAGE, ZORK3_CHANNEL, 66, 52, 108, 23},
    {2, ZORK3_DAMP_PASSAGE, ZORK3_MOSS_AND_LICHEN, 72, 64, 96, 18},
    {2, ZORK3_CLIFF_TOP, ZORK3_RUBBLE, 149, 38, 35, 18}, // broken masonry around the misty opening
    {2, ZORK3_CLIFF_TOP, ZORK3_TREE, 17, 15, 74, 44}, // rope-bearing tree, from visible branches to roots
    {2, ZORK3_CLIFF_TOP, ZORK3_STONE_WALL, 86, 32, 125, 21}, // wall across the back of the clearing
    {2, ZORK3_CLIFF_TOP, ZORK3_CLIFF_220, 22, 54, 56, 36}, // precipice and exposed rock face on the left
    {2, ZORK3_BARREN_AREA, ZORK3_RUBBLE, 51, 41, 50, 20}, // broken masonry at the foot of the wall
    {2, ZORK3_BARREN_AREA, ZORK3_STONE_WALL, 82, 15, 156, 49},
    {2, ZORK3_LAKE, ZORK3_STAIRS, 183, 57, 43, 31},
    {2, ZORK3_LAKE, ZORK3_LAKE_223, 9, 45, 206, 35},
    // Mark the projecting shelf edge above the path instead of a patch of wall.
    {2, ZORK3_CLIFF_BASE, ZORK3_LEDGE, 11, 17, 171, 27},
    {2, ZORK3_TECHNOLOGY_947, ZORK3_PLAQUE, 5, 37, 15, 15},
    {2, ZORK3_TECHNOLOGY_PRESENT, ZORK3_PLAQUE, 2, 36, 17, 17},
    {2, ZORK3_HAIRPIN_LOOP, ZORK3_RUBBLE, 8, 25, 49, 33},
    {2, ZORK3_ROYAL_HALL, ZORK3_ROYAL_SEAL, 175, 20, 42, 36},
    {2, ZORK3_LAND_OF_SHADOW_69, ZORK3_RUBBLE, 94, 46, 62, 31},
    {2, ZORK3_LAND_OF_SHADOW_69, ZORK3_STONE_WALL, 5, 20, 230, 54},
    {2, ZORK3_WEST_SHORE, ZORK3_REEDS, 146, 66, 34, 21},
    {2, ZORK3_WEST_SHORE, ZORK3_LAKE_223, 106, 45, 126, 32},
    {2, ZORK3_NARROW_GUARDIANS_EAST, ZORK3_PANEL_147, 13, 30, 55, 38},
    {2, ZORK3_NARROW_GUARDIANS_WEST, ZORK3_DUNGEON_DOOR, 13, 30, 55, 38},
    {2, ZORK3_ENGRAVINGS_ROOM, ZORK3_RUNES, 41, 23, 62, 32},
    {2, ZORK3_ENGRAVINGS_ROOM, ZORK3_STAIRS, 103, 36, 34, 44},
    {2, ZORK3_ENGRAVINGS_ROOM, ZORK3_ENGRAVINGS_SECRET_DOOR, 178, 31, 32, 43},
    {2, ZORK3_NARROW_CORRIDOR, ZORK3_DUNGEON_DOOR, 102, 16, 36, 52},
    {2, ZORK3_HIGH_ARCH, ZORK3_CHANNEL, 151, 23, 89, 67}, // channel curving along the right
    {2, ZORK3_HIGH_ARCH, ZORK3_AQUEDUCT_156, 24, 15, 124, 75}, // arcades and piers
    {2, ZORK3_AQUEDUCT, ZORK3_CHANNEL, 17, 61, 206, 27},
    {2, ZORK3_AQUEDUCT, ZORK3_AQUEDUCT_156, 64, 31, 111, 40},
    {2, ZORK3_AQUEDUCT, ZORK3_MOSS_AND_LICHEN, 8, 32, 224, 30},
    {2, ZORK3_AQUEDUCT_VIEW, ZORK3_STAIRS, 5, 25, 48, 43},
    {2, ZORK3_WATER_SLIDE, ZORK3_CHANNEL, 76, 27, 147, 61}, // descending channel floor
    {2, ZORK3_WATER_SLIDE, ZORK3_AQUEDUCT_156, 73, 17, 156, 72}, // channel and masonry walls
    {2, ZORK3_WATER_SLIDE, ZORK3_MOSS_AND_LICHEN, 81, 73, 45, 16}, // moss in the lower trough by the rocky hole
    {2, ZORK3_CLIFF_LEDGE, ZORK3_RUBBLE, 9, 46, 111, 27}, // loose rocks along the back of the ledge
    {2, ZORK3_CLIFF_LEDGE, ZORK3_LEDGE, 3, 72, 214, 18}, // foreground shelf underfoot
    {2, ZORK3_CLIFF_LEDGE, ZORK3_CLIFF_220, 156, 28, 82, 44}, // upper shelf and exposed cliff face below
    {2, ZORK3_ENDLESS_STAIR, ZORK3_STAIRS, 50, 40, 120, 48},
    {2, ZORK3_SOUTH_SHORE, ZORK3_STAIRS, 6, 36, 76, 51},
    {2, ZORK3_NARROW_CORRIDOR, ZORK3_PANEL_147, 112, 26, 16, 12}, // barred panel in the wooden door
    {2, ZORK3_HALLWAY_169, ZORK3_PANEL_29, 165, 25, 28, 42},
    {2, ZORK3_HALLWAY_169, ZORK3_WOODEN_WALL, 165, 25, 28, 42},
    {2, ZORK3_HALLWAY_169, ZORK3_COMPASS_ROSE, 92, 76, 55, 15},
    {2, ZORK3_HALLWAY_169, ZORK3_MIRROR, 165, 25, 28, 42},
    {2, ZORK3_HALLWAY_169, ZORK3_STONE_CHANNEL, 117, 66, 6, 11},
    // Jewel Room (947): the cage, its plaque, and the pedestal.
    {2, ZORK3_JEWEL_947, ZORK3_STEEL_CAGE, 52, 15, 114, 75},
    {2, ZORK3_JEWEL_947, ZORK3_BRONZE_PLAQUE, 101, 23, 24, 14},
    {2, ZORK3_JEWEL_947, ZORK3_PEDESTAL, 89, 69, 36, 21},
    {2, ZORK3_JEWEL_PRESENT, ZORK3_PEDESTAL, 89, 69, 36, 21},
    // Land of Shadow clifftop: the ruined north wall and the rubble crossing.
    {2, ZORK3_LAND_OF_SHADOW_170, ZORK3_STONE_WALL, 119, 29, 65, 16},
    {2, ZORK3_LAND_OF_SHADOW_170, ZORK3_RUBBLE, 182, 36, 45, 18}, // rubble at the inland end of the wall
    // Museum Entrance: west iron door, open north wooden door, east stone door.
    {2, ZORK3_MUSEUM_ENTRANCE_ALT, ZORK3_IRON_DOOR, 28, 23, 29, 42},
    {2, ZORK3_MUSEUM_ENTRANCE_ALT, ZORK3_WOODEN_DOOR_82, 85, 15, 65, 50},
    {2, ZORK3_MUSEUM_ENTRANCE_ALT, ZORK3_STONE_DOOR, 195, 23, 27, 41},
    // Technology Museum: grey machine, black machine, open wooden door.
    {2, ZORK3_TECHNOLOGY_947, ZORK3_GREY_MACHINE, 28, 34, 37, 32},
    {2, ZORK3_TECHNOLOGY_947, ZORK3_BLACK_MACHINE, 174, 37, 47, 30},
    {2, ZORK3_TECHNOLOGY_947, ZORK3_WOODEN_DOOR_82, 85, 26, 69, 37},
    // Aqueduct View: the aqueduct arches across the east side.
    {2, ZORK3_AQUEDUCT_VIEW, ZORK3_AQUEDUCT_156, 115, 15, 125, 70},
    {2, ZORK3_JEWEL_PAST, ZORK3_PEDESTAL, 104, 60, 31, 13},
    {2, ZORK3_JEWEL_PAST, ZORK3_ROBOT, 164, 54, 35, 26},
    {2, ZORK3_SOUTH_CORRIDOR, ZORK3_BRONZE_DOOR, 91, 28, 58, 33},
    {2, ZORK3_SOUTH_SHORE, ZORK3_LAKE_223, 128, 32, 109, 44},
    {2, ZORK3_LAKE, ZORK3_FISH, 119, 63, 25, 12},
    {2, ZORK3_MINE_DEAD_END, ZORK3_LADDER, 119, 50, 22, 20},

    // Zork I canyon, waterfall, and rainbow landmarks.
    {0, ZORK1_CANYON_VIEW, ZORK1_CLIFF, 100, 25, 135, 33},
    {0, ZORK1_CANYON_VIEW, ZORK1_WATER_6, 16, 25, 220, 49},
    {0, ZORK1_CANYON_VIEW, ZORK1_RIVER, 150, 60, 68, 28},
    {0, ZORK1_CANYON_VIEW, ZORK1_RAINBOW_59, 68, 55, 45, 20},
    {0, ZORK1_ROCKY_LEDGE, ZORK1_CLIFF, 19, 49, 117, 29},
    {0, ZORK1_ROCKY_LEDGE, ZORK1_WATER_6, 16, 26, 220, 48},
    {0, ZORK1_ROCKY_LEDGE, ZORK1_RIVER, 122, 66, 72, 22},
    {0, ZORK1_CANYON_BOTTOM, ZORK1_WATER_6, 2, 62, 105, 26},
    {0, ZORK1_CANYON_BOTTOM, ZORK1_CLIFF, 16, 20, 220, 49},
    {0, ZORK1_CANYON_BOTTOM, ZORK1_RIVER, 2, 62, 105, 26},
    {0, ZORK1_RAINBOW_END, ZORK1_WATER_6, 151, 64, 87, 25},
    {0, ZORK1_RAINBOW_END, ZORK1_RAINBOW_59, 95, 28, 110, 45},
    {0, ZORK1_RAINBOW_END, ZORK1_RIVER, 151, 64, 87, 25},
    {0, ZORK1_FALLS, ZORK1_RAINBOW_59, 16, 26, 220, 52},
    {0, ZORK1_FALLS, ZORK1_RIVER, 108, 63, 59, 26},
    {0, ZORK1_RAINBOW, ZORK1_RAINBOW_59, 48, 64, 186, 25},
    {0, ZORK1_DAM_BASE, ZORK1_WATER_6, 20, 67, 200, 20}, {0, ZORK1_DAM_BASE, ZORK1_RIVER, 20, 67, 200, 20},
    {0, ZORK1_FRIGID_RIVER_53, ZORK1_WATER_6, 2, 56, 236, 12}, {0, ZORK1_FRIGID_RIVER_53, ZORK1_RIVER, 2, 56, 236, 12},
    {0, ZORK1_STREAM_VIEW, ZORK1_WATER_6, 2, 46, 161, 40},
    {0, ZORK1_STREAM, ZORK1_WATER_6, 2, 45, 170, 22},
    {0, ZORK1_FRIGID_RIVER_37, ZORK1_WATER_6, 20, 65, 200, 22}, {0, ZORK1_FRIGID_RIVER_37, ZORK1_RIVER, 20, 65, 200, 22},
    {0, ZORK1_FRIGID_RIVER_174, ZORK1_WATER_6, 20, 65, 200, 22}, {0, ZORK1_FRIGID_RIVER_174, ZORK1_RIVER, 20, 65, 200, 22},
    {0, ZORK1_FRIGID_RIVER_45, ZORK1_WATER_6, 20, 65, 200, 22}, {0, ZORK1_FRIGID_RIVER_45, ZORK1_RIVER, 20, 65, 200, 22},
    {0, ZORK1_FRIGID_RIVER_182, ZORK1_WATER_6, 20, 65, 200, 22}, {0, ZORK1_FRIGID_RIVER_182, ZORK1_RIVER, 20, 65, 200, 22},
    {0, ZORK1_SANDY_BEACH, ZORK1_WATER_6, 2, 44, 100, 22}, {0, ZORK1_SANDY_BEACH, ZORK1_RIVER, 2, 44, 100, 22},
    {0, ZORK1_SHORE, ZORK1_WATER_6, 2, 48, 139, 41}, {0, ZORK1_SHORE, ZORK1_RIVER, 2, 48, 139, 41},
    {0, ZORK1_FALLS, ZORK1_WATER_6, 108, 63, 59, 26},

    // Zork II bridge and stream landmarks.
    {1, ZORK2_NARROW_TUNNEL, ZORK2_BRIDGE, 76, 48, 108, 20},
    {1, ZORK2_NARROW_TUNNEL, ZORK2_CHASM, 10, 38, 220, 42},
    {1, ZORK2_NARROW_TUNNEL, ZORK2_STREAM, 20, 66, 200, 17},
    {1, ZORK2_NARROW_TUNNEL, ZORK2_MOSSES, 28, 15, 184, 19},
    {1, ZORK2_FOOT_BRIDGE, ZORK2_BRIDGE, 84, 47, 83, 18},
    {1, ZORK2_FOOT_BRIDGE, ZORK2_CHASM, 8, 37, 224, 40},
    {1, ZORK2_GREAT_CAVERN, ZORK2_MOSSES, 8, 17, 224, 59},
    {1, ZORK2_SHALLOW_FORD, ZORK2_WATER_5, 19, 71, 186, 17},
    // In each mist room the player is inside the crystal sphere. Frame its
    // curved shell around the scene rather than an absent loose sphere sprite.
    {1, ZORK2_ROOM_OF_RED_MIST, ZORK2_SPHERE, 4, 18, 232, 72},
    {1, ZORK2_ROOM_OF_BLUE_MIST, ZORK2_SPHERE, 4, 18, 232, 72},
    {1, ZORK2_ROOM_OF_WHITE_MIST, ZORK2_SPHERE, 4, 18, 232, 72},

    // Zork III lake-side stair and water surface.
    {2, ZORK3_LAKE_SHORE, ZORK3_LAKE_223, 62, 33, 127, 50},
    {2, ZORK3_LAKE_SHORE, ZORK3_STAIRS, 168, 45, 72, 46},

    // The room inside the mirror has several small, individually selectable props.
    {2, ZORK3_MIRROR_INTERIOR, ZORK3_SHORT_POLE, 18, 40, 14, 18},
    {2, ZORK3_MIRROR_INTERIOR, ZORK3_MAHOGANY_PANEL, 10, 22, 48, 58},
    {2, ZORK3_MIRROR_INTERIOR, ZORK3_WHITE_PANEL, 3, 17, 10, 68},
    {2, ZORK3_MIRROR_INTERIOR, ZORK3_PINE_PANEL, 184, 22, 52, 58},
    {2, ZORK3_MIRROR_INTERIOR, ZORK3_BLACK_PANEL, 121, 27, 58, 42},
    {2, ZORK3_MIRROR_INTERIOR, ZORK3_COMPASS_ROSE, 70, 74, 94, 17},
    {2, ZORK3_MIRROR_INTERIOR, ZORK3_STONE_CHANNEL, 113, 78, 14, 12}, // floor channel below the compass depression
    {2, ZORK3_MIRROR_INTERIOR, ZORK3_COMPASS_ARROW, 113, 70, 14, 14},
    {2, ZORK3_MIRROR_INTERIOR, ZORK3_WOODEN_BAR, 20, 50, 200, 9},
    {2, ZORK3_MIRROR_INTERIOR, ZORK3_T_BAR, 106, 72, 28, 11},
    {2, ZORK3_MIRROR_INTERIOR, ZORK3_LONG_POLE, 114, 17, 12, 62},
    {2, ZORK3_MIRROR_INTERIOR, ZORK3_RED_PANEL, 58, 27, 61, 42},
    {2, ZORK3_MIRROR_INTERIOR, ZORK3_YELLOW_PANEL, 228, 17, 10, 68},
    {2, ZORK3_TECHNOLOGY_PAST, ZORK3_ROBOT, 175, 44, 39, 31},
    {2, ZORK3_TECHNOLOGY_PAST, ZORK3_WOODEN_DOOR_82, 216, 36, 22, 36},
    {2, ZORK3_TECHNOLOGY_PRESENT, ZORK3_ROBOT, 175, 44, 39, 31},
    {2, ZORK3_TECHNOLOGY_PRESENT, ZORK3_WOODEN_DOOR_82, 100, 26, 41, 34},
    {2, ZORK3_TECHNOLOGY_PRESENT, ZORK3_GREY_MACHINE, 30, 39, 39, 29},
    {2, ZORK3_TECHNOLOGY_PRESENT, ZORK3_BLACK_MACHINE, 175, 44, 39, 31},
    {2, ZORK3_MUSEUM_ENTRANCE_PRESENT, ZORK3_ROBOT, 175, 44, 39, 31},
    {2, ZORK3_MUSEUM_ENTRANCE_PRESENT, ZORK3_WOODEN_DOOR_82, 100, 26, 41, 34},
    {2, ZORK3_MUSEUM_ENTRANCE_PRESENT, ZORK3_CLEFT, 5, 25, 24, 41},
    {2, ZORK3_MUSEUM_ENTRANCE, ZORK3_STAIRS, 20, 83, 205, 8},
    {2, ZORK3_MUSEUM_ENTRANCE_ALT, ZORK3_STAIRS, 20, 83, 205, 8},
    {2, ZORK3_MUSEUM_ENTRANCE_PRESENT, ZORK3_STAIRS, 20, 84, 205, 7},
    {2, ZORK3_MUSEUM_ENTRANCE_PRESENT, ZORK3_IRON_DOOR, 39, 22, 28, 43},
    {2, ZORK3_MUSEUM_ENTRANCE_PRESENT, ZORK3_STONE_DOOR, 195, 23, 27, 41},

    // Zork I house and forest landmarks.
    {0, ZORK1_WEST_OF_HOUSE, ZORK1_DOOR, 130, 50, 20, 28},
    {0, ZORK1_WEST_OF_HOUSE, ZORK1_WHITE_HOUSE, 80, 20, 145, 66},
    {0, ZORK1_WEST_OF_HOUSE, ZORK1_BOARD, 130, 52, 20, 24},
    {0, ZORK1_WEST_OF_HOUSE, ZORK1_FOREST_1, 8, 18, 85, 66},
    {0, ZORK1_SOUTH_OF_HOUSE, ZORK1_BOARDED_WINDOW, 28, 20, 44, 42},
    {0, ZORK1_SOUTH_OF_HOUSE, ZORK1_BOARD, 30, 23, 40, 36},
    {0, ZORK1_SOUTH_OF_HOUSE, ZORK1_WHITE_HOUSE, 2, 17, 153, 70},
    {0, ZORK1_SOUTH_OF_HOUSE, ZORK1_FOREST_1, 157, 17, 81, 70},
    {0, ZORK1_BEHIND_HOUSE, ZORK1_WHITE_HOUSE, 2, 17, 156, 70},
    {0, ZORK1_BEHIND_HOUSE, ZORK1_FOREST_1, 162, 17, 76, 70},
    {0, ZORK1_FOREST_32, ZORK1_TREE, 5, 15, 62, 74},
    {0, ZORK1_FOREST_32, ZORK1_FOREST_1, 67, 15, 163, 70},
    {0, ZORK1_FOREST_167, ZORK1_TREE, 5, 15, 55, 74},
    {0, ZORK1_FOREST_167, ZORK1_MOUNTAIN_RANGE, 49, 16, 145, 55},
    {0, ZORK1_FOREST_221, ZORK1_TREE, 5, 15, 62, 74},
    {0, ZORK1_FOREST_221, ZORK1_FOREST_1, 67, 15, 163, 70},
    {0, ZORK1_WHITE_CLIFFS_SHORE, ZORK1_WHITE_CLIFFS, 2, 15, 95, 50},
    {0, ZORK1_WHITE_CLIFFS_SHORE, ZORK1_WATER_6, 166, 47, 72, 35}, {0, ZORK1_WHITE_CLIFFS_SHORE, ZORK1_RIVER, 166, 47, 72, 35},
    {0, ZORK1_WHITE_CLIFFS_BEACH, ZORK1_WHITE_CLIFFS, 66, 15, 174, 53},
    {0, ZORK1_WHITE_CLIFFS_BEACH, ZORK1_WATER_6, 2, 53, 94, 31}, {0, ZORK1_WHITE_CLIFFS_BEACH, ZORK1_RIVER, 2, 53, 94, 31},
    {0, ZORK1_DAMP_CAVE, ZORK1_CRACK, 109, 20, 25, 52},
    {0, ZORK1_DEEP_CANYON, ZORK1_STAIRS, 111, 57, 70, 25},
    {0, ZORK1_STUDIO, ZORK1_CHIMNEY, 141, 15, 54, 62},
    {0, ZORK1_NORTH_OF_HOUSE, ZORK1_BOARDED_WINDOW, 186, 31, 44, 48},
    {0, ZORK1_NORTH_OF_HOUSE, ZORK1_BOARD, 188, 35, 40, 38},
    {0, ZORK1_NORTH_OF_HOUSE, ZORK1_WHITE_HOUSE, 119, 24, 96, 60},
    {0, ZORK1_NORTH_OF_HOUSE, ZORK1_FOREST_1, 7, 17, 90, 67},
    {0, ZORK1_FOREST_PATH, ZORK1_TREE, 100, 22, 138, 45},
    {0, ZORK1_FOREST_PATH, ZORK1_SONGBIRD, 106, 45, 18, 16},
    {0, ZORK1_FOREST_PATH, ZORK1_WHITE_HOUSE, 151, 28, 63, 47},
    {0, ZORK1_FOREST_PATH, ZORK1_FOREST_1, 6, 18, 226, 64},
    {0, ZORK1_UP_A_TREE, ZORK1_TREE, 38, 38, 143, 43},
    {0, ZORK1_UP_A_TREE, ZORK1_SONGBIRD, 112, 47, 18, 15},
    {0, ZORK1_UP_A_TREE, ZORK1_WHITE_HOUSE, 115, 27, 42, 31},
    {0, ZORK1_UP_A_TREE, ZORK1_FOREST_1, 7, 17, 226, 65},
    {0, ZORK1_CLEARING_128, ZORK1_TREE, 29, 23, 78, 59},
    {0, ZORK1_CLEARING_128, ZORK1_SONGBIRD, 132, 39, 15, 13},
    {0, ZORK1_CLEARING_128, ZORK1_WHITE_HOUSE, 164, 29, 52, 39},
    {0, ZORK1_CLEARING_128, ZORK1_FOREST_1, 6, 17, 92, 65},
    {0, ZORK1_FOREST_87, ZORK1_TREE, 18, 24, 62, 57},
    {0, ZORK1_FOREST_87, ZORK1_SONGBIRD, 119, 35, 16, 14},
    {0, ZORK1_FOREST_87, ZORK1_WHITE_HOUSE, 154, 27, 54, 41},
    {0, ZORK1_FOREST_87, ZORK1_FOREST_1, 6, 17, 95, 67},
    {0, ZORK1_KITCHEN, ZORK1_KITCHEN_TABLE, 41, 59, 120, 20},
    {0, ZORK1_KITCHEN, ZORK1_KITCHEN_WINDOW, 178, 19, 46, 34},
    {0, ZORK1_KITCHEN, ZORK1_CHIMNEY, 8, 18, 34, 39},
    // Kitchen's two stair treads sit at the far right edge and continue offscreen.
    {0, ZORK1_KITCHEN, ZORK1_STAIRS, 214, 63, 24, 25},
    {0, ZORK1_LIVING_ROOM, ZORK1_TROPHY_CASE, 155, 15, 62, 52}, // Cabinet frame and base.
    {0, ZORK1_LIVING_ROOM, ZORK1_STAIRS, 88, 76, 70, 13}, // Treads below the raised lid.
    {0, ZORK1_ATTIC, ZORK1_TABLE, 104, 52, 124, 23},
    {0, ZORK1_CELLAR, ZORK1_STAIRS, 92, 22, 55, 41},
    {0, ZORK1_CYCLOPS_ROOM, ZORK1_STAIRS, 172, 28, 66, 60},
    {0, ZORK1_TREASURE_ROOM, ZORK1_STAIRS, 2, 48, 30, 40},
    {0, ZORK1_SLIDE_ROOM, ZORK1_CHUTE, 54, 23, 95, 68},
    // The troll holds this axe in some states; its floor sprite is framed by
    // the ordinary item renderer once the story drops it into the room.
    {0, ZORK1_TROLL_ROOM, ZORK1_BLOODY_AXE, 100, 54, 16, 18},
    {0, ZORK1_DAM, ZORK1_CONTROL_PANEL, 82, 51, 74, 31},
    {0, ZORK1_DAM, ZORK1_DAM_223, 64, 19, 112, 48},
    {0, ZORK1_DAM, ZORK1_WATER_6, 2, 28, 236, 30},
    {0, ZORK1_RESERVOIR, ZORK1_WATER_6, 25, 63, 190, 23},
    {0, ZORK1_RESERVOIR_NORTH, ZORK1_WATER_6, 154, 58, 81, 22},
    {0, ZORK1_STONE_BARROW_244, ZORK1_STONE_BARROW_113, 34, 18, 200, 60},
    {0, ZORK1_STONE_BARROW_244, ZORK1_STONE_DOOR, 170, 22, 42, 56},
    {0, ZORK1_MACHINE_ROOM, ZORK1_MACHINE, 171, 28, 50, 40},
    {0, ZORK1_SANDY_CAVE, ZORK1_SAND, 44, 66, 53, 15},

    // Zork I stairs, engravings, and temple fixtures.
    {0, ZORK1_EAST_WEST_PASSAGE, ZORK1_STAIRS, 91, 64, 58, 22},
    {0, ZORK1_ATLANTIS_ROOM, ZORK1_STAIRS, 188, 47, 48, 41},
    {0, ZORK1_TORCH_ROOM, ZORK1_STAIRS, 6, 26, 44, 34},
    {0, ZORK1_TEMPLE, ZORK1_STAIRS, 190, 58, 48, 30},
    {0, ZORK1_EGYPTIAN_ROOM, ZORK1_STAIRS, 3, 39, 34, 43},
    {0, ZORK1_CAVE_BELOW_ALTAR, ZORK1_STAIRS, 174, 53, 48, 31},
    {0, ZORK1_LOUD_ROOM, ZORK1_STAIRS, 149, 32, 81, 53},
    {0, ZORK1_TINY_CAVE, ZORK1_STAIRS, 172, 55, 49, 29},
    {0, ZORK1_SMELLY_ROOM, ZORK1_STAIRS, 88, 63, 62, 25},
    {0, ZORK1_ENGRAVINGS_CAVE, ZORK1_WALL_WITH_ENGRAVINGS, 21, 38, 198, 34},
    {0, ZORK1_TEMPLE, ZORK1_PRAYER, 177, 15, 61, 46},

    // Zork II garden scene landmarks, including the unicorn's carried items.
    {1, ZORK2_NORTH_END_OF_GARDEN, ZORK2_GAZEBO_235, 170, 27, 49, 54},
    {1, ZORK2_NORTH_END_OF_GARDEN, ZORK2_MOSSES, 13, 15, 212, 18},
    {1, ZORK2_NORTH_END_OF_GARDEN, ZORK2_ROSES, 22, 58, 76, 17},
    {1, ZORK2_GAZEBO_16, ZORK2_TABLE_178, 24, 55, 54, 31},
    {1, ZORK2_GAZEBO_16, ZORK2_GAZEBO_235, 5, 15, 230, 69},
    {1, ZORK2_TOPIARY, ZORK2_HEDGE, 33, 32, 194, 47},
    {1, ZORK2_TOPIARY, ZORK2_UNICORN_154, 168, 26, 40, 36},
    {1, ZORK2_TOPIARY, ZORK2_MOSSES, 43, 15, 179, 15},
    {1, ZORK2_TOPIARY, ZORK2_ROSES, 12, 60, 79, 17},
    {1, ZORK2_FORMAL_GARDEN, ZORK2_MOSSES, 13, 15, 208, 17},
    {1, ZORK2_FORMAL_GARDEN, ZORK2_ROSES, 23, 56, 72, 16},
    {1, ZORK2_FORMAL_GARDEN, ZORK2_UNICORN_154, 34, 40, 32, 29},
    {1, ZORK2_NORTH_END_OF_GARDEN, ZORK2_RIBBON, 158, 53, 14, 10},
    {1, ZORK2_NORTH_END_OF_GARDEN, ZORK2_GOLD_KEY, 158, 55, 12, 10},

    // Zork II stream, well, pool, and room fixtures.
    {1, ZORK2_PATH_NEAR_STREAM, ZORK2_BRIDGE, 16, 60, 207, 28},
    {1, ZORK2_PATH_NEAR_STREAM, ZORK2_CHASM, 19, 27, 213, 56},
    {1, ZORK2_PATH_NEAR_STREAM, ZORK2_STREAM, 22, 20, 34, 68},
    {1, ZORK2_CIRCULAR_ROOM, ZORK2_WALL_WITH_ETCHINGS_9, 174, 37, 43, 22},
    {1, ZORK2_CIRCULAR_ROOM, ZORK2_WELL, 50, 43, 139, 38},
    {1, ZORK2_CIRCULAR_ROOM, ZORK2_WATER_186, 128, 50, 20, 8},
    {1, ZORK2_TOP_OF_WELL, ZORK2_WELL, 4, 34, 150, 56},
    {1, ZORK2_TEA_ROOM, ZORK2_OBLONG_TABLE, 28, 48, 184, 30},
    {1, ZORK2_POSTS_ROOM, ZORK2_WOODEN_POSTS, 7, 18, 226, 62},
    {1, ZORK2_POSTS_ROOM, ZORK2_CHASM, 73, 37, 91, 41},
    {1, ZORK2_POOL_ROOM, ZORK2_POOL_OF_TEARS, 43, 62, 153, 23},
    {1, ZORK2_POOL_ROOM, ZORK2_LEAK, 113, 17, 20, 34},
    {1, ZORK2_GAS_CAGE, ZORK2_STEEL_CAGE, 7, 18, 226, 69},
    {1, ZORK2_MARBLE_HALL, ZORK2_STREAM, 92, 24, 58, 42},
    {1, ZORK2_DEEP_FORD, ZORK2_WATER_5, 9, 67, 222, 17},
    {1, ZORK2_DEEP_FORD, ZORK2_CHASM, 7, 18, 226, 67},
    {1, ZORK2_DEEP_FORD, ZORK2_STREAM, 9, 67, 222, 17},
    {1, ZORK2_LEDGE_IN_RAVINE, ZORK2_CHASM, 2, 20, 50, 68},
    {1, ZORK2_DREARY_ROOM, ZORK2_NARROW_CRACK, 210, 19, 21, 54},
    {1, ZORK2_DREARY_ROOM, ZORK2_TABLE_251, 85, 54, 122, 36},
    {1, ZORK2_DREARY_ROOM, ZORK2_OAK_DOOR, 28, 20, 26, 58},
    {1, ZORK2_DREARY_ROOM, ZORK2_BARRED_WINDOW, 17, 20, 37, 24},
    {1, ZORK2_DRAGON_ROOM, ZORK2_BRIDGE, 43, 37, 94, 42}, // curved span and its stone supports
    {1, ZORK2_STONE_BRIDGE, ZORK2_BRIDGE, 60, 46, 130, 25},
    {1, ZORK2_STONE_BRIDGE, ZORK2_CHASM, 8, 20, 222, 61},
    {1, ZORK2_COOL_ROOM, ZORK2_BRIDGE, 45, 54, 145, 22},
    {1, ZORK2_WORKROOM, ZORK2_WORKBENCH, 16, 50, 208, 33},
    {1, ZORK2_WORKROOM, ZORK2_ARCANE_ITEM, 177, 34, 48, 35},
    {1, ZORK2_AQUARIUM_ROOM, ZORK2_AQUARIUM, 34, 16, 154, 60},
    {1, ZORK2_DUSTY_ROOM, ZORK2_HOLE, 195, 50, 17, 9},
    {1, ZORK2_DUSTY_ROOM, ZORK2_BOX, 150, 30, 46, 38},
    {1, ZORK2_DUSTY_ROOM, ZORK2_EXPLOSION_DEBRIS, 143, 62, 71, 13},
    {1, ZORK2_DEPOSITORY, ZORK2_CURTAIN_OF_LIGHT, 34, 18, 172, 60},
    {1, ZORK2_DEPOSITORY, ZORK2_LARGE_STONE_CUBE, 72, 44, 97, 39},
    {1, ZORK2_DEPOSITORY, ZORK2_NORTH_WALL_50, 8, 19, 222, 62},
    {1, ZORK2_BANK_SMALL_ROOM, ZORK2_EAST_WALL_145, 166, 24, 55, 58}, {1, ZORK2_BANK_SMALL_ROOM, ZORK2_WEST_WALL_211, 16, 24, 55, 58},
    {1, ZORK2_BANK_SMALL_ROOM, ZORK2_NORTH_WALL_50, 75, 17, 90, 25}, {1, ZORK2_BANK_SMALL_ROOM, ZORK2_SOUTH_WALL_199, 75, 61, 90, 24},
    {1, ZORK2_VAULT, ZORK2_EAST_WALL_145, 166, 24, 55, 58}, {1, ZORK2_VAULT, ZORK2_WEST_WALL_211, 16, 24, 55, 58},
    {1, ZORK2_VAULT, ZORK2_NORTH_WALL_50, 75, 17, 90, 25}, {1, ZORK2_VAULT, ZORK2_SOUTH_WALL_199, 75, 61, 90, 24},
    {1, ZORK2_EAST_VIEWING_ROOM, ZORK2_EAST_WALL_145, 166, 24, 55, 58}, {1, ZORK2_EAST_VIEWING_ROOM, ZORK2_WEST_WALL_211, 16, 24, 55, 58},
    {1, ZORK2_EAST_VIEWING_ROOM, ZORK2_NORTH_WALL_50, 75, 17, 90, 25}, {1, ZORK2_EAST_VIEWING_ROOM, ZORK2_SOUTH_WALL_199, 75, 61, 90, 24},
    {1, ZORK2_PENTAGRAM_ROOM, ZORK2_PENTAGRAM, 48, 55, 145, 34},
    {1, ZORK2_STAIRWAY_240, ZORK2_STAIRS, 157, 48, 77, 39},
    {1, ZORK2_ANGLED_ENTRY, ZORK2_STAIRS, 2, 20, 70, 68},
    {1, ZORK2_CERBERUS_ROOM, ZORK2_STAIRS, 15, 30, 72, 58},
    {1, ZORK2_CRYPT_ANTEROOM, ZORK2_CRYPT_DOOR, 102, 30, 50, 59},
    {1, ZORK2_CRYPT, ZORK2_MARBLE_CRYPT, 55, 34, 139, 33},
    {1, ZORK2_CRYPT, ZORK2_POLED_HEADS, 18, 45, 204, 28},
    {1, ZORK2_CRYPT, ZORK2_CRYPT_DOOR, 87, 22, 68, 52},
    {1, ZORK2_ICE_ROOM, ZORK2_GLACIER, 0, 15, 114, 53},

    // Zork III floor items and prison landmarks.
    {2, ZORK3_PRISON_CELL, ZORK3_DUNGEON_MASTER_11, 80, 34, 32, 48},
    {2, ZORK3_PRISON_CELL_ALT, ZORK3_FLAMING_PIT, 177, 52, 50, 34},


    // Zork II balloon hooks are fixed fittings at the cable endpoints.

    // The Crypt's sarcophagus, wall heads, and threshold.

};

typedef enum {
    ITEM_DEFAULT, ITEM_WHEN_LIT, ITEM_WHEN_OPEN, ITEM_WHEN_BOTTLE_FULL, ITEM_WHEN_SWORD_EMBEDDED,
    ITEM_WHEN_LIZARD_ASLEEP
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
    ART(0, ZORK1_LUNCH, Lunch),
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
    VARIANT(0, ZORK1_BOTTLE, BottleEmpty, BottleFull, ITEM_WHEN_BOTTLE_FULL),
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
    ART(0, ZORK1_BROKEN_TIMBER, Z3BrokenTimber),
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
    VARIANT(1, ZORK2_LIZARD, LizardHeadAwakeEmbedded, LizardHeadAsleepEmbedded, ITEM_WHEN_LIZARD_ASLEEP),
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
    ART(2, ZORK3_BROKEN_STAFF, BrokenStaff),
    ART(2, ZORK3_GOLDEN_AMULET, Z3AmuletPendant),
    ART(2, ZORK3_WAYBREAD, WaybreadPiece),
    ART(2, ZORK3_GOLDEN_RING, Z3GoldenRingGold),
    ART(2, ZORK3_SHINY_OBJECT, Z3AmuletPendant),
    ART(2, ZORK3_GOLD_MACHINE, MachineGold),
    VARIANT(2, ZORK3_LAMP_126, LanternOff, LanternOn, ITEM_WHEN_LIT),
    ART(2, ZORK3_HOOD, Z3HoodFloor),
    ART(2, ZORK3_BROKEN_TIMBER, Z3BrokenTimber),
    ART(2, ZORK3_BROKEN_LANTERN, BrokenLanternFloor),
    ART(2, ZORK3_WATER_164, NewPropsWater),
    ART(2, ZORK3_BURNED_OUT_TORCH, BurnedTorch),
    ART(2, ZORK3_WARNING_NOTE, GreenNotePaper),
    ART(2, ZORK3_KNIFE, KnifeJewelledFloor),
    ART(2, ZORK3_SCEPTRE, SceptreFloor),
    ART(2, ZORK3_LAMP_185, OilLamp),
    VARIANT(2, ZORK3_SWORD_ROCK, SwordRockEmpty, SwordRockEmbedded, ITEM_WHEN_SWORD_EMBEDDED),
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
    {0, ZORK1_HADES_GATE, ZORK1_PILE_OF_BODIES, ZORK1_HADES_GATE, {92, 78}, true, &ArtPileBodiesDistant},
    {0, ZORK1_LAND_OF_THE_DEAD, ZORK1_PILE_OF_BODIES, ZORK1_LAND_OF_THE_DEAD, {46, 76}, false, NULL},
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
static void report_focused(unsigned object, int x, int y, int width, int height) {
#ifdef VISUAL_QA
    if (measuring_focus) return;
    extern void visual_qa_focused_visual(unsigned object, int kind, int x, int y, int width, int height);
    visual_qa_focused_visual(object, 0, x, y, width, height);
#else
    (void)object; (void)x; (void)y; (void)width; (void)height;
#endif
}

static void report_focused_feature(unsigned object, int x, int y, int width, int height) {
#ifdef VISUAL_QA
    if (measuring_focus) return;
    extern void visual_qa_focused_visual(unsigned object, int kind, int x, int y, int width, int height);
    visual_qa_focused_visual(object, 1, x, y, width, height);
#else
    (void)object; (void)x; (void)y; (void)width; (void)height;
#endif
}

static void corners(unsigned object, int x, int y, int width, int height, int length) {
    if (object != current_focused) return;
    // A border around an edge-of-band sprite can spill above row 15 or below
    // row 90; keep the whole box inside the art band.
    if (y < 15) { height -= 15 - y; y = 15; }
    if (y + height > 91) height = 91 - y;
    if (x < 0) { width += x; x = 0; }
    if (x + width > SCREEN_W) width = SCREEN_W - x;
    if (width <= 0 || height <= 0) return;
#ifdef VISUAL_QA
    extern void visual_qa_marker(int x, int y, int width, int height);
    extern void visual_qa_focused_box(unsigned object, int x, int y, int width, int height);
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

static void focus_feature_box(unsigned object, int x, int y, int width, int height, int length) {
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

bool room_visuals_animate(unsigned chapter, unsigned room, unsigned story_stage) {
    visual_frame++;
    bool changed = animation_room != room || finale_stage != story_stage;
    if (animation_room != room) { animation_room = room; finale_age = 0; finale_stage = story_stage; }
    if (finale_stage != story_stage) { finale_stage = story_stage; finale_age = 0; }
    bool finished_fade = room == ZORK2_LANDING && story_stage == 1 && finale_age == 63;
    if (finale_age < 64) finale_age++;
    if (chapter != 1) return false;
    bool finale = room == ZORK2_LANDING && (story_stage == 0 || (story_stage == 1 && finale_age < 64));
    // Room 106 is only entered when taking the sphere drops the cage. The
    // story starts the poison gas in that same turn; there is no gas-free
    // prompt inside the cage.
    bool cage_gas = room == ZORK2_GAS_CAGE;
    bool robot_winding = chapter == 1 && room == ZORK2_MACHINE_ROOM && z_global(ZORK2_MACHINE_SPEED) == 1;
    return changed || finished_fade ||
           (!(visual_frame & 3) && (finale || zork2_fuse_burning() || cage_gas || robot_winding));
}

static void draw_fuse_spark(int x, int y) {
    unsigned phase = (visual_frame >> 2) & 3;
    fill(x, y - 3, 2, 4, RGB(230, 124, 37));
    fill(x, y - 2, 1, 3, RGB(255, 225, 132));
    pixel(x + (phase & 1), y - 4 - (int)(phase >> 1), SCENE_CREAM);
}

static bool in_scene(const Targets *targets, unsigned object) {
    for (unsigned i = 0; i < targets->count; i++) {
        if (targets->id[i] == object) return true;
    }
    return false;
}

extern const Color art_west[], art_north[], art_south[], art_rear[];
extern const Color art_kitchen[], art_living[], art_living_moved[], art_cellar[];
extern const Color art_barrow[], art_stairway[], art_cavern[], art_water[];
extern const Color art_hall[], art_forest[], art_troll_room[], art_riddle_room[];
extern const Color art_riddle_room_open[], art_mirror_room_v2[], art_canyon[];
extern const Color art_z2_riddle_room_238[], art_z2_riddle_room_238_open[];
extern const Color art_dam[], art_egyptian[], art_carousel[];
extern const Color art_tea[], art_lake_shore[], art_jewel_room[], art_treasure_room[];
extern const Color art_atlantis[], art_great_cavern[], art_workroom[];
extern const Color art_cliff_ledge_upper_shelf[];
extern const Color art_flathead_ocean[], art_cyclops_room[], art_aragain_falls[], art_end_of_rainbow[];
extern const Color art_pentagram_room[], art_menhir_room[], art_flathead_ship[], art_dragon_room[];
extern const Color art_robot_machine[], art_land_of_shadow[], art_dungeon_entrance[], art_aquarium[];
extern const Color art_aquarium_broken[];
extern const Color art_bank_vault[], art_cerberus_room[], art_hades[], art_engravings[], art_cliff_top[];
extern const Color art_bank_small_room[], art_bank_depository[], art_crypt_anteroom[], art_crypt_anteroom_open[];
extern const Color art_hades_inside[], art_cliff_base[];
extern const Color art_junction[], art_technology_museum[], art_museum_entrance[], art_museum_entrance_open[];
extern const Color art_z3_underwater[], art_z3_lake_surface[], art_z3_west_shore[], art_z3_south_shore[];
extern const Color art_z3_aqueduct[], art_z3_high_arch[], art_z3_water_slide[], art_z3_damp_passage[];
extern const Color art_z3_aqueduct_view[], art_z3_scenic_vista[];
extern const Color art_z3_technology_unfinished[], art_z3_jewel_unfinished[], art_z3_treasury[];
extern const Color art_z3_crystal_grotto[], art_z3_foggy_room[], art_z3_great_door[];
extern const Color art_z3_endless_stair[], art_z3_marble_hall[], art_z3_marble_hall_prison_open[];
extern const Color art_z3_prison_cell_open[];
extern const Color art_z3_prison_cell_closed[], art_z3_beam_room[], art_z3_button_room[];
extern const Color art_z3_timber_room[], art_z3_royal_puzzle_entrance[], art_z3_royal_hall[];
extern const Color art_z3_mirror_hall_closed[], art_z3_mirror_hall_open[];
extern const Color art_z3_narrow_mirror[], art_z3_parapet[];
extern const Color art_z3_narrow_mirror_guardians[], art_z3_narrow_mirror_guardians_north[];
extern const Color art_z3_ladder_top[], art_z3_ladder_bottom[], art_z3_mine_dead_end[], art_z3_side_room[];
extern const Color art_z3_narrow_mirror_west[], art_z3_narrow_mirror_guardians_west[];
extern const Color art_z3_narrow_mirror_guardians_north_west[];
extern const Color art_z3_barren_area[], art_z3_dead_end[], art_z3_east_corridor[];
extern const Color art_z3_guardian_hallway_v3[], art_z3_hairpin_loop[], art_z3_key_room[];
extern const Color art_z3_narrow_corridor[], art_z3_puzzle_room[], art_z3_south_corridor[];
extern const Color art_z3_tight_squeeze[], art_z3_west_corridor[];
extern const Color art_z3_creepy_crawl[], art_z3_prison_cell_bronze[], art_z3_shadow_cliff[];
extern const Color art_z3_land_of_shadow_69[];
extern const Color art_z3_land_of_shadow_30[], art_z3_land_of_shadow_63[], art_z3_land_of_shadow_123[];
extern const Color art_z3_museum_cleft[], art_z3_museum_cleft_open[];
extern const Color art_z3_great_door_cleft[], art_z3_prison_cell_bronze[];

typedef struct {
    const Color *background;
    ScenePoint left, right;
} RoomFloor;

#define FLOOR(name, lx, ly, rx, ry) {art_##name, {lx, ly}, {rx, ry}}
static const RoomFloor room_floors[] = {
#define ZORK2_SCENE(name, room, lx, ly, rx, ry) FLOOR(z2_##name, lx, ly, rx, ry),
#include "zork2_scenes.def"
#undef ZORK2_SCENE
    FLOOR(west, 63, 85, 194, 86), FLOOR(north, 85, 86, 164, 88),
    FLOOR(south, 104, 88, 184, 85), FLOOR(rear, 66, 88, 167, 85),
    FLOOR(kitchen, 44, 87, 190, 89), FLOOR(living, 88, 83, 148, 85),
    FLOOR(living_moved, 76, 83, 160, 85), FLOOR(cellar, 70, 84, 180, 86),
    FLOOR(barrow, 98, 84, 146, 85), FLOOR(stairway, 105, 86, 166, 84),
    FLOOR(cavern, 94, 86, 158, 84), FLOOR(water, 39, 85, 50, 86),
    FLOOR(hall, 82, 81, 155, 83), FLOOR(forest, 89, 86, 153, 86),
    FLOOR(troll_room, 73, 83, 168, 82), FLOOR(riddle_room, 74, 88, 159, 88),
    FLOOR(riddle_room_open, 74, 87, 159, 88),
    FLOOR(z2_riddle_room_238, 74, 88, 159, 88),
    FLOOR(z2_riddle_room_238_open, 74, 88, 159, 88),
    FLOOR(mirror_room_v2, 65, 84, 170, 84),
    FLOOR(canyon, 46, 86, 55, 86),
    FLOOR(dam, 56, 87, 180, 87), FLOOR(egyptian, 60, 87, 185, 88),
    FLOOR(carousel, 67, 83, 174, 84),
    FLOOR(tea, 49, 85, 194, 85), FLOOR(lake_shore, 144, 87, 191, 84),
    FLOOR(jewel_room, 55, 85, 176, 85), FLOOR(treasure_room, 98, 87, 157, 87),
    FLOOR(atlantis, 52, 87, 182, 89), FLOOR(great_cavern, 83, 86, 171, 81),
    FLOOR(workroom, 61, 87, 175, 87), FLOOR(cliff_ledge_upper_shelf, 78, 83, 158, 79),
    FLOOR(flathead_ocean, 167, 86, 185, 84), FLOOR(flathead_ship, 167, 86, 185, 84),
    FLOOR(cyclops_room, 91, 80, 157, 85), FLOOR(aragain_falls, 156, 86, 182, 87),
    FLOOR(end_of_rainbow, 62, 87, 103, 87), FLOOR(pentagram_room, 67, 84, 178, 82),
    FLOOR(menhir_room, 80, 84, 158, 83), FLOOR(dragon_room, 76, 85, 173, 84),
    FLOOR(robot_machine, 77, 84, 164, 81), FLOOR(land_of_shadow, 75, 84, 157, 85),
    FLOOR(dungeon_entrance, 76, 87, 150, 86), FLOOR(aquarium, 75, 86, 180, 81),
    FLOOR(aquarium_broken, 75, 86, 180, 81),
    FLOOR(bank_vault, 89, 83, 157, 85), FLOOR(cerberus_room, 98, 86, 158, 86),
    FLOOR(hades, 87, 83, 167, 84), FLOOR(engravings, 68, 81, 161, 83),
    FLOOR(cliff_top, 108, 84, 153, 85),
    FLOOR(bank_small_room, 89, 83, 158, 84), FLOOR(bank_depository, 65, 84, 176, 85),
    FLOOR(crypt_anteroom, 81, 83, 165, 84), FLOOR(crypt_anteroom_open, 81, 83, 165, 84),
    FLOOR(hades_inside, 85, 85, 159, 83), FLOOR(cliff_base, 79, 85, 154, 84),
    FLOOR(junction, 77, 85, 166, 86), FLOOR(technology_museum, 94, 84, 159, 86),
    FLOOR(museum_entrance, 84, 85, 155, 86), FLOOR(museum_entrance_open, 84, 85, 155, 86),
    FLOOR(z3_underwater, 53, 85, 185, 85), FLOOR(z3_lake_surface, 70, 85, 181, 85),
    FLOOR(z3_west_shore, 66, 85, 190, 84), FLOOR(z3_south_shore, 78, 86, 119, 86),
    FLOOR(z3_aqueduct, 62, 84, 180, 84), FLOOR(z3_high_arch, 73, 82, 169, 81),
    FLOOR(z3_water_slide, 24, 86, 63, 87),
    FLOOR(z3_damp_passage, 71, 84, 166, 84),
    FLOOR(z3_aqueduct_view, 78, 83, 168, 82), FLOOR(z3_scenic_vista, 83, 84, 172, 84),
    FLOOR(z3_technology_unfinished, 72, 84, 170, 84),
    FLOOR(z3_jewel_unfinished, 66, 85, 177, 85), FLOOR(z3_treasury, 66, 85, 178, 84),
    FLOOR(z3_crystal_grotto, 70, 85, 177, 84), FLOOR(z3_foggy_room, 70, 84, 178, 84),
    FLOOR(z3_great_door, 70, 84, 170, 84), FLOOR(z3_endless_stair, 82, 82, 157, 83),
    FLOOR(z3_marble_hall, 66, 84, 177, 84),
    FLOOR(z3_marble_hall_prison_open, 66, 84, 177, 84),
    FLOOR(z3_prison_cell_open, 70, 84, 174, 84),
    FLOOR(z3_prison_cell_closed, 72, 84, 172, 84), FLOOR(z3_beam_room, 78, 84, 162, 84),
    FLOOR(z3_button_room, 58, 84, 182, 84), FLOOR(z3_timber_room, 64, 84, 178, 84),
    FLOOR(z3_royal_puzzle_entrance, 60, 84, 180, 84), FLOOR(z3_royal_hall, 70, 84, 176, 84),
    FLOOR(z3_mirror_hall_open, 65, 84, 175, 84),
    FLOOR(z3_mirror_hall_closed, 65, 84, 175, 84),
    FLOOR(z3_narrow_mirror, 78, 84, 162, 84),
    FLOOR(z3_narrow_mirror_guardians, 78, 84, 162, 84),
    FLOOR(z3_narrow_mirror_guardians_north, 78, 84, 162, 84),
    FLOOR(z3_narrow_mirror_west, 78, 84, 162, 84),
    FLOOR(z3_narrow_mirror_guardians_west, 78, 84, 162, 84),
    FLOOR(z3_narrow_mirror_guardians_north_west, 78, 84, 162, 84),
    FLOOR(z3_ladder_top, 72, 84, 151, 85), FLOOR(z3_ladder_bottom, 69, 85, 173, 85),
    FLOOR(z3_mine_dead_end, 72, 85, 170, 85), FLOOR(z3_side_room, 58, 85, 188, 85),
    FLOOR(z3_parapet, 46, 84, 190, 84),
    FLOOR(z3_barren_area, 65, 85, 176, 85), FLOOR(z3_dead_end, 70, 85, 170, 85),
    FLOOR(z3_east_corridor, 72, 84, 168, 84), FLOOR(z3_west_corridor, 72, 84, 168, 84),
    FLOOR(z3_guardian_hallway_v3, 54, 84, 186, 84), FLOOR(z3_hairpin_loop, 70, 85, 170, 85),
    FLOOR(z3_key_room, 64, 84, 176, 84), FLOOR(z3_narrow_corridor, 75, 85, 165, 85),
    FLOOR(z3_puzzle_room, 72, 84, 168, 84), FLOOR(z3_south_corridor, 70, 85, 170, 85),
    FLOOR(z3_tight_squeeze, 72, 85, 168, 85),
    FLOOR(z3_creepy_crawl, 72, 86, 165, 86),
    FLOOR(z3_prison_cell_bronze, 72, 84, 172, 84), FLOOR(z3_shadow_cliff, 120, 85, 200, 85),
    FLOOR(z3_land_of_shadow_69, 68, 86, 173, 86),
    FLOOR(z3_land_of_shadow_30, 75, 84, 157, 85), FLOOR(z3_land_of_shadow_63, 75, 84, 157, 85),
    FLOOR(z3_land_of_shadow_123, 113, 85, 177, 85),
    FLOOR(z3_museum_cleft, 84, 85, 155, 86), FLOOR(z3_museum_cleft_open, 84, 85, 155, 86),
    FLOOR(z3_great_door_cleft, 70, 84, 170, 84),
    FLOOR(z1_rear_open, 66, 88, 167, 85), FLOOR(z1_kitchen_shut, 44, 87, 190, 88),
    FLOOR(z1_living_shortcut, 88, 83, 148, 85), FLOOR(z1_living_moved_shortcut, 76, 83, 160, 85),
    FLOOR(z1_hatch_open, 65, 84, 190, 84), FLOOR(z1_hatch_open_shortcut, 65, 84, 190, 84),
    FLOOR(z1_cellar_hatch, 69, 86, 173, 86), FLOOR(z1_cellar_hatch_open, 69, 86, 173, 86),
    FLOOR(z1_dam_open, 56, 87, 180, 87), FLOOR(z1_dam_low, 56, 87, 180, 87),
    FLOOR(z1_dam_refill, 56, 87, 180, 87), FLOOR(z1_dam_lobby, 50, 84, 180, 85),
    FLOOR(z1_maintenance, 84, 85, 153, 86), FLOOR(z1_dam_base, 60, 85, 95, 85),
    FLOOR(z1_reservoir_south, 89, 85, 172, 85), FLOOR(z1_reservoir_south_dry, 89, 85, 172, 85),
    FLOOR(z1_reservoir_north, 156, 85, 189, 85), FLOOR(z1_reservoir_drained, 79, 85, 166, 85),
    FLOOR(z1_sandy_beach, 111, 85, 179, 86), FLOOR(z1_white_cliffs, 154, 85, 195, 85),
    FLOOR(z1_white_cliffs_south, 74, 85, 107, 86),
    FLOOR(z1_shore, 153, 85, 207, 85), FLOOR(z1_stream_view, 157, 85, 207, 85),
    FLOOR(z1_stream, 183, 85, 214, 85),
    FLOOR(z1_damp_cave, 72, 85, 174, 85), FLOOR(z1_deep_canyon, 84, 87, 168, 87),
    FLOOR(z1_forest_path, 102, 85, 151, 85), FLOOR(z1_forest167, 70, 84, 170, 84),
    FLOOR(z1_studio, 75, 86, 168, 86),
    FLOOR(z1_tree_canopy, 68, 76, 159, 74), FLOOR(z1_attic, 59, 86, 188, 86),
    FLOOR(z1_maze_dead_end, 66, 87, 176, 87), FLOOR(z1_torch_room, 61, 85, 186, 85),
    FLOOR(z1_ladder_top, 53, 85, 102, 85), FLOOR(z1_ladder_bottom, 73, 87, 131, 86),
    FLOOR(z1_gas_room, 92, 85, 173, 86),
    FLOOR(z1_mirror_north, 72, 85, 175, 84), FLOOR(z1_mirror_south, 72, 85, 175, 84),
    FLOOR(z1_dome, 56, 88, 194, 88), FLOOR(z1_shaft, 140, 86, 199, 86),
    FLOOR(z1_shaft_bottom, 72, 86, 173, 84), FLOOR(z1_altar, 54, 86, 179, 85),
    FLOOR(z1_grate_clearing, 66, 84, 167, 85),
    FLOOR(z1_grate_clearing_open, 66, 84, 167, 85),
    FLOOR(z1_grate_clearing_leaves, 66, 84, 167, 85),
    FLOOR(z1_grate_cellar, 72, 85, 179, 85),
    FLOOR(z1_grate_cellar_open, 72, 85, 179, 85),
    FLOOR(z1_strange_passage, 84, 85, 162, 84), FLOOR(z1_barrow_outside, 78, 86, 180, 84),
    FLOOR(z1_temple, 64, 85, 158, 85), FLOOR(z1_round_room, 72, 85, 168, 85),
    FLOOR(z1_slide_room, 60, 85, 180, 85), FLOOR(z1_machine_room, 68, 84, 174, 84),
    FLOOR(z1_smelly_room, 66, 84, 174, 84), FLOOR(z1_gallery, 66, 84, 174, 84),
    FLOOR(z1_mine_dead_end, 72, 85, 170, 85), FLOOR(z1_squeaky_room, 72, 85, 168, 85),
    FLOOR(z1_rainbow_top, 68, 84, 172, 84), FLOOR(z1_loud_room, 68, 85, 172, 85),
    FLOOR(z1_bat_room, 67, 87, 157, 87), FLOOR(z1_canyon_bottom, 62, 87, 180, 87),
    FLOOR(z1_chasm_east, 153, 86, 202, 86), FLOOR(z1_chasm_south, 147, 86, 194, 86),
    FLOOR(z1_coal_mine, 72, 87, 168, 87), FLOOR(z1_cold_passage, 64, 87, 171, 87),
    FLOOR(z1_east_west_passage, 78, 86, 161, 86), FLOOR(z1_engraving_cave, 60, 87, 174, 87),
    FLOOR(z1_maze, 66, 87, 176, 87), FLOOR(z1_mine_entrance, 91, 87, 182, 87),
    FLOOR(z1_narrow_passage, 88, 87, 153, 87), FLOOR(z1_north_south_passage, 91, 87, 152, 87),
    FLOOR(z1_rocky_ledge, 49, 86, 99, 86), FLOOR(z1_sandy_cave, 56, 88, 188, 88),
    FLOOR(z1_tiny_cave, 63, 87, 164, 87),
};
#undef FLOOR

static const RoomFloor *room_floor(const Color *background) {
    for (unsigned i = 0; i < sizeof(room_floors) / sizeof(room_floors[0]); i++) {
        if (room_floors[i].background == background) return &room_floors[i];
    }
    return NULL;
}

static ScenePoint encounter_position(const Encounter *figure, unsigned room, const Color *background) {
    if (figure->chapter == 1 && figure->icon == PRINCESS && room == ZORK2_DRAGONS_LAIR &&
        z_global(ZORK2_PRINCESS_AWAKE))
        return (ScenePoint){180, 85};
    if (figure->chapter == 2 && figure->icon == DUNGEON_MASTER && room == ZORK3_PARAPET)
        return (ScenePoint){54, 89};
    if (figure->home_room == room) return figure->at;
    if (figure->chapter == 1 && room == ZORK2_NORTH_END_OF_GARDEN) {
        if (figure->icon == UNICORN) return (ScenePoint){161, 55};
    }
    if (figure->chapter == 1 && room == ZORK2_GAZEBO_16) {
        if (figure->icon == PRINCESS) return (ScenePoint){145, 85};
    }
    const RoomFloor *floor = room_floor(background);
    if (floor && floor->left.y) return figure->at.x < SCREEN_W / 2 ? floor->left : floor->right;
    return figure->at;
}

static void draw_encounter(const Encounter *figure, unsigned room, const Color *background, unsigned focused) {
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
        if ((figure->chapter == 2 && figure->icon == OLD_MAN && room == ZORK3_ENGRAVINGS_ROOM) ||
            (figure->chapter == 2 && figure->icon == DUNGEON_MASTER && room == ZORK3_PARAPET))
            ground_shadow(x + pose->width / 8, feet - 3, pose->width * 3 / 4);
    }
    bool mirrored = (figure->facing == FACE_LEFT && at.x < 111) ||
                    (figure->facing == FACE_RIGHT && at.x > 129);
    draw_masked_pixels(x, y, pose->width, pose->height, pose->pixels, mirrored);
    if (focused == figure->object) {
        report_focused(figure->object, x, y, pose->width, pose->height);
        corners(figure->object, x - 2, y - 2, pose->width + 4, pose->height + 4, 4);
    } else if (figure->icon == HOODED && (focused == ZORK3_HOOD || focused == ZORK3_CLOAK)) {
        bool kneeling = pose == &ArtHoodedKneeling;
        bool hood = focused == ZORK3_HOOD;
        int left = hood ? (kneeling ? 10 : 14) : 6;
        int top = hood ? 0 : 8;
        int width = hood ? 10 : (kneeling ? 23 : 21);
        int height = hood ? 12 : (kneeling ? 20 : 28);
        if (mirrored) left = pose->width - left - width;
        focus_feature_box(focused, x + left - 1, y + top - 1, width + 2, height + 2, 3);
    }
}

typedef struct {
    int x, y, width, height;
} ItemBounds;

static const SceneSprite *item_pose(unsigned chapter, unsigned object) {
    for (unsigned i = 0; i < sizeof(items) / sizeof(items[0]); i++) {
        const RoomItem *item = &items[i];
        if (item->chapter != chapter || item->object != object) continue;
        if (item->state == ITEM_WHEN_LIT && z_attr(object, ATTR_LIT)) return item->alternate;
        if (item->state == ITEM_WHEN_OPEN && z_attr(object, ATTR_OPEN)) return item->alternate;
        if (item->state == ITEM_WHEN_BOTTLE_FULL && z_parent(ZORK1_BOTTLE_WATER) == object) return item->alternate;
        if (item->state == ITEM_WHEN_SWORD_EMBEDDED && z_parent(ZORK3_SWORD) == object) return item->alternate;
        if (item->state == ITEM_WHEN_LIZARD_ASLEEP && z_global(ZORK2_LIZARD_ASLEEP)) return item->alternate;
        return item->art;
    }
    return NULL;
}

static ItemBounds item_bounds(const SceneSprite *art, ScenePoint at) {
    return (ItemBounds){at.x - art->width / 2, at.y - art->height, art->width, art->height};
}

static void draw_room_item(unsigned focused_object, const SceneSprite *art,
                           ItemBounds bounds, bool shadow, bool selected) {
    int x = bounds.x, y = bounds.y, width = bounds.width, height = bounds.height;
    if (shadow && width >= 10) ground_shadow(x + width / 8, y + height - 3, width * 3 / 4);
    draw_masked_pixels(x, y, width, height, art->pixels, false);
    if (selected) {
        report_focused(focused_object, x, y, width, height);
        corners(focused_object, x - 1, y - 1, width + 2, height + 2, 3);
    }
}

static void content_pixel(int x, int y, Color color) {
    if ((unsigned)x < SCREEN_W && (unsigned)y < SCREEN_H) pixel(x, y, color);
}

static void draw_boat_cargo(unsigned focused_object, const SceneSprite *art, ScenePoint at, bool selected) {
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

static void draw_contents_sprite(unsigned object, const SceneSprite *art, ScenePoint at,
                                unsigned max_width, unsigned max_height, bool selected);

static void draw_zork1_item_contents(unsigned object, ItemBounds bounds,
                                     const Targets *targets, unsigned focused) {
    int center = bounds.x + bounds.width / 2, baseline = bounds.y + bounds.height;
    if (object == ZORK1_COFFIN && z_parent(ZORK1_SCEPTRE) == object && in_scene(targets, ZORK1_SCEPTRE)) {
        ScenePoint at = {center - 2, baseline - 9};
        draw_room_item(ZORK1_SCEPTRE, &ArtSceptreInside, item_bounds(&ArtSceptreInside, at), false,
            focused == ZORK1_SCEPTRE);
    }
    if (object == ZORK1_BOTTLE && z_parent(ZORK1_BOTTLE_WATER) == object && focused == ZORK1_BOTTLE_WATER)
        focus_feature_box(focused, bounds.x - 1, bounds.y - 1, bounds.width + 2, bounds.height + 2, 2);
    if (object == ZORK1_SHAFT_BASKET && z_parent(ZORK1_COAL) == object && in_scene(targets, ZORK1_COAL))
        draw_contents_sprite(ZORK1_COAL, &ArtCoalPile, (ScenePoint){center, baseline - 4}, 11, 6,
            focused == ZORK1_COAL);

    if (object == ZORK1_BROWN_SACK || object == ZORK1_EGG || object == ZORK1_BROKEN_EGG || object == ZORK1_RED_BUOY ||
        object == ZORK1_TUBE) {
        for (unsigned i = 0; i < targets->count; i++) {
            unsigned child = targets->id[i];
            if (z_parent(child) != object) continue;
            const SceneSprite *art = item_pose(0, child);
            if (!art) continue;
            if (object == ZORK1_BROWN_SACK && child == ZORK1_GARLIC && z_attr(object, ATTR_OPEN)) {
                // Once opened, the clove is visible on the tabletop beside the sack.
                // Keep its native sprite size so the pre-pickup scene reads clearly.
                ScenePoint at = {center - 16, baseline};
                draw_room_item(child, art, item_bounds(art, at), false, child == focused);
                continue;
            }
            ScenePoint at = {center, baseline - 4};
            unsigned max_width = 9, max_height = 7;
            if (object == ZORK1_BROWN_SACK) {
                at.x += child == ZORK1_GARLIC ? -5 : 5;
                at.y -= 2;
                max_width = 8;
                max_height = 5;
            } else if (object == ZORK1_EGG || object == ZORK1_BROKEN_EGG) {
                at.y -= 3;
                max_width = 9;
                max_height = 7;
            } else if (object == ZORK1_RED_BUOY) {
                at.y -= 2;
                max_width = 8;
                max_height = 8;
            } else {
                at.y -= 1;
                max_width = 9;
                max_height = 5;
            }
            draw_contents_sprite(child, art, at, max_width, max_height, child == focused);
        }
    }
    if (object != ZORK1_MAGIC_BOAT) return;

    // These seats follow the hull, so cargo moves with the boat down the river.
    static const int8_t cargo_x[] = {-10, 0, 9, 3};
    static const int8_t cargo_y[] = {-13, -11, -9, -6};
    unsigned drawn = 0;
    for (unsigned i = 0; i < targets->count && drawn < sizeof(cargo_x); i++) {
        unsigned child = targets->id[i];
        if (z_parent(child) != object) continue;
        const SceneSprite *art = child == ZORK1_TAN_LABEL ? &ArtBoatLabelTan : item_pose(0, child);
        if (!art) continue;
        ScenePoint at = {center + cargo_x[drawn], baseline + cargo_y[drawn]};
        draw_boat_cargo(child, art, at, child == focused);
        drawn++;
    }
}

static void draw_contents_sprite(unsigned object, const SceneSprite *art, ScenePoint at,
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

static void draw_contents_marker(unsigned object, const SceneSprite *art, ScenePoint at,
                                 unsigned max_width, unsigned max_height) {
    ItemBounds bounds = contents_bounds(art, at, max_width, max_height);
    report_focused(object, bounds.x, bounds.y, bounds.width, bounds.height);
    corners(object, bounds.x - 1, bounds.y - 1, bounds.width + 2, bounds.height + 2, 2);
}

static void draw_zork2_item_contents(unsigned object, ItemBounds bounds,
                                    const Targets *targets, unsigned focused) {
    if (object == ZORK2_BRICK && z_parent(ZORK2_BLACK_STRING) == ZORK2_BRICK) {
        int x = bounds.x + bounds.width - 3, y = bounds.y + bounds.height / 2;
        fill(x - 3, y, 4, 1, SCENE_SHADOW);
        if (zork2_fuse_burning()) draw_fuse_spark(x, y);
        if (focused == ZORK2_BLACK_STRING) focus_feature_box(ZORK2_BLACK_STRING, x - 4, y - 6, 8, 10, 2);
        return;
    }
    if (object != ZORK2_STEEL_BOX && object != ZORK2_WOODEN_CHEST && object != ZORK2_PURPLE_BOOK) return;
    int center = bounds.x + bounds.width / 2, baseline = bounds.y + bounds.height;
    unsigned slot = 0, capacity = object == ZORK2_PURPLE_BOOK ? 1 : 4;
    for (unsigned i = 0; i < targets->count; i++) {
        unsigned child = targets->id[i];
        if (z_parent(child) != object) continue;
        const SceneSprite *art = item_pose(1, child);
        if (!art) continue;
        ScenePoint at = {center, baseline - (object == ZORK2_PURPLE_BOOK ? 3 : 7)};
        if (slot >= capacity) {
            // Show extra cargo in a separate inspection slot so the visible
            // contents keep their places even in an overfilled container.
            if (child != focused) continue;
            at.y -= 14;
        } else if (object != ZORK2_PURPLE_BOOK) {
            at.x += (slot & 1) ? 6 : -6;
            at.y -= (slot < 2) ? 5 : 0;
        }
        draw_contents_sprite(child, art, at, object == ZORK2_PURPLE_BOOK ? 12 : 10, object == ZORK2_PURPLE_BOOK ? 8 : 5,
                             child == focused);
        slot++;
    }
}

static void draw_zork3_item_contents(unsigned object, ItemBounds bounds,
                                    const Targets *targets, unsigned focused) {
    // The seat, dial and button are drawn as part of the time machine sprite,
    // so frame them wherever the machine itself was placed.
    if (object == ZORK3_GOLD_MACHINE && in_scene(targets, focused)) {
        if (focused == ZORK3_MACHINE_SEAT || focused == ZORK3_SEAT_121)
            focus_feature_box(focused, bounds.x + 26, bounds.y, 26, 14, 3);
        else if (focused == ZORK3_DIAL)
            focus_feature_box(focused, bounds.x + 9, bounds.y + 4, 8, 8, 3);
        else if (focused == ZORK3_BUTTON)
            focus_feature_box(focused, bounds.x + 4, bounds.y + 4, 7, 7, 3);
        return;
    }
    if (object != ZORK3_PEDESTAL) return;
    int center = bounds.x + bounds.width / 2;
    int baseline = bounds.y + bounds.height;
    fill(center - 9, baseline - 4, 18, 4, RGB(76, 75, 69));
    fill(center - 7, baseline - 13, 14, 9, RGB(126, 126, 118));
    fill(center - 10, baseline - 15, 20, 2, RGB(182, 171, 142));
    fill(center - 8, baseline - 14, 16, 1, RGB(211, 195, 159));
}

static void draw_z3_jewel_display(unsigned room, const Color *background,
                                  const Targets *targets, unsigned focused) {
    if ((room != ZORK3_JEWEL_947 && room != ZORK3_JEWEL_PRESENT && room != ZORK3_JEWEL_PAST) ||
        !in_scene(targets, ZORK3_PEDESTAL)) return;

    static const unsigned jewels[] = {111, 174, 180};
    static const int8_t shifts[] = {-10, 0, 10};
    bool behind_cage = background == art_jewel_room;
    int center = behind_cage ? 106 : 120;
    int baseline = behind_cage ? 71 : 66;
    bool focused_drawn = false;
    for (unsigned i = 0; i < sizeof(jewels) / sizeof(jewels[0]); i++) {
        unsigned object = jewels[i];
        if (!in_scene(targets, object) || z_parent(object) != ZORK3_PEDESTAL) continue;
        const SceneSprite *art = item_pose(2, object);
        if (!art) continue;
        draw_contents_sprite(object, art, (ScenePoint){center + shifts[i], baseline}, 13, 9, false);
        if (object == focused) focused_drawn = true;
    }

    // Restore the foreground cage bars over the jewels. The bars are part
    // of the background art; copying their original pixels keeps the props behind
    // the cage instead of making them appear to float in front of it.
    if (behind_cage) {
        static const uint8_t bars[] = {98, 99, 100, 111, 112, 113, 122, 123, 124};
        for (int row = baseline - 10; row <= baseline; row++) {
            unsigned source_row = (unsigned)(row - 5);
            for (unsigned i = 0; i < sizeof(bars); i++) {
                unsigned x = bars[i];
                Color sample = background[source_row * SCREEN_W + x];
                pixel(x, row, sample);
            }
        }
    }

    // Selection corners sit above the cage bars so the focused jewel stays easy
    // to identify while preserving the physical depth of the scene.
    if (focused_drawn) {
        unsigned index = 0;
        while (index < sizeof(jewels) / sizeof(jewels[0]) && jewels[index] != focused) index++;
        if (index < sizeof(jewels) / sizeof(jewels[0])) {
            const SceneSprite *art = item_pose(2, focused);
            if (art) draw_contents_marker(focused, art, (ScenePoint){center + shifts[index], baseline}, 13, 9);
        }
    }
}

static void draw_z3_beam(unsigned room, const Targets *targets) {
    if (room != ZORK3_BEAM_ROOM && room != ZORK3_BUTTON_ROOM) return;
    bool present = room == ZORK3_BUTTON_ROOM || in_scene(targets, ZORK3_RED_BEAM_OF_LIGHT);
    if (!present) return;
    bool interrupted = z_parent(ZORK3_SWORD) == ZORK3_BEAM_ROOM;
    int y = room == ZORK3_BEAM_ROOM ? 59 : 53;
    int left = room == ZORK3_BEAM_ROOM ? 103 : 109;
    int right = room == ZORK3_BEAM_ROOM ? 137 : 131;
    if (interrupted && room == ZORK3_BEAM_ROOM) {
        scene_segment((ScenePoint){left, y}, (ScenePoint){113, y}, RGB(255, 115, 83));
        scene_segment((ScenePoint){127, y}, (ScenePoint){right, y}, RGB(255, 115, 83));
        fill(left - 1, y - 1, 3, 3, RGB(239, 72, 62));
        fill(right - 1, y - 1, 3, 3, RGB(239, 72, 62));
    } else if (!interrupted) {
        scene_segment((ScenePoint){left, y}, (ScenePoint){right, y}, RGB(255, 88, 67));
        scene_segment((ScenePoint){left, y + 1}, (ScenePoint){right, y + 1}, RGB(217, 55, 48));
        fill(left - 1, y - 1, 3, 4, RGB(242, 89, 66));
        fill(right - 1, y - 1, 3, 4, RGB(242, 89, 66));
    }
}

static void draw_sundial_digit(unsigned digit, int x, int y) {
    static const uint8_t rows[8][5] = {
        {2, 6, 2, 2, 7}, {6, 1, 2, 4, 7}, {6, 1, 2, 1, 6}, {5, 5, 7, 1, 1},
        {7, 4, 6, 1, 6}, {3, 4, 6, 5, 2}, {7, 1, 2, 2, 2}, {2, 5, 2, 5, 2}
    };
    if (digit < 1 || digit > 8) return;
    for (int row = 0; row < 5; row++) {
        for (int col = 0; col < 3; col++) {
            if (!(rows[digit - 1][row] & (1u << (2 - col)))) continue;
            // The dark lower edge and warm upper glint make each mark read as cut into stone.
            pixel(x + col + 1, y + row + 1, RGB(75, 48, 27));
            pixel(x + col, y + row, row == 0 ? RGB(179, 129, 69) : RGB(93, 58, 31));
        }
    }
}

static void draw_z3_parapet(void) {
    static const uint8_t half_width[] = {
        54, 53, 53, 52, 51, 50, 49, 47, 46, 44, 42,
        40, 37, 34, 30, 26, 22, 17, 12, 6, 0
    };
    // Repaint the whole dial face as one pixel-art object so its numerals and grooves
    // share the same elliptical perspective, lighting, and stone palette.
    int cx = 120, cy = 68;
    for (int row = -20; row <= 20; row++) {
        unsigned depth = (unsigned)(row < 0 ? -row : row);
        int width = half_width[depth];
        int y = cy + row;
        Color face = row < -10 ? RGB(184, 128, 73) :
                     row < 0 ? RGB(177, 116, 61) :
                     row < 10 ? RGB(162, 99, 48) : RGB(145, 83, 40);
        fill(cx - width, y, width * 2 + 1, 1, RGB(75, 47, 27));
        if (width > 2) fill(cx - width + 2, y, (width - 2) * 2 + 1, 1, face);
        if (width > 7 && row < -13) fill(cx - width + 4, y, (width - 4) * 2 + 1, 1,
                                        RGB(199, 147, 88));
    }

    // Eight recessed dividers sit between the eight numbered sectors.
    static const int8_t edge_x[] = {20, 45, 45, 20, -20, -45, -45, -20};
    static const int8_t edge_y[] = {-16, -7, 7, 16, 16, 7, -7, -16};
    for (unsigned i = 0; i < 8; i++) {
        ScenePoint edge = {cx + edge_x[i], cy + edge_y[i]};
        scene_segment((ScenePoint){cx, cy + 1}, (ScenePoint){edge.x, edge.y + 1}, RGB(92, 57, 31));
        scene_segment((ScenePoint){cx - 1, cy}, (ScenePoint){edge.x - 1, edge.y}, RGB(194, 137, 76));
    }

    // Numerals sit at sector centers, not on top of the divider lines.
    static const int8_t dx[] = {0, 23, 32, 23, 0, -23, -32, -23};
    static const int8_t dy[] = {-13, -9, 0, 9, 13, 9, 0, -9};
    for (unsigned i = 0; i < 8; i++)
        draw_sundial_digit(i + 1, cx + dx[i] - 1, cy + dy[i] - 2);

    unsigned selected = visual_state_parapet_dial();
    if (selected < 1 || selected > 8) selected = 1;
    unsigned direction = selected - 1;
    ScenePoint start = {cx + dx[direction] / 8, cy + dy[direction] / 8};
    ScenePoint tip = {cx + dx[direction] * 3 / 4, cy + dy[direction] * 3 / 4};
    scene_segment((ScenePoint){start.x + 1, start.y + 1}, (ScenePoint){tip.x + 1, tip.y + 1},
                  RGB(77, 46, 24));
    scene_segment(start, tip, SCENE_GOLD);
    scene_segment((ScenePoint){tip.x, tip.y}, (ScenePoint){tip.x - dx[direction] / 8 - dy[direction] / 8,
                  tip.y - dy[direction] / 8 + dx[direction] / 8}, RGB(250, 210, 123));
    scene_segment((ScenePoint){tip.x, tip.y}, (ScenePoint){tip.x - dx[direction] / 8 + dy[direction] / 8,
                  tip.y - dy[direction] / 8 - dx[direction] / 8}, RGB(250, 210, 123));

    // Raised central button covers the pointer's pivot and catches the firelight.
    fill(cx - 5, cy - 2, 11, 5, RGB(80, 49, 27));
    fill(cx - 4, cy - 2, 9, 3, RGB(164, 102, 44));
    fill(cx - 3, cy - 3, 7, 1, RGB(218, 161, 82));
    fill(cx - 2, cy - 2, 5, 1, RGB(239, 184, 98));
    fill(cx - 3, cy + 1, 7, 1, RGB(125, 73, 33));
}

static void draw_z3_mirror_cues(void) {
    static const int8_t dx[] = {0, 1, 1, 1, 0, -1, -1, -1};
    static const int8_t dy[] = {-1, -1, 0, 1, 1, 1, 0, -1};
    unsigned direction = visual_state_mirror_arrow();
    int cx = 120, cy = 77;
    ScenePoint tip = {cx + dx[direction] * 8, cy + dy[direction] * 8};
    scene_segment((ScenePoint){cx, cy}, tip, SCENE_GOLD);
    scene_segment((ScenePoint){tip.x, tip.y}, (ScenePoint){tip.x - dx[direction] - dy[direction],
                  tip.y - dy[direction] + dx[direction]}, SCENE_GOLD);
    scene_segment((ScenePoint){tip.x, tip.y}, (ScenePoint){tip.x - dx[direction] + dy[direction],
                  tip.y - dy[direction] - dx[direction]}, SCENE_GOLD);

    // The short pole's hand grip rises above the rail when it is lifted.
    int pole_top = visual_state_mirror_pole_raised() ? 28 : 41;
    int pole_bottom = 55;
    fill(24, pole_top, 2, pole_bottom - pole_top, RGB(149, 98, 56));
    fill(23, pole_top, 4, 2, RGB(207, 161, 103));
    if (visual_state_mirror_pine_open()) {
        fill(178, 35, 18, 39, RGB(20, 25, 24));
        fill(176, 34, 2, 41, RGB(164, 116, 70));
        scene_segment((ScenePoint){179, 73}, (ScenePoint){194, 68}, RGB(101, 71, 48));
        scene_segment((ScenePoint){194, 68}, (ScenePoint){194, 38}, RGB(101, 71, 48));
    }
}

static void draw_z3_secret_door(void) {
    if (!z_attr(ZORK3_ENGRAVINGS_SECRET_DOOR, ATTR_OPEN)) return;
    fill(103, 36, 34, 44, RGB(17, 23, 24));
    box(103, 36, 34, 44, RGB(17, 23, 24), RGB(119, 104, 83));
    for (int step = 0; step < 6; step++) {
        int y = 72 - step * 5, inset = step * 2;
        fill(106 + inset, y, 28 - inset * 2, 1, RGB(125 + step * 8, 110 + step * 7, 87 + step * 5));
    }
}

static unsigned stand_socket_height(unsigned object) {
    if (object == ZORK2_OBSIDIAN_STAND) return 10;
    if (object == ZORK2_RUBY_STAND || object == ZORK2_DIAMOND_STAND ||
        object == ZORK2_SAPPHIRE_STAND) return 8;
    return 0;
}

static unsigned draw_stand_spheres(const ItemPlacement *stand, const Targets *targets, unsigned focused,
                                   ItemBounds *occupied, bool *drawn) {
    unsigned socket_height = stand_socket_height(stand->object);
    if (!socket_height) return 0;

    // Any crystal can be placed here. Additional occupants cluster around the base.
    static const int8_t shifts[] = {0, -14, 14, 28};
    unsigned rendered = 0;
    for (unsigned i = 0; i < targets->count; i++) {
        unsigned object = targets->id[i];
        if ((object != ZORK2_RUBY_SPHERE && object != ZORK2_DIAMOND_SPHERE &&
             object != ZORK2_SAPPHIRE_SPHERE && object != ZORK2_OBSIDIAN_SPHERE) ||
            z_parent(object) != stand->object) continue;
        const SceneSprite *art = item_pose(1, object);
        ScenePoint at = {stand->at.x + shifts[rendered], stand->at.y};
        if (!rendered) at.y -= socket_height;
        ItemBounds bounds = item_bounds(art, at);
        draw_room_item(object, art, bounds, rendered != 0, object == focused);
        occupied[rendered++] = bounds;
        drawn[object] = true;
    }
    return rendered;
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

static void draw_scaled_scene_sprite(const SceneSprite *art, int x, int y, int width, int height);

// Story-local targets whose object-tree parent is another room or container, but
// whose description and art place them in this room (thief's loot, the shared
// coal pile and diamond, the attic knife, the nest egg).
static const struct { uint8_t chapter; uint16_t room, object; } loose_extras[] = {
    {0, ZORK1_MACHINE_ROOM, ZORK1_DIAMOND}, {0, ZORK1_SHAFT_ROOM, ZORK1_DIAMOND}, {0, ZORK1_DRAFTY_ROOM, ZORK1_DIAMOND}
};

static bool loose_extra(unsigned chapter, unsigned room, unsigned object) {
    for (unsigned i = 0; i < sizeof(loose_extras) / sizeof(loose_extras[0]); i++)
        if (loose_extras[i].chapter == chapter && loose_extras[i].room == room &&
            loose_extras[i].object == object) return true;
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
    if (chapter == 1) {
        for (unsigned i = 0; i < sizeof(encounters) / sizeof(*encounters); i++) {
            const Encounter *figure = &encounters[i];
            if (figure->chapter != chapter || figure->icon == WIZARD ||
                !in_scene(targets, figure->object) || z_parent(figure->object) != room) continue;
            const SceneSprite *pose = encounter_pose(figure, room);
            ScenePoint at = encounter_position(figure, room, background);
            occupied[count++] = (ItemBounds){at.x - pose->width / 2 - 2, at.y - 12, pose->width + 4, 14};
        }
    }
    for (unsigned i = 0; i < sizeof(item_placements) / sizeof(item_placements[0]); i++) {
        const ItemPlacement *place = &item_placements[i];
        unsigned object = place->object;
        bool shared_hades_bodies = chapter == 0 && object == ZORK1_PILE_OF_BODIES &&
                                   (room == ZORK1_LAND_OF_THE_DEAD || room == ZORK1_HADES_GATE);
        if (chapter != place->chapter || room != place->room || drawn[object] || !in_scene(targets, object) ||
            (!shared_hades_bodies && z_parent(object) != place->parent)) continue;
        if (chapter == 2 && room == ZORK3_LAND_OF_SHADOW_30 && object == ZORK3_CLOAK &&
            in_scene(targets, ZORK3_HOODED_FIGURE)) {
            // The encounter sprite includes the cloak while the hooded figure
            // wears it. Don't also draw a loose cloak at its post-encounter spot.
            drawn[object] = true;
            continue;
        }
        // When the player is aboard, replace the shore-side boat sprite with
        // a foreground view from inside the boat (drawn after the room items).
        if (chapter == 0 && object == ZORK1_MAGIC_BOAT && z_parent(chapters[0].player) == ZORK1_MAGIC_BOAT) {
            drawn[object] = true;
            continue;
        }
        if (chapter == 1) {
            if ((object == ZORK2_BANK_PORTRAIT || object == ZORK2_SAPPHIRE_SPHERE) &&
                story_touched(chapter, object)) continue;
            // The story marks the mat not-described only while it is slid under the door.
            if (room == ZORK2_TINY_ROOM && object == ZORK2_PLACE_MAT && !z_attr(object, ATTR_NO_DESCRIPTION)) continue;
        }
        if (chapter == 2 && object == ZORK3_TORCH && story_touched(chapter, object)) continue;
        // These story props initially sit on scenery but share the room as a parent with dropped items.
        if (chapter == 0 && room == ZORK1_LIVING_ROOM && story_touched(chapter, object)) continue;
        if (chapter == 0 && room == ZORK1_STUDIO && object == ZORK1_OWNERS_MANUAL && story_touched(chapter, object))
            continue;
        if (chapter == 0 && room == ZORK1_DOME_ROOM && object == ZORK1_ROPE && !z_global(ZORK1_DOME_ROPE_TIED))
            continue;
        if (chapter == 2 && room == ZORK3_KEY_ROOM && object == ZORK3_STRANGE_KEY && story_touched(chapter, object))
            continue;
        // In the Clearing's covered state, the leaf pile is part of the
        // background illustration. Keep it selectable without drawing the
        // small inventory sprite over the larger scene art.
        if (chapter == 0 && room == ZORK1_GRATING_CLEARING && object == ZORK1_PILE_OF_LEAVES &&
            z_parent(object) == room && z_attr(ZORK1_GRATING, ZORK1_ATTR_INVISIBLE)) {
            occupied[count++] = (ItemBounds){94, 56, 52, 21};
            drawn[object] = true;
            continue;
        }
        if (chapter == 0 && object == ZORK1_COFFIN) {
            // Opening the coffin sets TOUCHBIT too. The story clears its pickup score only when taken.
            const uint8_t *value;
            if (z_property(object, ZORK1_TAKE_VALUE, &value) == 2 && !(value[0] || value[1])) continue;
        }
        const SceneSprite *art = place->special_art ? place->special_art : item_pose(chapter, object);
        if (!art) continue;
        ScenePoint at = place->at;
        if (chapter == 1 && object == ZORK2_LIZARD && z_attr(ZORK2_COBWEB_DOOR, ATTR_OPEN)) {
            at = (ScenePoint){145, 54};
            art = z_global(ZORK2_LIZARD_ASLEEP) ? &ArtLizardHeadAsleepOpen : &ArtLizardHeadAwakeOpen;
        }
        if (chapter == 0 && room == ZORK1_GRATING_CLEARING && object == ZORK1_PILE_OF_LEAVES &&
            in_scene(targets, ZORK1_GRATING))
            at.x += 48;
        ItemBounds bounds = item_bounds(art, at);
        bool selected = object == focused;
        if (chapter == 2 && object == ZORK3_SWORD_ROCK &&
            z_parent(ZORK3_SWORD) == object) {
            draw_room_item(object, art, bounds, place->shadow, false);
            if (focused == ZORK3_SWORD)
                focus_feature_box(focused, at.x - 8, bounds.y - 1, 19, 34, 3);
            else if (selected)
                focus_feature_box(object, bounds.x - 1, at.y - 29, bounds.width + 2, 30, 3);
            if (focus_measured()) return;
            occupied[count++] = bounds;
            drawn[object] = true;
            continue;
        }
        if (chapter == 0 && room == ZORK1_GALLERY && object == ZORK1_PAINTING) {
            // The old large frame is centered above an arch. The story painting
            // belongs on the smaller, lighter wall patch to the right.
            bounds = (ItemBounds){at.x - 12, at.y - 22, 24, 22};
            draw_scaled_scene_sprite(art, bounds.x, bounds.y, bounds.width, bounds.height);
            if (selected) {
                unsigned focus_object = selected ? focused : object;
                report_focused(focus_object, bounds.x, bounds.y, bounds.width, bounds.height);
                corners(focus_object, bounds.x - 1, bounds.y - 1, bounds.width + 2, bounds.height + 2, 3);
            }
        } else {
            draw_room_item(selected ? focused : object, art, bounds, place->shadow, selected);
        }
        if (chapter == 0 && room == ZORK1_STUDIO && object == ZORK1_OWNERS_MANUAL)
            pixel(at.x, bounds.y, RGB(92, 74, 57)); // Pin the manual to the wall.
        if (chapter == 0) draw_zork1_item_contents(object, bounds, targets, focused);
        if (chapter == 1) draw_zork2_item_contents(object, bounds, targets, focused);
        if (chapter == 2) draw_zork3_item_contents(object, bounds, targets, focused);
        if (focus_measured()) return;
        occupied[count++] = bounds;
        drawn[object] = true;
        if (chapter == 1 && room == ZORK2_WORKROOM)
            count += draw_stand_spheres(place, targets, focused, occupied + count, drawn);
        if (focus_measured()) return;
    }
    const RoomFloor *floor = room_floor(background);
    if (!floor || !floor->left.y) return;
    // Assign floor slots in target order so cycling focus cannot move items.
    for (unsigned i = 0; i < targets->count; i++) {
        unsigned object = targets->id[i];
        bool extra = loose_extra(chapter, room, object);
        if (object >= sizeof(drawn) / sizeof(drawn[0]) || drawn[object] ||
            (!extra && (z_parent(object) != room ||
             (!z_attr(object, ATTR_PORTABLE) && !(chapter == 2 && object == ZORK3_GOLD_MACHINE))))) continue;
        // The boat has no shore-side placement in several river rooms, so it
        // reaches this generic dropped-item pass while the player is aboard.
        // The interior POV below already depicts the boat around the player.
        if (chapter == 0 && object == ZORK1_MAGIC_BOAT && z_parent(chapters[0].player) == ZORK1_MAGIC_BOAT) {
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
        if (chapter == 0) draw_zork1_item_contents(object, bounds, targets, focused);
        if (chapter == 1) draw_zork2_item_contents(object, bounds, targets, focused);
        if (chapter == 2) draw_zork3_item_contents(object, bounds, targets, focused);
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
        if (chapter == 1) draw_zork2_item_contents(focused, focused_bounds, targets, focused);
        if (chapter == 2) draw_zork3_item_contents(focused, focused_bounds, targets, focused);
    }
    if (focused_compact) draw_contents_sprite(focused, focused_compact, focused_compact_at, 20, 18, true);
}

static void draw_zork1_trophy_case(const Targets *targets, unsigned focused) {
    if (!in_scene(targets, ZORK1_TROPHY_CASE) || z_parent(ZORK1_TROPHY_CASE) != ZORK1_LIVING_ROOM) return;
    unsigned slot = 0;
    for (unsigned i = 0; i < targets->count; i++) {
        unsigned object = targets->id[i];
        if (z_parent(object) != ZORK1_TROPHY_CASE) continue;
        if (object == ZORK1_ANCIENT_MAP) continue; // The ancient map has its own full-size case placement.
        const SceneSprite *art = item_pose(0, object);
        if (!art) continue;
        if (slot >= 40) break;
        unsigned column = slot % 8, row = slot / 8;
        draw_contents_sprite(object, art, (ScenePoint){158 + (int)column * 6, 43 - (int)row * 5},
                             5, 4, object == focused);
        slot++;
    }
}

static void draw_menhir(unsigned focused) {
    // MENHIR-POSITION in the bundled Zork II story tracks movement and levitation.
    unsigned position = z_global(ZORK2_MENHIR_POSITION);
    if (position == 2 || z_parent(ZORK2_MENHIR_166) == ZORK2_PENTAGRAM_ROOM) return;
    const SceneSprite *art = position == 1 ? &ArtMenhirFallen : &ArtMenhirUpright;
    ScenePoint at = position == 1 ? (ScenePoint){100, 83} : (ScenePoint){40, position == 3 ? 64 : 79};
    ItemBounds bounds = item_bounds(art, at);
    // In Release 63, waving the wand at the upright menhir sets G63 to -1
    // until the follow-up "float" command. That is the short-lived dim-glow state.
    bool enchanted = position == 0 && z_global(ZORK2_MENHIR_ENCHANTED) == 0xffff;
    if (enchanted) {
        Color aura = RGB(119, 168, 143);
        tint_rect(bounds.x - 4, bounds.y + 7, bounds.width + 8, bounds.height - 14, aura, 1);
        tint_rect(bounds.x - 2, bounds.y + 10, bounds.width + 4, bounds.height - 20,
                  RGB(147, 190, 153), 2);
        for (int y = bounds.y + 9; y < bounds.y + bounds.height - 8; y += 5) {
            pixel(bounds.x - 2, y, aura);
            pixel(bounds.x + bounds.width + 1, y + 2, aura);
        }
    }
    draw_room_item(focused, art, bounds, position != 3, focused == ZORK2_MENHIR_84 || focused == ZORK2_MENHIR_166);
    if (position != 1)
        label(at.x - 1, bounds.y + art->height / 3, "F", enchanted ? RGB(157, 207, 167) : SCENE_EDGE);
}

static void draw_grating(unsigned room, const Targets *targets, unsigned focused) {
    if (room == ZORK1_GRATING_CLEARING) {
        if (focused == ZORK1_GRATING && in_scene(targets, ZORK1_GRATING)) {
            report_focused_feature(ZORK1_GRATING, 102, 56, 36, 19);
            corners(29, 102, 56, 36, 19, 3);
        }
        if (focused == ZORK1_PILE_OF_LEAVES && in_scene(targets, ZORK1_PILE_OF_LEAVES) &&
            z_parent(ZORK1_PILE_OF_LEAVES) == room && z_attr(ZORK1_GRATING, ZORK1_ATTR_INVISIBLE)) {
            report_focused_feature(ZORK1_PILE_OF_LEAVES, 94, 56, 52, 21);
            corners(157, 94, 56, 52, 21, 3);
        }
    } else if (room == ZORK1_GRATING_ROOM && focused == ZORK1_GRATING && in_scene(targets, ZORK1_GRATING)) {
        report_focused_feature(ZORK1_GRATING, 56, 15, 128, 25);
        corners(29, 56, 15, 128, 25, 3);
    }
}

static void draw_shaft_chain(unsigned room) {
    bool raised = z_parent(ZORK1_SHAFT_BASKET) == ZORK1_SHAFT_ROOM;
    int x = room == ZORK1_SHAFT_ROOM ? 80 : 119;
    int end = room == ZORK1_SHAFT_ROOM ? (raised ? 56 : 81) : (raised ? 28 : 65);
    for (int y = room == ZORK1_SHAFT_ROOM ? 28 : 15; y < end; y += 4) {
        pixel(x - 1, y, SCENE_EDGE);
        pixel(x, y + 1, SCENE_STEEL);
        pixel(x, y + 2, SCENE_STEEL);
        pixel(x - 1, y + 3, SCENE_SHADOW);
    }
    if (room == ZORK1_SHAFT_ROOM) {
        // The winch at the right rim drives a crossarm over the basket.
        scene_segment((ScenePoint){80, 27}, (ScenePoint){164, 21}, RGB(40, 37, 32));
        scene_segment((ScenePoint){80, 25}, (ScenePoint){164, 19}, RGB(104, 98, 83));
        scene_segment((ScenePoint){80, 24}, (ScenePoint){164, 18}, RGB(155, 144, 114));
        box(76, 23, 9, 8, RGB(88, 82, 69), RGB(47, 43, 36));
        pixel(80, 26, RGB(174, 159, 125));
    }
}

static void draw_hanging_rope(int x, int top, int end) {
    for (int y = top; y <= end; y++) {
        pixel(x - 1, y, RGB(75, 49, 31));
        pixel(x, y, y % 5 == 0 ? RGB(151, 103, 63) : RGB(224, 177, 116));
    }
}

static void draw_z3_cliff_rope(unsigned room, const Targets *targets) {
    if (room == ZORK3_CLIFF_TOP && in_scene(targets, ZORK3_ROPE_47) && z_parent(ZORK3_ROPE_47) == room) {
        // Wrap the tree and lead the rope over the lip on the west side.
        scene_segment((ScenePoint){38, 50}, (ScenePoint){61, 57}, RGB(75, 49, 31));
        scene_segment((ScenePoint){38, 49}, (ScenePoint){61, 56}, RGB(224, 177, 116));
        scene_segment((ScenePoint){61, 56}, (ScenePoint){48, 67}, RGB(224, 177, 116));
        draw_hanging_rope(48, 67, 89);
        focus_feature_box(ZORK3_ROPE_47, 35, 46, 30, 44, 4);
    }
    if (room == ZORK3_CLIFF_LEDGE && in_scene(targets, ZORK3_ROPE_137)) {
        int end = story_cliff_rope_lowered() ? 76 : 49;
        scene_segment((ScenePoint){179, 36}, (ScenePoint){174, 40}, RGB(224, 177, 116));
        draw_hanging_rope(174, 40, end);
        focus_feature_box(ZORK3_ROPE_137, 170, 33, 13, end - 30, 3);
    }
}

static void draw_dam_indicator(unsigned focused) {
    bool enabled = z_global(ZORK1_DAM_BUTTON_ON) != 0;
    Color glass = enabled ? RGB(106, 213, 114) : RGB(63, 92, 58);
    fill(116, 56, 8, 5, SCENE_SHADOW);
    fill(117, 56, 6, 1, SCENE_STEEL);
    fill(117, 57, 6, 3, glass);
    pixel(118, 57, enabled ? RGB(223, 255, 191) : SCENE_EDGE);
    if (focused == ZORK1_GREEN_BUBBLE) focus_feature_box(ZORK1_GREEN_BUBBLE, 114, 54, 12, 9, 3);
}

static void draw_maintenance_buttons(unsigned focused) {
    static const struct { uint8_t id, x; Color color; } buttons[] = {
        {225, 99, RGB(92, 156, 203)}, {63, 119, RGB(211, 181, 78)},
        {151, 139, RGB(149, 103, 68)}, {212, 160, RGB(188, 77, 60)},
    };
    for (unsigned i = 0; i < sizeof(buttons) / sizeof(buttons[0]); i++) {
        int x = buttons[i].x;
        fill(x - 3, 35, 7, 4, buttons[i].color);
        fill(x - 2, 34, 5, 1, buttons[i].color);
        fill(x - 2, 39, 5, 1, SCENE_SHADOW);
        pixel(x - 2, 35, RGB(235, 220, 177));
        if (focused == buttons[i].id) focus_feature_box(buttons[i].id, x - 6, 31, 13, 12, 3);
    }
}

static void draw_maintenance_water(unsigned focused) {
    unsigned level = z_global(ZORK1_MAINTENANCE_WATER_LEVEL);
    if (level == 0 || level > 14) return;
    int surface = 89 - 3 * level;
    tint_rect(0, surface, SCREEN_W, 91 - surface, RGB(49, 104, 112), 8);
    tint_rect(0, surface, SCREEN_W, 1, RGB(130, 172, 170), 9);
    for (int y = surface + 3; y < 90; y += 5) {
        tint_rect(17 + (y & 7) * 3, y, 80, 1, RGB(163, 193, 177), 5);
        tint_rect(140 - (y & 7) * 2, y + 1, 65, 1, RGB(163, 193, 177), 5);
    }
    if (surface > 53) {
        tint_rect(187, 51, 3, surface - 51, RGB(125, 186, 188), 7);
        if (focused == ZORK1_LEAK) focus_feature_box(ZORK1_LEAK, 184, 49, 9, surface - 47, 2);
    }
}

static void draw_vehicle_contents(unsigned parent, const Targets *targets, unsigned focused,
                                  ScenePoint first, int spacing, unsigned capacity,
                                  unsigned width, unsigned height) {
    unsigned slot = 0;
    for (unsigned i = 0; i < targets->count; i++) {
        unsigned child = targets->id[i];
        if (child == ZORK2_PLAYER || (parent == ZORK2_BUCKET && child == ZORK2_WATER_186) || z_parent(child) != parent)
            continue;
        const SceneSprite *art = item_pose(1, child);
        if (!art) continue;
        if (slot >= capacity && child != focused) continue;
        unsigned visible_slot = slot < capacity ? slot : capacity;
        draw_contents_sprite(child, art, (ScenePoint){first.x + (int)visible_slot * spacing, first.y},
                             width, height, focused == child);
        slot++;
    }
}

static void draw_z2_bucket_bail(int center_x, int rim_y) {
    const Color iron_shadow = RGB(48, 48, 44);
    const Color iron = RGB(124, 126, 114);
    const Color iron_highlight = RGB(183, 166, 126);
    ScenePoint arch[] = {
        {center_x - 8, rim_y + 4}, {center_x - 8, rim_y + 1},
        {center_x - 5, rim_y - 3}, {center_x, rim_y - 5},
        {center_x + 5, rim_y - 3}, {center_x + 8, rim_y + 1},
        {center_x + 8, rim_y + 4}
    };
    for (unsigned i = 0; i + 1 < sizeof(arch) / sizeof(arch[0]); i++)
        scene_segment(arch[i], arch[i + 1], iron_shadow);
    for (unsigned i = 0; i + 1 < sizeof(arch) / sizeof(arch[0]); i++) {
        ScenePoint a = {arch[i].x + 1, arch[i].y};
        ScenePoint b = {arch[i + 1].x + 1, arch[i + 1].y};
        scene_segment(a, b, iron);
    }
    pixel(center_x, rim_y - 5, iron_highlight);
}

static void draw_z2_bucket_tether(int center_x, int end_y) {
    int length = end_y - 10 + 1;
    if (length <= 0) return;
    fill(center_x - 2, 10, 5, length, RGB(48, 37, 29));
    fill(center_x - 1, 10, 3, length, RGB(122, 82, 48));
    fill(center_x, 10, 1, length, RGB(194, 145, 81));
    for (int y = 12; y + 2 < end_y; y += 4) {
        pixel(center_x - 1, y, RGB(177, 126, 69));
        pixel(center_x + 1, y + 2, RGB(75, 52, 34));
    }
}

static void draw_zork2_bucket(unsigned room, const Targets *targets, unsigned focused) {
    if ((room != ZORK2_CIRCULAR_ROOM && room != ZORK2_TOP_OF_WELL) || !in_scene(targets, ZORK2_BUCKET) ||
        z_parent(ZORK2_BUCKET) != room)
        return;
    if (z_parent(ZORK2_PLAYER) == ZORK2_BUCKET) {
        const SceneSprite *rim = &ArtBucketPovRim;
        draw_room_item(ZORK2_BUCKET, rim, item_bounds(rim, (ScenePoint){120, 90}), false, focused == ZORK2_BUCKET);
        draw_vehicle_contents(52, targets, focused, (ScenePoint){65, 81}, 22, 6, 18, 11);
        if (z_parent(ZORK2_WATER_186) == ZORK2_BUCKET) {
            fill(111, 84, 18, 2, RGB(40, 75, 79));
            fill(108, 86, 24, 2, RGB(49, 91, 94));
            fill(112, 88, 16, 1, RGB(36, 69, 75));
            fill(117, 85, 9, 1, RGB(99, 140, 133));
            if (focused == ZORK2_WATER_186) focus_feature_box(ZORK2_WATER_186, 106, 82, 28, 9, 2);
        }
        return;
    }
    const SceneSprite *art = &ArtBucketWooden;
    ScenePoint at = room == ZORK2_TOP_OF_WELL ? (ScenePoint){82, 82} : (ScenePoint){141, 86};
    ItemBounds bounds = item_bounds(art, at);
    if (room == ZORK2_CIRCULAR_ROOM) {
        // From the foot chamber, the bucket hangs directly below the unseen
        // wellhead. The braided cable reaches the bail at the top of the scene.
        draw_z2_bucket_tether(at.x, bounds.y - 3);
    }
    draw_room_item(ZORK2_BUCKET, art, bounds, room == ZORK2_CIRCULAR_ROOM, focused == ZORK2_BUCKET);
    // The handle is raised while suspended and gives the rope a visible anchor.
    draw_z2_bucket_bail(at.x, bounds.y + 2);
    if (z_parent(ZORK2_WATER_186) == ZORK2_BUCKET) {
        // The story specifies a puddle, not a bucket filled to its rim.
        int y = bounds.y + 8;
        fill(at.x - 5, y, 10, 1, RGB(42, 83, 91));
        fill(at.x - 3, y + 1, 6, 1, RGB(79, 119, 128));
        if (focused == ZORK2_WATER_186) focus_feature_box(ZORK2_WATER_186, at.x - 7, y - 1, 14, 4, 2);
    }
    draw_vehicle_contents(52, targets, focused, (ScenePoint){at.x - 6, bounds.y + 10}, 6, 3, 5, 5);
}

static void scene_segment(ScenePoint a, ScenePoint b, Color color) {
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

static void wire_segment(ScenePoint a, ScenePoint b) { scene_segment(a, b, SCENE_STEEL); }

static void draw_z2_well_etchings(unsigned focused) {
    int left = 23, top = 63;
    for (int offset = 0; offset <= 34; offset += 7) {
        int x = left + offset;
        ScenePoint crest = {x + 2, top + offset / 9};
        scene_segment((ScenePoint){x, crest.y + 3}, crest, RGB(65, 59, 48));
        scene_segment(crest, (ScenePoint){x + 4, crest.y + 3}, RGB(134, 120, 94));
        pixel(x + 2, crest.y + 4, RGB(69, 63, 52));
    }
    if (focused == ZORK2_WALL_WITH_ETCHINGS_191)
        focus_feature_box(ZORK2_WALL_WITH_ETCHINGS_191, left - 2, top - 2, 43, 13, 2);
}

static void draw_scaled_scene_sprite(const SceneSprite *art, int x, int y, int width, int height) {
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

static void draw_z3_guardians(unsigned room, unsigned focused) {
    int left_center, right_center, width, height, baseline;
    switch (room) {
        case ZORK3_GUARDIANS_HALL:
            // The player is passing between the pair, so they stand at full scale
            // on the near alcove floors.
            left_center = 44; right_center = 196; width = 38; height = 59; baseline = 82;
            break;
        case ZORK3_GUARDIANS_SOUTH:
            // From the mirror side, the same statues are farther up the corridor.
            left_center = 62; right_center = 178; width = 25; height = 39; baseline = 76;
            break;
        case ZORK3_GUARDIANS_NORTH:
            // From the north approach, they remain distant but slightly larger.
            left_center = 60; right_center = 180; width = 29; height = 44; baseline = 72;
            break;
        default:
            return;
    }
    int left_x = left_center - width / 2;
    int right_x = right_center - width / 2;
    int top = baseline - height;
    draw_scaled_scene_sprite(&ArtGuardiansLeft, left_x, top, width, height);
    draw_scaled_scene_sprite(&ArtGuardiansRight, right_x, top, width, height);
    if (focused == ZORK3_GUARDIANS) {
        // The target is the identical pair; frame both statues as one object.
        int x = left_x < right_x ? left_x : right_x;
        int right = (left_x > right_x ? left_x : right_x) + width;
        report_focused(ZORK3_GUARDIANS, x, top, right - x, height);
        corners(152, x - 2, top - 2, right - x + 4, height + 4, 4);
    }
}

static void draw_z3_unfinished_museum(unsigned room, const Targets *targets, unsigned focused) {
    if (room != ZORK3_TECHNOLOGY_PAST) return;
    static const struct {
        unsigned object;
        const SceneSprite *art;
        ScenePoint at;
        bool shadow;
    } exhibits[] = {
        {219, &ArtMuseumPlaqueMounted, {207, 44}, false},
        {92, &ArtMuseumGreyMachineExhibit, {47, 76}, true},
        {132, &ArtMuseumBlackMachineExhibit, {195, 72}, true},
    };
    for (unsigned i = 0; i < sizeof(exhibits) / sizeof(*exhibits); i++) {
        unsigned object = exhibits[i].object;
        if (z_parent(object) != room || !in_scene(targets, object)) continue;
        const SceneSprite *art = exhibits[i].art;
        draw_room_item(object, art, item_bounds(art, exhibits[i].at),
                       exhibits[i].shadow, focused == object);
    }
}

static void draw_z3_prison_master(unsigned room, const Targets *targets, unsigned focused) {
    if (room != ZORK3_PRISON_CELL || !z_attr(ZORK3_CELL_DOOR, ATTR_OPEN) || !in_scene(targets, ZORK3_DUNGEON_MASTER_11))
        return;
    // He stays in the corridor when the player enters the cell. Through the
    // open doorway he is visible at a distance; the closed door occludes him.
    ground_shadow(222, 58, 12);
    draw_scaled_scene_sprite(&ArtMasterEncounter, 222, 34, 12, 25);
    if (focused == ZORK3_DUNGEON_MASTER_11) report_focused(ZORK3_DUNGEON_MASTER_11, 222, 34, 12, 25);
}

static void draw_zork2_balloon(unsigned room, const Targets *targets, unsigned focused) {
    if (z_parent(ZORK2_BALLOON) != room || !in_scene(targets, ZORK2_BALLOON)) return;
    bool aboard = z_parent(ZORK2_PLAYER) == ZORK2_BALLOON;
    bool inflated = z_global(ZORK2_BALLOON_INFLATED);
    const SceneSprite *art = aboard ? &ArtBalloonBasketPov :
                            inflated ? &ArtBalloonInflatedVehicle : &ArtBalloonDeflatedVehicle;
    ScenePoint at = aboard ? (ScenePoint){120, 90} :
                    (room == ZORK2_NARROW_LEDGE ||
                        room == ZORK2_WIDE_LEDGE) ? (ScenePoint){109, 89} : (ScenePoint){165, 89};
    ItemBounds bounds = item_bounds(art, at);
    draw_room_item(ZORK2_BALLOON, art, bounds, !aboard, aboard && focused == ZORK2_BALLOON);
    if (aboard && inflated) {
        const SceneSprite *envelope = &ArtBalloonEnvelopeOpenMouth;
        ItemBounds canopy = item_bounds(envelope, (ScenePoint){120, 22});
        int clipped_rows = 15 - canopy.y;
        wire_segment((ScenePoint){97, 19}, (ScenePoint){83, 70});
        wire_segment((ScenePoint){143, 19}, (ScenePoint){155, 70});
        draw_masked_pixels(canopy.x, 15, canopy.width, canopy.height - clipped_rows,
                           envelope->pixels + clipped_rows * canopy.width, false);
        if (focused == ZORK2_CLOTH_BAG)
            focus_feature_box(ZORK2_CLOTH_BAG, canopy.x - 1, 15, canopy.width + 2,
                              canopy.height - clipped_rows + 1, 3);
    } else if (aboard) {
        const SceneSprite *bag = &ArtBalloonClothBagDeflated;
        draw_room_item(ZORK2_CLOTH_BAG, bag, item_bounds(bag, (ScenePoint){90, 87}), false, focused == ZORK2_CLOTH_BAG);
    } else if (focused == ZORK2_BALLOON || focused == ZORK2_CLOTH_BAG) {
        if (inflated && focused == ZORK2_CLOTH_BAG)
            focus_feature_box(ZORK2_CLOTH_BAG, bounds.x - 1, bounds.y - 1, bounds.width + 2, bounds.height - 19, 3);
        else if (inflated)
            focus_feature_box(ZORK2_BALLOON, at.x - 13, 70, 26, 21, 3);
        else if (focused == ZORK2_CLOTH_BAG)
            focus_feature_box(ZORK2_CLOTH_BAG, at.x - 10, 51, 39, 39, 3);
        else
            focus_feature_box(ZORK2_BALLOON, bounds.x - 1, bounds.y - 1, 26, bounds.height + 2, 3);
    }
    if (aboard) {
        draw_vehicle_contents(169, targets, focused, (ScenePoint){62, 76}, 20, 6, 17, 10);
    } else draw_vehicle_contents(169, targets, focused, (ScenePoint){at.x - 6, 82}, 5, 3, 4, 4);
    int burner_x = aboard ? 173 : at.x, burner_y = aboard ? 78 : 81;
    if (z_parent(ZORK2_NEWSPAPER) == ZORK2_RECEPTACLE && in_scene(targets, ZORK2_NEWSPAPER)) {
        const SceneSprite *paper = &ArtBalloonNewspaperKindling;
        draw_contents_sprite(ZORK2_NEWSPAPER, paper, (ScenePoint){burner_x, burner_y},
                             aboard ? 15 : 8, aboard ? 18 : 9, focused == ZORK2_NEWSPAPER);
        if (z_attr(ZORK2_NEWSPAPER, ATTR_LIT)) {
            int flame_y = burner_y - (aboard ? 18 : 9);
            fill(burner_x + 2, flame_y + 1, 3, 4, RGB(210, 114, 43));
            fill(burner_x + 3, flame_y - 1, 1, 5, RGB(242, 190, 92));
            pixel(burner_x + 3, flame_y + 1, SCENE_CREAM);
        }
    }
    ScenePoint basket = aboard ? (ScenePoint){199, 78} : (ScenePoint){at.x + 9, 82};
    if (in_scene(targets, ZORK2_BRAIDED_WIRE)) {
        bool moored = (room == ZORK2_NARROW_LEDGE || room == ZORK2_WIDE_LEDGE) && z_global(ZORK2_BALLOON_TIED);
        ScenePoint end = moored ? (room == ZORK2_NARROW_LEDGE ? (ScenePoint){90, 43} : (ScenePoint){146, 78}) :
                                  (ScenePoint){basket.x + 13, basket.y + 10};
        ScenePoint bend = moored ? end : (ScenePoint){basket.x + 9, basket.y + 3};
        wire_segment(basket, bend);
        if (!moored) wire_segment(bend, end);
        int left = basket.x < end.x ? basket.x : end.x;
        int right = basket.x > end.x ? basket.x : end.x;
        int top = basket.y < end.y ? basket.y : end.y;
        int bottom = basket.y > end.y ? basket.y : end.y;
        if (focused == ZORK2_BRAIDED_WIRE) focus_feature_box(ZORK2_BRAIDED_WIRE, left - 2, top - 2,
                                              right - left + 5, bottom - top + 4, 2);
    }
    if (focused == ZORK2_RECEPTACLE) focus_feature_box(ZORK2_RECEPTACLE, burner_x - 8, burner_y - 2, 17,
                                         91 - (burner_y - 2), 2);
}

static void draw_zork2_cage(void) {
    tint_rect(0, 72, SCREEN_W, 18, RGB(144, 157, 134), 1);
    // The room is reached only after the cage drops. The transcript says the
    // gas starts immediately, so show it low behind the bars on every visit.
    tint_rect(0, 78, SCREEN_W, 10, RGB(123, 153, 91), 5);
    unsigned drift = (visual_frame >> 3) & 7;
    Color gas_edge = RGB(91, 128, 89), gas_light = RGB(144, 174, 105);
    for (int i = 0; i < 3; i++) {
        int y = 79 + i * 3;
        int offset = (int)((drift + i * 3) & 7);
        scene_segment((ScenePoint){3 + offset, y + 1}, (ScenePoint){22 + offset, y - 1}, gas_edge);
        scene_segment((ScenePoint){22 + offset, y - 1}, (ScenePoint){42 + offset, y + 1}, gas_light);
        scene_segment((ScenePoint){136 - offset, y + 1}, (ScenePoint){157 - offset, y - 1}, gas_edge);
        scene_segment((ScenePoint){157 - offset, y - 1}, (ScenePoint){179 - offset, y + 1}, gas_light);
    }
    for (int x = 23; x < SCREEN_W; x += 40) {
        fill(x, 17, 4, 73, RGB(48, 60, 63));
        fill(x + 1, 17, 1, 73, RGB(151, 167, 169));
        fill(x + 2, 17, 1, 73, RGB(88, 111, 117));
    }
    fill(0, 18, SCREEN_W, 3, RGB(73, 91, 95));
    fill(0, 87, SCREEN_W, 3, RGB(73, 91, 95));
}

static void draw_z2_oak_door_hardware(unsigned room, unsigned focused) {
    bool tiny = room == ZORK2_TINY_ROOM;
    bool open = z_attr(ZORK2_OAK_DOOR, ATTR_OPEN);
    unsigned lid = tiny ? 112 : 109;
    unsigned keyhole = tiny ? 130 : 108;
    int x = tiny ? 132 : 80, y = tiny ? 62 : 55;
    bool lid_open = z_attr(lid, ATTR_OPEN);
    Color iron = RGB(123, 114, 94);
    if (lid_open || open) {
        fill(x - 2, y - 2, 5, 5, iron);
        pixel(x, y, SCENE_SHADOW);
        pixel(x, y + 1, SCENE_SHADOW);
        scene_segment((ScenePoint){x + 3, y - 4}, (ScenePoint){x + 5, y - 2}, SCENE_STEEL);
    } else {
        fill(x - 2, y - 2, 5, 5, iron);
        pixel(x + 1, y + 1, SCENE_SHADOW);
    }
    if (focused == keyhole) focus_feature_box(keyhole, x - 3, y - 3, 7, 7, 2);
    if (focused == lid) {
        if (lid_open || open) focus_feature_box(lid, x + 2, y - 5, 5, 5, 2);
        else focus_feature_box(lid, x - 4, y - 4, 9, 9, 2);
    }
    if (tiny) {
        if (open) {
            // The barred inset is foreshortened on the open oak leaf.
            fill(176, 35, 5, 12, RGB(32, 29, 24));
            fill(177, 35, 1, 12, iron);
            fill(179, 35, 1, 12, iron);
        }
        if (focused == ZORK2_OAK_DOOR)
            focus_feature_box(ZORK2_OAK_DOOR, open ? 170 : 135, 21, open ? 20 : 53, 65, 3);
        if (focused == ZORK2_BARRED_WINDOW)
            focus_feature_box(ZORK2_BARRED_WINDOW, open ? 174 : 148, open ? 33 : 30, open ? 9 : 29, 17, 2);
    }
}

static void draw_z2_door_cobwebs(unsigned room) {
    int x = room == ZORK2_GUARDED_ROOM ? 142 : 182;
    int y = 22;
    Color silk = RGB(157, 148, 128);
    const ScenePoint spokes[] = {{x + 24, y + 1}, {x + 22, y + 8},
                                 {x + 14, y + 15}, {x + 5, y + 21}};
    for (unsigned i = 0; i < sizeof(spokes) / sizeof(*spokes); i++)
        scene_segment((ScenePoint){x, y}, spokes[i], silk);
    scene_segment((ScenePoint){x + 15, y + 1}, (ScenePoint){x + 13, y + 5}, silk);
    scene_segment((ScenePoint){x + 13, y + 5}, (ScenePoint){x + 8, y + 9}, silk);
    scene_segment((ScenePoint){x + 8, y + 9}, (ScenePoint){x + 3, y + 13}, silk);
}

static void draw_zork2_cues(unsigned room, const Targets *targets, unsigned focused) {
    draw_zork2_bucket(room, targets, focused);
    draw_zork2_balloon(room, targets, focused);
    if (room == ZORK2_TOP_OF_WELL) draw_z2_well_etchings(focused);
    if ((room == ZORK2_NARROW_LEDGE && in_scene(targets, ZORK2_HOOK_88)) || (room == ZORK2_WIDE_LEDGE &&
        in_scene(targets, ZORK2_HOOK_65))) {
        int x = room == ZORK2_NARROW_LEDGE ? 90 : 146, y = room == ZORK2_NARROW_LEDGE ? 43 : 78;
        fill(x - 2, y - 7, 4, 2, RGB(153, 120, 80));
        scene_segment((ScenePoint){x + 1, y - 6}, (ScenePoint){x + 1, y - 1}, SCENE_STEEL);
        scene_segment((ScenePoint){x + 1, y - 1}, (ScenePoint){x - 2, y + 1}, SCENE_STEEL);
        pixel(x - 2, y, SCENE_STEEL);
        if (focused == ZORK2_HOOK_88 || focused == ZORK2_HOOK_65)
            focus_feature_box(focused, x - 4, y - 9, 9, 13, 2);
    }
    if (room == ZORK2_GUARDED_ROOM || room == ZORK2_WORKSHOP) draw_z2_door_cobwebs(room);
    if (focused == ZORK2_COBWEB_DOOR && room == ZORK2_WORKSHOP)
        focus_feature_box(ZORK2_COBWEB_DOOR, 179, 16, 56, 65, 3);
    if (focused == ZORK2_COBWEB_DOOR && room == ZORK2_GUARDED_ROOM)
        focus_feature_box(ZORK2_COBWEB_DOOR, 137, 16, 66, 65, 3);
    if (room == ZORK2_DUSTY_ROOM && z_parent(ZORK2_BRICK) == ZORK2_HOLE) {
        // The charge occupies the chipped oblong hole in the safe's front door.
        draw_contents_sprite(ZORK2_BRICK, &ArtBrickClay, (ScenePoint){181, 51}, 11, 6, focused == ZORK2_BRICK);
        if (z_parent(ZORK2_BLACK_STRING) == ZORK2_BRICK) {
            wire_segment((ScenePoint){182, 48}, (ScenePoint){186, 52});
            if (zork2_fuse_burning()) draw_fuse_spark(186, 52);
            if (focused == ZORK2_BLACK_STRING) focus_feature_box(ZORK2_BLACK_STRING, 180, 46, 9, 8, 2);
        }
    }
    if (room == ZORK2_MACHINE_ROOM && z_global(ZORK2_MACHINE_SPEED) == 1) {
        // The square-button order increases the whirring without changing the
        // robot's pose. Draw broad sound waves that remain legible in still
        // captures, while a four-frame pulse keeps the live scene animated.
        unsigned pulse = (visual_frame >> 2) & 3;
        Color glow = pulse & 1 ? RGB(255, 210, 120) : RGB(171, 222, 211);
        Color outer = pulse & 1 ? RGB(221, 159, 82) : RGB(124, 180, 172);
        for (int ring = 0; ring < 3; ring++) {
            int inset = 7 + ring * 5;
            int left = 96 - inset;
            int right = 144 + inset;
            int top = 47 - ring;
            int bottom = 71 + ring;
            Color wave = ring == 2 ? outer : glow;
            scene_segment((ScenePoint){left + 4, top}, (ScenePoint){left, top + 5}, wave);
            scene_segment((ScenePoint){left, top + 5}, (ScenePoint){left, bottom - 5}, wave);
            scene_segment((ScenePoint){left, bottom - 5}, (ScenePoint){left + 4, bottom}, wave);
            scene_segment((ScenePoint){right - 4, top}, (ScenePoint){right, top + 5}, wave);
            scene_segment((ScenePoint){right, top + 5}, (ScenePoint){right, bottom - 5}, wave);
            scene_segment((ScenePoint){right, bottom - 5}, (ScenePoint){right - 4, bottom}, wave);
        }
        int flicker = pulse & 1 ? 1 : 0;
        pixel(116, 43, SCENE_CREAM);
        pixel(121 + flicker, 44, glow);
        pixel(126, 43 + flicker, SCENE_CREAM);
    }
    if (room == ZORK2_CERBERUS_ROOM && z_parent(ZORK2_DOG_COLLAR) == ZORK2_CERBERUS) {
        const SceneSprite *collar = &ArtCollarWorn;
        // Only the front/lower arc is in front of the Cerberus from this view;
        // the upper half wraps behind the neck and is hidden by the body.
        int width = collar->width, height = collar->height;
        int x = 145 - width / 2, y = 65 - height;
        int front = height / 2;
        draw_masked_pixels(x, y + front, width, height - front,
                           collar->pixels + front * width, false);
        if (focused == ZORK2_DOG_COLLAR) focus_feature_box(ZORK2_DOG_COLLAR, x, y, width, height, 3);
    }
    if (room == ZORK2_TINY_ROOM || room == ZORK2_DREARY_ROOM) draw_z2_oak_door_hardware(room, focused);
    if (room == ZORK2_ODDLY_ANGLED_ROOM_202 || room == ZORK2_ODDLY_ANGLED_ROOM_121 ||
        room == ZORK2_ODDLY_ANGLED_ROOM_242 || room == ZORK2_ODDLY_ANGLED_ROOM_75 ||
        room == ZORK2_ODDLY_ANGLED_ROOM_95 || room == ZORK2_ODDLY_ANGLED_ROOM_142 ||
            room == ZORK2_ODDLY_ANGLED_ROOM_185 || room == ZORK2_ODDLY_ANGLED_ROOM_226) {
        // Story text: global 58 = 0..4 reads dark, flickering dimly, dimly glowing, glowing,
        // glowing brightly; global 13 (passage opened) reads "glowing serenely".
        static const unsigned glass_light[] = {18, 30, 44, 62, 83, 100};
        unsigned glow = z_global(ZORK2_DIAMOND_GLOW);
        if (glow > 4) glow = 4;
        if (z_global(ZORK2_DIAMOND_SOLVED)) glow = 5;
        const SceneSprite *window = &ArtDiamondFloorWindowPane;
        int left = 120 - window->width / 2, top = 76 - window->height / 2;
        for (int y = 0; y < window->height; y++) {
            for (int x = 0; x < window->width; x++) {
                Color color = window->pixels[y * window->width + x];
                if (!(color & 0x8000)) continue;
                unsigned red = color & 31, green = (color >> 5) & 31, blue = (color >> 10) & 31;
                if (green > red && green > blue) {
                    unsigned light = glass_light[glow];
                    color = RGB(red * 8 * light / 100, green * 8 * light / 100,
                                blue * 8 * light / 100);
                }
                pixel(left + x, top + y, color & 0x7fff);
            }
        }
        if (focused == ZORK2_DIAMOND_SHAPED_WINDOW)
            focus_feature_box(ZORK2_DIAMOND_SHAPED_WINDOW, left - 2, top - 2, window->width + 4, window->height + 4, 2);
    }
    if (room == ZORK2_GAS_CAGE) draw_zork2_cage();
    if (room == ZORK2_LANDING && (finale_stage == 0 || (finale_stage == 1 && finale_age < 64))) {
        // Follow the displayed narration: undulating lines, their flare, then disappearance.
        unsigned glow = finale_stage == 1 ? 64 - finale_age : 18 + ((visual_frame >> 2) & 7);
        Color color = RGB(24 + glow * 3, 80 + glow * 2, 38 + glow * 2);
        int drift = (visual_frame >> 3) & 3;
        for (int i = 0; i < 3; i++) {
            int y = 76 + i * 4;
            scene_segment((ScenePoint){8, y + drift}, (ScenePoint){34, y - 2}, color);
            scene_segment((ScenePoint){34, y - 2}, (ScenePoint){57, y + 2 - drift}, color);
            scene_segment((ScenePoint){57, y + 2 - drift}, (ScenePoint){83, y - 2}, color);
        }
    }
}

static void draw_zork1_boat_pov(unsigned room, const Targets *targets, unsigned focused) {
    if (z_parent(chapters[0].player) != ZORK1_MAGIC_BOAT || z_parent(ZORK1_MAGIC_BOAT) != room) return;

    // Use the same approved tube and dark single-slat floor in every river room.
    // Cargo is drawn afterward so it remains visible on top of the interior.
    draw_masked_pixels(0, 68, ArtBoatInteriorView.width, ArtBoatInteriorView.height,
                       ArtBoatInteriorView.pixels, false);

    // Keep visible cargo inside the raft instead of drawing it on the shore-side hull.
    unsigned slot = 0;
    for (unsigned i = 0; i < targets->count; i++) {
        unsigned child = targets->id[i];
        if (z_parent(child) != ZORK1_MAGIC_BOAT) continue;
        const SceneSprite *art = child == ZORK1_TAN_LABEL ? &ArtBoatLabelTan : item_pose(0, child);
        if (!art) continue;
        if (slot >= 18) break;
        ScenePoint at = {95 + (int)(slot % 6) * 10, 88 - (int)(slot / 6) * 6};
        draw_contents_sprite(child, art, at, 9, 6, child == focused);
        slot++;
    }
    // boat seen from inside: rows 68-90, the bottom of the art band
    if (focused == ZORK1_MAGIC_BOAT) focus_feature_box(ZORK1_MAGIC_BOAT, 0, 68, 240, 23, 3);
}

static void draw_z3_manhole(unsigned focused) {
    // The story records the displaced cover in global 35 rather than OPEN.
    bool open = z_global(ZORK3_MANHOLE_OPEN) != 0;
    if (open) {
        fill(178, 58, 20, 6, RGB(29, 34, 33));
        fill(180, 59, 16, 4, RGB(19, 23, 23));
        scene_segment((ScenePoint){178, 58}, (ScenePoint){181, 55}, RGB(120, 124, 114));
        scene_segment((ScenePoint){195, 58}, (ScenePoint){192, 55}, RGB(100, 107, 101));
    }
    const SceneSprite *cover = &ArtKeyRoomManholeCover;
    ScenePoint at = open ? (ScenePoint){212, 73} : (ScenePoint){188, 65};
    draw_room_item(ZORK3_MANHOLE_COVER, cover, item_bounds(cover, at), false, focused == ZORK3_MANHOLE_COVER);
}

static void draw_room_target_anchor(unsigned chapter, unsigned room, const Targets *targets, unsigned focused) {
    if (chapter == 0 && room == ZORK1_TROLL_ROOM && focused == ZORK1_BLOODY_AXE && z_parent(ZORK1_BLOODY_AXE) == room)
        return; // The axe's floor sprite has its own focus box in this state.
    if (chapter == 0 && room == ZORK1_LIVING_ROOM && in_scene(targets, focused)) {
        bool hatch_covered = z_attr(ZORK1_TRAP_DOOR, ZORK1_ATTR_INVISIBLE);
        if (focused == ZORK1_CARPET) {
            // The carpet lies flat or is rolled beside the chair. The shortcut
            // changes the wall behind it, leaving the floor art in place.
            if (hatch_covered) focus_feature_box(ZORK1_CARPET, 53, 68, 148, 23, 4);
            else focus_feature_box(ZORK1_CARPET, 38, 62, 32, 29, 4);
            return;
        }
        if (focused == ZORK1_TRAP_DOOR) {
            if (!hatch_covered) {
                if (z_attr(ZORK1_TRAP_DOOR, ATTR_OPEN))
                    focus_feature_box(focused, 72, 36, 104, 55, 4);
                else
                    focus_feature_box(focused, 78, 75, 96, 16, 4);
            }
            return;
        }
    }
    if (chapter == 2 && focused == ZORK3_DUNGEON_MASTER_11 && in_scene(targets, ZORK3_DUNGEON_MASTER_11) &&
        (room == ZORK3_PRISON_CELL || room == ZORK3_PRISON_CELL_ALT || room == ZORK3_PRISON_CELL_ISOLATED)) {
        unsigned door = room == ZORK3_PRISON_CELL       ? ZORK3_CELL_DOOR
                        : room == ZORK3_PRISON_CELL_ALT ? ZORK3_CELL_DOOR_ALT
                                                        : ZORK3_CELL_DOOR_ISOLATED;
        if (room == ZORK3_PRISON_CELL && z_attr(door, ATTR_OPEN)) {
            // He stays in the corridor; through the open doorway he is visible
            // at a distance, so frame that sprite.
            focus_feature_box(ZORK3_DUNGEON_MASTER_11, 220, 32, 16, 29, 3);
        } else {
            // He is outside the shut cell door. The barred window is the only
            // view of him and the place the conversation happens.
            focus_feature_box(ZORK3_DUNGEON_MASTER_11, 203, 15, 32, 17, 3);
        }
        return;
    }
    if (chapter == 2 && room == ZORK3_PRISON_CELL && in_scene(targets, focused)) {
        bool open = z_attr(ZORK3_CELL_DOOR, ATTR_OPEN);
        if (focused == ZORK3_CELL_DOOR) {
            if (open) focus_feature_box(ZORK3_CELL_DOOR, 158, 15, 43, 57, 3);
            else focus_feature_box(ZORK3_CELL_DOOR, 191, 15, 42, 54, 3);
            return;
        }
        if (focused == ZORK3_PARAPET_206 || focused == ZORK3_FLAMING_PIT) {
            if (!open) focus_feature_box(focused, 203, 15, 20, 15, 2);
            else if (focused == ZORK3_PARAPET_206) focus_feature_box(ZORK3_PARAPET_206, 199, 32, 23, 8, 2);
            else focus_feature_box(ZORK3_FLAMING_PIT, 199, 18, 23, 16, 2);
            return;
        }
    }
    if (chapter == 2 && room == ZORK3_GUARDIANS_SOUTH && in_scene(targets, focused) &&
        (focused == ZORK3_PANEL_29 || focused == ZORK3_MIRROR)) {
        // The mirror/panel at the north end; room 54 always uses the closed view.
        focus_feature_box(focused, 82, 31, 76, 36, 4);
        return;
    }
    if (chapter == 2 && room == ZORK3_HALLWAY_169 && in_scene(targets, focused) &&
        (focused == ZORK3_PANEL_29 || focused == ZORK3_WOODEN_WALL || focused == ZORK3_MIRROR)) {
        if (zork3_mirror_panel_open()) focus_feature_box(focused, 158, 20, 82, 70, 4);
        else focus_feature_box(focused, 82, 31, 76, 36, 4);
        return;
    }
    if (chapter == 2 && room == ZORK3_GREAT_DOOR && in_scene(targets, focused)) {
        bool cleft_open = zork3_great_door_cleft_open();
        if (focused == ZORK3_CLEFT) {
            if (cleft_open) focus_feature_box(focused, 224, 15, 16, 74, 4);
            else focus_feature_box(focused, 226, 23, 12, 57, 3);
        } else if (focused == ZORK3_IRON_DOOR) {
            focus_feature_box(focused, 154, 15, 72, 68, 4);
        }
        return;
    }
    for (unsigned i = 0; i < sizeof(anchors) / sizeof(anchors[0]); i++) {
        const RoomAnchor *anchor = &anchors[i];
        if (anchor->chapter == chapter && anchor->room == room && anchor->object == focused &&
            in_scene(targets, focused)) {
            // During the encounter the cloak is worn by the hooded figure;
            // after the figure vanishes, the same object is a loose floor item.
            // Only use this figure-sized target while the wearer is present.
            if (chapter == 2 && room == ZORK3_LAND_OF_SHADOW_30 && focused == ZORK3_CLOAK &&
                !in_scene(targets, ZORK3_HOODED_FIGURE))
                continue;
            report_focused_feature(focused, anchor->x, anchor->y, anchor->width, anchor->height);
            corners(focused, anchor->x - 2, anchor->y - 2, anchor->width + 4, anchor->height + 4, 4);
        }
    }
}

static void draw_cellar_chute(unsigned focused) {
    // The west alcove contains the foot of the metal ramp from the Slide Room.
    const SceneSprite *art = &ArtCellarChuteRamp;
    draw_room_item(ZORK1_CHUTE, art, item_bounds(art, (ScenePoint){24, 87}), false, focused == ZORK1_CHUTE);
}

static void draw_thief_gear(ScenePoint at, const Targets *targets, unsigned focused) {
    if (z_parent(ZORK1_STILETTO) == ZORK1_THIEF && in_scene(targets, ZORK1_STILETTO))
        draw_contents_sprite(ZORK1_STILETTO, &ArtNewPropsStiletto,
                             (ScenePoint){at.x - 12, at.y - 12}, 13, 7, focused == ZORK1_STILETTO);
    if (z_parent(ZORK1_LARGE_BAG) == ZORK1_THIEF && in_scene(targets, ZORK1_LARGE_BAG))
        draw_contents_sprite(ZORK1_LARGE_BAG, &ArtCoinsBag,
                             (ScenePoint){at.x + 10, at.y - 6}, 13, 13, focused == ZORK1_LARGE_BAG);
    if (z_parent(ZORK1_EGG) == ZORK1_THIEF && in_scene(targets, ZORK1_EGG))
        draw_contents_sprite(ZORK1_EGG, item_pose(0, ZORK1_EGG),
                             (ScenePoint){at.x + 13, at.y - 20}, 8, 9, focused == ZORK1_EGG);
}

static void draw_jewel_room_door(unsigned room, unsigned focused) {
    if (room != ZORK3_JEWEL_947 && room != ZORK3_JEWEL_PRESENT && room != ZORK3_JEWEL_PAST)
        return;
    bool unfinished = room == ZORK3_JEWEL_PAST;
    bool open = z_attr(ZORK3_STONE_DOOR, ATTR_OPEN);
    // The west exit is seen on the right, matching the unfinished room.
    int x = unfinished ? 202 : 201, y = 31;
    int width = unfinished ? 25 : 26, height = unfinished ? 49 : 48;
    if (open) {
        Color edge = unfinished ? RGB(132, 87, 59) : RGB(79, 106, 92);
        if (unfinished)
            fill(x + 1, y + 1, width - 2, height - 2, RGB(47, 31, 34));
        // Preserve the arch in the finished Jewel Room. The slab is seen
        // edge-on against the right jamb, with the threshold below it.
        fill(x + width - 6, y + 3, 4, height - 4, edge);
        fill(x + width - 5, y + 3, 1, height - 4,
             unfinished ? RGB(158, 105, 66) : RGB(100, 122, 103));
        fill(x + 2, y + height - 2, width - 6, 1, edge);
    } else if (!unfinished) {
        box(x, y, width, height, RGB(53, 72, 67), RGB(100, 113, 96));
        fill(x + 2, y + 2, width - 4, 1, RGB(127, 135, 112));
        fill(x + 3, y + 4, 1, height - 8, RGB(72, 91, 80));
        fill(x + width - 4, y + 3, 2, height - 6, RGB(36, 55, 53));
        for (int row = 5; row < height - 3; row++) {
            int grain = (row * 7) % 9;
            fill(x + 5 + grain, y + row, 4, 1, RGB(57 + grain, 75 + grain, 69 + grain));
        }
    }
    if (focused == ZORK3_STONE_DOOR) focus_feature_box(ZORK3_STONE_DOOR, x - 1, y - 1, width + 2, height + 2, 3);
}

static void draw_museum_entrance_stone_door(void) {
    if (!z_attr(ZORK3_STONE_DOOR, ATTR_OPEN)) return;

    // Reuse the open doorway pixels while keeping the established room around them.
    for (int y = 23; y < 65; y++) {
        for (int x = 195; x < 222; x++) {
            pixel(x, y, art_z3_museum_cleft_open[(y - 5) * SCREEN_W + x]);
        }
    }
}

static void draw_puzzle_entrance_sandstone(void) {
    // Span the shaft opening while leaving its stone rim visible.
    static const uint8_t half_widths[] = {10, 23, 31, 37, 41, 44, 46, 48, 49, 50, 50};
    for (int y = 51; y < 91; y++) {
        int depth = y - 51;
        int section = depth / 4;
        int half = half_widths[section] +
                   (half_widths[section + 1] - half_widths[section]) * (depth % 4) / 4;
        for (int x = 110 - half; x <= 110 + half; x++) {
            int grain = (x * 17 + y * 23 + (x * y) % 13) % 9;
            int shade = 9 - depth / 5 + grain;
            if (x <= 112 - half || x >= 108 + half || depth < 2) shade -= 13;
            pixel(x, y, RGB(150 + shade, 108 + shade, 71 + shade));
        }
    }
}

void draw_room_details(unsigned chapter, unsigned room, const Color *background,
                       const Targets *targets, unsigned focused) {
    focus_box_pending = false;
    current_focused = focused;
    if (chapter == 1 && room == ZORK2_CRYPT) {
        if (background == art_z2_crypt_dark || background == art_z2_crypt_secret_open) {
            if (!z_attr(ZORK2_CRYPT_SECRET_DOOR, ATTR_OPEN)) label(119, 49, "F", RGB(92, 112, 101));
            if (focused == ZORK2_CRYPT_SECRET_DOOR) focus_feature_box(ZORK2_CRYPT_SECRET_DOOR, 103, 24, 35, 43, 3);
            draw_room_target_anchor(chapter, room, targets, focused);
            draw_scene_focus_box();
            return;
        }
        if (focused == ZORK2_CRYPT_SECRET_DOOR && z_attr(ZORK2_CRYPT_SECRET_DOOR, ATTR_OPEN))
            focus_feature_box(ZORK2_CRYPT_SECRET_DOOR, 100, 31, 40, 49, 4);
    }
    if (chapter == 2) {
        if (room == ZORK3_MUSEUM_ENTRANCE_PRESENT && !measuring_focus) draw_museum_entrance_stone_door();
        if (room == ZORK3_PRISON_CELL && !measuring_focus) {
            // Use the same bronze panel as the other cell, with either wooden door state.
            for (int y = 15; y < 53; y++)
                for (int x = 108; x < 150; x++)
                    pixel(x, y, art_z3_prison_cell_bronze[(y - 5) * SCREEN_W + x]);
        }
        if (room == ZORK3_DAMP_PASSAGE && !measuring_focus) {
            // Bring the lower stones down to the floor of the blocked channel.
            for (int y = 55; y < 63; y++) {
                int inset = (y - 55) * 2;
                for (int x = 89 + inset; x < 143 - inset; x++) {
                    pixel(x, y, background[(y - 13) * SCREEN_W + x]);
                }
            }
        }
        if (room == ZORK3_GREAT_DOOR && !measuring_focus && zork3_great_door_cleft_open()) {
            // Fit the cleft artwork into the masonry beside the iron door.
            for (int y = 15; y < 89; y++) {
                for (int x = 225; x < SCREEN_W; x++) {
                    int source_x = 203 + (x - 225) * 2;
                    pixel(x, y, art_z3_great_door_cleft[(y - 5) * SCREEN_W + source_x]);
                }
            }
        }
        if (room == ZORK3_HIGH_ARCH) {
            const SceneSprite *moss = &ArtHighArchMossPatch;
            draw_room_item(ZORK3_MOSS_AND_LICHEN, moss, item_bounds(moss, (ScenePoint){89, 73}),
                           false, focused == ZORK3_MOSS_AND_LICHEN);
        }
        draw_z3_beam(room, targets);
        draw_jewel_room_door(room, focused);
        if (room == ZORK3_PUZZLE_ENTRANCE && !measuring_focus) draw_puzzle_entrance_sandstone();
        // Only Zork III has the blurred east exit in this shared cave.
        if (room == ZORK3_ROOM_8)
            draw_scaled_scene_sprite(&ArtRoom8ExitBlurred, 188, 26, 49, 52);
        if (room == ZORK3_KEY_ROOM) draw_z3_manhole(focused);
        if (room == ZORK3_PARAPET && !measuring_focus) draw_z3_parapet();
        if (room == ZORK3_MIRROR_INTERIOR) draw_z3_mirror_cues();
        if (room == ZORK3_ENGRAVINGS_ROOM) draw_z3_secret_door();
        if (room == ZORK3_SCENIC_VISTA) {
            static const SceneSprite *const indicators[] = {
                [VISTA_UNKNOWN] = &ArtVistaIndicatorUnknown,
                [VISTA_I] = &ArtVistaIndicatorI,
                [VISTA_II] = &ArtVistaIndicatorII,
                [VISTA_III] = &ArtVistaIndicatorIII,
                [VISTA_IV] = &ArtVistaIndicatorIV,
            };
            uint8_t value = visual_state_vista();
            if (value <= VISTA_IV) {
                const SceneSprite *glyph = indicators[value];
                draw_masked_pixels(39 - glyph->width / 2, 35 - glyph->height / 2,
                                   glyph->width, glyph->height, glyph->pixels, false);
            }
        }
    }
    if (chapter == 1 && room == ZORK2_MENHIR_ROOM) draw_menhir(focused);
    if (chapter == 0) {
        if (room == ZORK1_CELLAR) draw_cellar_chute(focused);
        if (room == ZORK1_TORCH_ROOM && z_global(ZORK1_DOME_ROPE_TIED)) draw_hanging_rope(113, 15, 44);
        if (room == ZORK1_GRATING_CLEARING || room == ZORK1_GRATING_ROOM) draw_grating(room, targets, focused);
        if (room == ZORK1_SHAFT_ROOM || room == ZORK1_DRAFTY_ROOM) draw_shaft_chain(room);
        if (room == ZORK1_DAM) draw_dam_indicator(focused);
        if (room == ZORK1_MAINTENANCE_ROOM) draw_maintenance_buttons(focused);
    }
    if (chapter == 2 && room == ZORK3_FLATHEAD_OCEAN_181 && in_scene(targets, ZORK3_VIKING_SHIP)) {
        const SceneSprite *sailor = &ArtSailorEncounter;
        // The bow is the raised left stem. The sailor looks out to sea.
        ground_shadow(35 - sailor->width / 2 + sailor->width / 8, 53,
                      sailor->width * 3 / 4);
        draw_masked_pixels(35 - sailor->width / 2, 56 - sailor->height,
                           sailor->width, sailor->height, sailor->pixels, true);
    }
    for (unsigned i = 0; i < sizeof(encounters) / sizeof(encounters[0]); i++) {
        const Encounter *figure = &encounters[i];
        if (figure->chapter != chapter || !in_scene(targets, figure->object)) continue;
        if (chapter == 0 && figure->object == ZORK1_TROLL && visual_state_troll_disappeared()) continue;
        unsigned parent = z_parent(figure->object);
        bool through_glass = chapter == 1 && room == ZORK2_AQUARIUM_ROOM &&
                             figure->object == ZORK2_SERPENT && parent == ZORK2_AQUARIUM;
        if (parent == room || through_glass || (chapter == 2 && figure->object == ZORK3_CLIFF_MAN))
            draw_encounter(figure, room, background, focused);
        if (chapter == 0 && figure->icon == THIEF && parent == room)
            draw_thief_gear(encounter_position(figure, room, background), targets, focused);
    }
    if (chapter == 2) {
        draw_z3_unfinished_museum(room, targets, focused);
        draw_z3_prison_master(room, targets, focused);
        draw_z3_guardians(room, focused);
        draw_z3_cliff_rope(room, targets);
    }
    if (focus_measured()) return;
    draw_room_items(chapter, room, background, targets, focused);
    if (focus_measured()) return;
    if (chapter == 0 && room == ZORK1_LIVING_ROOM) draw_zork1_trophy_case(targets, focused);
    if (chapter == 1 && in_scene(targets, ZORK2_WIZARD) && z_parent(ZORK2_WIZARD) == room &&
        z_parent(ZORK2_WAND) == ZORK2_WIZARD) {
        const SceneSprite *wand = item_pose(1, ZORK2_WAND);
        if (wand)
            draw_room_item(ZORK2_WAND, wand, item_bounds(wand, (ScenePoint){184, 47}), false, focused == ZORK2_WAND);
    }
    if (chapter == 2) draw_z3_jewel_display(room, background, targets, focused);
    if (chapter == 1) draw_zork2_cues(room, targets, focused);
    if (chapter == 0 && room == ZORK1_MAINTENANCE_ROOM) draw_maintenance_water(focused);
    if (chapter == 0) draw_zork1_boat_pov(room, targets, focused);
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
