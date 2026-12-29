#ifndef ZORK_ROOM_ART_H
#define ZORK_ROOM_ART_H

#include <stdbool.h>
#include <stdint.h>

#include "chapter.h"

// The drawing kit that room_visuals.c shares with each story's room art
// (story/zorkN/room_art.c), and the hooks a story fills in to add to a scene.

enum { SPRITE_LOOP = 4 }; // steps in a moving sprite's loop, counting its own pose

typedef struct SceneSprite {
    uint8_t width, height;
    const Color *pixels; // The high bit marks an opaque pixel.
    // The other steps of a flame's loop, SPRITE_LOOP - 1 of them; NULL when it is still.
    const struct SceneSprite *const *loop;
} SceneSprite;

// A layer drawn at one fixed place in a scene: a rope, a chain, a light.
typedef struct {
    uint8_t x, y, width, height;
    const Color *pixels;     // The high bit marks a pixel the layer covers.
    const uint8_t *strength; // How strongly each pixel covers the scene, 0 to 16; NULL for solid.
} SceneFilm;

typedef struct {
    uint8_t x, y;
} ScenePoint;

typedef struct {
    int x, y, width, height;
} ItemBounds;

// Whether a story's figure is drawn: only when it is in the room, never, or
// also when the story shows it from elsewhere (through glass, on a cliff).
typedef enum { FIGURE_IF_PRESENT, FIGURE_HIDDEN, FIGURE_SHOWN } FigureView;

// One story's additions to a room scene. draw_room_details calls them in this
// order: scenery, the room's figures (figure_view and figure_gear for each),
// figures, the room's items (item_contents and placed_items for each), props,
// then the focus box (target_anchor first). Any hook may be NULL.
// What a story does with an item its placement table puts in the room.
typedef enum {
    PLACE_DRAW,      // draw it at its placement
    PLACE_ELSEWHERE, // not here now; the loose-item pass may still draw it
    PLACE_IN_SCENE,  // the scene or a figure already shows it
} ItemPlace;

// Flags for an item the loose-item pass meets on the floor.
enum {
    LOOSE_FIXTURE = 1, // drawn though it can't be carried
    LOOSE_HIDDEN = 2,  // not drawn: the scene already shows it
};

// The small icon drawn for an object, and the icon a figure uses beside its name.
typedef enum {
    MARK, ITEM, PERSON, KEY_ICON, PAPER_ICON, LAMP, SWORD, DOOR_ICON, BOX_ICON,
    POT, CAKE, GEM, HANDLE_ICON, MATCHBOOK, FOLDED_PAPER, COFFIN, CHALICE, TRIDENT, STAND,
    CYCLOPS, VIAL, WIZARD, DEMON, WAND, GOLD_POT, TROLL, THIEF, BAT, GHOSTS, ROBOT, DRAGON,
    DRAGON_DOWN, CERBERUS, PRINCESS, UNICORN, GNOME, SERPENT, OLD_MAN, HOODED,
    CLIFF_MAN, DUNGEON_MASTER, AXE, HOOD, CLOAK, GARLIC_ICON,
    MAILBOX_ICON, NEST_ICON, EGG_ICON, BOTTLE_ICON, TABLE_ICON, SACK_ICON,
    TREE_ICON, WATER_ICON, DROP_ICON, ROCK_ICON, RUBBLE_ICON, STAIRS_ICON, LADDER_ICON, BUTTON_ICON,
    SQUARE_BUTTON_ICON,
    TRIANGLE_BUTTON_ICON, WALL_ICON, HOLE_ICON, MOUNTAIN_ICON, HOUSE_ICON, RUG_ICON, MIRROR_ICON, BELL_ICON, COIN_ICON,
    BILLS_ICON, ROPE_ICON, KNIFE_ICON, BOOK_ICON, WRENCH_ICON, SCREWDRIVER_ICON, SHOVEL_ICON, PUMP_ICON,
    PICTURE_ICON, STATUE_ICON, SKULL_ICON, BREAD_ICON, CANDY_ICON, LEAF_ICON, FLOWER_ICON, BIRD_ICON,
    NECKLACE_ICON, RING_ICON, CROWN_ICON, ORB_ICON, SHIP_ICON, RAFT_ICON, BASKET_ICON, CAGE_ICON,
    MACHINE_ICON, SWITCH_ICON, TIMBER_ICON, STAFF_ICON, SCEPTRE_ICON, DIAL_ICON, COMPASS_ICON,
    CASE_ICON, AQUARIUM_ICON, WINDOW_ICON, GRATING_ICON, CANDLES_ICON, TORCH_ICON, VIOLIN_ICON,
    BRICK_ICON, FIRE_ICON, RAINBOW_ICON, BRIDGE_ICON, HOOK_ICON, KEYHOLE_ICON, SIGN_ICON, CARD_ICON,
    TAG_ICON, MAP_ICON, NEWSPAPER_ICON, SPRAY_ICON, CLUB_ICON, TUBE_ICON, TOMB_ICON, BEAM_ICON,
    BUCKET_ICON, WELL_ICON, GAZEBO_ICON, SEAT_ICON, BUOY_ICON, BOLT_ICON, SAFE_ICON, PANEL_ICON,
    PENTAGRAM_ICON, LIZARD_ICON, LID_ICON, DAM_ICON
} Icon;

