#include "pickers.h"

#include "../text.h"
#include "../zmachine.h"
#include "theme.h"
#include "widgets.h"

static const char symbols[] = "1234567890.,'\"-!?:";

static void select_letter(Keyboard *kb, unsigned letter) {
    kb->letter = letter;
    kb->word = 0;
    kb->first_match = kb->first[letter];
    kb->word_count = kb->first[letter + 1] - kb->first_match;
}

// The bundled dictionaries are sorted. Index visible words once per opening,
// so moving across the keyboard never has to scan the story dictionary.
void keyboard_open(Keyboard *kb, uint16_t indices[SPEECH_WORDS_MAX], bool (*allowed)(const char *)) {
    kb->text[0] = 0;
    kb->cursor = kb->symbol = kb->length = kb->prefix_length = 0;
    kb->typed_from = COMMAND_SIZE;
    kb->browsing = kb->symbols = kb->after_word = false;
    kb->indices = indices;
    unsigned size = z_dictionary_size(), next = 0, count = 0;
    for (unsigned i = 0; i < size && count < SPEECH_WORDS_MAX; i++) {
        char word[Z_WORD_MAX];
        speech_word(i, word);
        if (word[0] < 'a' || word[0] > 'z' || !allowed(word)) continue;
        unsigned letter = word[0] - 'a';
        while (next <= letter) kb->first[next++] = count;
        indices[count++] = i;
    }
    while (next <= 26) kb->first[next++] = count;
    select_letter(kb, 0);
}

void keyboard_word(const Keyboard *kb, unsigned row, char word[Z_WORD_MAX]) {
    speech_word(kb->indices[kb->first_match + row], word);
}

// A picked word is complete even while its following space is deferred.
// Only edits change the prefix, so D-pad movement preserves the current page.
static void refresh_matches(Keyboard *kb) {
    unsigned start = kb->length;
    if (!kb->after_word)
        while (start && kb->text[start - 1] != ' ') start--;
    unsigned previous = kb->prefix_length;
    kb->prefix_length = kb->length - start;
    if (!kb->prefix_length) {
        if (previous) select_letter(kb, kb->cursor < 26 ? kb->cursor : kb->letter);
        return;
    }

    const char *prefix = kb->text + start;
    kb->word = kb->word_count = 0;
    if (*prefix < 'a' || *prefix > 'z' || kb->prefix_length >= Z_WORD_MAX) return;
    select_letter(kb, *prefix - 'a');
    if (kb->prefix_length == 1) return;

    // Matching entries are contiguous in the sorted dictionary.
    kb->word_count = 0;
    for (unsigned i = kb->first[kb->letter]; i < kb->first[kb->letter + 1]; i++) {
        char word[Z_WORD_MAX];
        speech_word(kb->indices[i], word);
        unsigned j = 0;
        while (prefix[j] && prefix[j] == word[j]) j++;
        if (!prefix[j]) {
            if (!kb->word_count) kb->first_match = i;
            kb->word_count++;
        } else if (kb->word_count) break;
    }
}

static bool word_limit(const Keyboard *kb) {
    unsigned words = 0;
    for (unsigned i = 0; i < kb->length; i++)
        if (kb->text[i] != ' ' && (!i || kb->text[i - 1] == ' ')) words++;
    return words + (kb->prefix_length == 0) > WORDS_PER_COMMAND;
}

static KeyboardResult erase_character(Keyboard *kb) {
    if (!kb->length) return KEYBOARD_STAY;
    kb->text[--kb->length] = 0;
    if (kb->length <= kb->typed_from) kb->typed_from = COMMAND_SIZE;
    kb->after_word = false;
    refresh_matches(kb);
    return KEYBOARD_MOVE;
}

