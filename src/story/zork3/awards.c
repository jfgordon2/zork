#include "rules.h"
#include "ids.h"
#include "../../chapter.h"

// Zork III's achievements: what each award watches for, and when a hidden
// one is far enough along to show in the list.

void zork3_award_before_turn(unsigned player_parent) {
    (void)player_parent;
    award_state_before = z_parent(ZORK3_GRUE_REPELLENT) == chapters[2].player;
}

void zork3_award_turn(const AwardTurn *turn, const uint8_t visited[VISITED_BYTES], uint8_t *notes) {
    (void)visited;
    unsigned before = turn->before;
    unsigned after = turn->after;
    const char *response = turn->response;
    bool victory = turn->victory;
    unsigned player = chapters[2].player;
    bool moved = before != after;
    bool lit = !story_dark(2);
    // Remember meeting the old man so A Helping Hand stays revealed after leaving.
    if (after == ZORK3_ENGRAVINGS_ROOM && z_parent(ZORK3_OLD_MAN) == after) *notes |= ZORK3_NOTE_OLD_MAN_MET;
    if (text_has(response, "takes the waybread") && text_has(response, "Perhaps what you seek is through there!"))
        award_unlock(Z3_A_HELPING_HAND);
    if (before == ZORK3_UNDERWATER && after == ZORK3_LAKE) award_unlock(Z3_LAKE_DIVER);
    if (before == ZORK3_UNDERWATER && !award_state_before && z_parent(ZORK3_GRUE_REPELLENT) == player)
        award_unlock(Z3_A_CAN_DO_ATTITUDE);
    if (moved && text_has(response, "You experience a brief period of disorientation") &&
        text_has(response, "When your vision returns")) {
        award_unlock(Z3_TIME_TRAVELER);
        if (after == ZORK3_JEWEL_PAST || after == ZORK3_TECHNOLOGY_PAST) award_attempt |= Z3_ERA_776;
        if (after == ZORK3_JEWEL_947 || after == ZORK3_TECHNOLOGY_947) award_attempt |= Z3_ERA_947;
        if (after == ZORK3_JEWEL_PRESENT || after == ZORK3_TECHNOLOGY_PRESENT) award_attempt |= Z3_ERA_948;
        if ((award_attempt & Z3_ALL_ERAS) == Z3_ALL_ERAS) award_unlock(Z3_THREE_TIMES_THE_VIEW);
    }
    if (text_has(response, "You find the ring under the seat") && z_parent(ZORK3_GOLDEN_RING) == player)
        award_unlock(Z3_A_RING_THROUGH_TIME);
    if (moved && lit && (after == ZORK3_TECHNOLOGY_947 || after == ZORK3_TECHNOLOGY_PAST ||
        after == ZORK3_TECHNOLOGY_PRESENT))
        award_unlock(Z3_MUSEUM_MEMBER);
    // Either museum plaque counts. The Technology Museum's exhibit notes are part of its
    // room description, so reading its plaque (in any era) is the deliberate act here.
    if (text_has(response, "The plaque explains that this room was to be the home of the Crown Jewels") ||
        ((before == ZORK3_TECHNOLOGY_947 || before == ZORK3_TECHNOLOGY_PAST ||
          before == ZORK3_TECHNOLOGY_PRESENT) &&
         text_has(response, "The plaque merely identifies the machines")))
        award_unlock(Z3_MUSEUM_S_MESSAGE);
    if (before == ZORK3_ROYAL_PUZZLE_ROOM && moved && text_has(response, "With the help of the ladder"))
        award_unlock(Z3_A_ROYAL_MOVE);
    if (moved && lit && (after == ZORK3_SIDE_ROOM || after == ZORK3_SIDE_ROOM_ALT))
        award_unlock(Z3_SIDE_ROOM_TOURIST);
    // The box only turns once the short pole is out of the hole or channel, raised or
    // resting on the floor.
    if (before == ZORK3_MIRROR_INTERIOR &&
        (text_has(response, "The structure rotates clockwise") ||
         text_has(response, "The structure rotates counterclockwise"))) award_attempt |= Z3_ROTATED_WITH_POLE;
    if (before == ZORK3_MIRROR_INTERIOR && moved) {
        award_unlock(Z3_THROUGH_THE_LOOKING_GLASS);
        // Only the full solution counts: the box turned with the pole raised, then
        // leaving at the Dungeon Entrance rather than backing out or stopping at a Narrow Room.
        if ((award_attempt & Z3_ROTATED_WITH_POLE) && after == ZORK3_DUNGEON_ENTRANCE)
            award_unlock(Z3_SHORT_POLE_LONG_WAY);
        award_attempt |= Z3_EXITED_MIRROR;
        if (after == ZORK3_DUNGEON_ENTRANCE) award_unlock(Z3_THE_GUARDIANS_SECRET);
    }
    if (moved && (award_attempt & Z3_EXITED_MIRROR) && award_room_named(before, "Narrow Room") &&
        (after == ZORK3_MIRROR_INTERIOR || !award_room_named(after, "Narrow Room")))
        award_unlock(Z3_A_NARROW_ESCAPE);
    if (before == ZORK3_GUARDIANS_HALL && after == ZORK3_GUARDIANS_NORTH)
        award_unlock(Z3_THE_GUARDIANS_SECRET);
    if (before == ZORK3_ENGRAVINGS_ROOM && after == ZORK3_BUTTON_ROOM) award_unlock(Z3_THE_HIDDEN_WAY);
    if ((before == ZORK3_PRISON_CELL && moved && z_attr(ZORK3_CELL_DOOR, ATTR_OPEN)) || victory)
        award_unlock(Z3_PRISON_BREAK);
    if (victory) {
        award_unlock(Z3_THE_FINAL_DOOR);
        award_unlock(Z3_READY_FOR_THE_MANTLE);
    }
}

