// Text.cpp -- the texts of the game in the chosen language: reads them from a table of comma separated values and finds them by name

#include "types.h"
#include "functions.h"
#include "globals.h"
#include "library.h"
#include "FileMgr.h"
#include "logging.h"

TextContainer game_text;
TextContainer mc_text;

/*
================
load_all_game_text

Loads the main game and memory card text tables for the active language.
================
*/
void load_all_game_text()
{
    char filename[256];

    sprintf(filename, "%s%sText.CSV", "TEXT\\", language_dir);
    game_text.load(filename, 4);

    sprintf(filename, "%s%sMCText.CSV", "TEXT\\", language_dir);
    mc_text.load(filename, 4);
}

/*
================
TextContainer::skip_ws

Advances the parse cursor past spaces, tabs and line breaks, optionally stopping at a carriage return.
================
*/
void TextContainer::skip_ws(lbool leave_cr)
{
    char cr;
    char c;

    cr = '\r';
    if (!leave_cr) {
        cr = -1;
    }
    while ((c = *m_pos_p)) {
        if (c == cr) {
            break;
        }
        if (c == ' ' || c == '\n' || c == '\r' || c == '\t') {
            m_pos_p++;
        } else {
            break;
        }
    }
}

/*
================
TextContainer::clear_if_just_ws

Clears the string and returns 1 if it is empty; otherwise leaves it unchanged and returns 0.
================
*/
lbool TextContainer::clear_if_just_ws(char *string_p)
{
    int len = strlen(string_p);                 // our name

    if (len > 0) {
        return 0;
    }
    *string_p = '\0';
    return 1;
}

/*
================
TextContainer::get_column

Extracts the next comma-separated column in place and stores its pointer in result_pp (or NULL when empty).
Returns 1 if the column ends the line.
================
*/
lbool TextContainer::get_column(char **result_pp, lbool is_id, lbool is_last_column)
{
    lbool in_quotes;
    lbool found_end;
    lbool found_cr;
    char *ret_p;

    if (is_id) {
        while (*m_pos_p) {
            if (strncmp(m_pos_p, "TEXT_ID_", 8) == 0) {
                break;
            }
            m_pos_p++;
        }
    }

    in_quotes = 0;
    found_end = 0;
    found_cr = 0;
    ret_p = m_pos_p;

    if (is_last_column && ret_p[-1] == '\0') {
        if (*ret_p == '\r' || *ret_p == '\n') {
            ret_p--;
            found_cr = 1;
            found_end = 1;
        }
    }

    while (*m_pos_p && !found_end) {
        switch (*m_pos_p) {
        case '\0':
            found_end = 1;
            break;

        case '"':
            in_quotes ^= 1;
            break;

        case ',':
            if (!in_quotes) {
                if (m_pos_p[1] != ',') {
                    *m_pos_p++ = '\0';
                    found_end = 1;
                }
            }
            break;

        case '\r':
            *m_pos_p++ = '\0';
            found_end = 1;
            found_cr = 1;
            break;
        }

        if (!found_end) {
            m_pos_p++;
        }
    }

    if (*ret_p == '"') {
        ret_p++;
    }

    if (ret_p[strlen(ret_p) - 1] == '"') {
        ret_p[strlen(ret_p) - 1] = '\0';
    }

    clear_if_just_ws(ret_p);

    if (*ret_p) {
        *result_pp = ret_p;
    } else {
        *result_pp = NULL;
    }

    return found_cr;
}

/*
================
TextContainer::grab_line

Reads the next text entry's ID and localised string from the CSV buffer.
Returns 1 when a pair was found, or 0 at the end or on an incomplete line.
================
*/
int TextContainer::grab_line(char **id_pp, char **text_pp)
{
    char *shared_p;
    char *xbox_p;

    *id_pp = *text_pp = NULL;

    skip_ws(0);

    if (!*m_pos_p) {
        return 0;
    }

    if (get_column(id_pp, 1, 0)) {
        return 0;
    }

    get_column(&shared_p, 0, 0);
    get_column(&xbox_p, 0, 1);

    if (!shared_p) {
        return 0;
    }

    if (m_target == 4) {
        *text_pp = shared_p;
    } else {
        if (!xbox_p) {
            *text_pp = shared_p;
        } else {
            *text_pp = xbox_p;
        }
    }
    return 1;
}

/*
================
TextContainer::load

Reads a whole table of texts. target chooses the column: 4 takes the texts that all consoles share. 0 when the file or the
memory for it is missing.
BUG: the text's memory goes into a local with the name of the member, so destroy frees a pointer that was never set
================
*/
lbool TextContainer::load(char *filename_p, int target)
{
    int handle;
    int size;
    char *m_mem_p;
    char *ids[1024];
    char *text[1024];
    char *id_p;
    char *text_p;

    m_target = target;
    handle = file_mgr.open_file(filename_p, FM_READ_ONLY);
    if (handle < 0) {
        return 0;
    }

    size = file_mgr.get_file_size(handle);
    m_mem_p = (char *) dbg_malloc(0, size + 1, 302, __FILE__, "GameText#1");
    if (!m_mem_p) {
        file_mgr.close_file(handle);
        return 0;
    }
    file_mgr.read_file(handle, m_mem_p, size);
    m_mem_p[size] = '\0';
    file_mgr.close_file(handle);

    memset(ids, 0, sizeof(ids));
    memset(text, 0, sizeof(text));
    m_num_text_ids = 0;
    m_pos_p = m_mem_p;
    while (grab_line(&id_p, &text_p)) {
        if (strncmp(id_p, "TEXT_ID_", 8) != 0) {
            SHUT_DOWN("Error Parsing Text Database", 347);
        }
        ids[m_num_text_ids] = id_p;
        text[m_num_text_ids] = text_p;
        m_num_text_ids++;
    }

    m_text_ids_pp = (char **) dbg_malloc(0, m_num_text_ids * sizeof(char *), 355, __FILE__, "GameText#2");
    if (!m_text_ids_pp) {
        m_num_text_ids = 0;
        dbg_free(m_mem_p);
        return 0;
    }
    memcpy(m_text_ids_pp, ids, m_num_text_ids * sizeof(char *));
    m_text_items_pp = (char **) dbg_malloc(0, m_num_text_ids * sizeof(char *), 364, __FILE__, "GameText#3");
    if (!m_text_items_pp) {
        m_num_text_ids = 0;
        dbg_free(m_mem_p);
        dbg_free(m_text_ids_pp);
        return 0;
    }
    memcpy(m_text_items_pp, text, m_num_text_ids * sizeof(char *));
    // BUG: no result
}

/*
================
TextContainer::get

Looks up the text for id_p, returning "<MISSING>" when no entry matches.
================
*/
char *TextContainer::get(char *id_p)
{
    for (int i = 0; i < m_num_text_ids; i++) {
        if (strcmp(m_text_ids_pp[i], id_p) == 0) {
            return m_text_items_pp[i];
        }
    }

    return "<MISSING>";
}

/*
================
TextContainer::destroy

Frees the loaded CSV buffer and lookup tables.
================
*/
void TextContainer::destroy()
{
    dbg_free(m_mem_p);
    dbg_free(m_text_ids_pp);
    dbg_free(m_text_items_pp);
}
