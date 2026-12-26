// PreProc.cpp -- the preprocessor of the scripts. Only #define was begun, and nothing calls it: a script comes out as it went in

#include "types.h"
#include "functions.h"
#include "globals.h"
#include "library.h"
#include "Vector.h"
#include "Parse.h"
#include "PreProc.h"

char *preproc_keywords[6] = { "endif", "ifndef", "ifdef", "define", "include", NULL };    // in the order of preproc_keyword_e
static int number_of_defines = 0;
static DefineSymbol define_table[256];

/*
================
DefineSymbol::init

Defines name_p as literal_p. Returns 0 if one of them is too long. BUG: it looks at the name's length both times.
================
*/
lbool DefineSymbol::init(char *name_p, char *literal_p, ulong num_args)
{
    int len;

    len = strlen(name_p);
    if (len >= 32) {
        return 0;
    }
    if (len >= 128) {
        return 0;
    }

    strcpy(m_name, name_p);
    strcpy(m_literal, literal_p);
    m_num_args = num_args;

    m_flags |= 1;

    number_of_defines++;

    return 1;
}

/*
================
PreprocFile::get_token

Returns which of the preprocessor's words this is, or PREPROC_ERROR. Never called.
================
*/
preproc_keyword_e PreprocFile::get_token(char *keyword_p)
{
    int i;

    for (i = 0; preproc_keywords[i]; i++) {
        if (strcmp(keyword_p, preproc_keywords[i]) == 0) {
            return (preproc_keyword_e) i;
        }
    }

    return PREPROC_ERROR;
}

/*
================
PreprocFile::parse_me

Copies the text, without its comments. Returns how long the copy is, or 0 if there is no room for it.
================
*/
ulong PreprocFile::parse_me(char *input_buffer_p, ulong input_buffer_size, char *output_buffer_p, ulong output_buffer_size)
{
    char keyword[32];    // never used

    if (!init(input_buffer_p, input_buffer_size, PARSE_COMMENTS)) {
        return 0;
    }

    m_output_buffer_p = m_current_output_buffer_p = output_buffer_p;
    m_max_output_buffer_size = output_buffer_size;
    m_current_output_buffer_size = 0;

    while (!is_eof()) {
        if (output_overfloat()) {
            return 0;
        }

        char c = get_next_char();    // our name

        *m_current_output_buffer_p++ = c;
        m_current_output_buffer_size++;
    }

    return m_current_output_buffer_size;
}

/*
================
PreprocFile::parse_define

Reads what stands behind #define. A name with a bracket gets a text for a test. Returns 0 if something is missing. Never called.
BUG: strlen(name - 1) for strlen(name) - 1: it begins to count in front of the name. And the first printf shows a literal that nobody has read.
================
*/
lbool PreprocFile::parse_define(preproc_keyword_e token)
{
    char name[32];
    char literal[32];
    lbool has_args;

    skip_white_spaces();

    if (!get_next_word(name)) {
        return 0;
    }

    skip_white_spaces();

    has_args = name[strlen(name - 1)] == '(';

    if (has_args) {
        name[strlen(name - 1)] = 0;
    } else {
        if (get_current_char() == '(') {
            has_args = 1;
        }
    }

    if (has_args) {
        printf("#define %s()\t%s\n", name, literal);

        if (!define_table[number_of_defines].init(name, "temp( %1 , %2 , %3 , %4", 4)) {
            return 0;
        }
    } else {
        if (!get_next_word(literal)) {
            return 0;
        }

        printf("#define %s\t%s\n", name, literal);

        define_table[number_of_defines].init(name, literal, 0);
    }

    return 1;
}