// Defer the space after a picked word so punctuation can follow it directly.
static KeyboardResult insert_text(Keyboard *kb, const char *value, bool picked) {
    if (picked) value += kb->prefix_length;
    unsigned size = 0;
    while (value[size]) size++;
    bool space = kb->length && kb->text[kb->length - 1] != ' ' &&
        ((picked && !kb->prefix_length) || (kb->after_word && ((*value >= 'a' && *value <= 'z') || (*value >= '0' && *value <= '9'))));
    unsigned end = kb->length + space + size;
    if (end > z_input_limit() || end >= COMMAND_SIZE) return KEYBOARD_FULL;
    if (space) kb->text[kb->length++] = ' ';
    // Only a typed letter makes the command a typed one. Space, digits and
    // punctuation from the keys, and words from the list, don't.
    if (!picked && *value >= 'a' && *value <= 'z' && kb->typed_from == COMMAND_SIZE) kb->typed_from = kb->length;
    for (unsigned i = 0; i < size; i++) kb->text[kb->length++] = value[i];
    kb->text[end] = 0;
    kb->after_word = picked;
    refresh_matches(kb);
    kb->browsing = false;
    return KEYBOARD_ACCEPT;
}

enum { SYMBOL_ABC = 18, SYMBOL_SPACE, SYMBOL_DELETE };
_Static_assert(sizeof(symbols) - 1 == SYMBOL_ABC, "symbol key count");

static KeyboardResult symbol_press(Keyboard *kb, uint16_t pressed) {
    // The two rows of digits and punctuation share the same horizontal axis.
    static const uint8_t grid[2][9] = {{0,1,2,3,4,10,11,12,13}, {5,6,7,8,9,14,15,16,17}};
    unsigned key = kb->symbol;
    if ((pressed & KEY_B) || ((pressed & KEY_A) && key == SYMBOL_ABC)) {
        kb->symbols = false;
        return KEYBOARD_MOVE;
    }
    if (pressed & KEY_A) {
        if (key == SYMBOL_DELETE) return erase_character(kb);
        char value[] = {key == SYMBOL_SPACE ? ' ' : symbols[key], 0};
        return insert_text(kb, value, false);
    }
    if (!(pressed & DPAD_KEYS)) return KEYBOARD_STAY;
    unsigned row = key >= SYMBOL_ABC ? 2 : key < 10 ? key / 5 : (key - 10) / 4;
    unsigned col = row == 2 ? key - SYMBOL_ABC : key < 10 ? key % 5 : 5 + (key - 10) % 4;
    if (pressed & (KEY_LEFT | KEY_RIGHT)) rotate(&col, row == 2 ? 3 : 9, pressed & KEY_RIGHT);
    else {
        if (row == 2) col = col * 3 + 1;
        rotate(&row, 3, pressed & KEY_DOWN);
        if (row == 2) col /= 3;
    }
    kb->symbol = row == 2 ? SYMBOL_ABC + col : grid[row][col];
    return KEYBOARD_MOVE;
}

static KeyboardResult move_key(Keyboard *kb, uint16_t pressed) {
    unsigned key = kb->cursor;
    unsigned row = key >= KEYBOARD_SYMBOLS ? 4 : key / 7;
    unsigned col = row == 4 ? (key == KEYBOARD_SYMBOLS ? 1 : 5) : key % 7;
    if (pressed & KEY_RIGHT) {
        if (col == 6 || key == KEYBOARD_SPACE || key == KEYBOARD_DELETE) {
            if (!kb->word_count) return KEYBOARD_STAY;
            kb->browsing = true;
            return KEYBOARD_MOVE;
        }
        key++;
    } else if (pressed & KEY_LEFT) {
        if (!col || key == KEYBOARD_SYMBOLS) return KEYBOARD_STAY;
        key--;
    } else {
        rotate(&row, 5, pressed & KEY_DOWN);
        key = row == 4 ? (col < 4 ? KEYBOARD_SYMBOLS : KEYBOARD_DELETE) : row * 7 + col;
        if (row == 3 && col >= 5) key = KEYBOARD_SPACE;
    }
    kb->cursor = key;
    if (!kb->prefix_length && key < 26 && key != kb->letter) select_letter(kb, key);
    return KEYBOARD_MOVE;
}

