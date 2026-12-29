#include "room_visuals.h"
#include "room_art.h"
#include "chapter.h"
#include "scenes.h"
#include "story/chapter_rules.h"
#include "visual_state.h"
#include "qa_hooks.h"

#include "scene_art.h"
#include "ui/theme.h"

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

// The first box queued wins, giving sprites and special cases priority over
// background anchors. Paint it after scenery and foreground overlays.
static bool focus_box_pending;
static bool measuring_focus;
static int focus_box[4];
static int focus_box_length;
static unsigned current_focused;

enum { FLAME_SHIFT = 3 };
static unsigned loop_frames; // frames between the scene's quickest loop steps; 0 when nothing in it loops

static bool focus_measured(void) {
    return measuring_focus && focus_box_pending;
}

// The focused sprite's actual drawn rect, reported independently of the gold
// box so the replay audit can prove the box surrounds the right thing.
void begin_scene_focus(unsigned focused) {
    focus_box_pending = false;
    current_focused = focused;
    if (!measuring_focus) loop_frames = 0;
}

void report_focused(unsigned object, int x, int y, int width, int height) {
    if (!measuring_focus) visual_qa_focused_visual(object, 0, x, y, width, height);
}

void report_focused_feature(unsigned object, int x, int y, int width, int height) {
    if (!measuring_focus) visual_qa_focused_visual(object, 1, x, y, width, height);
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
    if (!measuring_focus) {
        visual_qa_marker(x, y, width, height);
        if (!focus_box_pending) visual_qa_focused_box(object, x, y, width, height);
    }
    if (focus_box_pending) return;
    focus_box_pending = true;
    focus_box[0] = x, focus_box[1] = y, focus_box[2] = width, focus_box[3] = height;
    focus_box_length = length;
}

