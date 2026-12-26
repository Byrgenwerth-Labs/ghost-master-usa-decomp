// Font.cpp -- texts on the screen. A font is a texture with all its letters, and their places are found by looking for the gaps between them

#include "types.h"
#include "functions.h"
#include "globals.h"
#include "library.h"
#include "names.h"
#include "RenderMgr.h"
#include "vif1.h"
#include "DisplayMgr.h"
#include "BaseDisplayMgr.h"
#include "TextureMgr.h"
#include "Font.h"
#include "logging.h"

// Copies 128 bits, as sceVu0CopyVector in Sony's library does

Font *big_font_p = NULL;
font_rect_s Font::m_window_save_area;

/*
================
Font::~Font
================
*/
Font::~Font()
{
}

/*
================
Font::Font

Loads the texture of the font a second time from its file, as a picture of 256 x 256 pixels, and looks there for the letters. They stand in rows
of the same height, and the next one begins behind an empty column. get_char_info, if there's one, says for each letter how much space it wants
================
*/
Font::Font(char *name_p, int line_height, void (*get_char_info)(int, float *))
{
    char filename[64];
    ulong *mem1_p;
    ulong *mem2_p;
    int i;
    int scan_x;
    int scan_y;

    memset(this, 0, sizeof(Font));

    set_scale(1.0f, 1.0f);
    m_window_save_area.tl_x = 32.0f;
    m_window_save_area.tl_y = 32.0f;
    m_window_save_area.width = 576.0f;
    m_window_save_area.height = 416.0f;

    m_window_default.tl_x = m_window_default.tl_y = 0.0f;
    m_window_default.width = 640.0f;
    m_window_default.height = 480.0f;

    m_window_default.clip(m_window_save_area);

    reset_window();
    reset_pos();
    set_tab(0.0f);

    strcpy(m_name, name_p);
    strupr(m_name);

    m_record_rect = 0;
    memset(&m_recorded_rect, 0, sizeof(font_rect_s));

    m_line_height = line_height;
    set_space_size(6.0f);
    m_num_chars_added = 0;
    m_format_mode = FONT_FORMAT_LEFT;
    m_alpha_top_modifier = m_alpha_bottom_modifier = 1.0f;

    sprintf(filename, "Fonts\\%s.tga", m_name);
    m_tex_id = texture_mgr.load_texture(filename, 0, true, NULL);

    m_texture_width = texture_mgr.get_texture_width(m_tex_id);
    m_texture_height = texture_mgr.get_texture_height(m_tex_id);
    m_u_texel_size = 1.0f / m_texture_width;
    m_v_texel_size = 1.0f / m_texture_height;

    for (i = 0; i < 256; i++) {
        m_font_info[i].uv1.float32[0] = i;
        m_font_info[i].uv1.float32[1] = 0.0f;
        m_font_info[i].uv2.float32[0] = 1.0f;
        m_font_info[i].uv2.float32[1] = m_line_height - 1;
    }

    unsigned char tga_header[18];
    FILE *file_p;
    char new_filename[64];

    mem1_p = (ulong *) dbg_malloc(0, 256 * 256 * 4, 197, __FILE__, NULL);
    if (!mem1_p) {
        return;
    }

    strcpy(new_filename, filename);
    strupr(new_filename);

    file_p = fopen(new_filename, "rb");
    if (!file_p) {
        dbg_free(mem1_p);
        return;
    }

    fread(tga_header, sizeof(tga_header), 1, file_p);
    if (!fread(mem1_p, 256 * 256 * 4, 1, file_p)) {
        dbg_free(mem1_p);
        fclose(file_p);
        return;
    } else {
        fclose(file_p);

        scan_x = 0;
        scan_y = 0;

        // the file has its lowest row first
        for (i = 0; i < 256; i++) {
            float x_spacing = 1.0f;

            if (get_char_info) {
                get_char_info(i, &x_spacing);
            }

            mem2_p = &mem1_p[scan_x + (255 - scan_y) * 256];

            while (!scan_column(mem2_p)) {
                scan_x++;
                mem2_p++;
                if (scan_x >= 256) {
                    scan_x = 0;
                    scan_y += m_line_height;
                    mem2_p = &mem1_p[(255 - scan_y) * 256];
                    if (scan_y > 255 - m_line_height) {
                        break;
                    }
                }
            }

            if (scan_y > 255 - m_line_height) {
                break;
            }

            m_font_info[i].uv1.float32[0] = scan_x - x_spacing;
            m_font_info[i].uv1.float32[1] = scan_y;

            while (scan_column(mem2_p)) {
                mem2_p++;
                scan_x++;
            }

            m_font_info[i].uv2.float32[0] = scan_x - m_font_info[i].uv1.float32[0] + x_spacing;
            m_font_info[i].uv2.float32[1] = m_line_height;
        }

        dbg_free(mem1_p);
    }

    m_line_offset = 0;

    // up to here uv2 is the size in pixels. Now both become coordinates of the texture, from the middle of the first pixel on
    for (i = 0; i < 256; i++) {
        float u1;
        float v1;
        float u2;
        float v2;

        m_font_info[i].x_size = m_font_info[i].uv2.float32[0];
        m_font_info[i].y_size = m_font_info[i].uv2.float32[1];

        u1 = m_font_info[i].uv1.float32[0];
        v1 = m_font_info[i].uv1.float32[1];
        u2 = u1 + m_font_info[i].x_size;
        v2 = v1 + m_font_info[i].y_size;

        u1 = u1 / m_texture_width + m_u_texel_size * 0.5f;
        v1 = v1 / m_texture_height + m_v_texel_size * 0.5f;
        u2 = u2 / m_texture_width - m_u_texel_size;
        v2 = v2 / m_texture_height - m_v_texel_size;

        m_font_info[i].uv1.float32[0] = u1;
        m_font_info[i].uv1.float32[1] = v1;
        m_font_info[i].uv1.float32[2] = 1.0f;
        m_font_info[i].uv1.float32[3] = 0.0f;

        m_font_info[i].uv2.float32[0] = u2;
        m_font_info[i].uv2.float32[1] = v2;
        m_font_info[i].uv2.float32[2] = 1.0f;
        m_font_info[i].uv2.float32[3] = 0.0f;

        if (m_line_offset < m_font_info[i].y_size) {
            m_line_offset = m_font_info[i].y_size;
        }
    }
}

