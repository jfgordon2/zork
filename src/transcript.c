#include "transcript.h"

#include <stddef.h>

#include "interaction.h"
#include "iwram.h"
#include "text.h"
#include "transcript_codec.h"
#include "ui/theme.h"
#include "ui/widgets.h"

char transcript[TRANSCRIPT_CAPACITY];
char transcript_expanded[TRANSCRIPT_ENTRY_CAPACITY];
uint16_t transcript_start[TRANSCRIPT_ENTRIES], transcript_length[TRANSCRIPT_ENTRIES];
static uint8_t transcript_rows[TRANSCRIPT_ENTRIES];
unsigned transcript_used, transcript_count, transcript_page;
bool transcript_trimmed;
unsigned room_entry IWRAM_DATA;

void transcript_log_clear(void) {
    transcript_used = transcript_count = transcript_page = 0;
    room_entry = 0;
    transcript_trimmed = false;
    transcript[0] = 0;
}

void transcript_log_load(unsigned size, bool trimmed) {
    if (size > sizeof(transcript)) size = sizeof(transcript);
    if (size && transcript[size - 1] != 0) {
        if (size < sizeof(transcript)) transcript[size++] = 0;
        else transcript[size - 1] = 0;
    }
    if (!size) transcript[0] = 0;
    transcript_count = transcript_page = 0;
    room_entry = 0;
    transcript_trimmed = trimmed;
    // Keep only the newest TRANSCRIPT_ENTRIES non-empty entries, packed from offset 0, so
    // every byte in transcript_used belongs to an indexed entry (discarding relies on it).
    unsigned entries = 0;
    for (unsigned pos = 0; pos < size; pos++) {
        if (transcript[pos] && (pos == 0 || !transcript[pos - 1])) entries++;
    }
    unsigned skip = entries > TRANSCRIPT_ENTRIES ? entries - TRANSCRIPT_ENTRIES : 0;
    if (skip) transcript_trimmed = true;
    unsigned write = 0;
    for (unsigned pos = 0; pos < size;) {
        unsigned start = pos;
        while (pos < size && transcript[pos]) pos++;
        unsigned length = pos - start;
        pos++;
        if (!length) continue;
        if (skip) { skip--; continue; }
        for (unsigned i = 0; i < length; i++) transcript[write + i] = transcript[start + i];
        transcript_start[transcript_count] = (uint16_t)write;
        transcript_rows[transcript_count] = 0;
        transcript_length[transcript_count++] = (uint16_t)length;
        if (transcript_room_marker(transcript[start])) room_entry = transcript_count;
        write += length;
        transcript[write++] = 0;
    }
    transcript_used = write;
    if (!write) transcript[0] = 0;
}

void transcript_discard_oldest(void) {
    if (!transcript_count) return;
    // Keep the pinned room description even during an extended stay.
    unsigned entry = room_entry == 1 && transcript_count > 1 ? 1 : 0;
    unsigned removed = transcript_length[entry] + 1;
    for (unsigned i = transcript_start[entry] + removed; i < transcript_used; i++)
        transcript[i - removed] = transcript[i];
    transcript_used -= removed;
    for (unsigned i = entry + 1; i < transcript_count; i++) {
        transcript_start[i - 1] = transcript_start[i] - removed;
        transcript_length[i - 1] = transcript_length[i];
        transcript_rows[i - 1] = transcript_rows[i];
    }
    transcript_count--;
    if (room_entry > entry) room_entry--;
    transcript_trimmed = true;
}

