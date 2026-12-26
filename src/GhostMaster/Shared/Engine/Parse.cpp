// Parse.cpp -- reads a text file word by word: words, texts in quotes, and numbers

#include "types.h"
#include "functions.h"
#include "globals.h"
#include "library.h"
#include "Vector.h"
#include "Parse.h"

static char *parse_error_table[12] = {
    "OK", "Word Too Long", "Missing Open Quote In String", "Missing Close Quote In String", "Null Buffer Pointer",
    "Zero Buffer Size", "Missing Int", "Missing Float", "Missing Separator", "Unexpected End Of File",
    "Word Mismatch", NULL
};

/*
================
BaseParser::BaseParser

Has no text yet.
================
*/
BaseParser::BaseParser()
{
    m_source_file_p = NULL;
    m_file_size = 0;
    m_flags = 0;
    set_error(PARSE_ERR_OK);
    reset_source_pointer();
}

/*
================
BaseParser::init

Takes a text of this size, which must stay where it is. flags are PARSE_ values. Returns false if there is none.
================
*/
bool BaseParser::init(char *memory_p, int size, ulong flags)
{
    if (!memory_p) {
        set_error(PARSE_ERR_NULL_POINTER);
        return false;
    }

    if (size == 0) {
        set_error(PARSE_ERR_ZERO_SIZE);
        return false;
    }

    m_source_file_p = memory_p;
    m_file_size = size;
    set_error(PARSE_ERR_OK);
    reset_source_pointer();
    set_flag(flags);

    return true;
}

/*
================
BaseParser::destroy

Forgets the text.
================
*/
bool BaseParser::destroy()
{
    m_source_file_p = NULL;
    m_file_size = 0;
    set_error(PARSE_ERR_OK);

    return true;
}

/*
================
BaseParser::skip_white_spaces

Goes on to the next word.
================
*/
void BaseParser::skip_white_spaces()
{
    while (!is_eof() && is_white_space(get_current_char())) {
        get_next_char();
    }
}

/*
================
BaseParser::get_current_char

Returns the next character without going on. A line end of two characters counts as one, and a comment as nothing. BUG: one slash is enough for it.
================
*/
char BaseParser::get_current_char()
{
    if (!is_eof() && *m_current_source_p == '\n') {
        m_current_source_p++;
    }

    if (*m_current_source_p == '/' && test_flag(PARSE_COMMENTS) && !test_flag(PARSE_IN_QUOTES)) {
        skip_to_end_of_line();
    }
    return *m_current_source_p;
}

/*
================
BaseParser::get_next_char

Returns the next character and goes on. It counts the lines, and remembers whether it is between two quotes. Returns 0 at the end.
================
*/
char BaseParser::get_next_char()
{
    char c = is_eof() ? 0 : *m_current_source_p++;

    if (c == '\n') {
        c = is_eof() ? 0 : *m_current_source_p++;
    }

    if (c == '"') {
        if (!test_flag(PARSE_IN_QUOTES)) {
            set_flag(PARSE_IN_QUOTES);
        } else {
            clear_flag(PARSE_IN_QUOTES);
        }
        return c;
    }

    if (test_flag(PARSE_COMMENTS) && !test_flag(PARSE_IN_QUOTES)) {
        if (c == '/' && !is_eof() && *m_current_source_p == c) {
            skip_to_end_of_line();
            c = get_current_char();
        }
    }

    if (c == '\r') {
        increment_line_number();
    }

    return c;
}

/*
================
BaseParser::skip_line

Goes on to the next line.
================
*/
void BaseParser::skip_line()
{
    char c;    // our name

    do {
        c = is_eof() ? 0 : *m_current_source_p++;
    } while (c != 0 && c != '\r');

    if (c == '\r') {
        increment_line_number();
    }
}

/*
================
BaseParser::skip_to_end_of_line

Goes on to the end of this line.
================
*/
void BaseParser::skip_to_end_of_line()
{
    char c;    // our name

    do {
        c = is_eof() ? 0 : *m_current_source_p++;
    } while (c != 0 && c != '\r');

    if (c == '\r') {
        m_current_source_p--;
    }
}

/*
================
BaseParser::skip_word

Reads need_p. Returns false if something else is there.
================
*/
bool BaseParser::skip_word(char *need_p)
{
    char word_result[32];
    int skip_len = strlen(need_p);
    int word_length = 0;

    while (!is_eof() && skip_len != 0) {
        char c = get_next_char();

        if (is_white_space(c)) {
            break;
        }

        word_result[word_length++] = c;

        if (word_length == 32) {
            set_error(PARSE_ERR_MAX_WORD_LENGTH);
            return false;
        }

        skip_len--;
    }

    if (skip_len != 0) {
        set_error(PARSE_ERR_UNEXPECTED_EOF);
        return false;
    }

    word_result[word_length] = 0;

    if (strcmp(word_result, need_p) != 0) {
        set_error(PARSE_ERR_WORD_MISMATCH);
        return false;
    }

    set_error(PARSE_ERR_OK);
    return true;
}

/*
================
BaseParser::get_next_word

Reads the next word, up to a space or a line end. It may have 31 characters.
================
*/
bool BaseParser::get_next_word(char (&word_result)[32])
{
    int word_length;

    skip_white_spaces();

    word_length = 0;

    while (!is_eof()) {
        char c = get_next_char();

        if (is_white_space(c)) {
            break;
        }

        word_result[word_length++] = c;

        if (word_length == 32) {
            set_error(PARSE_ERR_MAX_WORD_LENGTH);
            return false;
        }
    }

    word_result[word_length] = 0;

    set_error(PARSE_ERR_OK);
    return true;
}