// A figure the story puts in a room: a troll, a wizard, the Dungeon Master.
typedef enum { FACE_PLAYER, FACE_LEFT, FACE_RIGHT } Facing;
typedef enum { ENCOUNTER_GROUNDED, ENCOUNTER_FLOATING, ENCOUNTER_HANGING, ENCOUNTER_SWIMMING } EncounterMotion;

typedef struct {
    uint8_t object, home_room;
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
#define GROUNDED(obj, room, x, y, face, icon, color, pose) \
    {obj, room, {x, y}, face, ENCOUNTER_GROUNDED, 0, true, icon, color, pose}
#define FLOATING(obj, room, x, y, face, height, shadow, icon, color, pose) \
    {obj, room, {x, y}, face, ENCOUNTER_FLOATING, height, shadow, icon, color, pose}
#define HANGING(obj, room, x, y, face, icon, color, pose) \
    {obj, room, {x, y}, face, ENCOUNTER_HANGING, 0, false, icon, color, pose}
#define SWIMMING(obj, room, x, y, face, icon, color, pose) \
    {obj, room, {x, y}, face, ENCOUNTER_SWIMMING, 0, false, icon, color, pose}

// An item's sprite, and the alternate it shows in another state.
typedef enum {
    ITEM_DEFAULT, ITEM_WHEN_LIT, ITEM_WHEN_OPEN,
    ITEM_WHEN_STORY // the story's alternate_item hook decides
} ItemState;

typedef struct {
    uint8_t object;
    const SceneSprite *art, *alternate;
    ItemState state;
} RoomItem;

#define ART(object, name) {object, &Art##name, NULL, ITEM_DEFAULT}
#define VARIANT(object, name, alternate, state) \
    {object, &Art##name, &Art##alternate, state}

// Where an item sits in a room. Coordinates are contact points in the room's
// visible crop. Parent keeps table, stand, or container placement separate from
// an item dropped nearby.
typedef struct {
    uint8_t room, object, parent;
    ScenePoint at;
    bool shadow;
    const SceneSprite *special_art;
} ItemPlacement;

// An item placed with this parent is drawn whichever object holds it, for an
// item that more than one room shows (Hades' pile of bodies).
#define ANY_PARENT 0

// A fixed table, altar or other holder in a room's art, and the row its
// contents stand on: anything the story puts on or in it that no placement
// draws is set out along that row, between left and right. A nonzero
// max_width and max_height shrink each item to fit a small holder.
typedef struct {
    uint8_t room, holder;
    uint8_t left, right, y;
    uint8_t max_width, max_height;
    bool shadow;
} ItemShelf;

// A fixed feature of a room's art that can take the focus: a door, a wall, a
// stair. The box is in the room's visible crop.
typedef struct {
    uint8_t room, object, x, y, width, height;
} RoomAnchor;

// An item the story draws as a shared icon (a cake, a vial) where it has no sprite.
typedef struct {
    uint8_t object;
    Icon icon;
    Color accent;
} ItemIcon;

typedef struct RoomArt {
    // Drawn before the figures. Returns true when the scene is finished early.
    bool (*scenery)(unsigned room, const Color *background, const Targets *targets, unsigned focused);
    FigureView (*figure_view)(unsigned object, unsigned room, unsigned parent);
    // A figure's pose for the story's state, or NULL for its usual sprite.
    const SceneSprite *(*figure_pose)(unsigned object, unsigned room);
    // Sets where a figure stands when the story moves it. at_home is true in the
    // room its usual spot belongs to. Returns false to use that spot or the floor.
    bool (*figure_spot)(unsigned object, unsigned room, bool at_home, ScenePoint *at);
    // Whether the figure's shadow is drawn twice, to show on a dark floor.
    bool (*dark_shadow)(unsigned object, unsigned room);
    // Frames a part of the figure (a hood, a cloak) when that part has the focus.
    void (*figure_focus)(unsigned object, const SceneSprite *pose, ScenePoint top_left, bool mirrored,
                         unsigned focused);
    // What a figure in the room carries, drawn at its floor point.
    void (*figure_gear)(unsigned object, unsigned room, ScenePoint at, const Targets *targets, unsigned focused);
    void (*figures)(unsigned room, const Targets *targets, unsigned focused);
    void (*props)(unsigned room, const Color *background, const Targets *targets, unsigned focused);
    // What a drawn item holds, drawn over it; focused_contents redraws that over
    // the focused item when it is lifted in front of a pile.
    void (*item_contents)(unsigned object, ItemBounds bounds, const Targets *targets, unsigned focused);
    void (*focused_contents)(unsigned object, ItemBounds bounds, const Targets *targets, unsigned focused);
    // Items that sit on a placed item (the Workroom's stands). Returns how many
    // bounds it added to occupied.
    unsigned (*placed_items)(unsigned room, unsigned object, ScenePoint at, const Targets *targets,
                             unsigned focused, ItemBounds *occupied, bool *drawn);
    // Story exceptions to the item placement table. PLACE_IN_SCENE may set
    // reserved to floor the scene's own drawing of the item covers.
    ItemPlace (*place_item)(unsigned room, unsigned object, const Targets *targets, ItemBounds *reserved);
    // Moves a placed item or swaps its sprite for the story's state.
    void (*place_pose)(unsigned room, unsigned object, const Targets *targets, const SceneSprite **art,
                       ScenePoint *at);
    // Draws a placed item in the story's own way. Returns true when it drew it,
    // having set bounds to where.
    bool (*draw_placed)(unsigned room, unsigned object, const SceneSprite *art, ScenePoint at, bool shadow,
                        unsigned focused, ItemBounds *bounds);
    unsigned (*loose_item)(unsigned room, unsigned object); // LOOSE_ flags
    // Whether a figure standing in the room keeps items off its floor spot.
    bool (*keeps_floor)(unsigned object);
    // Returns true when the focused object's box is drawn here instead of from the anchor table.
    bool (*target_anchor)(unsigned room, const Targets *targets, unsigned focused);
    // Whether the scene should redraw this frame. previous_age is the finale's
    // age before this frame counted.
    bool (*animates)(unsigned room, unsigned story_stage, unsigned previous_age);
    // Whether an item drawn in two states shows its alternate sprite (a full
    // bottle, a sleeping lizard).
    bool (*alternate_item)(unsigned object);
    // The focus boxes for the features drawn into the story's room art.
    const RoomAnchor *anchors;
    unsigned anchor_count;
    // The story's figures, drawn in this order.
    const Encounter *encounters;
    unsigned encounter_count;
    // The story's item sprites, and where items sit in its rooms, checked in order.
    const RoomItem *items;
    unsigned item_count;
    const ItemPlacement *placements;
    unsigned placement_count;
    // Where the rest of a fixed holder's contents stand, after its placements.
    const ItemShelf *shelves;
    unsigned shelf_count;
    // Icons for the story's own items, checked before the shared icons chosen by name.
    const ItemIcon *icons;
    unsigned icon_count;
} RoomArt;

bool in_scene(const Targets *targets, unsigned object);
const SceneSprite *item_pose(unsigned chapter, unsigned object);
const SceneSprite *encounter_art(unsigned chapter, unsigned object);
ItemBounds item_bounds(const SceneSprite *art, ScenePoint at);
void draw_room_item(unsigned focused_object, const SceneSprite *art,
                    ItemBounds bounds, bool shadow, bool selected);
void draw_contents_sprite(unsigned object, const SceneSprite *art, ScenePoint at,
                          unsigned max_width, unsigned max_height, bool selected);
void draw_contents_marker(unsigned object, const SceneSprite *art, ScenePoint at,
                          unsigned max_width, unsigned max_height);
// What a carried container holds, shrunk to max_width by max_height and set
// in a row from first (a contact point), step apart, skipping one object that
// the story draws its own way. Past five, only the focused one shows, a little higher.
void draw_held_items(unsigned chapter, unsigned holder, unsigned skip, ScenePoint first, int step,
                     unsigned max_width, unsigned max_height, const Targets *targets, unsigned focused);
void draw_boat_cargo(unsigned focused_object, const SceneSprite *art, ScenePoint at, bool selected);
// Everything a vehicle carries, seen from inside it: full size, closing up when crowded.
void draw_cargo_aboard(unsigned chapter, unsigned vehicle, unsigned skip, const Targets *targets, unsigned focused,
                       int middle_x, int width);
void draw_scaled_scene_sprite(const SceneSprite *art, int x, int y, int width, int height);
// Draws a layer; strength 16 is its full strength.
void draw_scene_film(const SceneFilm *film, unsigned strength);
// The layer moved by dx, dy to follow what it belongs to, cut off at the art band's top and bottom.
SceneFilm film_beside(const SceneFilm *film, int dx, int dy);
// Slowly brightens and dims glowing moss: moss is the scene's own, at its brightest.
void draw_moss_glow(const SceneFilm *moss);
// Draws a layer in front of the scene's items, which still show dimly through it.
void draw_scene_film_over(const SceneFilm *film, const Color *background, unsigned strength);

// Focus boxes: report where the focused object is drawn, and frame it.
void report_focused(unsigned object, int x, int y, int width, int height);
void report_focused_feature(unsigned object, int x, int y, int width, int height);
void corners(unsigned object, int x, int y, int width, int height, int length);
void focus_feature_box(unsigned object, int x, int y, int width, int height, int length);
void focus_scene_film(unsigned object, const SceneFilm *film, int length);
// Starts a scene whose focus box is drawn by draw_scene_focus_box once the
// scene is done.
void begin_scene_focus(unsigned focused);
void draw_scene_focus_box(void);

// True while room_focus_order draws invisibly to measure focus boxes.
bool room_art_measuring(void);
// The animation clock: frames drawn, and the Zork II finale's stage and age.
unsigned room_art_frame(void);
// The step a loop in this scene has reached, for art that moves for as long as
// it is on screen. Each step lasts 1 << shift frames. Calling it is what keeps
// the scene redrawing, so call it only when drawing the art that moves.
unsigned scene_loop_step(unsigned shift);
unsigned room_art_finale_age(void);
unsigned room_art_finale_stage(void);

#endif