KeyboardResult keyboard_press(Keyboard *kb, uint16_t pressed) {
    if (pressed & KEY_START) return kb->length ? KEYBOARD_SEND : KEYBOARD_STAY;
    if (kb->symbols) return symbol_press(kb, pressed);
    if ((pressed & KEY_SELECT) && kb->word_count) {
        kb->browsing = !kb->browsing;
        return KEYBOARD_MOVE;
    }
    if (pressed & (KEY_L | KEY_R)) {
        unsigned pages = (kb->word_count + KEYBOARD_ROWS - 1) / KEYBOARD_ROWS;
        if (pages < 2) return KEYBOARD_STAY;
        unsigned page = kb->word / KEYBOARD_ROWS;
        rotate(&page, pages, pressed & KEY_R);
        kb->word = page * KEYBOARD_ROWS;
        return KEYBOARD_PAGE;
    }
    if (kb->browsing) {
        if (pressed & (KEY_B | KEY_LEFT)) {
            kb->browsing = false;
            return KEYBOARD_MOVE;
        }
        if (pressed & (KEY_UP | KEY_DOWN)) {
            rotate(&kb->word, kb->word_count, pressed & KEY_DOWN);
            return KEYBOARD_MOVE;
        }
        if (pressed & KEY_A) {
            if (word_limit(kb)) return KEYBOARD_FULL;
            char word[Z_WORD_MAX];
            keyboard_word(kb, kb->word, word);
            return insert_text(kb, word, true);
        }
        return KEYBOARD_STAY;
    }
    if (pressed & KEY_B) return kb->length ? erase_character(kb) : KEYBOARD_BACK;
    if (pressed & DPAD_KEYS) return move_key(kb, pressed);
    if (!(pressed & KEY_A)) return KEYBOARD_STAY;
    if (kb->cursor == KEYBOARD_SYMBOLS) {
        kb->symbols = true;
        return KEYBOARD_ACCEPT;
    }
    if (kb->cursor == KEYBOARD_DELETE) return erase_character(kb);
    char value[] = {kb->cursor == KEYBOARD_SPACE ? ' ' : 'a' + kb->cursor, 0};
    return insert_text(kb, value, false);
}

static void draw_key(int x, int y, int w, int h, const char *name, bool active, bool parked) {
    box(x, y, w, h, active ? UI_GOLD : parked ? UI_CURSOR_FILL : UI_INK,
        active ? UI_GOLD : parked ? UI_BACK : UI_LINE);
    label(x + (w - label_width(name)) / 2, y + (h - 7) / 2, name, active ? UI_INK : parked ? UI_BACK : UI_PAPER);
}

static void draw_symbols(const Keyboard *kb) {
    label(7, 45, "Numbers", UI_GOLD);
    label(136, 45, "Punctuation", UI_GOLD);
    fill(129, 44, 1, 67, UI_LINE);
    for (unsigned i = 0; i < SYMBOL_ABC; i++) {
        char name[] = {symbols[i], 0};
        int x = i < 10 ? 6 + 24 * (i % 5) : 135 + 25 * ((i - 10) % 4);
        int y = 58 + 28 * (i < 10 ? i / 5 : (i - 10) / 4);
        draw_key(x, y, i < 10 ? 22 : 23, 25, name, kb->symbol == i, false);
    }
    draw_key(6, 117, 62, 23, "ABC", kb->symbol == SYMBOL_ABC, false);
    draw_key(71, 117, 93, 23, "Space", kb->symbol == SYMBOL_SPACE, false);
    draw_key(167, 117, 67, 23, "Delete", kb->symbol == SYMBOL_DELETE, false);
    FOOTER({KEY_A, "Choose", 0}, {KEY_START, "Send", DIM_IF(!kb->length, KEY_START)}, {KEY_B, "ABC", 0});
}