/*
================
Font::get_font_info

The place and the size of a letter, NULL if the font doesn't have it. A scaled one is only valid until the next call
================
*/
font_info_s *Font::get_font_info(int chr)
{
    chr -= '!';
    if (chr < 0) {
        return NULL;
    }
    if (chr >= 256) {
        return NULL;
    }

    if (m_scale_x != 1.0f || m_scale_y != 1.0f) {
        static font_info_s info;

        info = m_font_info[chr];
        info.x_size *= m_scale_x;
        info.y_size *= m_scale_y;
        return &info;
    }

    return &m_font_info[chr];
}

/*
================
Font::get_text_width

Also counts the letters, without the spaces
================
*/
float Font::get_text_width(char *text_p, int &printable_chars)
{
    float width;
    ubyte *c_p;
    ulong chr;

    printable_chars = 0;
    width = 0.0f;
    c_p = (ubyte *) text_p;

    while ((chr = *c_p++) != 0) {
        if (chr == ' ') {
            width += get_space_size();
        } else {
            font_info_s *info_p = get_font_info(chr);

            if (info_p) {
                width += info_p->x_size;
                printable_chars++;
            }
        }
    }

    return width;
}

/*
================
Font::get_text_size
================
*/
void Font::get_text_size(const char *text_p, float *out_width_p, float *out_height_p)
{
    int printable_chars;

    *out_width_p = get_text_width((char *) text_p, printable_chars);
    *out_height_p = get_line_offset();
}

/*
================
Font::scan_column

Is there anything of a letter in this column of the picture? Goes up from its lowest pixel and looks at the alpha
================
*/
ulong Font::scan_column(ulong *SrcPtr)
{
    ulong result = 0;

    for (int i = 0; i < m_line_height - 1; i++) {
        result |= *SrcPtr;
        SrcPtr -= 256;
    }

    return result & 0xF0000000;
}

/*
================
Font::set_window
================
*/
void Font::set_window(float tl_x, float tl_y, float width, float height)
{
    m_window.tl_x = tl_x;
    m_window.tl_y = tl_y;
    m_window.width = width;
    m_window.height = height;
    m_window.clip(m_window_save_area);
}

/*
================
font_rect_t::clip

Does nothing on the PS2
================
*/
void font_rect_t::clip(font_rect_t &max_area)
{
}

/*
================
Font::reset_window
================
*/
void Font::reset_window()
{
    m_window_default.clip(m_window_save_area);
    m_window = m_window_default;
}

/*
================
Font::set_colour

In textures and here the graphics chip counts 128 as full, so each part is halved
================
*/
void Font::set_colour(ulong colour)
{
    m_colour = (colour & 0xFEFEFEFE) >> 1;
}