bool zork3_award_hinted(unsigned id, const uint8_t visited[VISITED_BYTES], unsigned notes, unsigned room) {
    switch (id) {
        case Z3_A_HELPING_HAND:
            return (notes & ZORK3_NOTE_OLD_MAN_MET) ||
                   (room == ZORK3_ENGRAVINGS_ROOM && z_parent(ZORK3_OLD_MAN) == room);
        case Z3_LAKE_DIVER: return visited_has(visited, ZORK3_LAKE);
        case Z3_A_CAN_DO_ATTITUDE:
            return visited_has(visited, ZORK3_UNDERWATER) && z_parent(ZORK3_GRUE_REPELLENT) == ZORK3_UNDERWATER;
        case Z3_TIME_TRAVELER: case Z3_THREE_TIMES_THE_VIEW: return award_earned(Z3_MUSEUM_MEMBER);
        case Z3_MUSEUM_S_MESSAGE: case Z3_A_RING_THROUGH_TIME: return award_earned(Z3_MUSEUM_MEMBER);
        case Z3_A_ROYAL_MOVE: return visited_has(visited, ZORK3_ROYAL_PUZZLE_ROOM);
        case Z3_SIDE_ROOM_TOURIST:
            return visited_has(visited, ZORK3_PUZZLE_ENTRANCE) || visited_has(visited, ZORK3_PUZZLE_ENTRANCE_ALT);
        case Z3_THROUGH_THE_LOOKING_GLASS: case Z3_SHORT_POLE_LONG_WAY: case Z3_A_NARROW_ESCAPE:
            return visited_has(visited, ZORK3_MIRROR_INTERIOR);
        case Z3_THE_GUARDIANS_SECRET:
            return visited_has(visited, ZORK3_GUARDIANS_SOUTH) || visited_has(visited, ZORK3_GUARDIANS_NORTH);
        case Z3_THE_HIDDEN_WAY: return award_earned(Z3_A_HELPING_HAND);
        case Z3_PRISON_BREAK:
            return visited_has(visited, ZORK3_PRISON_CELL) || visited_has(visited, ZORK3_PRISON_CELL_ALT);
        case Z3_THE_FINAL_DOOR: return visited_has(visited, ZORK3_PRISON_CELL_ALT);
        default: return false;
    }
}
