// Label.cpp -- a line of text in a menu, with a shadow

#include "types.h"
#include "functions.h"
#include "globals.h"
#include "library.h"
#include "names.h"
#include "MiniFindpath.h"
#include "Animator.h"
#include "ItemColour.h"
#include "List.h"
#include "Font.h"
#include "ItemText.h"
#include "Item.h"
#include "Label.h"
#include "Vector.h"

/*
================
Label::Label

One without a text
================
*/
Label::Label(LayoutMgr *layout_mgr_p) : Item(layout_mgr_p), m_text(NULL)
{
    init(-1, Text(""));
}

/*
================
Label::Label
================
*/
Label::Label(const Text &text, LayoutMgr *layout_mgr_p) : Item(layout_mgr_p), m_text(NULL)
{
    init(-1, text);
}

/*
================
Label::Label
================
*/
Label::Label(int id, const Text &text, LayoutMgr *layout_mgr_p) : Item(layout_mgr_p), m_text(NULL)
{
    init(id, text);
}

/*
================
Label::~Label
================
*/
Label::~Label()
{
}

/*
================
Label::init
================
*/
void Label::init(int id, const Text &text)
{
    Item::init(id);
    set_text(text);
}

/*
================
Label::add

Puts another label into this one and returns it
================
*/
Label *Label::add(int id, const Text &text)
{
    Label *label_p = new Label(id, text, NULL);

    add(label_p);
    return label_p;
}

/*
================
Label::add

Adds a label for each name of the table, with ids that go up from first_id. An empty name ends the table
================
*/
void Label::add(int first_id, char **text_pp)
{
    while (**text_pp) {
        add(first_id++, Text(*text_pp++));
    }
}

/*
================
Label::set_text

The label becomes as large as the text. An empty one gets the size 0
================
*/
void Label::set_text(const Text &text)
{
    m_text = text;

    Vec3 size(0.0f, 0.0f, 0.0f);

    if (!m_text.is_empty()) {
        big_font_p->set_scale(1.0f, 1.0f);
        big_font_p->get_text_size(m_text.get(), &size.x, &size.y);
        big_font_p->reset_scale();
    }
    set_flag(ITEM_REALIGN);
    set_area_size(size);
}

/*
================
Label::process
================
*/
bool Label::process()
{
    if (!Item::process()) {
        return false;
    }
    return post_process();
}

/*
================
Label::display

Writes the text twice: in black, one pixel further to the right and down, and then in the label's colour
================
*/
bool Label::display()
{
    if (!Item::display()) {
        return false;
    }
    if (m_text.is_empty()) {
        return true;
    }

    ItemColour colour = get_colour();

    {                                                   // the shadow
        ItemColour outline_colour(0);

        outline_colour.set_alpha(colour.get_alpha());

        big_font_p->set_window(get_client_pos().x + get_pos().x + 1.0f, get_client_pos().y + get_pos().y + 1.0f,
                get_size().x + 1.0f, get_size().y);
        big_font_p->set_pos(0.0f, 0.0f);
        big_font_p->set_scale(get_scale().x, get_scale().y);
        big_font_p->set_colour(outline_colour.get_argb());
        big_font_p->print(m_text.get());
    }

    big_font_p->set_window(get_client_pos().x + get_pos().x, get_client_pos().y + get_pos().y, get_size().x + 1.0f, get_size().y);
    big_font_p->set_pos(0.0f, 0.0f);
    big_font_p->set_scale(get_scale().x, get_scale().y);
    big_font_p->set_colour(colour.get_argb());
    big_font_p->print(m_text.get());

    big_font_p->reset_pos();
    big_font_p->reset_mode();
    big_font_p->reset_scale();
    return true;
}