/*
================
Font::set_colour_default
================
*/
void Font::set_colour_default(ulong colour)
{
    m_colour_default = (colour & 0xFEFEFEFE) >> 1;
}

/*
================
Font::FitInBox

Does the text fit into the window, if its lines are broken between words? Writes nothing
================
*/
bool Font::FitInBox(char *text_p)
{
    char line[1024];
    char *in_p = text_p;

    while (*in_p != 0) {
        int size;
        int printable_chars;
        lbool fits_on_line;

        if (m_pos.y + get_line_offset() > m_window.height) {
            reset_pos();
            return false;
        }

        strcpy(line, in_p);
        size = strlen(line);
        fits_on_line = 1;

        while (get_text_width(line, printable_chars) >= m_pos.x + m_window.width) {
            fits_on_line = 0;
            size--;
            while (size && line[size] != ' ') {
                size--;
            }
            line[size] = 0;
        }

        for (int return_check = 0; return_check < size; return_check++) {
            if (line[return_check] == '\n') {
                size = return_check + 1;
                fits_on_line = 0;
                break;
            }
        }

        in_p += size;
        if (!fits_on_line) {
            cr_lf();
        }

        if (*in_p == ' ') {
            in_p++;
        }
    }

    reset_pos();
    return true;
}

/*
================
Font::print
================
*/
char *Font::print(char *text_p, ...)
{
    char outstr[2048];
    va_list args;    // our name

    va_start(args, text_p);
    vsprintf(outstr, text_p, args);
    va_end(args);

    return print_fast(outstr);
}

/*
================
Font::print_fast

Writes a text without a format, broken into lines that fit into the window. Always returns NULL
================
*/
char *Font::print_fast(char *text_p)
{
    char line[1024];
    char *in_p = text_p;

    draw_begin();

    while (*in_p) {
        float width;
        int size;
        int real_size;
        int printable_chars;
        lbool fits_on_line;

        strcpy(line, in_p);
        size = strlen(line);
        fits_on_line = 1;
        real_size = size;

        while ((width = get_text_width(line, printable_chars)) >= m_pos.x + m_window.width) {
            if (width == 0.0f) {
                break;
            }

            size--;
            fits_on_line = 0;
            while (size && line[size] != ' ') {
                size--;
            }

            if (size) {
                line[size] = 0;
            } else {
                // a single word is too long: it goes over the edge
                strcpy(line, in_p);
                size = real_size;
                break;
            }
        }

        for (int return_check = 0; return_check < size; return_check++) {
            if (line[return_check] == '\n') {
                line[return_check] = 0;
                size = return_check + 1;
                fits_on_line = 0;
                width = get_text_width(line, printable_chars);
                break;
            }
        }

        add_line(line, width, printable_chars);

        in_p += size;
        if (!fits_on_line) {
            cr_lf();
        }

        if (*in_p == ' ') {
            in_p++;
        }
    }

    draw_end();
    return NULL;
}

/*
================
Font::record_rect

From here on print_fast notes the rectangle of what it writes
================
*/
void Font::record_rect()
{
    m_record_rect = 1;
}

/*
================
Font::record_rect

That rectangle. Returns 0 if nothing was written since
================
*/
lbool Font::record_rect(font_rect_s &output_rect)
{
    output_rect = m_recorded_rect;
    return m_record_rect == 2;
}

static gif_tag_s gif_tag = { 2, 1, 0, 0, 1, 86, 0, 2, 2, 5, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 };

