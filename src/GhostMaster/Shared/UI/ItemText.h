// ItemText.h -- texts of the menus
#ifndef ITEMTEXT_H
#define ITEMTEXT_H

#include "types.h"

inline RawText::RawText(const char *text_p)
{
    m_text_p = (char *) text_p;
}

inline RawText::RawText(const RawText &text)
{
    m_text_p = *text;
}

inline RawText::~RawText()
{
}

inline char *RawText::get() const
{
    return m_text_p;
}

inline void RawText::set_raw(const char *text_p)
{
    m_text_p = (char *) text_p;
}

inline void RawText::set(const RawText &text)
{
    set_raw(text.get());
}

inline char *RawText::operator*() const
{
    return get();
}

inline bool RawText::is_null() const
{
    return !get();
}

inline bool RawText::is_empty() const
{
    return is_null() || !*get();
}

inline Text::Text(const char *text_p) : RawText(NULL)
{
    set(text_p);
}

// The text itself, not a name to look up
inline Text::Text(const RawText &text) : RawText(text)
{
}

inline Text::~Text()
{
}

// Looks the text up by its name
inline void Text::set(const char *text_id_p)
{
    set_raw(text_id_p ? game_text.get((char *) text_id_p) : NULL);
}

inline void Text::set(const Text &text)
{
    RawText::set(text);
}

inline void Text::operator=(const Text &text)
{
    set(text);
}

#endif
