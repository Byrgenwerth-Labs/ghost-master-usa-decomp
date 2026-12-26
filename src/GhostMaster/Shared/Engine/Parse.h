// Parse.h -- reads a text file word by word
#ifndef PARSE_H
#define PARSE_H

#include "types.h"

// For m_flags
#define PARSE_COMMENTS 0x1    // our name: text behind // counts as a comment
#define PARSE_IN_QUOTES 0x2    // our name: the last character that was read stands between two quotes

inline int BaseParser::get_line_number()
{
    return m_line_number;
}

inline char *BaseParser::get_base_memory()
{
    return m_source_file_p;
}

inline void BaseParser::set_flag(ulong flags)
{
    m_flags |= flags;
}

inline void BaseParser::clear_flag(ulong flags)
{
    m_flags &= ~flags;
}

inline bool BaseParser::test_flag(ulong flags)
{
    return m_flags & flags;
}

inline void BaseParser::reset_source_pointer()
{
    m_current_source_p = m_source_file_p;
    m_line_number = 1;
}

inline bool BaseParser::is_white_space(char c)
{
    return c == '\t' || c == '\r' || c == '\n' || c == ' ';
}

inline bool BaseParser::is_eof()
{
    return m_current_source_p - m_source_file_p >= m_file_size;
}

inline void BaseParser::set_error(parse_error_e error)
{
    m_last_error = error;
}

inline int BaseParser::increment_line_number()
{
    return m_line_number++;
}

#endif
