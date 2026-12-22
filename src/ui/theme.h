#ifndef ZORK_UI_THEME_H
#define ZORK_UI_THEME_H

#include "../video.h"

// The game's colors in one place. The menus, the map and the room sprites
// grew their own palettes, and a few shared names ended up as slightly
// different colors (the UI's gold and the scenes' gold, for example). Each
// keeps its own name here, so no pixel changes.

// Menus, status bar, text panels and the controls.
#define UI_BLACK RGB(12, 17, 17)
#define UI_INK RGB(18, 25, 23)
#define UI_PANEL RGB(34, 45, 39)
#define UI_LINE RGB(96, 104, 77)
#define UI_GOLD RGB(249, 195, 109)
#define UI_PAPER RGB(250, 233, 201)
#define UI_FOCUS_TEXT RGB(255, 251, 235)
#define UI_DIM RGB(170, 184, 160)
#define UI_BACK RGB(115, 208, 196)
#define UI_CURSOR_FILL RGB(37, 52, 42) // Behind the cursor row or cell, and nowhere else.
#define UI_WARNING RGB(220, 96, 82)

// The world map. It shares ink, gold, paper and dim with the UI.
#define MAP_PANEL RGB(27, 43, 36)
#define MAP_ROOM UI_PANEL
#define MAP_GRID_DOT RGB(48, 66, 56)
#define MAP_LINE RGB(101, 112, 88)
#define MAP_HERE UI_BACK

// Sprites drawn over the room scenes.
#define SCENE_SHADOW RGB(19, 25, 24)
#define SCENE_EDGE RGB(92, 104, 97)
#define SCENE_STEEL RGB(146, 170, 167)
#define SCENE_CREAM RGB(236, 221, 178)
#define SCENE_GOLD RGB(249, 192, 93)
#define SCENE_INK RGB(22, 32, 31)
#define SCENE_TEAL RGB(147, 190, 158)
#define SCENE_BROWN RGB(151, 102, 60)
#define SCENE_MATCH_RED RGB(161, 78, 60)
#define SCENE_SPARK_ORANGE RGB(230, 124, 37)
#define SCENE_SPARK_YELLOW RGB(255, 225, 132)
#define SCENE_ROPE_SHADOW RGB(75, 49, 31)
#define SCENE_ROPE_KNOT RGB(151, 103, 63)
#define SCENE_ROPE RGB(224, 177, 116)
#define SCENE_GROUND_SHADOW RGB(15, 12, 16)

// Accents for the small object icons, beside the scene colors above.
#define ICON_RED RGB(201, 105, 88)
#define ICON_SKY RGB(96, 155, 198)
#define ICON_WATER RGB(84, 140, 176)
#define ICON_LEAF RGB(104, 160, 84)
#define ICON_PURPLE RGB(150, 112, 182)
#define ICON_ROSE RGB(222, 134, 148)
#define ICON_SAND RGB(206, 178, 124)
#define ICON_SUN RGB(246, 226, 140)
#define ICON_STONE RGB(140, 146, 140)
#define ICON_PALE RGB(214, 228, 230)
#define ICON_INK RGB(82, 86, 110)

#endif
