#include "rules.h"
#include "../../chapter.h"
#include "../../visual_state.h"

// Zork I's music. Room defaults apply across visual variants, and story
// state can override them. Unlisted rooms use the exploration bed.
static const uint8_t room_music[256] = {
    [5] = AUDIO_FOREST, [27] = AUDIO_HOUSE,
    [32] = AUDIO_FOREST, [64] = AUDIO_FOREST, [74] = AUDIO_WATER,
    [75] = AUDIO_HOUSE, [85] = AUDIO_FOREST, [87] = AUDIO_FOREST,
    [122] = AUDIO_HOUSE, [220] = AUDIO_HOUSE,
    [30] = AUDIO_WATER, [37] = AUDIO_WATER, [40] = AUDIO_WATER,
    [45] = AUDIO_WATER, [47] = AUDIO_FALLS, [53] = AUDIO_WATER,
    [67] = AUDIO_WATER, [86] = AUDIO_WATER, [95] = AUDIO_STILL_WATER,
    [111] = AUDIO_WATER, [123] = AUDIO_STILL_WATER, [125] = AUDIO_WATER,
    [166] = AUDIO_WATER, [174] = AUDIO_WATER, [178] = AUDIO_WATER,
    [182] = AUDIO_WATER, [184] = AUDIO_WATER, [191] = AUDIO_STILL_WATER, [202] = AUDIO_WATER,
    [128] = AUDIO_FOREST, [137] = AUDIO_FOREST, [160] = AUDIO_FOREST,
    [167] = AUDIO_FOREST, [187] = AUDIO_HOUSE, [209] = AUDIO_FOREST,
    [221] = AUDIO_FOREST, [238] = AUDIO_FOREST, [244] = AUDIO_FOREST,
    [13] = AUDIO_OMINOUS, [38] = AUDIO_OMINOUS,
    [2] = AUDIO_MIRROR, [52] = AUDIO_MIRROR, [110] = AUDIO_MIRROR,
    [129] = AUDIO_MIRROR, [4] = AUDIO_MIRROR, [11] = AUDIO_MIRROR,
    [18] = AUDIO_MIRROR, [241] = AUDIO_MIRROR,
    [3] = AUDIO_MINE, [46] = AUDIO_MINE, [90] = AUDIO_MINE, [112] = AUDIO_MINE,
    [156] = AUDIO_MINE, [173] = AUDIO_MINE, [188] = AUDIO_MINE,
    [245] = AUDIO_MINE, [249] = AUDIO_MINE, [8] = AUDIO_MINE, [16] = AUDIO_MINE,
    [31] = AUDIO_MINE, [72] = AUDIO_MINE, [171] = AUDIO_MINE, [235] = AUDIO_MINE,
    [120] = AUDIO_MACHINERY, [224] = AUDIO_MACHINERY,
    [21] = AUDIO_CANYON_WIND, [22] = AUDIO_CANYON_WIND,
    [106] = AUDIO_CANYON_WIND, [162] = AUDIO_CANYON_WIND, [247] = AUDIO_CANYON_WIND,
    [19] = AUDIO_MAZE, [34] = AUDIO_MAZE, [42] = AUDIO_MAZE, [50] = AUDIO_MAZE,
    [51] = AUDIO_MAZE, [54] = AUDIO_MAZE, [81] = AUDIO_MAZE, [104] = AUDIO_MAZE,
    [134] = AUDIO_MAZE, [141] = AUDIO_MAZE, [143] = AUDIO_MAZE, [147] = AUDIO_MAZE,
    [152] = AUDIO_MAZE, [153] = AUDIO_MAZE, [158] = AUDIO_MAZE, [161] = AUDIO_MAZE,
    [170] = AUDIO_MAZE, [193] = AUDIO_MAZE, [218] = AUDIO_MAZE,
    // Ordinary caves and passages retain the exploration loop.
    [15] = AUDIO_CAVE, [25] = AUDIO_CAVE, [33] = AUDIO_CAVE, [62] = AUDIO_CAVE,
    [102] = AUDIO_CAVE, [130] = AUDIO_CAVE, [139] = AUDIO_CAVE, [145] = AUDIO_CAVE,
    [155] = AUDIO_CAVE, [175] = AUDIO_CAVE, [176] = AUDIO_CAVE, [228] = AUDIO_CAVE,
    [78] = AUDIO_CAVE, [82] = AUDIO_CAVE, [127] = AUDIO_CAVE,
    [69] = AUDIO_CAVE, [89] = AUDIO_CAVE, [93] = AUDIO_CAVE, [117] = AUDIO_CAVE,
    [216] = AUDIO_CAVE,
};

static bool zork1_encounter_active(unsigned room) {
    if (room == ZORK1_CYCLOPS_ROOM && z_parent(ZORK1_CYCLOPS) == room &&
        !z_attr(ZORK1_CYCLOPS, ZORK1_ATTR_INVISIBLE) && !z_global(ZORK1_CYCLOPS_PASSABLE))
        return true;
    if (room == ZORK1_TROLL_ROOM && z_parent(ZORK1_TROLL) == room && !z_attr(ZORK1_TROLL, ZORK1_ATTR_INVISIBLE) &&
        !visual_state_troll_disappeared() && !zork1_villain_unconscious(ZORK1_TROLL)) return true;
    // The Thief moves between rooms and can be concealed even when present.
    return z_parent(ZORK1_THIEF) == room && !z_attr(ZORK1_THIEF, ZORK1_ATTR_INVISIBLE) &&
           !zork1_villain_unconscious(ZORK1_THIEF);
}

AudioTrack zork1_music(unsigned room, bool dark) {
    if (zork1_barrow_finished()) return AUDIO_SILENCE;
    if (room == ZORK1_LOUD_ROOM) {
        // Zork I LOUD-FLAG, GATES-OPEN, and LOW-TIDE match LOUD-ROOM-FCN.
        bool quiet = z_global(ZORK1_LOUD_ROOM_QUIET) || (!z_global(ZORK1_SLUICES_OPEN) &&
            z_global(ZORK1_RESERVOIR_DRAINED));
        return quiet ? AUDIO_SILENCE : AUDIO_LOUD_ROOM_ROAR;
    }
    if (dark) return AUDIO_OMINOUS;
    if ((room == ZORK1_RESERVOIR || room == ZORK1_RESERVOIR_SOUTH || room == ZORK1_RESERVOIR_NORTH) &&
        z_global(ZORK1_RESERVOIR_DRAINED)) return AUDIO_CAVE; // The reservoir is drained.
    if (!room || room >= 256) return AUDIO_SILENCE;
    if (zork1_encounter_active(room)) return AUDIO_ENCOUNTER;
    return story_room_music(room_music, room);
}