void keyboard_draw(const Keyboard *kb) {
    header("Enter command", kb->browsing && word_limit(kb) ? "Six words selected" : kb->symbols ? "Symbols" : kb->browsing ? "Words" : "Letters");
    fill(0, ART_Y, SCREEN_W, FOOT_Y - ART_Y, UI_PANEL);
    box(6, 16, 228, 23, UI_INK, UI_LINE);
    const char *text = kb->text, *end;
    while (*text) {
        const char *next = wrap_line(text, 216, &end);
        if (!*next || !*wrap_line(next, 216, &end)) break;
        text = next;
    }
    if (!*text) label(12, 24, kb->symbols ? "Choose a number or symbol" : "Type or choose a word", UI_DIM);
    else {
        paragraph(12, 19, 216, 2, text, UI_PAPER);
        const char *last = wrap_line(text, 216, &end);
        int x = 13 + label_width(*last ? last : text);
        fill(x < 230 ? x : 230, *last ? 29 : 19, 2, 7, UI_GOLD);
    }
    if (kb->symbols) {
        draw_symbols(kb);
        return;
    }
    for (unsigned i = 0; i < 26; i++) {
        char name[] = {'A' + i, 0};
        draw_key(6 + 22 * (i % 7), 42 + 20 * (i / 7), 20, 18, name,
                 !kb->browsing && kb->cursor == i, kb->browsing && kb->cursor == i);
    }
    draw_key(116, 102, 42, 18, "Space", !kb->browsing && kb->cursor == KEYBOARD_SPACE, false);
    draw_key(6, 122, 86, 18, "123 / Symbols", !kb->browsing && kb->cursor == KEYBOARD_SYMBOLS, false);
    draw_key(94, 122, 64, 18, "Delete", !kb->browsing && kb->cursor == KEYBOARD_DELETE, false);
    fill(162, 42, 1, 98, UI_LINE);
    char title[] = "A words";
    title[0] += kb->letter;
    label(168, 44, kb->prefix_length ? "Matches" : title, UI_GOLD);
    unsigned pages = (kb->word_count + KEYBOARD_ROWS - 1) / KEYBOARD_ROWS;
    if (pages) {
        char count[16];
        counter_text(count, kb->word / KEYBOARD_ROWS + 1, pages);
        label(233 - label_width(count), 44, count, UI_BACK);
    }
    fill(168, 55, 65, 1, UI_LINE);
    if (!kb->word_count) label(168, 63, "No words", UI_DIM);
    unsigned first = kb->word - kb->word % KEYBOARD_ROWS;
    for (unsigned i = first; i < kb->word_count && i < first + KEYBOARD_ROWS; i++) {
        int y = 57 + (i - first) * 12;
        char word[Z_WORD_MAX];
        keyboard_word(kb, i, word);
        if (kb->browsing && i == kb->word) draw_selected_row(166, y, 69, 12);
        label(172, y + 2, word, kb->browsing && i == kb->word ? UI_FOCUS_TEXT : UI_PAPER);
    }
    bool full = kb->browsing && word_limit(kb);
    FootHint hints[] = {
        {KEY_A, kb->browsing ? "Add" : kb->cursor >= KEYBOARD_SYMBOLS ? "Pick" : "Type", DIM_IF(full, KEY_A)},
        {KEY_START, "Send", DIM_IF(!kb->length, KEY_START)},
        {KEY_B, kb->browsing || !kb->length ? "Back" : "Del", 0},
        {KEY_SELECT, "Words", DIM_IF(!kb->word_count, KEY_SELECT)},
        {KEY_L | KEY_R, "Page", 0},
    };
    if (kb->browsing) hints[3] = hints[4];
    footer_hints(hints, 3 + !kb->browsing + (pages > 1));
}

static const char *const word_titles[] = {
    [WORDS_SAY] = "Say", [WORDS_ANSWER] = "Answer", [WORDS_GREET] = "Greet"
};

void speech_open(SpeechPicker *speech, WordMode mode) {
    speech->mode = mode;
    speech->letter = speech->spoken_count = 0;
    speech->delete_focused = false;
}

void speech_phrase(const SpeechPicker *speech, char phrase[WORDS_PER_COMMAND * Z_WORD_MAX]) {
    phrase[0] = 0;
    for (unsigned i = 0; i < speech->spoken_count; i++) {
        char word[Z_WORD_MAX];
        speech_word(speech->spoken[i], word);
        if (i) append_text(phrase, WORDS_PER_COMMAND * Z_WORD_MAX, " ");
        append_text(phrase, WORDS_PER_COMMAND * Z_WORD_MAX, word);
    }
}

static void collect_words(SpeechPicker *speech, bool (*word_allowed)(const char *word)) {
    speech->word = speech->word_count = 0;
    unsigned size = z_dictionary_size();
    for (unsigned i = 0; i < size && speech->word_count < SPEECH_WORDS_MAX; i++) {
        char word[Z_WORD_MAX];
        speech_word(i, word);
        if (word[0] != 'a' + (int)speech->letter) continue;
        if (word_allowed && !word_allowed(word)) continue;
        speech->words[speech->word_count++] = i;
    }
}

