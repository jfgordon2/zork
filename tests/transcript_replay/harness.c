#include "transcript_replay.h"

uint8_t story[STORY_CAPACITY];
char replay_response[RESPONSE_CAPACITY];
unsigned replay_response_size;
unsigned chapter, seed;
bool replay_response_overflow;

static void collect_text(const char *text, size_t size) {
    visual_state_observe(chapter, z_global(0), text, size);
    for (size_t i = 0; i < size; i++) {
        char ch = text[i] == '\r' ? '\n' : text[i];
        if (ch != '\n' && (unsigned char)ch < 32) ch = ' ';
        if (ch == '\n' && replay_response_size >= 2 && replay_response[replay_response_size - 1] == '\n' &&
            replay_response[replay_response_size - 2] == '\n') continue;
        if (replay_response_size + 1 >= sizeof(replay_response)) {
            replay_response_overflow = true;
            return;
        }
        replay_response[replay_response_size++] = ch;
    }
    replay_response[replay_response_size] = 0;
}

static void fatal(const char *reason, unsigned pc, unsigned opcode) {
    if (z_probe_last_line()) fprintf(stderr, "during probe: %s\n", z_probe_last_line());
    fprintf(stderr, "Story %u VM error: %s (PC %x, opcode %x)\n", chapter + 1, reason, pc, opcode);
    abort();
}

static uint32_t entropy(void) { return seed; }
const ZPlatform platform = {collect_text, fatal, entropy, NULL, NULL, NULL};

void response_reset(void) {
    replay_response_size = 0;
    replay_response_overflow = false;
    replay_response[0] = 0;
}

void response_trim(void) {
    static const char ending_prompt[] = "Would you like to restart the game from the beginning";
    replay_response[replay_response_size] = 0;
    char *prompt = strstr(replay_response, ending_prompt);
    if (prompt) replay_response_size = (unsigned)(prompt - replay_response);
    while (replay_response_size && (replay_response[replay_response_size - 1] == '\n' || replay_response[replay_response_size - 1] == ' ' ||
                             replay_response[replay_response_size - 1] == '>')) replay_response_size--;
    replay_response[replay_response_size] = 0;
}


void poke_global(unsigned number, uint16_t value) {
    // Test-only: visit rooms the winning routes never reach by rewriting story globals.
    uint8_t *dynamic = (uint8_t *)z_dynamic();
    unsigned address = (story[0x0C] << 8 | story[0x0D]) + 2 * number;
    dynamic[address] = value >> 8;
    dynamic[address + 1] = value & 0xFF;
}


static uint8_t *qa_object_entry(unsigned object) {
    assert(object && object <= z_object_count());
    unsigned table = ((unsigned)story[0x0A] << 8 | story[0x0B]) + 62u;
    unsigned address = table + 9u * (object - 1u);
    assert(address + 9u <= z_dynamic_size());
    return (uint8_t *)z_dynamic() + address;
}

static void qa_unlink_object(unsigned object) {
    uint8_t *entry = qa_object_entry(object);
    unsigned parent = entry[4], sibling = entry[5];
    if (parent) {
        uint8_t *parent_entry = qa_object_entry(parent);
        unsigned cursor = parent_entry[6], previous = 0;
        while (cursor && cursor != object) {
            previous = cursor;
            cursor = qa_object_entry(cursor)[5];
        }
        assert(cursor == object);
        if (previous) qa_object_entry(previous)[5] = sibling;
        else parent_entry[6] = sibling;
    }
    entry[4] = 0;
    entry[5] = 0;
}

QAPlayerLocation qa_place_player_in_room(unsigned room) {
    unsigned player = chapters[chapter].player;
    uint8_t *entry = qa_object_entry(player);
    QAPlayerLocation location = {entry[4], entry[5], 0, false};
    if (location.parent == room) return location;
    if (location.parent) {
        unsigned cursor = qa_object_entry(location.parent)[6];
        while (cursor && cursor != player) {
            location.previous_sibling = cursor;
            cursor = qa_object_entry(cursor)[5];
        }
        assert(cursor == player);
    }
    qa_unlink_object(player);
    uint8_t *room_entry = qa_object_entry(room);
    entry[4] = (uint8_t)room;
    entry[5] = room_entry[6];
    room_entry[6] = (uint8_t)player;
    location.moved = true;
    return location;
}

void qa_restore_player_location(QAPlayerLocation location) {
    if (!location.moved) return;
    unsigned player = chapters[chapter].player;
    qa_unlink_object(player);
    uint8_t *entry = qa_object_entry(player);
    entry[4] = location.parent;
    entry[5] = location.sibling;
    if (location.parent) {
        if (location.previous_sibling)
            qa_object_entry(location.previous_sibling)[5] = (uint8_t)player;
        else qa_object_entry(location.parent)[6] = (uint8_t)player;
    }
}

bool object_is_room(unsigned id) {
    static const uint8_t exits[] = {31, 30, 28, 29, 27, 25, 24, 26, 23, 22, 21, 20};
    for (unsigned i = 0; i < sizeof(exits) / sizeof(*exits); i++) {
        const uint8_t *bytes;
        if (z_property(id, exits[i], &bytes)) return true;
    }
    return false;
}