/*
================
BaseParser::get_next_string

Reads a text in quotes, without them. It may have 31 characters.
================
*/
bool BaseParser::get_next_string(char (&word_result)[32])
{
    int word_length;

    skip_white_spaces();

    if (get_next_char() != '"') {
        set_error(PARSE_ERR_MISSING_OPEN_QUOTE);
        return false;
    }

    word_length = 0;

    while (!is_eof() && get_current_char() != '"' && get_current_char() != '\r') {
        word_result[word_length++] = get_next_char();

        if (word_length == 32) {
            set_error(PARSE_ERR_MAX_WORD_LENGTH);
            return false;
        }
    }

    if (get_current_char() != '"') {
        set_error(PARSE_ERR_MISSING_CLOSE_QUOTE);
        return false;
    }

    get_next_char();

    word_result[word_length] = 0;

    set_error(PARSE_ERR_OK);
    return true;
}

/*
================
BaseParser::skip_separator

Reads one character, which must be need.
================
*/
bool BaseParser::skip_separator(char need)
{
    skip_white_spaces();

    if (get_next_char() != need) {
        set_error(PARSE_ERR_MISSING_SEPARATOR);
        return false;
    }

    set_error(PARSE_ERR_OK);
    return true;
}

/*
================
BaseParser::get_next_int

Reads a whole number, also a negative one. No number there counts as 0.
================
*/
bool BaseParser::get_next_int(int &result)
{
    char word_result[32];
    int word_length = 0;

    skip_white_spaces();

    if (get_current_char() == '-') {
        word_result[word_length++] = get_next_char();
    }

    while (!is_eof() && get_current_char() >= '0' && get_current_char() <= '9') {
        char c = get_next_char();

        if (is_white_space(c)) {
            break;
        }

        word_result[word_length++] = c;

        if (word_length == 32) {
            set_error(PARSE_ERR_MAX_WORD_LENGTH);
            return false;
        }
    }

    word_result[word_length] = 0;

    result = atoi(word_result);
    set_error(PARSE_ERR_OK);
    return true;
}

/*
================
BaseParser::get_next_int

The same for one without a sign.
================
*/
bool BaseParser::get_next_int(ulong &result)
{
    char word_result[32];
    int word_length = 0;

    skip_white_spaces();

    if (get_current_char() == '-') {
        word_result[word_length++] = get_next_char();
    }

    while (!is_eof() && get_current_char() >= '0' && get_current_char() <= '9') {
        char c = get_next_char();

        if (is_white_space(c)) {
            break;
        }

        word_result[word_length++] = c;

        if (word_length == 32) {
            set_error(PARSE_ERR_MAX_WORD_LENGTH);
            return false;
        }
    }

    word_result[word_length] = 0;

    result = atoi(word_result);
    set_error(PARSE_ERR_OK);
    return true;
}

/*
================
BaseParser::get_next_hex_int

Reads a hexadecimal number that begins with 0x. num_digits is how many digits it has, from 1 to 8.
================
*/
bool BaseParser::get_next_hex_int(ulong &result, int num_digits)
{
    char word_result[32];
    int word_length;

    skip_separator('0');
    skip_separator('x');

    skip_white_spaces();

    word_length = 0;

    // BUG: without a bracket around the three ranges, the end of the text only ends the first of them
    while ((!is_eof() && get_current_char() >= '0' && get_current_char() <= '9') || (get_current_char() >= 'a' && get_current_char() <= 'f')
        || (get_current_char() >= 'A' && get_current_char() <= 'F')) {
        char c = get_next_char();

        if (is_white_space(c)) {
            break;
        }

        word_result[word_length++] = c;

        if (word_length == 32) {
            set_error(PARSE_ERR_MAX_WORD_LENGTH);
            return false;
        }
    }

    word_result[word_length] = 0;

    switch (num_digits) {
    case 1:
        sscanf(word_result, "%01X", &result);
        break;

    case 2:
        sscanf(word_result, "%02X", &result);
        break;

    case 3:
        sscanf(word_result, "%03X", &result);
        break;

    case 4:
        sscanf(word_result, "%04X", &result);
        break;

    case 5:
        sscanf(word_result, "%05X", &result);
        break;

    case 6:
        sscanf(word_result, "%06X", &result);
        break;

    case 7:
        sscanf(word_result, "%07X", &result);
        break;

    case 8:
        sscanf(word_result, "%08X", &result);
        break;
    }

    set_error(PARSE_ERR_OK);
    return true;
}

/*
================
BaseParser::get_next_float

Reads a number with a point, also a negative one.
================
*/
bool BaseParser::get_next_float(float &result)
{
    char word_result[32];
    int word_length = 0;

    skip_white_spaces();

    if (get_current_char() == '-') {
        word_result[word_length++] = get_next_char();
    }

    // BUG: as in get_next_hex_int, a point at the end of the text goes on for ever
    while ((!is_eof() && get_current_char() >= '0' && get_current_char() <= '9') || get_current_char() == '.') {
        char c = get_next_char();

        if (is_white_space(c)) {
            break;
        }

        word_result[word_length++] = c;

        if (word_length == 32) {
            set_error(PARSE_ERR_MAX_WORD_LENGTH);
            return false;
        }
    }

    word_result[word_length] = 0;

    result = atof(word_result);
    set_error(PARSE_ERR_OK);
    return true;
}

/*
================
BaseParser::get_last_error_string

Returns what went wrong last, as a text.
================
*/
char *BaseParser::get_last_error_string()
{
    return parse_error_table[m_last_error];
}
