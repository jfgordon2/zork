#ifndef SCENES_H
#define SCENES_H

#include "video.h"

// One art_<name> background for each row of data/scenes.tsv.
#define SCENE_ART(name) extern const Color art_##name[];
#include "scenes.def"

#endif