void transcript_log_record(const char *command, const char *response, uint8_t room_marker) {
    unsigned command_length = 0;
    while (command[command_length]) command_length++;
    unsigned response_length = 0;
    while (response[response_length]) response_length++;
    if (!room_marker && !command_length && !response_length) {
        return;
    }

    char command_line[COMMAND_SIZE + 4];
    unsigned command_line_length = 0;
    if (command_length) {
        command_line[command_line_length++] = '>';
        command_line[command_line_length++] = ' ';
        for (unsigned i = 0; i < command_length; i++) command_line[command_line_length++] = command[i];
        command_line[command_line_length++] = '\n';
    }
    // Encode once into the expansion scratch buffer, then copy into the log once room is made.
    uint8_t *encoded = (uint8_t *)transcript_expanded;
    unsigned command_size = 0, response_encoded_size = 0;
    if (command_line_length &&
        !transcript_codec_encode(command_line, command_line_length, encoded,
                                 sizeof(transcript_expanded), &command_size)) {
        return;
    }
    if (!transcript_codec_encode(response, response_length, encoded + command_size,
                                 sizeof(transcript_expanded) - command_size, &response_encoded_size)) {
        return;
    }
    unsigned encoded_size = command_size + response_encoded_size;
    unsigned entry_size = encoded_size + (room_marker != 0);
    unsigned needed = entry_size + 1;
    if (needed > sizeof(transcript)) {
        return;
    }
    while (transcript_count == TRANSCRIPT_ENTRIES || transcript_used + needed > sizeof(transcript)) {
        // Every stored byte belongs to an indexed entry; if none remain, start the log afresh
        // instead of looping forever.
        if (!transcript_count) {
            bool trimmed = transcript_used != 0 || transcript_trimmed;
            transcript_used = 0;
            transcript[0] = 0;
            transcript_trimmed = trimmed;
            break;
        }
        transcript_discard_oldest();
    }

    unsigned start = transcript_used;
    if (room_marker) transcript[transcript_used++] = room_marker;
    for (unsigned i = 0; i < encoded_size; i++) transcript[transcript_used + i] = (char)encoded[i];
    transcript_used += encoded_size;
    transcript_length[transcript_count] = (uint16_t)entry_size;
    transcript_rows[transcript_count] = 0;
    transcript_start[transcript_count++] = (uint16_t)start;
    if (room_marker) room_entry = transcript_count;
    transcript[transcript_used++] = 0;
}

bool transcript_expand_entry(unsigned entry) {
    const uint8_t *encoded = (const uint8_t *)transcript + transcript_start[entry];
    unsigned marker = transcript_room_marker(*encoded);
    unsigned expanded_length;
    return transcript_codec_expand(encoded + marker, transcript_length[entry] - marker,
                                   transcript_expanded, sizeof(transcript_expanded), &expanded_length);
}

static const char *after_text_prefix(const char *line, const char *prefix) {
    while (*prefix && *line == *prefix) { line++; prefix++; }
    return *prefix ? NULL : line;
}

const char *transcript_room_heading(const char *line, uint8_t marker, const char *room_name) {
    while (*line) {
        if (marker == TRANSCRIPT_ROOM_DARKNESS) {
            if (after_text_prefix(line, "It is pitch black.") ||
                after_text_prefix(line, "It is now pitch black."))
                return line;
        } else {
            const char *tail = room_name[0] ? after_text_prefix(line, room_name) : NULL;
            // Brief descriptions may end at the room name. Vehicles add a suffix.
            if (tail && (!*tail || *tail == '\n' || after_text_prefix(tail, ", in the ")))
                return line;
        }
        while (*line && *line != '\n') line++;
        if (*line) line++;
    }
    return NULL;
}

// Whether the expanded entry answers a command that reads something.
static bool expanded_is_reading(void) {
    return transcript_expanded[0] == '>' && transcript_expanded[1] == ' ' && command_reads(transcript_expanded + 2);
}

static const char *expanded_reply(void) {
    const char *line = transcript_expanded;
    if (line[0] == '>' && line[1] == ' ')
        while (*line && *line != '\n') line++;
    while (*line == '\n') line++;
    return line;
}

const char *transcript_last_reply(void) {
    if (!transcript_count || !transcript_expand_entry(transcript_count - 1)) return "";
    return expanded_reply();
}

void transcript_last_command(char *out, unsigned capacity) {
    unsigned length = 0;
    if (transcript_count && transcript_expand_entry(transcript_count - 1) &&
        transcript_expanded[0] == '>' && transcript_expanded[1] == ' ') {
        const char *command = transcript_expanded + 2;
        for (; command[length] && command[length] != '\n' && length + 1 < capacity; length++)
            out[length] = command[length];
    }
    out[length] = 0;
}

