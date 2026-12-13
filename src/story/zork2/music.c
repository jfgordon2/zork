#include "rules.h"
#include "ids.h"
#include "../../chapter.h"
#include "../../travel_rules.h"

// Zork II's music. Room defaults apply across visual variants, and story
// state can override them. Unlisted rooms use the exploration bed.
static const uint8_t room_music[256] = {
    [16] = AUDIO_FOREST, [157] = AUDIO_FOREST, [218] = AUDIO_FOREST, [234] = AUDIO_FOREST,
    [8] = AUDIO_WATER, [21] = AUDIO_WATER, [53] = AUDIO_WATER, [80] = AUDIO_WATER,
    [119] = AUDIO_WATER, [82] = AUDIO_STILL_WATER,
    [ZORK2_AQUARIUM_ROOM] = AUDIO_STILL_WATER,
    [15] = AUDIO_ICE_CAVERNS, [161] = AUDIO_ICE_CAVERNS,
    [172] = AUDIO_ICE_CAVERNS, [184] = AUDIO_ICE_CAVERNS,
    [212] = AUDIO_WATER, [231] = AUDIO_WATER,
    [91] = AUDIO_OMINOUS, [125] = AUDIO_OMINOUS, [162] = AUDIO_OMINOUS,
    [194] = AUDIO_OMINOUS, [201] = AUDIO_OMINOUS, [248] = AUDIO_OMINOUS,
    [210] = AUDIO_OMINOUS, [237] = AUDIO_UNDERWATER,
    [2] = AUDIO_BANK, [49] = AUDIO_BANK, [64] = AUDIO_BANK, [92] = AUDIO_BANK,
    [152] = AUDIO_BANK, [200] = AUDIO_BANK, [243] = AUDIO_BANK,
    [45] = AUDIO_WIZARD, [69] = AUDIO_WIZARD, [94] = AUDIO_WIZARD,
    [51] = AUDIO_ROYAL, [136] = AUDIO_HOUSE, [190] = AUDIO_HOUSE,
    [30] = AUDIO_WATER, [124] = AUDIO_CANYON_WIND, [171] = AUDIO_ICE_CAVERNS,
    [46] = AUDIO_OMINOUS, [59] = AUDIO_OMINOUS, [128] = AUDIO_OMINOUS,
    [63] = AUDIO_WIZARD, [230] = AUDIO_WIZARD,
    [141] = AUDIO_MIRROR, [159] = AUDIO_PUZZLE, [238] = AUDIO_PUZZLE,
    [224] = AUDIO_MIRROR, [227] = AUDIO_MIRROR, [228] = AUDIO_MIRROR,
    [13] = AUDIO_VOLCANO, [34] = AUDIO_VOLCANO, [86] = AUDIO_VOLCANO,
    [102] = AUDIO_VOLCANO, [113] = AUDIO_VOLCANO, [117] = AUDIO_VOLCANO,
    [143] = AUDIO_VOLCANO, [176] = AUDIO_VOLCANO, [177] = AUDIO_VOLCANO,
    [204] = AUDIO_VOLCANO,
    [54] = AUDIO_MACHINERY, [87] = AUDIO_MACHINERY, [106] = AUDIO_MACHINERY,
    [19] = AUDIO_ANGLED, [75] = AUDIO_ANGLED, [95] = AUDIO_ANGLED,
    [121] = AUDIO_ANGLED, [142] = AUDIO_ANGLED, [185] = AUDIO_ANGLED,
    [202] = AUDIO_ANGLED, [226] = AUDIO_ANGLED, [242] = AUDIO_ANGLED,
    [158] = AUDIO_CAVE, [168] = AUDIO_CAVE, [183] = AUDIO_CAVE, [240] = AUDIO_CAVE,
    [28] = AUDIO_CAVE, [38] = AUDIO_CAVE, [122] = AUDIO_CAVE, [144] = AUDIO_CAVE,
    [182] = AUDIO_CAVE, [187] = AUDIO_CAVE, [206] = AUDIO_CAVE, [207] = AUDIO_CAVE,
};

AudioTrack zork2_music(unsigned room, bool dark) {
    if (dark) return AUDIO_OMINOUS;
    if (!room || room >= 256) return AUDIO_SILENCE;
    if ((room == ZORK2_POOL_ROOM && z_parent(ZORK2_POOL_OF_TEARS) != ZORK2_POOL_ROOM) ||
        (room == ZORK2_AQUARIUM_ROOM && z_parent(ZORK2_SERPENT) != ZORK2_AQUARIUM))
        return AUDIO_CAVE; // Both rooms can lose their visible water.
    // The balloon can share a room with the player while grounded or moored.
    if (z_parent(chapters[1].player) == ZORK2_BALLOON && balloon_flight_room(room)) return AUDIO_BALLOON;
    return story_room_music(room_music, room);
}
