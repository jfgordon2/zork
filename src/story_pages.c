#include "story_pages.h"

#include "text.h"
#include "video.h"

char response[RESPONSE_CAPACITY];
unsigned response_size;
uint16_t page_offsets[STORY_PAGES_MAX];
unsigned page_count, page;
static bool text_truncated;

void story_pages_clear(void) {
    response_size = 0;
    response[0] = 0;
    page_count = page = 0;
    text_truncated = false;
}

void story_pages_append(const char *s, size_t size) {
    for (size_t i = 0; i < size; i++) {
        char ch = s[i];
        if (ch == '\r') ch = '\n';
        if (ch != '\n' && (unsigned char)ch < 32) ch = ' ';
        if (ch == '\n' && response_size >= 2 && response[response_size - 1] == '\n' &&
            response[response_size - 2] == '\n') continue;
        if (response_size + 32 >= sizeof(response)) {
            text_truncated = true;
            break;
        }
        response[response_size++] = ch;
    }
    response[response_size] = 0;
}

const char *next_story_page(const char *base, const char *line) {
    for (unsigned row = 0; row < STORY_LINES && *line; row++) {
        const char *end;
        int indent;
        line = story_wrap_line(base, line, 224, &end, &indent);
    }
    while (*line == '\n') line++;
    return line;
}

void text_pages(void) {
    // A second pass runs only when the first fills every page slot with text left over: the
    // text is cut at the start of the last page and the "omitted" note takes its place.
    for (unsigned pass = 0; pass < 2; pass++) {
        while (response_size && (response[response_size - 1] == '\n' ||
               response[response_size - 1] == ' ' || response[response_size - 1] == '>')) response_size--;
        response[response_size] = 0;
        if (text_truncated) append_text(response, sizeof(response), "\n[End of response omitted]");
        const char *line = response;
        while (*line == '\n') line++;
        page_count = page = 0;
        do {
            page_offsets[page_count++] = (uint16_t)(line - response);
            line = next_story_page(response, line);
        } while (*line && page_count < sizeof(page_offsets) / sizeof(page_offsets[0]));
        if (!*line) return;
        response_size = page_offsets[page_count - 1];
        text_truncated = true;
    }
}
