#ifndef ZORK_SCENE_ART_H
#define ZORK_SCENE_ART_H

#include "room_art.h"

// The generated sprite headers define every sprite as static data, and each
// file that draws scenes uses only some of them. The compiler drops the rest.
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wunused-const-variable"
#include "encounter_art.h"
#include "item_art.h"
#pragma GCC diagnostic pop

#endif