/*
================
Font::add_line

Adds two corners for each letter to the packets for the graphics chip: place in the texture, place on the screen
================
*/
void Font::add_line(char *text_in_p, float pixel_width, int printable_chars)
{
    ubyte *text_p = (ubyte *) text_in_p;
    float format_offset;
    QWdata *data_p;

    switch (m_format_mode) {
    case FONT_FORMAT_LEFT:
        format_offset = 0.0f;
        break;
    case FONT_FORMAT_RIGHT:
        format_offset = m_window.width - pixel_width - m_pos.x;
        break;
    case FONT_FORMAT_CENTRE:
        format_offset = (m_window.width - pixel_width) * 0.5f - m_pos.x;
        break;
    }

    Vif1_packet &vif = render_mgr.get_vif1_dma();    // our name

    vif.add_nop(3);
    vif.add_data(0x51000000 | 1 | printable_chars * 4);    // DIRECTHL

    gif_tag.nloop = printable_chars * 2;
    vif.add_qword_data(&gif_tag);
    data_p = (QWdata *) vif.skip_qwords(printable_chars * 4);

    while (*text_p) {
        ulong chr;
        font_info_s *info_p;
        float x1;
        float y1;
        float x2;
        float y2;

        chr = *text_p++;

        if (chr == '\n') {
            cr_lf();
            continue;
        }

        if (chr == ' ') {
            m_pos.x += get_space_size();
            continue;
        }

        info_p = get_font_info(chr);
        if (!info_p) {
            continue;
        }

        x1 = m_window.tl_x + m_pos.x + format_offset;
        y1 = m_window.tl_y + m_pos.y;
        x2 = x1 + info_p->x_size;
        y2 = y1 + info_p->y_size;

        if (m_record_rect) {
            if (m_record_rect == 1) {
                m_recorded_rect.tl_x = x1;
                m_recorded_rect.tl_y = y1;
                m_record_rect = 2;
            }
            m_recorded_rect.width = x2 - m_recorded_rect.tl_x;
            m_recorded_rect.height = y2 - m_recorded_rect.tl_y;
        }

        COPY_QWORD(data_p, &info_p->uv1);
        data_p++;
        ((int *) data_p)[0] = ((int) (x1 * display_mgr.get_scale_x()) + (2048 - (display_mgr.get_width() >> 1))) << 4;
        ((int *) data_p)[1] = ((int) (y1 * display_mgr.get_scale_y()) + (2048 - (display_mgr.get_height() >> 1))) << 4;
        ((int *) data_p)[2] = -655;
        ((int *) data_p)[3] = 0x10000;
        data_p++;

        COPY_QWORD(data_p, &info_p->uv2);
        data_p++;
        ((int *) data_p)[0] = ((int) (x2 * display_mgr.get_scale_x()) + (2048 - (display_mgr.get_width() >> 1))) << 4;
        ((int *) data_p)[1] = ((int) (y2 * display_mgr.get_scale_y()) + (2048 - (display_mgr.get_height() >> 1))) << 4;
        ((int *) data_p)[2] = -655;
        ((int *) data_p)[3] = 0x10000;
        data_p++;

        m_pos.x += info_p->x_size;
        m_num_chars_added++;
    }
}

/*
================
Font::draw_begin

Sets the registers of the graphics chip for texts
================
*/
void Font::draw_begin()
{
    m_num_chars_added = 0;

    Vif1_packet &vif = render_mgr.get_vif1_dma();    // our name

    vif.start_tag(1, 0, NULL);
    vif.start_direct();
    vif.add_direct_reg(SCE_GS_TEXFLUSH, 0);
    if (m_alpha_top_modifier == 1.0f && m_alpha_bottom_modifier == 1.0f) {
        vif.add_direct_reg(SCE_GS_RGBAQ, (u_long) (m_colour & 0xFF) | (u_long) (m_colour >> 8 & 0xFF) << 8 | (u_long) (m_colour >> 16 & 0xFF) << 16
                | (u_long) (m_colour >> 24 & 0xFF) << 24 | (u_long) 0x3F800000 << 32);
    } else {
        // the whole text gets the product of both: the edges can't be set by themselves here
        const ulong alpha = (ulong) ((float) (m_colour >> 24) * m_alpha_top_modifier * m_alpha_bottom_modifier);    // our name
        vif.add_direct_reg(SCE_GS_RGBAQ, (u_long) (m_colour & 0xFF) | (u_long) (m_colour >> 8 & 0xFF) << 8 | (u_long) (m_colour >> 16 & 0xFF) << 16
                | (u_long) alpha << 24 | (u_long) 0x3F800000 << 32);
    }

    vif.add_direct_reg(SCE_GS_TEX0_1, texture_mgr.get_tex0_registers(get_tex_id()));
    vif.add_direct_reg(SCE_GS_TEX1_1, texture_mgr.get_tex1_registers(get_tex_id()));
    vif.add_direct_reg(SCE_GS_CLAMP_1, 1 | 1 << 2);
    vif.add_direct_reg(SCE_GS_TEST_1, 1 | 7 << 1 | 1 << 16 | SCE_GS_DEPTH_GEQUAL << 17);
    vif.end_direct();

    render_mgr.add_blend_mode_to_dma_chain(BLEND_MODE_ALPHA, (long) get_tex_id());
}

/*
================
Font::draw_end
================
*/
void Font::draw_end()
{
    render_mgr.get_vif1_dma().end_tag();
    m_num_chars_added = 0;
}