SpeechResult speech_press(SpeechPicker *speech, uint16_t pressed, bool showing_words,
                          bool (*word_allowed)(const char *word)) {
    unsigned *letter = &speech->letter, *word = &speech->word;
    if (pressed & KEY_START) return SPEECH_SEND;
    if (pressed & KEY_B) {
        speech->delete_focused = false;
        return showing_words ? SPEECH_SHOW_LETTERS : SPEECH_BACK;
    }
    if (showing_words && (pressed & (KEY_L | KEY_R))) {
        unsigned pages = (speech->word_count + WORD_PAGE - 1) / WORD_PAGE;
        if (pages > 1) {
            unsigned current = *word / WORD_PAGE;
            rotate(&current, pages, pressed & KEY_R);
            *word = current * WORD_PAGE;
            speech->delete_focused = false;
        }
    } else if (pressed & KEY_SELECT) {
        if (speech->spoken_count) speech->spoken_count--;
    } else if (speech->delete_focused) {
        if (pressed & (KEY_DOWN | KEY_LEFT)) speech->delete_focused = false;
        else if ((pressed & KEY_A) && speech->spoken_count) speech->spoken_count--;
    } else if (!showing_words) {
        if (pressed & KEY_LEFT) rotate(letter, 26, false);
        else if (pressed & KEY_RIGHT) rotate(letter, 26, true);
        else if (pressed & KEY_UP) {
            if (*letter >= LETTER_COLUMNS) *letter -= LETTER_COLUMNS;
            else speech->delete_focused = true;
        } else if ((pressed & KEY_DOWN) && *letter + LETTER_COLUMNS < 26) *letter += LETTER_COLUMNS;
        else if ((pressed & KEY_A) && speech->spoken_count < WORDS_PER_PHRASE) {
            collect_words(speech, word_allowed);
            return SPEECH_SHOW_WORDS;
        }
    } else if (speech->word_count) {
        unsigned count = speech->word_count;
        if (pressed & KEY_UP) rotate(word, count, false);
        else if (pressed & KEY_DOWN) rotate(word, count, true);
        else if ((pressed & KEY_LEFT) && *word >= WORD_ROWS) *word -= WORD_ROWS;
        else if (pressed & KEY_RIGHT) {
            if (*word + WORD_ROWS < count && (*word / WORD_ROWS & 1u) == 0) *word += WORD_ROWS;
            else speech->delete_focused = true;
        } else if ((pressed & KEY_A) && speech->spoken_count < WORDS_PER_PHRASE) {
            speech->spoken[speech->spoken_count++] = speech->words[*word];
            return SPEECH_SHOW_LETTERS;
        }
    } else if (pressed & KEY_RIGHT) speech->delete_focused = true;
    return SPEECH_STAY;
}

