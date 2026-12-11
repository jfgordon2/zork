#include "room_visuals.h"
#include "room_art.h"
#include "scenes.h"
#include "story/chapter_rules.h"
#include "visual_state.h"
#include "qa_hooks.h"

#include "scene_art.h"
#include "ui/theme.h"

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

// The figure's pose for the story's current state: asleep, wounded, seated.
static const SceneSprite *encounter_pose(const RoomArt *art, const Encounter *figure, unsigned room) {
    const SceneSprite *pose = art->figure_pose ? art->figure_pose(figure->object, room) : NULL;
    return pose ? pose : figure->art;
}

const SceneSprite *encounter_art(unsigned chapter, unsigned object) {
    const RoomArt *art = chapter_rules[chapter].art;
    for (unsigned i = 0; i < art->encounter_count; i++)
        if (art->encounters[i].object == object) return art->encounters[i].art;
    return NULL;
}

void draw_story_icon(unsigned chapter, unsigned object, int x, int y) {
    const RoomArt *art = chapter_rules[chapter].art;
    for (unsigned i = 0; i < art->encounter_count; i++) {
        if (art->encounters[i].object != object) continue;
        sprite(art->encounters[i].icon, x, y, 1, art->encounters[i].accent);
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

static ScenePoint encounter_position(const RoomArt *art, const Encounter *figure, unsigned room,
                                     const Color *background) {
    bool at_home = figure->home_room == room;
    ScenePoint at;
    if (art->figure_spot && art->figure_spot(figure->object, room, at_home, &at)) return at;
    if (at_home) return figure->at;
    const RoomFloor *floor = room_floor(background);
    if (floor && floor->left.y) return figure->at.x < SCREEN_W / 2 ? floor->left : floor->right;
    return figure->at;
}

static void draw_encounter(const RoomArt *art, const Encounter *figure, unsigned room, const Color *background,
                           unsigned focused) {
    const SceneSprite *pose = encounter_pose(art, figure, room);
    ScenePoint at = encounter_position(art, figure, room, background);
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
    const RoomArt *art = chapter_rules[chapter].art;
    for (unsigned i = 0; i < art->item_count; i++) {
        const RoomItem *item = &art->items[i];
        if (item->object != object) continue;
        if (item->state == ITEM_WHEN_LIT && z_attr(object, ATTR_LIT)) return item->alternate;
        if (item->state == ITEM_WHEN_OPEN && z_attr(object, ATTR_OPEN)) return item->alternate;
        if (item->state == ITEM_WHEN_STORY && art->alternate_item(object))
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
        for (unsigned i = 0; i < story_art->encounter_count; i++) {
            const Encounter *figure = &story_art->encounters[i];
            if (!story_art->keeps_floor(figure->object) ||
                !in_scene(targets, figure->object) || z_parent(figure->object) != room) continue;
            const SceneSprite *pose = encounter_pose(story_art, figure, room);
            ScenePoint at = encounter_position(story_art, figure, room, background);
            occupied[count++] = (ItemBounds){at.x - pose->width / 2 - 2, at.y - 12, pose->width + 4, 14};
        }
    }
    for (unsigned i = 0; i < story_art->placement_count; i++) {
        const ItemPlacement *place = &story_art->placements[i];
        unsigned object = place->object;
        if (room != place->room || drawn[object] || !in_scene(targets, object) ||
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
    for (unsigned i = 0; i < art->encounter_count; i++) {
        const Encounter *figure = &art->encounters[i];
        if (!in_scene(targets, figure->object)) continue;
        unsigned parent = z_parent(figure->object);
        FigureView view = art->figure_view ? art->figure_view(figure->object, room, parent) : FIGURE_IF_PRESENT;
        if (view == FIGURE_HIDDEN) continue;
        if (parent == room || view == FIGURE_SHOWN)
            draw_encounter(art, figure, room, background, focused);
        if (art->figure_gear && parent == room)
            art->figure_gear(figure->object, encounter_position(art, figure, room, background), targets, focused);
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
