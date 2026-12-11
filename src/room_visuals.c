#include "room_visuals.h"
#include "room_art.h"
#include "scenes.h"
#include "story/chapter_rules.h"
#include "visual_state.h"

#include "scene_art.h"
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
void report_focused(unsigned object, int x, int y, int width, int height) {
#ifdef VISUAL_QA
    if (measuring_focus) return;
    extern void visual_qa_focused_visual(unsigned object, int kind, int x, int y, int width, int height);
    visual_qa_focused_visual(object, 0, x, y, width, height);
#else
    (void)object; (void)x; (void)y; (void)width; (void)height;
#endif
}

void report_focused_feature(unsigned object, int x, int y, int width, int height) {
#ifdef VISUAL_QA
    if (measuring_focus) return;
    extern void visual_qa_focused_visual(unsigned object, int kind, int x, int y, int width, int height);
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

const SceneSprite *item_pose(unsigned chapter, unsigned object) {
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
    const RoomArt *story_art = chapter_rules[chapter].art;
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