void draw_scene_focus_box(void) {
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

void focus_scene_film(unsigned object, const SceneFilm *film, int length) {
    int top = film->y > 15 ? film->y - 1 : 15, bottom = film->y + film->height + 1;
    if (bottom > 91) bottom = 91;
    focus_feature_box(object, film->x - 1, top, film->width + 2, bottom - top, length);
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

unsigned scene_loop_step(unsigned shift) {
    unsigned frames = 1u << shift;
    if (!measuring_focus && (!loop_frames || frames < loop_frames)) loop_frames = frames;
    return visual_frame >> shift;
}

bool room_visuals_animate(unsigned chapter, unsigned room, unsigned story_stage) {
    visual_frame++;
    bool changed = animation_room != room || finale_stage != story_stage;
    if (animation_room != room) { animation_room = room; finale_age = 0; finale_stage = story_stage; }
    if (finale_stage != story_stage) { finale_stage = story_stage; finale_age = 0; }
    unsigned previous_age = finale_age;
    if (finale_age < 64) finale_age++;
    const RoomArt *art = chapter_rules[chapter].art;
    if (loop_frames && !(visual_frame & (loop_frames - 1))) return true;
    return art->animates && (changed || art->animates(room, story_stage, previous_age));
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
    // Where dropped items may lie: solid ground from min_x to max_x, less a gap
    // such as a pool or a cage in the middle of the room.
    uint8_t min_x, max_x, gap_left, gap_right;
} RoomFloor;

static const RoomFloor room_floors[] = {
#define SCENE_FLOOR(name, lx, ly, rx, ry, min_x, max_x, gap_left, gap_right) \
    {art_##name, {lx, ly}, {rx, ry}, min_x, max_x, gap_left, gap_right},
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
    unsigned step = art->loop ? scene_loop_step(FLAME_SHIFT) % SPRITE_LOOP : 0;
    if (step) {
        const SceneSprite *moved = art->loop[step - 1];
        draw_masked_pixels(x, y + height - moved->height, moved->width, moved->height, moved->pixels, false);
    } else draw_masked_pixels(x, y, width, height, art->pixels, false);
    if (selected) {
        report_focused(focused_object, x, y, width, height);
        corners(focused_object, x - 1, y - 1, width + 2, height + 2, 3);
    }
}

static void content_pixel(int x, int y, Color color) {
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

void draw_cargo_aboard(unsigned chapter, unsigned vehicle, unsigned skip, const Targets *targets, unsigned focused,
                       int middle_x, int width) {
    // Cargo stands in the vehicle at full size. A fuller load closes up and
    // overlaps, with the selected item in front.
    enum { CARGO_LIMIT = 18 };
    int total = 0;
    for (unsigned i = 0, count = 0; i < targets->count && count < CARGO_LIMIT; i++) {
        unsigned child = targets->id[i];
        if (z_parent(child) != vehicle || child == skip) continue;
        const SceneSprite *art = item_pose(chapter, child);
        if (!art) continue;
        total += art->width + 3;
        count++;
    }
    // The cartridge links no division routine, so step down to the fitting scale (out of 256).
    int spacing = 256;
    while (total * spacing > width * 256) spacing--;
    for (unsigned pass = 0; pass < 2; pass++) {
        int used = 0;
        for (unsigned i = 0, count = 0; i < targets->count && count < CARGO_LIMIT; i++) {
            unsigned child = targets->id[i];
            if (z_parent(child) != vehicle || child == skip) continue;
            const SceneSprite *art = item_pose(chapter, child);
            if (!art) continue;
            int middle = middle_x + (((2 * used + art->width + 3 - total) * spacing) >> 9);
            used += art->width + 3;
            count++;
            if (pass != (child == focused)) continue;
            draw_room_item(child, art, item_bounds(art, (ScenePoint){middle, 88}), true, child == focused);
        }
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

void draw_held_items(unsigned chapter, unsigned holder, unsigned skip, ScenePoint first, int step,
                     unsigned max_width, unsigned max_height, const Targets *targets, unsigned focused) {
    enum { SLOTS = 5 };
    unsigned slot = 0;
    for (unsigned i = 0; i < targets->count; i++) {
        unsigned child = targets->id[i];
        if (child == skip || z_parent(child) != holder) continue;
        const SceneSprite *art = item_pose(chapter, child);
        if (!art) continue;
        ScenePoint at = first;
        if (slot < SLOTS) at.x = (uint8_t)(first.x + (int)slot * step);
        else if (child != focused) continue;
        else at.y = (uint8_t)(first.y - max_height - 2);
        draw_contents_sprite(child, art, at, max_width, max_height, child == focused);
        slot++;
    }
}

#ifdef VISUAL_QA
// Host-test hooks: draw one opaque pixel through the content paths at a chosen
// anchor so the replay tests can prove they clip instead of touching memory.
static const Color qa_content_pixel = 0x8000u | RGB(255, 255, 255);
static const SceneSprite qa_content_sprite = {1, 1, &qa_content_pixel, NULL};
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

// How much of what already lies in a scene a new item at `at` would cover.
static unsigned covered_area(ItemBounds at, const ItemBounds *occupied, unsigned count) {
    unsigned covered = 0;
    for (unsigned i = 0; i < count; i++) {
        const ItemBounds *other = &occupied[i];
        int left = at.x > other->x ? at.x : other->x, top = at.y > other->y ? at.y : other->y;
        int right = at.x + at.width, bottom = at.y + at.height;
        if (other->x + other->width < right) right = other->x + other->width;
        if (other->y + other->height < bottom) bottom = other->y + other->height;
        if (right <= left || bottom <= top) continue;
        unsigned overlap = (right - left) * (bottom - top);
        covered += overlap;
        // Hiding most of a small item is worse than crossing a large one.
        if (overlap * 3 > (unsigned)(other->width * other->height)) covered += 4096;
    }
    return covered;
}

// Where along a shelf an item `width` wide stands: the free spot nearest the
// shelf's middle, or, when the shelf is full, the one that covers the least.
static int shelf_spot(const ItemShelf *shelf, int width, int height, const ItemBounds *occupied, unsigned count) {
    int middle = (shelf->left + shelf->right) >> 1;
    int step = width + 3;
    for (int offset = 0; middle - offset - width / 2 >= shelf->left ||
                         middle + offset + (width - width / 2) <= shelf->right; offset += step) {
        for (int side = 0; side < (offset ? 2 : 1); side++) {
            int x = side ? middle - offset : middle + offset;
            ItemBounds at = {x - width / 2, shelf->y - height, width, height};
            if (at.x < shelf->left || at.x + width > shelf->right) continue;
            if (open_item_place(at, occupied, count)) return x;
        }
    }
    int best = middle;
    unsigned least = ~0u;
    for (int x = shelf->left + width / 2; x + (width - width / 2) <= shelf->right; x += 2) {
        unsigned covered = covered_area((ItemBounds){x - width / 2, shelf->y - height, width, height}, occupied, count);
        if (covered < least) { least = covered; best = x; }
    }
    return best;
}

static bool on_solid_floor(ItemBounds bound, const RoomFloor *floor) {
    int left = bound.x, right = bound.x + bound.width;
    return left >= floor->min_x && right <= floor->max_x &&
           (floor->gap_left == floor->gap_right || right <= floor->gap_left || left >= floor->gap_right);
}

static bool choose_item_place(const SceneSprite *art, const RoomFloor *floor, const ItemBounds *occupied,
                              unsigned count, ItemBounds *out) {
    static const int8_t shifts[] = {0, -18, 18, -31, 31};
    ScenePoint spots[] = {floor->right, floor->left};
    for (unsigned j = 0; j < sizeof(shifts) / sizeof(shifts[0]); j++) {
        for (unsigned i = 0; i < sizeof(spots) / sizeof(spots[0]); i++) {
            int x = spots[i].x + shifts[j];
            if (x < 2 || x >= SCREEN_W - 2) continue;
            *out = item_bounds(art, (ScenePoint){x, spots[i].y});
            if (on_solid_floor(*out, floor) && open_item_place(*out, occupied, count)) return true;
        }
    }
    // The usual spots are taken: look along the whole floor for the place that
    // covers the least of what already lies there.
    ItemBounds best = {0, 0, 0, 0};
    unsigned least = ~0u;
    for (int x = floor->min_x + art->width / 2; x < floor->max_x; x += 2) {
        ItemBounds at = item_bounds(art, (ScenePoint){x, floor->right.y});
        if (!on_solid_floor(at, floor)) continue;
        unsigned covered = covered_area(at, occupied, count);
        if (covered < least) { least = covered; best = at; }
    }
    if (least == ~0u) return false;
    *out = best;
    return true;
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
    // What sits on or in a fixed holder and has no placement of its own.
    for (unsigned s = 0; s < story_art->shelf_count; s++) {
        const ItemShelf *shelf = &story_art->shelves[s];
        if (shelf->room != room || !in_scene(targets, shelf->holder)) continue;
        for (unsigned i = 0; i < targets->count; i++) {
            unsigned object = targets->id[i];
            if (object >= sizeof(drawn) / sizeof(drawn[0]) || drawn[object] || z_parent(object) != shelf->holder)
                continue;
            const SceneSprite *art = item_pose(chapter, object);
            if (!art) continue;
            bool shrunk = shelf->max_width != 0;
            ItemBounds bounds = shrunk ? contents_bounds(art, (ScenePoint){0, 0}, shelf->max_width, shelf->max_height)
                                       : item_bounds(art, (ScenePoint){0, 0});
            ScenePoint at = {shelf_spot(shelf, bounds.width, bounds.height, occupied, count), shelf->y};
            bounds.x += at.x;
            bounds.y += at.y;
            if (shrunk) draw_contents_sprite(object, art, at, shelf->max_width, shelf->max_height, object == focused);
            else draw_room_item(object, art, bounds, shelf->shadow, object == focused);
            if (story_art->item_contents) story_art->item_contents(object, bounds, targets, focused);
            if (focus_measured()) return;
            occupied[count++] = bounds;
            drawn[object] = true;
        }
    }
    const RoomFloor *floor = room_floor(background);
    if (!floor || !floor->left.y) return;
    // Assign floor slots in target order so cycling focus cannot move items.
    for (unsigned i = 0; i < targets->count; i++) {
        unsigned object = targets->id[i];
        unsigned loose = story_art->loose_item ? story_art->loose_item(room, object) : 0;
        if (object >= sizeof(drawn) / sizeof(drawn[0]) || drawn[object] ||
            z_parent(object) != room ||
            (!z_attr(object, ATTR_PORTABLE) && !(loose & LOOSE_FIXTURE))) continue;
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
        // The selected item is drawn again below, and its contents with it.
        bool again = object == focused && story_art->focused_contents;
        if (story_art->item_contents && !again) story_art->item_contents(object, bounds, targets, focused);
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

void draw_scene_film(const SceneFilm *film, unsigned strength) {
    draw_layer(film->x, film->y, film->width, film->height, film->pixels, film->strength, strength, NULL, 0);
}

SceneFilm film_beside(const SceneFilm *film, int dx, int dy) {
    enum { ART_TOP = 15, ART_BOTTOM = 91 };
    SceneFilm moved = *film;
    int top = film->y + dy, hidden = top < ART_TOP ? ART_TOP - top : 0;
    if (hidden > film->height) hidden = film->height;
    moved.x = (uint8_t)(film->x + dx);
    moved.y = (uint8_t)(top + hidden);
    moved.height = (uint8_t)(film->height - hidden);
    moved.pixels += hidden * film->width;
    if (moved.strength) moved.strength += hidden * film->width;
    if (moved.y + moved.height > ART_BOTTOM) moved.height = (uint8_t)(ART_BOTTOM - moved.y);
    return moved;
}

void draw_moss_glow(const SceneFilm *moss) {
    enum { STEPS = 16, MOSS_SHIFT = 3 };
    static const uint8_t brightness[STEPS] = {0, 0, 3, 5, 8, 11, 14, 16, 16, 16, 14, 11, 8, 5, 3, 0};
    draw_scene_film(moss, brightness[scene_loop_step(MOSS_SHIFT) % STEPS]);
}

void draw_scene_film_over(const SceneFilm *film, const Color *background, unsigned strength) {
    // The background's first row is the screen's row 5.
    draw_layer(film->x, film->y, film->width, film->height, film->pixels, film->strength, strength,
               background + (film->y - 5) * SCREEN_W + film->x, 10);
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
    begin_scene_focus(focused);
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
            art->figure_gear(figure->object, room, encounter_position(art, figure, room, background), targets, focused);
    }
    if (art->figures) art->figures(room, targets, focused);
    if (focus_measured()) return;
    draw_room_items(chapter, room, background, targets, focused);
    if (focus_measured()) return;
    if (art->props) art->props(room, background, targets, focused);
    draw_room_target_anchor(chapter, room, targets, focused);
    draw_scene_focus_box();
}

void room_focus_order(unsigned chapter, unsigned room, const Color *background,
                      const PuzzleMap *map, const Targets *targets, uint8_t order[TARGET_LIMIT]) {
    uint32_t positions[TARGET_LIMIT];
    // Whatever the player rides in (a boat, basket, bucket or machine) comes
    // first, ahead of the things inside it.
    unsigned vehicle = z_parent(chapters[chapter].player);
    if (vehicle == room) vehicle = 0;
    measuring_focus = true;
    video_suppress_drawing(true);
    for (unsigned i = 0; i < targets->count; i++) {
        focus_box_pending = false;
        if (map) draw_puzzle_map(map, targets, targets->id[i], true);
        else if (background) draw_room_details(chapter, room, background, targets, targets->id[i]);
        // Characters come first, ahead of what they hold. Put broad scenery
        // behind smaller, actionable props. Keep doors and portable objects in
        // the foreground group even when their box is large. Room concepts
        // without a visible box remain last. Within each
        // group, move left-to-right, then top-to-bottom, preserving story order
        // for exact ties.
        unsigned center_x = focus_box[0] + focus_box[2] / 2;
        unsigned center_y = focus_box[1] + focus_box[3] / 2;
        bool character = targets->id[i] <= z_object_count() && z_attr(targets->id[i], ATTR_ACTOR);
        if (vehicle && targets->id[i] == vehicle) positions[i] = 0;
        else if (!focus_box_pending) positions[i] = character ? 32767 : UINT32_MAX;
        else {
            unsigned layer = character ? 0
                : 1 + room_focus_is_background(chapter, targets->id[i], focus_box[2], focus_box[3]);
            positions[i] = 1 + layer * 32768 + center_x * 128 + center_y;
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
