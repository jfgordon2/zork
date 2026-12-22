#include "room_visuals.h"
#include "room_art.h"
#include "story/chapter_rules.h"
#include "text.h"

#include "ui/theme.h"

// The small icon beside an object's name, and how one is chosen for it.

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
    [MAILBOX_ICON] = {
        "  KKKK A ", " KLMMMKAA", "KLLMMMMKK", "KMMMMMMMK", "KMKKKMMMK",
        "KMMMMMMMK", "KKKKKKKKK", "   KBK   ", "   KBK   "
    },
    [NEST_ICON] = {
        "         ", "  K   K  ", " KBKKKBK ", "KGBKKKBGK", "KBGBGBGBK",
        "KGBGBBGBK", " KBBGBGK ", "  KKKKK  ", "         "
    },
    [EGG_ICON] = {
        "   KKK   ", "  KLLAK  ", " KLLAAAK ", " KLGAGAK ", "KAGAGAGAK",
        "KAAGAGAAK", "KAAAAAAMK", " KAAAAMK ", "  KKKKK  "
    },
    [BOTTLE_ICON] = {
        "   KBK   ", "   KLK   ", "   KMK   ", "  KLMMK  ", " KLMMMMK ",
        " KLAAAAK ", " KAAAAAK ", " KAAAAAK ", "  KKKKK  "
    },
    [TABLE_ICON] = {
        "         ", "         ", " KKKKKKK ", "KGGGGGGGK", "KBBBBBBBK",
        " KBKKKBK ", " KBK KBK ", " KBK KBK ", " KKK KKK "
    },
    [SACK_ICON] = {
        "  K K K  ", "  KBKBK  ", "   KGK   ", "  KBGBK  ", " KBBBGBK ",
        "KBBBGBBBK", "KBBBBBBBK", "KBBBBBBBK", " KKKKKKK "
    },
    [TREE_ICON] = {
        "   KKK   ", "  KAAAK  ", " KALAAAK ", "KAALAAAAK", "KAAAAAAAK",
        " KKABAKK ", "   KBK   ", "   KBK   ", "  KKBKK  "
    },
    [WATER_ICON] = {
        "         ", " AA   AA ", "ALLA ALLA", "A  AAA  A", "         ",
        " AA   AA ", "ALLA ALLA", "A  AAA  A", "         "
    },
    [DROP_ICON] = {
        "    K    ", "   KAK   ", "   KAK   ", "  KAAAK  ", " KLAAAAK ",
        " KLAAAAK ", " KAAAAAK ", "  KAAAK  ", "   KKK   "
    },
    [ROCK_ICON] = {
        "         ", "   KKKK  ", "  KLAAAK ", " KLAAAAK ", " KAAAKAAK",
        "KAAKAAAAK", "KAAAAAKAK", " KKKKKKK ", "         "
    },
    [RUBBLE_ICON] = {
        "         ", "         ", "    KK   ", "   KLAK  ", "  KAAAKK ",
        " KKAAKLAK", "KLAKKAAAK", "KAAAKAAAK", "KKKKKKKKK"
    },
    [STAIRS_ICON] = {
        "       KK", "      KLK", "     KKMK", "    KLMMK", "   KKMMMK",
        "  KLMMMMK", " KKMMMMMK", "KLMMMMMMK", "KKKKKKKKK"
    },
    [LADDER_ICON] = {
        " KB   BK ", " KBBBBBK ", " KB   BK ", " KBBBBBK ", " KB   BK ",
        " KBBBBBK ", " KB   BK ", " KBBBBBK ", " KB   BK "
    },
    [BUTTON_ICON] = {
        "         ", " KKKKKKK ", " KMMMMMK ", "KMKAAAKMK", "KMALAAAMK",
        "KMAAAAAMK", "KMKAAAKMK", " KMMMMMK ", " KKKKKKK "
    },
    [SQUARE_BUTTON_ICON] = {
        "         ", "KKKKKKKKK", "KMMMMMMMK", "KMAAAAAMK", "KMALAAAMK",
        "KMAAAAAMK", "KMAAAAAMK", "KMMMMMMMK", "KKKKKKKKK"
    },
    [TRIANGLE_BUTTON_ICON] = {
        "    M    ", "   MAM   ", "   MAM   ", "  MALAM  ", "  MAAAM  ",
        " MALAAAM ", " MAAAAAM ", "MAAAAAAAM", "MMMMMMMMM"
    },
    [WALL_ICON] = {
        "KKKKKKKKK", "KAAAKAAAK", "KKKKKKKKK", "KAKAAAKAK", "KKKKKKKKK",
        "KAAAKAAAK", "KKKKKKKKK", "KAKAAAKAK", "KKKKKKKKK"
    },
    [HOLE_ICON] = {
        "         ", "         ", "  MMMMM  ", " MKKKKKM ", "MKKKKKKKM",
        "MKKKKKKKM", " MKKKKKM ", "  MMMMM  ", "         "
    },
    [MOUNTAIN_ICON] = {
        "         ", "    K    ", "   KLK   ", "  KLLAKK ", "  KAAAKLK",
        " KAAAKAAK", "KAAAAAAAK", "KAAAAAAAK", "KKKKKKKKK"
    },
    [HOUSE_ICON] = {
        "    K    ", "   KBK   ", "  KBBBK  ", " KBBBBBK ", "KKKKKKKKK",
        " KLLLGLK ", " KLBLLLK ", " KLBLLLK ", " KKKKKKK "
    },
    [RUG_ICON] = {
        "         ", "KKKKKKKKK", "KAGAGAGAK", "KGAAAAAGK", "KAAGLGAAK",
        "KGAAAAAGK", "KAGAGAGAK", "KKKKKKKKK", "         "
    },
    [MIRROR_ICON] = {
        "  KKKKK  ", " KGGGGGK ", "KGLLAAAGK", "KGLAAAAGK", "KGAAAALGK",
        "KGAAALLGK", " KGGGGGK ", "  KKKKK  ", "         "
    },
    [BELL_ICON] = {
        "    K    ", "   KAK   ", "  KAAAK  ", "  KLAAK  ", "  KLAAK  ",
        " KAAAAAK ", "KAAAAAAAK", "KKKKBKKKK", "    K    "
    },
    [COIN_ICON] = {
        "  KKKKK  ", " KGGGGGK ", "KGLLGGGGK", "KGLGKGGGK", "KGGGKGGGK",
        "KGGGKGGBK", "KGGGGGBBK", " KGGBBBK ", "  KKKKK  "
    },
    [BILLS_ICON] = {
        "         ", " KKKKKKK ", "KAAAAAAAK", "KALAGALAK", "KAAAAAAAK",
        "KKKKKKKKK", "KAAAAAAAK", "KKKKKKKKK", "         "
    },
    [ROPE_ICON] = {
        "  AAAAA  ", " AKKKKKA ", "AKAAAAAKA", "AKAKKKAKA", "AKAAAAAKA",
        " AKKKKKA ", "  AAAAAA ", "       AA", "        A"
    },
    [KNIFE_ICON] = {
        "         ", "       KK", "      KLK", "     KLMK", "    KLMK ",
        " KKKLMK  ", "  KAKK   ", " KAK     ", " KK      "
    },
    [BOOK_ICON] = {
        "         ", " KKKKKKK ", "KAAAAAAAK", "KAGGGGAAK", "KAAAAAAAK",
        "KAAAAAAAK", "KALLLLLLK", "KALLLLLLK", " KKKKKKK "
    },
    [WRENCH_ICON] = {
        " KK KK   ", "KMK KMK  ", "KMMKMMK  ", " KMMMK   ", "  KKMMK  ",
        "    KMMK ", "     KMMK", "      KMK", "       K "
    },
    [SCREWDRIVER_ICON] = {
        "       K ", "      KMK", "     KMK ", "    KMK  ", " KKKMK   ",
        "KAAAK    ", "KALAK    ", "KAAK     ", " KK      "
    },
    [SHOVEL_ICON] = {
        "       KK", "      KBK", "     KBK ", "    KBK  ", " KKKBK   ",
        "KLMMK    ", "KMMMK    ", "KMMMK    ", " KKK     "
    },
    [PUMP_ICON] = {
        " KKKKKKK ", " KBBBBBK ", "   KMK   ", "   KMK   ", "  KKKKK  ",
        "  KAAAK  ", "  KALAKKK", "  KAAAMMK", "  KKKKKKK"
    },
    [PICTURE_ICON] = {
        "KKKKKKKKK", "KGGGGGGGK", "KGAAALAGK", "KGAAAAAGK", "KGABAAAGK",
        "KGBBBABGK", "KGGGGGGGK", "KKKKKKKKK", "         "
    },
    [STATUE_ICON] = {
        "   KKK   ", "  KALAK  ", "   KAK   ", " KKAAAKK ", " KAKAKAK ",
        "   KAK   ", "  KAAAK  ", " KMMMMMK ", " KKKKKKK "
    },
    [SKULL_ICON] = {
        "  KKKKK  ", " KLLAAAK ", "KLAAAAAAK", "KAKKAKKAK", "KAKKAKKAK",
        " KAAKAAK ", "  KAAAK  ", "  KAKAK  ", "  KKKKK  "
    },
    [BREAD_ICON] = {
        "         ", "  KKKKK  ", " KGGGGGK ", "KGLGBGLGK", "KGGGGGGGK",
        "KBBBBBBBK", " KKKKKKK ", "         ", "         "
    },
    [CANDY_ICON] = {
        "         ", "         ", "KK KKK KK", "KAKALAKAK", " KAALAAK ",
        "KAKAAAKAK", "KK KKK KK", "         ", "         "
    },
    [LEAF_ICON] = {
        "         ", "     KKK ", "   KKAAK ", "  KAALAK ", " KAALAAK ",
        " KALAAK  ", " KLAAK   ", " KBKK    ", "KBK      "
    },
    [FLOWER_ICON] = {
        "  KK KK  ", " KAAKAAK ", " KAAGAAK ", "  KAAAK  ", "   KAK   ",
        "    B    ", "  BBB    ", "    B    ", "    B    "
    },
    [BIRD_ICON] = {
        "         ", "   KKK   ", "  KGGGK  ", " GGKGGK  ", "  KGGGKKK",
        "  KGAAAGK", "  KGGAGK ", "   KKKK  ", "   G G   "
    },
    [NECKLACE_ICON] = {
        " KK   KK ", "KG     GK", "KG     GK", "KG     GK", " KG   GK ",
        "  KG GK  ", "   KAK   ", "  KALAK  ", "   KAK   "
    },
    [RING_ICON] = {
        "   KKK   ", "  KALAK  ", "   KAK   ", "  KGGGK  ", " KGKKKGK ",
        " KG   GK ", " KGKKKGK ", "  KGGGK  ", "   KKK   "
    },
    [CROWN_ICON] = {
        "         ", "K   K   K", "GK KGK KG", "GGKGGGKGG", "KGGGGGGGK",
        "KGAGLGAGK", "KGGGGGGGK", " KKKKKKK ", "         "
    },
    [ORB_ICON] = {
        "  KKKKK  ", " KALAAAK ", "KALLAAAAK", "KALAAAAAK", "KAAAAAAAK",
        " KAAAAAK ", "  KKKKK  ", " KGGGGGK ", "  KKKKK  "
    },
    [SHIP_ICON] = {
        "    K    ", "    BLK  ", "    BLLK ", "    BLLLK", "    BKKK ",
        "KKKKBKKKK", "KAAAAAAAK", " KAAAAAK ", "  KKKKK  "
    },
    [RAFT_ICON] = {
        "         ", "         ", "         ", " KK   KK ", "KAAKKKAAK",
        "KALLLLLAK", "KAAAAAAAK", " KKKKKKK ", "         "
    },
    [BASKET_ICON] = {
        "  KKKKK  ", " KB   BK ", "KB     BK", "KKKKKKKKK", "KGBGBGBGK",
        "KBGBGBGBK", " KBGBGBK ", " KGBGBGK ", "  KKKKK  "
    },
    [CAGE_ICON] = {
        "    K    ", "  KKMKK  ", " KMMMMMK ", "KM M M MK", "KM M M MK",
        "KM M M MK", "KM M M MK", "KMMMMMMMK", "KKKKKKKKK"
    },
    [MACHINE_ICON] = {
        " KKKKKKK ", "KMMMMMMMK", "KMKKKKKMK", "KMKAAAKMK", "KMKKKKKMK",
        "KMMMMMMMK", "KMGMAMLMK", "KMMMMMMMK", "KKKKKKKKK"
    },
    [SWITCH_ICON] = {
        "      KK ", "     KAAK", "     KAAK", "    KMKK ", "   KMK   ",
        "  KMK    ", "KKKKKKKK ", "KMMMMMMK ", "KKKKKKKK "
    },
    [TIMBER_ICON] = {
        "      KKK", "     KBGK", "    KBBBK", "   KBBBK ", "  KBBBK  ",
        " KBBBK   ", "KGBBK    ", "KGGK     ", " KK      "
    },
    [STAFF_ICON] = {
        "     KKK ", "    KAAAK", "    KALAK", "    KAAAK", "     KBK ",
        "    KBK  ", "   KBK   ", "  KBK    ", "  KK     "
    },
    [SCEPTRE_ICON] = {
        "      KKK", "     KAAK", "    KGLAK", "    KGGK ", "   KGKK  ",
        "  KGK    ", " KGK     ", "KGK      ", "KK       "
    },
    [DIAL_ICON] = {
        "  MMMMM  ", " MLLALLM ", "MLLLALLLM", "MLLLALLLM", "MLLLAALLM",
        "MLLLLLLLM", "MLLLLLLLM", " MLLLLLM ", "  MMMMM  "
    },
    [COMPASS_ICON] = {
        "    A    ", "   KAK   ", "   KAK   ", " KKAAAKK ", "LLLLGMMMM",
        " KKMMMKK ", "   KMK   ", "   KMK   ", "    M    "
    },
    [CASE_ICON] = {
        "KKKKKKKKK", "KBBBBBBBK", "KBAAAAABK", "KBALAGABK", "KBBBBBBBK",
        "KBAGALABK", "KBAAAAABK", "KBBBBBBBK", "KKKKKKKKK"
    },
    [AQUARIUM_ICON] = {
        "MKKKKKKKM", "ML     AM", "MAAAAAAAM", "MAAAAGAAM", "MAAAGGKAM",
        "MALAAGAAM", "MAAAAAAAM", "MGGGGGGGM", "KKKKKKKKK"
    },
    [WINDOW_ICON] = {
        "KKKKKKKKK", "KBBBBBBBK", "KBLABLABK", "KBAABAABK", "KBBBBBBBK",
        "KBLABLABK", "KBAABAABK", "KBBBBBBBK", "KKKKKKKKK"
    },
    [GRATING_ICON] = {
        "KKKKKKKKK", "KMKMKMKMK", "KMMMMMMMK", "KMKMKMKMK", "KMMMMMMMK",
        "KMKMKMKMK", "KMMMMMMMK", "KMKMKMKMK", "KKKKKKKKK"
    },
    [CANDLES_ICON] = {
        "  A   A  ", " ALA ALA ", "  A   A  ", " KLK KLK ", " KLK KLK ",
        " KLK KLK ", " KLK KLK ", "KMMMKMMMK", "KKKKKKKKK"
    },
    [TORCH_ICON] = {
        "    A    ", "   AA    ", "  AALAA  ", "  ALLAA  ", "   ALA   ",
        "  KKKKK  ", "   KBK   ", "   KBK   ", "   KBK   "
    },
    [VIOLIN_ICON] = {
        "       KK", "      KBK", "     KBK ", "  KKKLK  ", " KGGKLGK ",
        "KGGKLGGK ", "KGGLKGK  ", "KBGGGBK  ", " KKKKK   "
    },
    [BRICK_ICON] = {
        "         ", "         ", "  KKKKKKK", " KAAAAAKK", "KKKKKKKAK",
        "KLLAAAKAK", "KAAAAAKAK", "KAAAAAKK ", "KKKKKKK  "
    },
    [FIRE_ICON] = {
        "   A     ", "   AA  A ", " A AAA A ", " AAGAAAA ", "AAGGGAAGA",
        "AGGLGGAGA", "AGLLLGGAA", "KGLLLLGKK", "KKKKKKKKK"
    },
    [RAINBOW_ICON] = {
        "         ", "  AAAAA  ", " AGGGGGA ", "AGLLLLLGA", "AGL   LGA",
        "AGL   LGA", "AGL   LGA", "         ", "         "
    },
    [BRIDGE_ICON] = {
        "         ", " K     K ", "KBK   KBK", "KBBBBBBBK", "KGBGBGBGK",
        "KKBKBKBKK", "KBKKKKKBK", "KBK   KBK", "KKK   KKK"
    },
    [HOOK_ICON] = {
        "   KKK   ", "  KMKMK  ", "   KMKK  ", "    KMK  ", "KK  KMK  ",
        "KMK KMK  ", "KMKKMMK  ", " KMMMK   ", "  KKK    "
    },
    [KEYHOLE_ICON] = {
        "  KKKKK  ", " KGGGGGK ", "KGGKKKGGK", "KGGKKKGGK", "KGGGKGGGK",
        "KGGGKGGGK", "KGGKKKGGK", " KGGGGGK ", "  KKKKK  "
    },
    [SIGN_ICON] = {
        " KKKKKKK ", "KAAAAAAAK", "KAKKAKKAK", "KAAAAAAAK", "KAKKKKAAK",
        "KAAAAAAAK", "KAKAKKKAK", "KAAAAAAAK", " KKKKKKK "
    },
    [CARD_ICON] = {
        "         ", " KKKKKKK ", "KAAAAAAAK", "KLLLLLLLK", "KLMMMLMLK",
        "KLLLLLLLK", "KLMMLLLLK", " KKKKKKK ", "         "
    },
    [TAG_ICON] = {
        "         ", "   KKKKKK", "  KAAAAAK", " KAALLLAK", "KAKAAAAAK",
        " KAALLAAK", "  KAAAAAK", "   KKKKKK", "         "
    },
    [MAP_ICON] = {
        "         ", "KKKKKKKKK", "KLLKLLKLK", "KLAKAGKLK", "KAALLGKAK",
        "KLLKLAKAK", "KLLKLLKLK", "KKKKKKKKK", "         "
    },
    [NEWSPAPER_ICON] = {
        "KKKKKKKK ", "KLLLLLLKK", "KLMMMMLMK", "KLLLLLLMK", "KLAALMLMK",
        "KLAALLLMK", "KLLLLMLMK", "KLMMMLLMK", "KKKKKKKKK"
    },
    [SPRAY_ICON] = {
        "  KKK  L ", "  KLKKL L", " KKKKK L ", " KAAAK   ", " KLLLK   ",
        " KMLMK   ", " KLLLK   ", " KAAAK   ", " KKKKK   "
    },
    [CLUB_ICON] = {
        "     KKK ", "    KBBBK", "    KBGBK", "   KBBBBK", "   KBBBK ",
        "  KBBKK  ", " KBK     ", "KBK      ", "KK       "
    },
    [TUBE_ICON] = {
        "         ", "KKKKKK   ", "KAAAAAKKK", "KLLLLLMMK", "KAAAAAMMK",
        "KAAAAAKKK", "KKKKKK   ", "         ", "         "
    },
    [TOMB_ICON] = {
        "  KKKKK  ", " KMMMMMK ", "KMMKKKMMK", "KMKKKKKMK", "KMKKKKKMK",
        "KMKKKKKMK", "KMKKKKKMK", "KMKKKKKMK", "KKKKKKKKK"
    },
    [BEAM_ICON] = {
        "AL AL AL ", "AL AL AL ", "AL AL AL ", "AL AL AL ", "AL AL AL ",
        "AL AL AL ", "AL AL AL ", "AL AL AL ", "LLLLLLLL "
    },
    [BUCKET_ICON] = {
        "  KKKKK  ", " KM   MK ", "KKKKKKKKK", "KBBGBBGBK", "KMMMMMMMK",
        "KBGBBGBBK", " KBBGBBK ", " KMMMMMK ", "  KKKKK  "
    },
    [WELL_ICON] = {
        "  KKKKK  ", " KBBBBBK ", "KBBBBBBBK", " KB   BK ", " KB M BK ",
        "KKKKKKKKK", "KMMKMMKMK", "KMKMMKMMK", "KKKKKKKKK"
    },
    [GAZEBO_ICON] = {
        "    K    ", "   KAK   ", "  KAAAK  ", " KAAAAAK ", "KKKKKKKKK",
        " KL   LK ", " KL   LK ", "KLLLLLLLK", "KKKKKKKKK"
    },
    [SEAT_ICON] = {
        " KKK     ", " KAK     ", " KAK     ", " KAKKKKK ", " KAAAAAK ",
        " KKKKKKK ", " KBK KBK ", " KBK KBK ", " KKK KKK "
    },
    [BUOY_ICON] = {
        "    K    ", "   KLK   ", "   KAK   ", "  KAAAK  ", "  KLLLK  ",
        " KAAAAAK ", "KKAAAAAKK", " KKKKKKK ", "         "
    },
    [BOLT_ICON] = {
        "  KKKKK  ", " KMLMMMK ", "KMLMMMMMK", " KKMMMKK ", "   KMK   ",
        "   KLK   ", "   KMK   ", "   KLK   ", "   KKK   "
    },
    [SAFE_ICON] = {
        "KKKKKKKKK", "KMMMMMMMK", "KMKKKKKMK", "KMKMGMKMK", "KMKGKGKMK",
        "KMKMGMKMK", "KMKKKKKMK", "KMMMMMMMK", "KKKKKKKKK"
    },
    [PANEL_ICON] = {
        "KKKKKKKKK", "KAAAAAAAK", "KAKKKKKAK", "KAKAAAKAK", "KAKALAKAK",
        "KAKAAAKAK", "KAKKKKKAK", "KAAAAAAAK", "KKKKKKKKK"
    },
    [PENTAGRAM_ICON] = {
        "    A    ", "   A A   ", "AAAAAAAAA", " A A A A ", "  A   A  ",
        "  AA AA  ", " A  A  A ", " AA   AA ", "A       A"
    },
    [LIZARD_ICON] = {
        " KKK     ", "KAKAK    ", "KAAAKK   ", " KKAAAK  ", "  KAAAAK ",
        " KAKKAAK ", " KK KAKAK", "    KK AK", "      KK "
    },
    [LID_ICON] = {
        "         ", "         ", "   KKK   ", "  KMMMK  ", "KKMLMMMKK",
        "KMMLMMMMK", "KMMMMMMMK", "KKKKKKKKK", "         "
    },
    [DAM_ICON] = {
        "KKKKKKKKK", "KMMMMMMMK", "KMKMKMKMK", "KMMMMMMMK", "KMAMAMAMK",
        "KMAMAMAMK", "KMAMAMAMK", "AAAAAAAAA", " AAAAAAA "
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

// An icon chosen by the words of an object's name. The first rule that fits
// wins, so a rule for one kind of book comes before the rule for any book.
typedef struct {
    const char *kind;  // one of these words must also be in the name, or NULL
    const char *words; // one of these words must be in the name
    Icon icon;
    Color accent; // 0: cream while the object is lit, brown while it is not
} IconRule;

static const IconRule icon_rules[] = {
    {NULL, "match matchbook", MATCHBOOK, SCENE_MATCH_RED},
    {NULL, "key", KEY_ICON, SCENE_TEAL},
    {"steel iron", "door", DOOR_ICON, SCENE_STEEL},
    {"bronze", "door", DOOR_ICON, SCENE_GOLD},
    {"stone crypt", "door", DOOR_ICON, ICON_STONE},
    {"wooden oak trap", "door", DOOR_ICON, SCENE_BROWN},
    {NULL, "door", DOOR_ICON, SCENE_TEAL},
    {NULL, "torch", TORCH_ICON, 0},
    {NULL, "candles candle", CANDLES_ICON, 0},
    {NULL, "engravings etchings plaque prayer runes", SIGN_ICON, ICON_STONE},
    {NULL, "lamp lantern", LAMP, 0},
    {"red", "beam", BEAM_ICON, ICON_RED},
    {NULL, "curtain beam", BEAM_ICON, ICON_SUN},
    {NULL, "crypt barrow", TOMB_ICON, SCENE_TEAL},
    {NULL, "table workbench altar", TABLE_ICON, SCENE_TEAL},
    {"ruby", "stand", STAND, ICON_RED},
    {"sapphire", "stand", STAND, ICON_SKY},
    {"diamond", "stand", STAND, ICON_PALE},
    {"obsidian", "stand", STAND, ICON_INK},
    {NULL, "stand pedestal", STAND, SCENE_TEAL},
    {NULL, "window", WINDOW_ICON, ICON_SKY},
    {NULL, "grating", GRATING_ICON, SCENE_TEAL},
    {NULL, "unicorn", UNICORN, SCENE_TEAL},
    {NULL, "serpent", SERPENT, ICON_STONE},
    {NULL, "lizard", LIZARD_ICON, ICON_LEAF},
    {NULL, "ring", RING_ICON, ICON_ROSE},
    {NULL, "crown", CROWN_ICON, ICON_RED},
    {NULL, "collar bracelet", NECKLACE_ICON, ICON_SKY},
    {NULL, "necklace", NECKLACE_ICON, ICON_PALE},
    {NULL, "amulet", NECKLACE_ICON, SCENE_GOLD},
    {NULL, "sceptre", SCEPTRE_ICON, ICON_ROSE},
    {NULL, "staff", STAFF_ICON, SCENE_TEAL},
    {NULL, "wand wands", WAND, SCENE_TEAL},
    {NULL, "club", CLUB_ICON, SCENE_TEAL},
    {NULL, "knife stiletto opener", KNIFE_ICON, SCENE_BROWN},
    {"black", "book", BOOK_ICON, ICON_INK},
    {"purple", "book", BOOK_ICON, ICON_PURPLE},
    {"blue", "book", BOOK_ICON, ICON_SKY},
    {"green", "book", BOOK_ICON, ICON_LEAF},
    {"white", "book", BOOK_ICON, ICON_PALE},
    {NULL, "book guidebook manual", BOOK_ICON, ICON_RED},
    {NULL, "map", MAP_ICON, ICON_SKY},
    {NULL, "newspaper", NEWSPAPER_ICON, ICON_STONE},
    {"blue", "label", TAG_ICON, ICON_SKY},
    {NULL, "label", TAG_ICON, ICON_SAND},
    {NULL, "card brochure", CARD_ICON, ICON_SKY},
    {NULL, "bills", BILLS_ICON, ICON_LEAF},
    {NULL, "stamp", PICTURE_ICON, ICON_ROSE},
    {NULL, "painting", PICTURE_ICON, ICON_SKY},
    {NULL, "portrait", PICTURE_ICON, ICON_PURPLE},
    {NULL, "seal", COIN_ICON, SCENE_GOLD},
    {NULL, "coins zorkmid valuables", COIN_ICON, SCENE_GOLD},
    {NULL, "trunk chest chests", BOX_ICON, SCENE_TEAL},
    {"deposit steel", "box", SAFE_ICON, SCENE_TEAL},
    {NULL, "cage", CAGE_ICON, SCENE_TEAL},
    {NULL, "aquarium", AQUARIUM_ICON, ICON_SKY},
    {NULL, "trophy cabinet", CASE_ICON, ICON_SKY},
    {NULL, "buoy", BUOY_ICON, ICON_RED},
    {NULL, "tube", TUBE_ICON, SCENE_TEAL},
    {NULL, "bucket", BUCKET_ICON, SCENE_TEAL},
    {NULL, "basket receptacle", BASKET_ICON, SCENE_TEAL},
    {"gold", "machine", MACHINE_ICON, SCENE_GOLD},
    {"black", "machine", MACHINE_ICON, ICON_INK},
    {NULL, "machine", MACHINE_ICON, SCENE_TEAL},
    {NULL, "control", MACHINE_ICON, ICON_RED},
    {NULL, "seat", SEAT_ICON, ICON_RED},
    {NULL, "pentagram", PENTAGRAM_ICON, ICON_RED},
    {"place", "mat", RUG_ICON, ICON_LEAF},
    {NULL, "carpet", RUG_ICON, ICON_RED},
    {NULL, "lid cover", LID_ICON, SCENE_TEAL},
    {NULL, "bag", SACK_ICON, SCENE_TEAL},
    {NULL, "flask", VIAL, SCENE_TEAL},
    {NULL, "bottles", BOTTLE_ICON, SCENE_TEAL},
    {NULL, "repellent", SPRAY_ICON, ICON_LEAF},
    {NULL, "candy", CANDY_ICON, ICON_ROSE},
    {NULL, "lunch waybread", BREAD_ICON, SCENE_TEAL},
    {NULL, "figurine", STATUE_ICON, ICON_LEAF},
    {NULL, "statuette", STATUE_ICON, SCENE_GOLD},
    {NULL, "canary songbird", BIRD_ICON, SCENE_TEAL},
    {"crystal", "skull", SKULL_ICON, ICON_SKY},
    {NULL, "skull skeleton bodies heads", SKULL_ICON, ICON_PALE},
    {"red", "bell", BELL_ICON, ICON_RED},
    {NULL, "bell", BELL_ICON, SCENE_GOLD},
    {NULL, "bauble", ORB_ICON, SCENE_GOLD},
    {"red", "sphere", ORB_ICON, ICON_RED},
    {"blue", "sphere", ORB_ICON, ICON_SKY},
    {"black", "sphere", ORB_ICON, ICON_INK},
    {NULL, "bubble", ORB_ICON, ICON_LEAF},
    {NULL, "sphere", ORB_ICON, ICON_PALE},
    {NULL, "emerald", GEM, ICON_LEAF},
    {NULL, "ruby", GEM, ICON_RED},
    {NULL, "diamond", GEM, ICON_PALE},
    {NULL, "scarab", GEM, ICON_PURPLE},
    {NULL, "violin", VIOLIN_ICON, SCENE_TEAL},
    {NULL, "platinum", BRICK_ICON, ICON_PALE},
    {NULL, "brick", BRICK_ICON, ICON_RED},
    {NULL, "rope", ROPE_ICON, ICON_SAND},
    {NULL, "string", ROPE_ICON, ICON_INK},
    {NULL, "wire", ROPE_ICON, ICON_STONE},
    {NULL, "ribbon", ROPE_ICON, ICON_ROSE},
    {NULL, "wrench", WRENCH_ICON, SCENE_TEAL},
    {NULL, "screwdriver", SCREWDRIVER_ICON, ICON_RED},
    {NULL, "shovel", SHOVEL_ICON, SCENE_TEAL},
    {NULL, "pump", PUMP_ICON, ICON_RED},
    {NULL, "boat", RAFT_ICON, ICON_SAND},
    {NULL, "ship", SHIP_ICON, ICON_RED},
    {NULL, "coal", RUBBLE_ICON, ICON_INK},
    {NULL, "sand", RUBBLE_ICON, ICON_SAND},
    {NULL, "plastic", RUBBLE_ICON, ICON_SKY},
    {NULL, "rubble debris", RUBBLE_ICON, ICON_STONE},
    {NULL, "timber board railing posts pole bar", TIMBER_ICON, SCENE_TEAL},
    {NULL, "switch t-bar", SWITCH_ICON, ICON_RED},
    {NULL, "bolt", BOLT_ICON, SCENE_TEAL},
    {"square", "button", SQUARE_BUTTON_ICON, ICON_RED},
    {"triangular", "button", TRIANGLE_BUTTON_ICON, ICON_RED},
    {"blue", "button", BUTTON_ICON, ICON_SKY},
    {"yellow", "button", BUTTON_ICON, SCENE_GOLD},
    {"brown", "button", BUTTON_ICON, SCENE_BROWN},
    {NULL, "button", BUTTON_ICON, ICON_RED},
    {NULL, "sundial dial indicator", DIAL_ICON, ICON_RED},
    {NULL, "compass", COMPASS_ICON, ICON_RED},
    {"black", "panel", PANEL_ICON, ICON_INK},
    {"red", "panel", PANEL_ICON, ICON_RED},
    {"white", "panel", PANEL_ICON, ICON_PALE},
    {"yellow", "panel", PANEL_ICON, SCENE_GOLD},
    {NULL, "panel", PANEL_ICON, SCENE_BROWN},
    {NULL, "mirror", MIRROR_ICON, ICON_SKY},
    {"wooden", "wall", WALL_ICON, SCENE_BROWN},
    {NULL, "wall chimney parapet", WALL_ICON, ICON_STONE},
    {NULL, "dam", DAM_ICON, ICON_SKY},
    {NULL, "rose", FLOWER_ICON, ICON_RED},
    {NULL, "roses", FLOWER_ICON, ICON_ROSE},
    {NULL, "leaves plants reeds", LEAF_ICON, ICON_LEAF},
    {NULL, "mosses moss", LEAF_ICON, SCENE_TEAL},
    {NULL, "tree forest hedge", TREE_ICON, ICON_LEAF},
    {NULL, "gazebo", GAZEBO_ICON, SCENE_TEAL},
    {NULL, "well", WELL_ICON, SCENE_TEAL},
    {NULL, "house", HOUSE_ICON, SCENE_TEAL},
    {NULL, "rainbow", RAINBOW_ICON, ICON_RED},
    {NULL, "bridge aqueduct", BRIDGE_ICON, SCENE_TEAL},
    {NULL, "stairs", STAIRS_ICON, SCENE_TEAL},
    {NULL, "ladder", LADDER_ICON, SCENE_TEAL},
    {NULL, "hook", HOOK_ICON, SCENE_TEAL},
    {NULL, "keyhole", KEYHOLE_ICON, SCENE_TEAL},
    {NULL, "flaming", FIRE_ICON, ICON_RED},
    {NULL, "quantity leak", DROP_ICON, ICON_WATER},
    {NULL, "water river stream lake pool channel", WATER_ICON, ICON_WATER},
    {NULL, "glacier", MOUNTAIN_ICON, ICON_WATER},
    {"white", "cliffs", MOUNTAIN_ICON, ICON_PALE},
    {NULL, "mountain cliff cliffs ledge", MOUNTAIN_ICON, ICON_STONE},
    {NULL, "rock menhir cube", ROCK_ICON, ICON_STONE},
    {NULL, "hole crack chute chasm cleft", HOLE_ICON, SCENE_TEAL},
    {NULL, "swords", SWORD, SCENE_TEAL},
};

static Color light_accent(unsigned object) { return z_attr(object, ATTR_LIT) ? SCENE_CREAM : SCENE_BROWN; }

void draw_story_icon(unsigned chapter, unsigned object, int x, int y) {
    const RoomArt *art = chapter_rules[chapter].art;
    for (unsigned i = 0; i < art->encounter_count; i++) {
        if (art->encounters[i].object != object) continue;
        sprite(art->encounters[i].icon, x, y, 1, art->encounters[i].accent);
        return;
    }
    for (unsigned i = 0; i < art->icon_count; i++) {
        if (art->icons[i].object != object) continue;
        sprite(art->icons[i].icon, x, y, 1, art->icons[i].accent);
        return;
    }
    char name[Z_NAME_MAX];
    story_name(chapter, object, name);
    for (unsigned i = 0; i < sizeof(icon_rules) / sizeof(*icon_rules); i++) {
        const IconRule *rule = &icon_rules[i];
        if (!text_has_word(name, rule->words) || (rule->kind && !text_has_word(name, rule->kind))) continue;
        sprite(rule->icon, x, y, 1, rule->accent ? rule->accent : light_accent(object));
        return;
    }
    Icon kind = MARK;
    Color accent = SCENE_TEAL;
    if (z_attr(object, ATTR_LIGHT)) {
        kind = LAMP;
        accent = light_accent(object);
    } else if (z_attr(object, ATTR_ACTOR)) kind = PERSON;
    else if (z_attr(object, ATTR_WEAPON)) kind = SWORD;
    else if (z_attr(object, ATTR_CONTAINER)) kind = BOX_ICON;
    else if (z_attr(object, ATTR_READABLE)) kind = PAPER_ICON;
    else if (z_attr(object, ATTR_PORTABLE)) kind = ITEM;
    sprite(kind, x, y, 1, accent);
}