void speech_draw(const SpeechPicker *speech, bool showing_words) {
    char phrase[WORDS_PER_COMMAND * Z_WORD_MAX];
    unsigned spoken_count = speech->spoken_count, word_count = speech->word_count;
    bool delete_focused = speech->delete_focused;
    speech_phrase(speech, phrase);
    header(word_titles[speech->mode], NULL);
    fill(0, ART_Y, SCREEN_W, FOOT_Y - ART_Y, UI_PANEL);
    box(6, 22, 228, 23, UI_INK, UI_LINE);
    paragraph(12, 26, 216, 2, *phrase ? phrase : "Choose words, then press Start.", *phrase ? UI_PAPER : UI_DIM);
    box(181, 47, 47, 13, delete_focused ? UI_CURSOR_FILL : UI_INK, delete_focused ? UI_GOLD : UI_LINE);
    label(181 + (47 - label_width("Delete")) / 2, 50, "Delete",
          !spoken_count ? UI_DIM : delete_focused ? UI_FOCUS_TEXT : UI_PAPER);
    if (!showing_words) {
        label(8, 52, spoken_count >= WORDS_PER_PHRASE ? "Full. Send or erase a word." : "First letter",
              UI_DIM);
        for (unsigned i = 0; i < 26; i++) {
            int x = 8 + (i % LETTER_COLUMNS) * 25, y = 68 + (i / LETTER_COLUMNS) * 23;
            bool active = !delete_focused && speech->letter == i;
            box(x, y, 20, 17, active ? UI_CURSOR_FILL : UI_INK, active ? UI_GOLD : UI_LINE);
            char letter[] = {(char)('A' + i), 0};
            label(x + 8, y + 5, letter, active ? UI_FOCUS_TEXT : UI_PAPER);
        }
    } else {
        unsigned first = speech->word - speech->word % WORD_PAGE;
        char letter[] = {(char)('A' + speech->letter), 0};
        label(8, 50, letter, UI_GOLD);
        if (word_count > WORD_PAGE) {
            char count[16];
            counter_text(count, first / WORD_PAGE + 1, (word_count + WORD_PAGE - 1) / WORD_PAGE);
            label(22, 50, count, UI_PAPER);
        }
        for (unsigned i = first; i < word_count && i < first + WORD_PAGE; i++) {
            int x = 8 + ((i - first) / WORD_ROWS) * 113, y = 62 + ((i - first) % WORD_ROWS) * 13;
            char word[Z_WORD_MAX];
            speech_word(speech->words[i], word);
            bool active = !delete_focused && i == speech->word;
            if (active) draw_selected_row(x, y, 107, 12);
            label(x + 5, y + 2, word, active ? UI_FOCUS_TEXT : UI_PAPER);
        }
        if (!word_count) label(8, 70, "No words under this letter.", UI_DIM);
    }
    bool full = spoken_count >= WORDS_PER_PHRASE;
    FootHint hints[5] = {
        {KEY_A, delete_focused ? "Delete" : !showing_words ? "Choose" : "Add",
         DIM_IF(delete_focused ? !spoken_count : full || (showing_words && !word_count), KEY_A)},
        {KEY_SELECT, "Delete", DIM_IF(!spoken_count, KEY_SELECT)},
        {KEY_START, "Send", DIM_IF(!spoken_count, KEY_START)},
        {KEY_B, "Back", 0},
        {KEY_L | KEY_R, "Page", 0},
    };
    footer_hints(hints, showing_words && word_count > WORD_PAGE ? 5 : 4);
}

void dial_open(Dial *dial, bool year) {
    dial->count = year ? sizeof(dial->digits) : 1;
    for (unsigned i = 0; i < sizeof(dial->digits); i++) dial->digits[i] = 0;
    dial->digits[0] = dial->count == 1 ? 1 : 0;
    dial->cursor = 0;
}

DialResult dial_press(Dial *dial, uint16_t pressed) {
    bool year = dial->count > 1;
    if (pressed & KEY_B) return DIAL_BACK;
    if (pressed & KEY_LEFT) rotate(&dial->cursor, dial->count, false);
    else if (pressed & KEY_RIGHT) rotate(&dial->cursor, dial->count, true);
    else if (pressed & (KEY_UP | KEY_DOWN)) {
        unsigned minimum = year ? 0 : 1, count = year ? 10 : 8;
        unsigned value = dial->digits[dial->cursor] - minimum;
        rotate(&value, count, pressed & KEY_UP);
        dial->digits[dial->cursor] = value + minimum;
    } else if (pressed & KEY_A) return DIAL_CONFIRM;
    return DIAL_STAY;
}

unsigned dial_value(const Dial *dial) {
    unsigned value = 0;
    for (unsigned i = 0; i < dial->count; i++) value = value * 10 + dial->digits[i];
    return value;
}

void dial_draw(const Dial *dial, const char *name) {
    header(name, NULL);
    fill(0, ART_Y, SCREEN_W, FOOT_Y - ART_Y, UI_PANEL);
    bool year = dial->count > 1;
    label(12, 33, year ? "Choose a year" : "Choose a dial position", UI_PAPER);
    label(12, 119, year ? "Up/down changes a digit. Left/right moves." : "Up/down changes the position.", UI_DIM);
    for (unsigned i = 0; i < dial->count; i++) {
        bool active = i == dial->cursor;
        int x = 106 - (year ? 36 : 0) + i * 36;
        box(x, 62, 28, 40, active ? UI_CURSOR_FILL : UI_INK, active ? UI_GOLD : UI_LINE);
        char digit[] = {(char)('0' + dial->digits[i]), 0};
        title(x + 10, 75, digit, active ? UI_FOCUS_TEXT : UI_PAPER, 2);
    }
    FOOTER({year ? DPAD_KEYS : KEY_UP | KEY_DOWN, "Adjust", 0}, {KEY_A, "Confirm", 0},
           {KEY_B, "Back", 0});
}