const char *transcript_room_text(const char *room_name) {
    if (!room_entry || !transcript_expand_entry(room_entry - 1))
        return "Room description unavailable. Choose Look in Room actions for a fresh description.";
    const char *line = expanded_reply();
    uint8_t marker = transcript[transcript_start[room_entry - 1]];
    if (marker == TRANSCRIPT_ROOM_DESCRIPTION || marker == TRANSCRIPT_ROOM_DARKNESS) {
        const char *heading = transcript_room_heading(line, marker, room_name);
        if (heading) return heading;
    }
    return line;
}

unsigned transcript_entry_rows(unsigned entry) {
    if (transcript_rows[entry]) return transcript_rows[entry];
    if (!transcript_expand_entry(entry)) return 1;
    const char *line = transcript_expanded;
    unsigned rows = 0;
    while (*line) {
        const char *end;
        int indent;
        line = story_wrap_line(transcript_expanded, line, 224, expanded_is_reading(), &end, &indent);
        rows++;
    }
    if (!rows) rows = 1;
    if (rows <= UINT8_MAX) transcript_rows[entry] = (uint8_t)rows;
    return rows;
}

unsigned transcript_page_count(void) {
    unsigned rows = transcript_trimmed ? 1 : 0;
    for (unsigned i = 0; i < transcript_count; i++) {
        rows += transcript_entry_rows(i);
        if (i) rows++;
    }
    if (!rows) rows = 1;
    return (rows + LOG_SCREEN_LINES - 1) / LOG_SCREEN_LINES;
}

static void draw_transcript_row(const char *start, const char *end, int x, int y, Color color) {
    char line[225];
    unsigned length = (unsigned)(end - start);
    if (length > sizeof(line) - 1) length = sizeof(line) - 1;
    for (unsigned i = 0; i < length; i++) line[i] = start[i];
    line[length] = 0;
    label(x, y, line, color);
}

void story_log_draw(void) {
    unsigned pages = transcript_page_count();
    if (transcript_page >= pages) transcript_page = pages - 1;
    char position[16];
    counter_text(position, transcript_page + 1, pages);
    header("Story so far", "Story");
    fill(0, ART_Y, SCREEN_W, FOOT_Y - ART_Y, UI_PANEL);
    label(8, 19, "Most recent first", UI_BACK);
    label(232 - label_width(position), 19, position, UI_DIM);

    unsigned skip = transcript_page * LOG_SCREEN_LINES, row = 0;
    int y = 30;
    for (unsigned item = transcript_count; item > 0 && row < LOG_SCREEN_LINES; item--) {
        // Entries wholly before this page are skipped by their cached row count, unexpanded.
        unsigned entry_rows = transcript_entry_rows(item - 1) + (item > 1 ? 1 : 0);
        if (skip >= entry_rows) {
            skip -= entry_rows;
            continue;
        }
        if (!transcript_expand_entry(item - 1)) {
            if (!skip) {
                label(8, y, "[Story text could not be expanded]", UI_PAPER);
                y += 10;
                row++;
            } else skip--;
            continue;
        }
        const char *line = transcript_expanded;
        bool verse = expanded_is_reading();
        const char *command_end = line;
        if (line[0] == '>' && line[1] == ' ')
            while (*command_end && *command_end != '\n') command_end++;
        while (*line && row < LOG_SCREEN_LINES) {
            const char *end;
            int indent;
            const char *next = story_wrap_line(transcript_expanded, line, 224, verse, &end, &indent);
            if (skip) skip--;
            else {
                draw_transcript_row(line, end, 8 + indent, y, line < command_end ? UI_GOLD : UI_PAPER);
                y += 10;
                row++;
            }
            line = next;
        }
        if (item > 1 && row < LOG_SCREEN_LINES) {
            if (skip) skip--;
            else {
                y += 10;
                row++;
            }
        }
    }
    if (transcript_trimmed && row < LOG_SCREEN_LINES) {
        if (skip) skip--;
        else label(8, y, "Earlier text trimmed.", UI_DIM);
    }
    if (!transcript_count) label(8, 30, "No story text yet.", UI_DIM);

    FOOTER({KEY_LEFT, "Newer", DIM_IF(transcript_page == 0, KEY_LEFT)},
           {KEY_RIGHT, "Older", DIM_IF(transcript_page + 1 >= pages, KEY_RIGHT)},
           {KEY_B, "Back", 0});
}
