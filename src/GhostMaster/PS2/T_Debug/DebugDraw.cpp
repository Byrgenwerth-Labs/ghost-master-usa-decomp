// DebugDraw.cpp -- draws lines, shapes, texts and sprites, on the screen or in the world: for the programmers first, but the game uses many of them

#include "types.h"
#include "functions.h"
#include "globals.h"
#include "library.h"
#include "names.h"
#include "RenderMgr.h"
#include "vif1.h"
#include "TextureMgr.h"
#include "DisplayMgr.h"
#include "BaseDisplayMgr.h"
#include "Vector.h"
#include "Matrix.h"
#include "CameraMgr.h"
#include "BaseTextureMgr.h"
#include "AppTimer.h"
#include "List.h"
#include "MiniFindpath.h"
#include "Font.h"

const u_int DBG_BLACK = 0x80000000;
const u_int DBG_RED = 0x800000FF;
const u_int DBG_GREEN = 0x8000FF00;
const u_int DBG_BLUE = 0x80FF0000;
const u_int DBG_YELLOW = 0x8000FFFF;
const u_int DBG_PURPLE = 0x80FF00FF;
const u_int DBG_CYAN = 0x80FFFF00;
const u_int DBG_WHITE = 0x80FFFFFF;
const u_int DBG_ORANGE = 0x800080FF;
lbool dbg_text_ps = 1;
float dbg_text_fixed_spacing_offset = 10.0f;
int number_of_world_space_lines = 0;
int number_of_persistent_world_space_lines = 0;
float text_pong = 16384.0f;
u_int *last_unpack_p = NULL;
gif_tag_s *last_gif_tag_p = NULL;
u_int *num_verts_p = NULL;
static int world_space_line_buffer_phase = 0;
static u_int *world_space_line_buffer_p = NULL;
int text_colour = 7;
static gif_tag_s packed_ad_gif_tag = { 1, 0, 0, 0, 0, 0, 0, 1, 14, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 };
static u_int dbg_text_colour = 0x80808080;
static u_int *world_space_line_buffers[2];
static float dbg_text_size;
float dbg_text_x;
static float dbg_text_y;
static float dbg_text_z;
static float dbg_text_tab_x;
static float dbg_text_line_space;

Vif1_packet draw_line_vif;
persist_line_s persist_lines[50];

/*
================
dbg_init_text

Creates the main font and resets the debug text settings
================
*/
void dbg_init_text()
{
    global_new_name_p = "Main_Font";
    big_font_p = new Font("Main_Font", 18, NULL);
    global_new_name_p = NULL;

    dbg_text_reset();
}

/*
================
dbg_text_set_proportional_spacing
================
*/
void dbg_text_set_proportional_spacing(lbool on_off)
{
    dbg_text_ps = on_off;
}

/*
================
dbg_text_set_fixed_spacing_offset
================
*/
void dbg_text_set_fixed_spacing_offset(float offset)
{
    dbg_text_fixed_spacing_offset = offset;
}

/*
================
dbg_text_set_size
================
*/
void dbg_text_set_size(float new_size)
{
    dbg_text_size = new_size;
}

/*
================
dbg_text_set_colour

Halves red, green and blue: for the graphics chip 0x80 is the full colour
================
*/
void dbg_text_set_colour(u_int new_colour)
{
    new_colour = ((new_colour & 0x00FEFEFE) >> 1) | (new_colour & 0xFF000000);
    dbg_text_colour = new_colour;
}

/*
================
dbg_text_set_pos
================
*/
void dbg_text_set_pos(float x, float y, float z)
{
    dbg_text_x = x;
    dbg_text_y = y;
    dbg_text_z = z;
}

/*
================
dbg_text_set_tab_pos

The text goes on there, and a new line begins there
================
*/
void dbg_text_set_tab_pos(float x)
{
    dbg_text_tab_x = x;
    dbg_text_x = x;
}

/*
================
dbg_text_set_y
================
*/
void dbg_text_set_y(float y)
{
    dbg_text_y = y;
}

/*
================
dbg_text_get_y
================
*/
float dbg_text_get_y()
{
    return dbg_text_y;
}

/*
================
dbg_text_get_x
================
*/
float dbg_text_get_x()
{
    return dbg_text_x;
}

/*
================
dbg_text_set_tab_pos

The left edge that lines have if nobody asks for another
================
*/
void dbg_text_set_tab_pos()
{
    dbg_text_tab_x = dbg_text_x = 32.0f;
}

/*
================
dbg_text_set_line_space
================
*/
void dbg_text_set_line_space(float gap)
{
    dbg_text_line_space = gap;
}

/*
================
dbg_text_reset

Sets the debug text position, tab stop, size, colour and line spacing back to their defaults
================
*/
void dbg_text_reset()
{
    dbg_text_set_pos(64.0f, 32.0f, 0.004f);
    dbg_text_set_tab_pos();
    dbg_text_set_size(8.0f);
    dbg_text_set_colour(0x80808080);
    dbg_text_set_line_space(1.0f);
}

float dbg_drop_shad_xo = 0.0f;
float dbg_drop_shad_yo = 0.0f;

/*
================
dbg_text_set_drop_shadow
================
*/
void dbg_text_set_drop_shadow(float xo, float yo)
{
    dbg_drop_shad_xo = xo;
    dbg_drop_shad_yo = yo;
}

float text_scale = 0.7f;

/*
================
test_draw_text

Draws a string of debug text at the current screen position using the main font, advancing the cursor past newlines and spaces
================
*/
void test_draw_text(char *text_p)
{
    static gif_tag_s gif_tag = { 2, 1, 0, 0, 1, 86, 0, 2, 2, 5, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 };
    Font *font_p;
    QWdata *data_p;
    long length;
    long full_length;
    char chr;
    char *c_p;
    int z;
    float xo;

    if (!text_p || dbg_text_y * text_scale > 448.0f || (dbg_text_y + dbg_text_size) * text_scale < 0.0f) {
        dbg_text_y += dbg_text_size + dbg_text_line_space;
        dbg_text_x = dbg_text_tab_x;
        return;
    }

    font_p = big_font_p;
    if (!font_p) {
        return;
    }

    Vif1_packet &vif1 = render_mgr.get_vif1_dma();      // our name

    if (vif1.get_base_address()) {
        vif1.start_tag(1, 0, NULL);

        vif1.start_direct();
        vif1.add_direct_reg(SCE_GS_TEXFLUSH, 0);
        vif1.add_direct_reg(SCE_GS_RGBAQ,
                SCE_GS_SET_RGBAQ(dbg_text_colour & 0xFF, (dbg_text_colour >> 8) & 0xFF,
                        (dbg_text_colour >> 16) & 0xFF, (dbg_text_colour >> 24) & 0xFF, 0x3F800000));
        vif1.add_direct_reg(SCE_GS_TEX0_1, texture_mgr.get_tex0_registers(font_p->get_tex_id()));
        vif1.add_direct_reg(SCE_GS_TEX1_1, texture_mgr.get_tex1_registers(font_p->get_tex_id()));
        vif1.add_direct_reg(SCE_GS_CLAMP_1, 5);
        vif1.add_direct_reg(SCE_GS_TEST_1, 0x5000F);

        vif1.end_direct();

        render_mgr.add_blend_mode_to_dma_chain(BLEND_MODE_ALPHA, (long) font_p->get_tex_id());

        full_length = strlen(text_p);
        length = full_length;

        c_p = text_p;
        while ((chr = *c_p++)) {
            if (chr == '\n') {
                length--;
            } else {
                chr -= '!';
                if (chr < 0) {
                    length--;
                }
            }
        }

        vif1.add_nop(3);
        vif1.add_data(0x51000000 | (u_int) (length * 4 + 1));

        gif_tag.nloop = length * 2;
        vif1.add_qword_data(&gif_tag);
        data_p = (QWdata *) vif1.skip_qwords(length * 4);

        z = -(int) (dbg_text_z * 16384.0f);

        if (!dbg_text_ps) {
            xo = dbg_text_fixed_spacing_offset;
        }

        for (long i = 0; i < full_length; i++) {
            font_info_s *info_p;

            chr = *text_p++;
            if (chr == '\n') {
                dbg_text_y += font_p->get_line_offset() + dbg_text_line_space;
                dbg_text_x = dbg_text_tab_x;
                continue;
            }
            if (chr == ' ') {
                dbg_text_x += font_p->get_space_size();
                continue;
            }

            info_p = font_p->get_font_info(chr);
            if (!info_p) {
                continue;
            }

            if (dbg_text_ps) {
                xo = info_p->x_size;
            }

            COPY_QWORD(data_p, &info_p->uv1);
            data_p++;

            data_p->ui32[0] = ((int) (dbg_text_x * text_scale * display_mgr.get_scale_x())
                    + (2048 - (display_mgr.get_width() >> 1))) << 4;
            data_p->ui32[1] = ((int) (dbg_text_y * text_scale * display_mgr.get_scale_y())
                    + (2048 - (display_mgr.get_height() >> 1))) << 4;
            data_p->ui32[2] = z;
            data_p->ui32[3] = 0x10000;
            data_p++;

            COPY_QWORD(data_p, &info_p->uv2);
            data_p++;

            data_p->ui32[0] = ((int) ((dbg_text_x + info_p->x_size) * text_scale * display_mgr.get_scale_x())
                    + (2048 - (display_mgr.get_width() >> 1))) << 4;
            data_p->ui32[1] = ((int) ((dbg_text_y + info_p->y_size) * text_scale * display_mgr.get_scale_y())
                    + (2048 - (display_mgr.get_height() >> 1))) << 4;
            data_p->ui32[2] = z;
            data_p->ui32[3] = 0x10000;
            data_p++;

            dbg_text_x += xo;
        }

        vif1.end_tag();
    }
}

static float sprite_u_scale = 1.0f;
static float sprite_v_scale = 1.0f;

/*
================
draw_screen_space_sprite

Draws a textured screen-space sprite between corners v1 and v2 using explicit GS texture registers,
optionally clamping texture coordinates
================
*/
void draw_screen_space_sprite(u_long tex0, u_long tex1, Vec4 &v1, Vec4 &v2, u_int colour, lbool clamp)
{
    static gif_tag_s gif_tag = { 2, 1, 0, 0, 1, 22, 0, 2, 2, 5, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 };
    QWdata *data_p;
    int z;
    Vif1_packet &vif1 = render_mgr.get_vif1_dma();      // our name

    if (!vif1.get_base_address()) {
        return;
    }

    vif1.start_tag(1, 0, NULL);
    vif1.add_nop();
    vif1.add_data(0x51000007);

    packed_ad_gif_tag.eop = 0;
    packed_ad_gif_tag.nloop = 6;
    vif1.add_qword_data(&packed_ad_gif_tag);
    data_p = (QWdata *) vif1.skip_qwords(6);

    data_p->ui32[0] = colour;
    data_p->ul64[1] = SCE_GS_RGBAQ;
    data_p->float32[1] = 1.0f;
    data_p++;

    data_p->ul64[0] = 0;
    data_p->ul64[1] = SCE_GS_TEXFLUSH;
    data_p++;

    data_p->ul64[0] = tex0;
    data_p->ul64[1] = SCE_GS_TEX0_1;
    data_p++;

    data_p->ul64[0] = tex1;
    data_p->ul64[1] = SCE_GS_TEX1_1;
    data_p++;

    data_p->ul64[0] = 0x50FF8;
    data_p->ul64[1] = SCE_GS_TEST_1;
    data_p++;

    if (clamp) {
        data_p->ul64[0] = 5;
        data_p->ul64[1] = SCE_GS_CLAMP_1;
    } else {
        data_p->ul64[0] = 0;
        data_p->ul64[1] = SCE_GS_CLAMP_1;
    }

    packed_ad_gif_tag.nloop = 1;
    vif1.add_nop(3);
    vif1.add_data(0x51000005);
    vif1.add_qword_data(&gif_tag);
    data_p = (QWdata *) vif1.skip_qwords(4);

    z = -(int) (v1.z * 16384.0f);

    data_p->ui32[0] = 0;
    data_p->ui32[1] = 0;
    data_p->float32[2] = sprite_u_scale;
    data_p->ui32[3] = 0;
    data_p++;

    data_p->ui32[0] = ((int) (v1.x * display_mgr.get_scale_x()) + (2048 - (display_mgr.get_width() >> 1))) << 4;
    data_p->ui32[1] = ((int) (v1.y * display_mgr.get_scale_y()) + (2048 - (display_mgr.get_height() >> 1))) << 4;
    data_p->ui32[2] = z;
    data_p->ui32[3] = 0x10000;
    data_p++;

    data_p->float32[0] = sprite_u_scale;
    data_p->float32[1] = sprite_v_scale;
    data_p->float32[2] = sprite_u_scale;
    data_p->ui32[3] = 0;
    data_p++;

    data_p->ui32[0] = ((int) (v2.x * display_mgr.get_scale_x()) + (2048 - (display_mgr.get_width() >> 1))) << 4;
    data_p->ui32[1] = ((int) (v2.y * display_mgr.get_scale_y()) + (2048 - (display_mgr.get_height() >> 1))) << 4;
    data_p->ui32[2] = z;
    data_p->ui32[3] = 0x10000;

    vif1.end_tag();
}

/*
================
draw_world_space_matrix

Draws the red X, green Y and blue Z axes of matrix in world space for the given number of frames.
When is_sony is non-zero, transposes the rotation part before drawing
================
*/
void draw_world_space_matrix(lbool is_sony, Matrix &matrix, float axis_length, int persistance)
{
    Matrix temp = matrix;

    if (is_sony) {
        Vec3 t;

        temp.get_translation(t);
        temp.set_translation(Vec3(0.0f, 0.0f, 0.0f));
        temp.transpose();
        temp.set_translation(t);
    }

    Vec4 pos;
    Vec4 x_end;
    Vec4 y_end;
    Vec4 z_end;

    temp.get_x_axis((Vec3 &) x_end);
    temp.get_y_axis((Vec3 &) y_end);
    temp.get_z_axis((Vec3 &) z_end);
    temp.get_translation((Vec3 &) pos);

    x_end = pos + x_end * axis_length;
    y_end = pos + y_end * axis_length;
    z_end = pos + z_end * axis_length;

    draw_world_space_line(pos, x_end, DBG_RED, DBG_RED, persistance);
    draw_world_space_line(pos, y_end, DBG_GREEN, DBG_GREEN, persistance);
    draw_world_space_line(pos, z_end, DBG_BLUE, DBG_BLUE, persistance);
}

/*
================
draw_world_space_matrix

Draws the red X, green Y and blue Z axes of matrix in world space and optionally prints its 4x4 elements as debug text
================
*/
void draw_world_space_matrix(lbool is_sony, Matrix &matrix, lbool show_values, float axis_length)
{
    Matrix temp = matrix;

    if (is_sony) {
        Vec3 t;

        temp.get_translation(t);
        temp.set_translation(Vec3(0.0f, 0.0f, 0.0f));
        temp.transpose();
        temp.set_translation(t);
    }

    Vec4 pos;
    Vec4 x_end;
    Vec4 y_end;
    Vec4 z_end;

    temp.get_x_axis((Vec3 &) x_end);
    temp.get_y_axis((Vec3 &) y_end);
    temp.get_z_axis((Vec3 &) z_end);
    temp.get_translation((Vec3 &) pos);

    x_end = pos + x_end * axis_length;
    y_end = pos + y_end * axis_length;
    z_end = pos + z_end * axis_length;

    draw_world_space_line(pos, x_end, DBG_RED, DBG_RED);
    draw_world_space_line(pos, y_end, DBG_GREEN, DBG_GREEN);
    draw_world_space_line(pos, z_end, DBG_BLUE, DBG_BLUE);

    if (show_values) {
        dbg_printf("%0.2f %0.2f %0.2f %0.2f\n",
                temp.m_elements.m_4x4[0][0], temp.m_elements.m_4x4[0][1],
                temp.m_elements.m_4x4[0][2], temp.m_elements.m_4x4[0][3]);
        dbg_printf("%0.2f %0.2f %0.2f %0.2f\n",
                temp.m_elements.m_4x4[1][0], temp.m_elements.m_4x4[1][1],
                temp.m_elements.m_4x4[1][2], temp.m_elements.m_4x4[1][3]);
        dbg_printf("%0.2f %0.2f %0.2f %0.2f\n",
                temp.m_elements.m_4x4[2][0], temp.m_elements.m_4x4[2][1],
                temp.m_elements.m_4x4[2][2], temp.m_elements.m_4x4[2][3]);
        dbg_printf("%0.2f %0.2f %0.2f %0.2f\n\n",
                temp.m_elements.m_4x4[3][0], temp.m_elements.m_4x4[3][1],
                temp.m_elements.m_4x4[3][2], temp.m_elements.m_4x4[3][3]);
    }
}

/*
================
draw_screen_space_sprite

Draws a textured screen-space sprite using texture id, with custom UV scaling
================
*/
void draw_screen_space_sprite(int id, Vec4 &v1, Vec4 &v2, u_int colour, float u_scale, float v_scale)
{
    sprite_u_scale = u_scale;
    sprite_v_scale = v_scale;

    draw_screen_space_sprite(texture_mgr.get_tex0_registers(id), texture_mgr.get_tex1_registers(id), v1, v2, colour, 1);

    sprite_u_scale = 1.0f;
    sprite_v_scale = 1.0f;
}

/*
================
draw_screen_space_sprite

Draws a textured screen-space sprite using texture id. The clamp flag isn't used
================
*/
void draw_screen_space_sprite(int id, Vec4 &v1, Vec4 &v2, u_int colour, lbool clamp)
{
    draw_screen_space_sprite(texture_mgr.get_tex0_registers(id), texture_mgr.get_tex1_registers(id), v1, v2, colour, 1);
}

/*
================
draw_screen_space_line

Draws a line in screen space between v1 and v2
================
*/
void draw_screen_space_line(Vec4 &v1, Vec4 &v2, u_int colour)
{
    static gif_tag_s gif_tag = { 2, 1, 0, 0, 1, 1, 0, 1, 5, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 };
    QWdata *data_p;
    Vif1_packet &vif1 = render_mgr.get_vif1_dma();      // our name

    if (!vif1.get_base_address()) {
        return;
    }

    vif1.start_tag(1, 0, NULL);
    vif1.add_nop();
    vif1.add_data(0x51000002);

    packed_ad_gif_tag.eop = 0;
    vif1.add_qword_data(&packed_ad_gif_tag);
    data_p = (QWdata *) vif1.skip_qwords(1);
    data_p->ul64[0] = colour;
    data_p->ul64[1] = SCE_GS_RGBAQ;

    vif1.add_nop(3);
    vif1.add_data(0x51000003);
    vif1.add_qword_data(&gif_tag);
    data_p = (QWdata *) vif1.skip_qwords(2);

    data_p[0].ui32[0] = ((int) (v1.x * display_mgr.get_scale_x()) + (2048 - (display_mgr.get_width() >> 1))) << 4;
    data_p[0].ui32[1] = ((int) (v1.y * display_mgr.get_scale_y()) + (2048 - (display_mgr.get_height() >> 1))) << 4;
    data_p[0].ui32[2] = 0xFFFFFFFF;
    data_p[0].ui32[3] = 0x10000;

    data_p[1].ui32[0] = ((int) (v2.x * display_mgr.get_scale_x()) + (2048 - (display_mgr.get_width() >> 1))) << 4;
    data_p[1].ui32[1] = ((int) (v2.y * display_mgr.get_scale_y()) + (2048 - (display_mgr.get_height() >> 1))) << 4;
    data_p[1].ui32[2] = 0xFFFFFFFF;
    data_p[1].ui32[3] = 0x10000;

    vif1.end_tag();
}

/*
================
draw_screen_space_marker

Draws a cross and a line from it towards the middle of the screen, with the text at the line's end
================
*/
void draw_screen_space_marker(Vec4 &cross_pos, char *text_p, float cross_radius, u_int cross_colour, float line_length,
        u_int line_colour)
{
    Vec4 pos2 = cross_pos;

    draw_screen_space_cross(cross_pos, cross_radius, cross_colour);

    if (cross_pos.x > 320.0f) {
        pos2.x -= line_length;
    } else {
        pos2.x += line_length;
    }
    if (cross_pos.y > 224.0f) {
        pos2.y -= line_length;
    } else {
        pos2.y += line_length;
    }

    draw_screen_space_line(cross_pos, pos2, line_colour);

    dbg_text_set_pos(pos2.x, pos2.y, pos2.z);
    dbg_printf(text_p);
}

/*
================
draw_screen_space_cross

The radius isn't used: each arm is 8 pixels long
================
*/
void draw_screen_space_cross(Vec4 pos, float radius, u_int colour)
{
    Vec4 pos2 = pos;

    pos2.x -= 8.0f;
    pos.x += 8.0f;
    draw_screen_space_line(pos, pos2, colour);

    pos2.x += 8.0f;
    pos.x -= 8.0f;
    pos2.y += 8.0f;
    pos.y -= 8.0f;
    draw_screen_space_line(pos, pos2, colour);
    pos2.y -= 8.0f;
    pos.y += 8.0f;
}

/*
================
draw_screen_space_circle

Draws an outline circle of 20 segments in screen space
================
*/
void draw_screen_space_circle(Vec4 &centre, float rad, u_int colour)
{
    static gif_tag_s gif_tag = { 1, 1, 0, 0, 1, 2, 0, 1, 5, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 };

    if (!dbg_line_switch) {
        return;
    }

    Vif1_packet &vif1 = render_mgr.get_vif1_dma();      // our name

    if (!vif1.get_base_address()) {
        return;
    }

    vif1.start_tag(1, 0, NULL);
    vif1.add_nop();
    vif1.add_data(0x51000002);

    packed_ad_gif_tag.eop = 0;
    vif1.add_qword_data(&packed_ad_gif_tag);
    QWdata *data_p = (QWdata *) vif1.skip_qwords(1);
    data_p->ul64[0] = colour;
    data_p->ul64[1] = SCE_GS_RGBAQ;

    gif_tag.nloop = 21;
    vif1.add_nop(3);
    vif1.add_data(0x51000000 | (u_int) (gif_tag.nloop + 1));
    vif1.add_qword_data(&gif_tag);
    data_p = (QWdata *) vif1.skip_qwords(gif_tag.nloop);

    Vec4 pos;
    int z = -(int) (centre.z * 16384.0f);

    float s = sinf(0.0f) * rad;
    float c = cosf(0.0f) * rad;

    pos = centre;
    pos.x += c;
    pos.y += s;

    data_p->ui32[0] = ((int) (pos.x * display_mgr.get_scale_x()) + (2048 - (display_mgr.get_width() >> 1))) << 4;
    data_p->ui32[1] = ((int) (pos.y * display_mgr.get_scale_y()) + (2048 - (display_mgr.get_height() >> 1))) << 4;
    data_p->ui32[2] = z;
    data_p->ui32[3] = 0x10000;
    data_p++;

    for (float i = 0.0f; i < 360.0f; i += 18.0f) {
        s = sinf((i + 18.0f) * geom3d::PI / 180.0f) * rad;
        c = cosf((i + 18.0f) * geom3d::PI / 180.0f) * rad;

        pos = centre;
        pos.x += c;
        pos.y += s;

        data_p->ui32[0] = ((int) (pos.x * display_mgr.get_scale_x()) + (2048 - (display_mgr.get_width() >> 1))) << 4;
        data_p->ui32[1] = ((int) (pos.y * display_mgr.get_scale_y()) + (2048 - (display_mgr.get_height() >> 1))) << 4;
        data_p->ui32[2] = z;
        data_p->ui32[3] = 0x10000;
        data_p++;
    }

    vif1.end_tag();
}

/*
================
draw_screen_space_disc

Draws a filled 20-segment disc in screen space around centre. Alpha blending is fixed by the first call
================
*/
void draw_screen_space_disc(Vec4 &centre, float rad, u_int colour, bool is_alpha)
{
    if (!dbg_line_switch) {
        return;
    }

    static gif_tag_s gif_tag = {
        1, 1, 0, 0, 1, 5 | ((u_long) is_alpha << 6), 0, 1,
        5, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0
    };
    Vif1_packet &vif1 = render_mgr.get_vif1_dma();      // our name

    if (!vif1.get_base_address()) {
        return;
    }

    vif1.start_tag(1, 0, NULL);
    vif1.add_nop();
    vif1.add_data(0x51000002);

    packed_ad_gif_tag.eop = 0;
    vif1.add_qword_data(&packed_ad_gif_tag);
    QWdata *data_p = (QWdata *) vif1.skip_qwords(1);
    data_p->ul64[0] = colour;
    data_p->ul64[1] = SCE_GS_RGBAQ;

    gif_tag.nloop = 22;
    vif1.add_nop(3);
    vif1.add_data(0x51000000 | (u_int) (gif_tag.nloop + 1));
    vif1.add_qword_data(&gif_tag);
    data_p = (QWdata *) vif1.skip_qwords(gif_tag.nloop);

    Vec4 pos;
    int z = -(int) (centre.z * 16384.0f);

    float s = sinf(0.0f) * rad;                           // their values are never read
    float c = cosf(0.0f) * rad;

    pos = centre;

    data_p->ui32[0] = ((int) (pos.x * display_mgr.get_scale_x()) + (2048 - (display_mgr.get_width() >> 1))) << 4;
    data_p->ui32[1] = ((int) (pos.y * display_mgr.get_scale_y()) + (2048 - (display_mgr.get_height() >> 1))) << 4;
    data_p->ui32[2] = z;
    data_p->ui32[3] = 0x10000;
    data_p++;

    for (float i = 0.0f; i < 360.0f; i += 18.0f) {
        s = sinf(i * geom3d::PI / 180.0f) * rad;
        c = cosf(i * geom3d::PI / 180.0f) * rad;

        pos = centre;
        pos.x += c;
        pos.y += s;

        data_p->ui32[0] = ((int) (pos.x * display_mgr.get_scale_x()) + (2048 - (display_mgr.get_width() >> 1))) << 4;
        data_p->ui32[1] = ((int) (pos.y * display_mgr.get_scale_y()) + (2048 - (display_mgr.get_height() >> 1))) << 4;
        data_p->ui32[2] = z;
        data_p->ui32[3] = 0x10000;
        data_p++;
    }

    s = sinf(0.0f) * rad;
    c = cosf(0.0f) * rad;

    pos = centre;
    pos.x += c;
    pos.y += s;

    data_p->ui32[0] = ((int) (pos.x * display_mgr.get_scale_x()) + (2048 - (display_mgr.get_width() >> 1))) << 4;
    data_p->ui32[1] = ((int) (pos.y * display_mgr.get_scale_y()) + (2048 - (display_mgr.get_height() >> 1))) << 4;
    data_p->ui32[2] = z;
    data_p->ui32[3] = 0x10000;

    vif1.end_tag();
}

/*
================
bob_draw_screen_space_disc

Draws a filled 20-segment disc in screen space around centre at an explicit depth value z. Alpha blending is fixed by the first call
================
*/
void bob_draw_screen_space_disc(Vec4 &centre, float rad, u_int colour, float z, bool is_alpha)
{
    if (!dbg_line_switch) {
        return;
    }

    static gif_tag_s gif_tag = {
        1, 1, 0, 0, 1, 5 | ((u_long) is_alpha << 6), 0, 1,
        5, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0
    };
    Vif1_packet &vif1 = render_mgr.get_vif1_dma();      // our name

    if (!vif1.get_base_address()) {
        return;
    }

    vif1.start_tag(1, 0, NULL);
    vif1.add_nop();
    vif1.add_data(0x51000002);

    packed_ad_gif_tag.eop = 0;
    vif1.add_qword_data(&packed_ad_gif_tag);
    QWdata *data_p = (QWdata *) vif1.skip_qwords(1);
    data_p->ul64[0] = colour;
    data_p->ul64[1] = SCE_GS_RGBAQ;

    gif_tag.nloop = 22;
    vif1.add_nop(3);
    vif1.add_data(0x51000000 | (u_int) (gif_tag.nloop + 1));
    vif1.add_qword_data(&gif_tag);
    data_p = (QWdata *) vif1.skip_qwords(gif_tag.nloop);

    Vec4 pos;
    float s = sinf(0.0f) * rad;                           // their values are never read
    float c = cosf(0.0f) * rad;

    pos = centre;

    int iz = (int) z;

    data_p->ui32[0] = ((int) (pos.x * display_mgr.get_scale_x()) + (2048 - (display_mgr.get_width() >> 1))) << 4;
    data_p->ui32[1] = ((int) (pos.y * display_mgr.get_scale_y()) + (2048 - (display_mgr.get_height() >> 1))) << 4;
    data_p->ui32[2] = iz;
    data_p->ui32[3] = 0x10000;
    data_p++;

    for (float i = 0.0f; i < 360.0f; i += 18.0f) {
        s = sinf(i * geom3d::PI / 180.0f) * rad;
        c = cosf(i * geom3d::PI / 180.0f) * rad;

        pos = centre;
        pos.x += c;
        pos.y += s;

        data_p->ui32[0] = ((int) (pos.x * display_mgr.get_scale_x()) + (2048 - (display_mgr.get_width() >> 1))) << 4;
        data_p->ui32[1] = ((int) (pos.y * display_mgr.get_scale_y()) + (2048 - (display_mgr.get_height() >> 1))) << 4;
        data_p->ui32[2] = iz;
        data_p->ui32[3] = 0x10000;
        data_p++;
    }

    s = sinf(0.0f) * rad;
    c = cosf(0.0f) * rad;

    pos = centre;
    pos.x += c;
    pos.y += s;

    data_p->ui32[0] = ((int) (pos.x * display_mgr.get_scale_x()) + (2048 - (display_mgr.get_width() >> 1))) << 4;
    data_p->ui32[1] = ((int) (pos.y * display_mgr.get_scale_y()) + (2048 - (display_mgr.get_height() >> 1))) << 4;
    data_p->ui32[2] = iz;
    data_p->ui32[3] = 0x10000;

    vif1.end_tag();
}

/*
================
draw_screen_space_triangle

Draws a filled screen-space triangle shaded red, blue and green at its corners
================
*/
void draw_screen_space_triangle(Vec4 &v1, Vec4 &v2, Vec4 &v3)
{
    static gif_tag_s gif_tag = { 3, 1, 0, 0, 1, 11, 0, 2, 1, 5, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 };
    QWdata *data_p;
    Vif1_packet &vif1 = render_mgr.get_vif1_dma();      // our name

    if (!vif1.get_base_address()) {
        return;
    }

    vif1.start_tag(1, 0, NULL);
    vif1.add_nop();
    vif1.add_data(0x51000007);
    vif1.add_qword_data(&gif_tag);
    data_p = (QWdata *) vif1.skip_qwords(6);

    data_p[0].ui32[0] = 255;
    data_p[0].ui32[1] = 0;
    data_p[0].ui32[2] = 0;
    data_p[0].ui32[3] = 0;

    data_p[1].ui32[0] = ((int) (v1.x * display_mgr.get_scale_x()) + (2048 - (display_mgr.get_width() >> 1))) << 4;
    data_p[1].ui32[1] = ((int) (v1.y * display_mgr.get_scale_y()) + (2048 - (display_mgr.get_height() >> 1))) << 4;
    data_p[1].ui32[2] = (u_int) -(v1.z * 16384.0f);
    data_p[1].ui32[3] = 0x10000;

    data_p[2].ui32[0] = 0;
    data_p[2].ui32[1] = 0;
    data_p[2].ui32[2] = 255;
    data_p[2].ui32[3] = 0;

    data_p[3].ui32[0] = ((int) (v2.x * display_mgr.get_scale_x()) + (2048 - (display_mgr.get_width() >> 1))) << 4;
    data_p[3].ui32[1] = ((int) (v2.y * display_mgr.get_scale_y()) + (2048 - (display_mgr.get_height() >> 1))) << 4;
    data_p[3].ui32[2] = (u_int) -(v2.z * 16384.0f);
    data_p[3].ui32[3] = 0x10000;

    data_p[4].ui32[0] = 0;
    data_p[4].ui32[1] = 255;
    data_p[4].ui32[2] = 0;
    data_p[4].ui32[3] = 0;

    data_p[5].ui32[0] = ((int) (v3.x * display_mgr.get_scale_x()) + (2048 - (display_mgr.get_width() >> 1))) << 4;
    data_p[5].ui32[1] = ((int) (v3.y * display_mgr.get_scale_y()) + (2048 - (display_mgr.get_height() >> 1))) << 4;
    data_p[5].ui32[2] = (u_int) -(v2.z * 16384.0f); // BUG: uses v2.z instead of v3.z
    data_p[5].ui32[3] = 0x10000;

    vif1.end_tag();
}

/*
================
draw_screen_space_rectangle

Draws a filled rectangle in screen space at v1 with size w by h. Alpha blending is fixed by the first call
================
*/
void draw_screen_space_rectangle(Vec4 &v1, float w, float h, int r, int g, int b, bool is_alpha, ubyte alpha)
{
    static gif_tag_s gif_tag = {
        1, 1, 0, 0, 1, 6 | ((u_long) is_alpha << 6), 0, 3,
        1, 5, 5, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0
    };
    QWdata *data_p;
    int z;
    Vif1_packet &vif1 = render_mgr.get_vif1_dma();      // our name

    if (!vif1.get_base_address()) {
        return;
    }

    vif1.start_tag(1, 0, NULL);
    vif1.add_nop();
    vif1.add_data(0x51000004);
    vif1.add_qword_data(&gif_tag);
    data_p = (QWdata *) vif1.skip_qwords(3);

    z = -(int) (v1.z * 16384.0f);

    data_p[0].ui32[0] = r;
    data_p[0].ui32[1] = g;
    data_p[0].ui32[2] = b;
    data_p[0].ui32[3] = alpha;

    data_p[1].ui32[0] = ((int) (v1.x * display_mgr.get_scale_x()) + (2048 - (display_mgr.get_width() >> 1))) << 4;
    data_p[1].ui32[1] = ((int) (v1.y * display_mgr.get_scale_y()) + (2048 - (display_mgr.get_height() >> 1))) << 4;
    data_p[1].ui32[2] = z;
    data_p[1].ui32[3] = 0x10000;

    data_p[2].ui32[0] = ((int) ((v1.x + w) * display_mgr.get_scale_x()) + (2048 - (display_mgr.get_width() >> 1))) << 4;
    data_p[2].ui32[1] = ((int) ((v1.y + h) * display_mgr.get_scale_y()) + (2048 - (display_mgr.get_height() >> 1))) << 4;
    data_p[2].ui32[2] = z;
    data_p[2].ui32[3] = 0x10000;

    vif1.end_tag();
}

/*
================
finish_off_vif_packet

Closes the current world-space line batch in draw_line_vif and flushes when last_packet is set
================
*/
void finish_off_vif_packet(bool last_packet)
{
    if (last_unpack_p) {
        int num_unpack_lines;

        num_unpack_lines = number_of_world_space_lines % 63;
        if (num_unpack_lines == 0) {
            num_unpack_lines = 63;
        }

        *last_unpack_p = 0x6C008000 | ((num_unpack_lines * 4 + 2) << 16);

        *num_verts_p = num_unpack_lines;

        last_gif_tag_p->eop = 1;
        last_gif_tag_p->flg = 0;

        last_gif_tag_p->prim = 9;
        last_gif_tag_p->pre = 1;

        last_gif_tag_p->nreg = 2;
        last_gif_tag_p->regs0 = 1;
        last_gif_tag_p->regs1 = 5;
        last_gif_tag_p->nloop = num_unpack_lines * 2;

        draw_line_vif.add_data(0x17000000);

        last_unpack_p = NULL;
        last_gif_tag_p = NULL;
    }

    if (last_packet) {
        draw_line_vif.add_data(0x13000000);
    }
}

/*
================
add_world_space_lines_to_world_dma

Draws any persistent lines, then uploads the line renderer microcode, camera matrices and frustum planes
and links the queued world-space line packet into the frame's VIF1 DMA chain
================
*/
void add_world_space_lines_to_world_dma()
{
    if (!dbg_line_switch) {
        return;
    }

    draw_persistent_lines();

    if (number_of_world_space_lines) {
        finish_off_vif_packet(true);
        draw_line_vif.end_tag();
        draw_line_vif.end_packet();

        Vif1_packet &vif1 = render_mgr.get_vif1_dma();  // our name

        vif1.add_microcode(vu1_line_renderers_begin);
        vif1.start_tag(1, 0, NULL);

        vif1.add_data(0x01000404);
        vif1.add_data(0x03000000);
        vif1.add_data(0x02000200);
        vif1.add_data(0x6C0E8000);

        vif1.add_qword_data(camera_mgr.get_world_to_screen_matrix(), 4);
        vif1.add_qword_data(camera_mgr.get_view_clip_matrix(), 4);

        vif1.add_qword_data(camera_mgr.get_frustum_plane(0), 1);
        vif1.add_qword_data(camera_mgr.get_frustum_plane(2), 1);
        vif1.add_qword_data(camera_mgr.get_frustum_plane(3), 1);
        vif1.add_qword_data(camera_mgr.get_frustum_plane(4), 1);
        vif1.add_qword_data(camera_mgr.get_frustum_plane(5), 1);
        vif1.add_qword_data(camera_mgr.get_frustum_plane(1), 1);

        vif1.add_data(((ulong) &init_lines >> 3) | 0x15000000);
        vif1.end_tag();

        render_mgr.get_vif1_dma().call_vif1_dma(draw_line_vif);

        number_of_world_space_lines = 0;
        number_of_persistent_world_space_lines = 0;
    }
}

/*
================
draw_world_space_line

Draws a line in world space immediately when persistence is 1 or less, or queues it for that many frames
================
*/
void draw_world_space_line(Vec4 &p1, Vec4 &p2, u_int c1, u_int c2, int persistence)
{
    Vec4 newp1;
    Vec4 newp2;
    static lbool init = 1;
    persist_line_s *line_p;
    int i;

    newp1 = p1;
    newp2 = p2;
    p1.w = p2.w = 0.0f;

    if (persistence <= 1) {
        draw_world_space_line(newp1, newp2, c1, c2);
        return;
    }

    if (init) {
        init = 0;
        memset(persist_lines, 0, sizeof(persist_lines));
    }

    line_p = persist_lines;
    i = 50;
    while (i--) {
        if (!line_p->persistence) {
            line_p->p1 = newp1;
            line_p->p2 = newp2;
            line_p->c1 = c1;
            line_p->c2 = c2;
            line_p->persistence = persistence;
            number_of_persistent_world_space_lines++;
            return;
        }
        line_p++;
    }
}

/*
================
draw_persistent_lines

Draws the lines that were asked for with a number of frames, and counts those down
================
*/
void draw_persistent_lines()
{
    persist_line_s *line_p;
    int i;

    line_p = persist_lines;
    i = 50;
    while (i--) {
        if (line_p->persistence) {
            draw_world_space_line(line_p->p1, line_p->p2, line_p->c1, line_p->c2);
            line_p->persistence--;
            if (line_p->persistence == 0) {
                number_of_persistent_world_space_lines--;
            }
        }
        line_p++;
    }
}

/*
================
draw_world_space_line

Queues a coloured line between p1 and p2 in the world-space line DMA buffer, flushing a batch every 63 lines
================
*/
void draw_world_space_line(Vec4 &p1, Vec4 &p2, u_int c1, u_int c2)
{
    if (!dbg_line_switch) {
        return;
    }

    if (number_of_world_space_lines == 0x4000) {
        return;
    }

    if (!number_of_world_space_lines) {
        if (!world_space_line_buffer_p) {
            world_space_line_buffer_phase = 0;
            world_space_line_buffers[0] = (u_int *) (((u_int) dbg_malloc(64, 0x100080, 1660, __FILE__, "W-Spc Line DMA1") & 0x0FFFFFFF)
                    | 0x20000000);
            world_space_line_buffers[1] = (u_int *) (((u_int) dbg_malloc(64, 0x100080, 1662, __FILE__, "W-Spc Line DMA2") & 0x0FFFFFFF)
                    | 0x20000000);
        }

        world_space_line_buffer_p = world_space_line_buffers[world_space_line_buffer_phase];
        world_space_line_buffer_phase ^= 1;

        draw_line_vif.start_packet(world_space_line_buffer_p, 0x10008);
        draw_line_vif.start_tag(1, 0, NULL);
    }

    if (!last_unpack_p) {
        draw_line_vif.add_data(0x10000000);
        draw_line_vif.align();
        draw_line_vif.add_nop(3);

        last_unpack_p = draw_line_vif.add_data(0);
        num_verts_p = draw_line_vif.skip_qwords(1);
        last_gif_tag_p = (gif_tag_s *) draw_line_vif.skip_qwords(1);
    }

    draw_line_vif.add_float_data(c1 & 0xFF);
    draw_line_vif.add_float_data((c1 >> 8) & 0xFF);
    draw_line_vif.add_float_data((c1 >> 16) & 0xFF);
    draw_line_vif.add_float_data(255.0f);
    draw_line_vif.add_qword_data(&p1);

    draw_line_vif.add_float_data(c2 & 0xFF);
    draw_line_vif.add_float_data((c2 >> 8) & 0xFF);
    draw_line_vif.add_float_data((c2 >> 16) & 0xFF);
    draw_line_vif.add_float_data(255.0f);
    draw_line_vif.add_qword_data(&p2);

    number_of_world_space_lines++;

    if ((number_of_world_space_lines % 63) == 0) {
        finish_off_vif_packet(false);
    }
}

/*
================
draw_world_space_triangle
================
*/
void draw_world_space_triangle(Vec4 &v1, Vec4 &v2, Vec4 &v3, u_int colour)
{
    draw_world_space_line(v1, v2, colour, colour);
    draw_world_space_line(v2, v3, colour, colour);
    draw_world_space_line(v3, v1, colour, colour);
}

/*
================
draw_world_space_sphere

Three circles and the three axes. Without a colour the circles are green, blue and red
================
*/
void draw_world_space_sphere(Vec4 &centre, float rad, u_int *colour_p)
{
    Vec4 pos1;
    Vec4 pos2;

    if (!dbg_line_switch) {
        return;
    }

    for (float i = 0.0f; i < 360.0f; i += 18.0f) {
        float s1 = sinf(i * geom3d::PI / 180.0f) * rad;
        float c1 = cosf(i * geom3d::PI / 180.0f) * rad;
        float s2 = sinf((i + 18.0f) * geom3d::PI / 180.0f) * rad;
        float c2 = cosf((i + 18.0f) * geom3d::PI / 180.0f) * rad;

        pos1 = centre;
        pos1.y += s1;
        pos1.z += c1;
        pos2 = centre;
        pos2.y += s2;
        pos2.z += c2;
        if (colour_p) {
            draw_world_space_line(pos1, pos2, *colour_p, *colour_p);
        } else {
            draw_world_space_line(pos1, pos2, DBG_GREEN, DBG_GREEN);
        }

        pos1 = centre;
        pos1.z += c1;
        pos1.x += s1;
        pos2 = centre;
        pos2.z += c2;
        pos2.x += s2;
        if (colour_p) {
            draw_world_space_line(pos1, pos2, *colour_p, *colour_p);
        } else {
            draw_world_space_line(pos1, pos2, DBG_BLUE, DBG_BLUE);
        }

        pos1 = centre;
        pos1.x += c1;
        pos1.y += s1;
        pos2 = centre;
        pos2.x += c2;
        pos2.y += s2;
        if (colour_p) {
            draw_world_space_line(pos1, pos2, *colour_p, *colour_p);
        } else {
            draw_world_space_line(pos1, pos2, DBG_RED, DBG_RED);
        }
    }

    pos1 = centre;
    pos1.x -= rad;
    pos2 = centre;
    pos2.x += rad;
    draw_world_space_line(pos1, pos2, 0x00404040, 0x00404040);

    pos1 = centre;
    pos1.y -= rad;
    pos2 = centre;
    pos2.y += rad;
    draw_world_space_line(pos1, pos2, 0x00404040, 0x00404040);

    pos1 = centre;
    pos1.z -= rad;
    pos2 = centre;
    pos2.z += rad;
    draw_world_space_line(pos1, pos2, 0x00404040, 0x00404040);
}

/*
================
draw_world_space_cylinder

An upright one that stands on centre
================
*/
void draw_world_space_cylinder(Vec4 centre, float radius, float height, u_int colour)
{
    if (!dbg_line_switch) {
        return;
    }

    draw_world_space_circle(centre, radius, X, &colour);

    for (float i = 0.0f; i < 360.0f; i += 18.0f) {
        float s1 = sinf(i * geom3d::PI / 180.0f) * radius;
        float c1 = cosf(i * geom3d::PI / 180.0f) * radius;
        Vec4 pos1;
        Vec4 pos2;

        pos1 = centre;
        pos1.z += c1;
        pos1.x += s1;
        pos2 = pos1;
        pos2.y += height;
        draw_world_space_line(pos1, pos2, colour, colour);
    }

    centre.y += height;
    draw_world_space_circle(centre, radius, X, &colour);
}

/*
================
draw_world_space_circle

The axis isn't the one round which the circle goes: X lies flat. Without a colour X and Z are blue, Y is green
================
*/
void draw_world_space_circle(Vec4 &centre, float rad, circle_axis_e axis, u_int *colour_p)
{
    if (!dbg_line_switch) {
        return;
    }

    for (float i = 0.0f; i < 360.0f; i += 18.0f) {
        float s1 = sinf(i * geom3d::PI / 180.0f) * rad;
        float c1 = cosf(i * geom3d::PI / 180.0f) * rad;
        float s2 = sinf((i + 18.0f) * geom3d::PI / 180.0f) * rad;
        float c2 = cosf((i + 18.0f) * geom3d::PI / 180.0f) * rad;
        Vec4 pos1;
        Vec4 pos2;

        switch (axis) {
        case X:
            pos1 = centre;
            pos1.z += c1;
            pos1.x += s1;
            pos2 = centre;
            pos2.z += c2;
            pos2.x += s2;
            if (colour_p) {
                draw_world_space_line(pos1, pos2, *colour_p, *colour_p);
            } else {
                draw_world_space_line(pos1, pos2, DBG_BLUE, DBG_BLUE);
            }
            break;

        case Y:
            pos1 = centre;
            pos1.y += s1;
            pos1.z += c1;
            pos2 = centre;
            pos2.y += s2;
            pos2.z += c2;
            if (colour_p) {
                draw_world_space_line(pos1, pos2, *colour_p, *colour_p);
            } else {
                draw_world_space_line(pos1, pos2, DBG_GREEN, DBG_GREEN);
            }
            break;

        case Z:
            pos1 = centre;
            pos1.x += c1;
            pos1.y += s1;
            pos2 = centre;
            pos2.x += c2;
            pos2.y += s2;
            if (colour_p) {
                draw_world_space_line(pos1, pos2, *colour_p, *colour_p);
            } else {
                draw_world_space_line(pos1, pos2, DBG_BLUE, DBG_BLUE);
            }
            break;
        }
    }
}

float text_3d_x_offset = 256.0f;
float text_3d_y_offset = 256.0f;
float text_3d_z = 0.004f;

/*
================
dbg_printf

Formats and draws debug text at a point in world space. Returns 0 when debug text is off or the point is behind the camera
================
*/
lbool dbg_printf(Vec4 world_pos, char *text, ...)
{
    sceVu0IVECTOR result;
    float temp_dbg_text_x;
    float temp_dbg_text_y;
    float temp_dbg_text_z;
    float temp_dbg_text_tab_x;
    char outstr[2048];
    va_list ap;                                         // our name

    if (!dbg_printf_switch) {
        return 0;
    }
    if (!text) {
        return 0;
    }

    sceVu0RotTransPers(result, camera_mgr.get_world_to_screen_matrix(), &world_pos.x, 0);
    if (result[2] <= 0) {
        return 0;
    }

    temp_dbg_text_x = dbg_text_x;
    temp_dbg_text_y = dbg_text_y;
    temp_dbg_text_z = dbg_text_z;
    temp_dbg_text_tab_x = dbg_text_tab_x;

    dbg_text_x = result[0];
    dbg_text_y = result[1];

    dbg_text_x = dbg_text_x / 16.0f - 2048.0f;
    dbg_text_y = dbg_text_y / 16.0f - 2048.0f;

    dbg_text_x += text_3d_x_offset;
    dbg_text_y += text_3d_y_offset;

    dbg_text_x *= 1.25f / text_scale;
    dbg_text_y *= 0.9375f / text_scale;

    dbg_text_z = text_3d_z;
    dbg_text_tab_x = dbg_text_x;

    va_start(ap, text);
    vsprintf(outstr, text, ap);
    va_end(ap);

    test_draw_text(outstr);

    dbg_text_x = temp_dbg_text_x;
    dbg_text_y = temp_dbg_text_y;
    dbg_text_z = temp_dbg_text_z;
    dbg_text_tab_x = temp_dbg_text_tab_x;

    return 1;
}

/*
================
dbg_printf

Formats and draws debug text at the current screen position, with a drop shadow when its offset is non-zero
================
*/
void dbg_printf(char *text, ...)
{
    char outstr[2048];
    va_list ap;                                         // our name

    if (!dbg_printf_switch) {
        return;
    }
    if (!text) {
        return;
    }

    va_start(ap, text);
    vsprintf(outstr, text, ap);
    va_end(ap);

    if (dbg_drop_shad_xo != 0.0f || dbg_drop_shad_yo != 0.0f) {
        float old_x = dbg_text_x;
        float old_y = dbg_text_y;
        ulong old_c = dbg_text_colour;

        dbg_text_x += dbg_drop_shad_xo;
        dbg_text_y += dbg_drop_shad_yo;
        dbg_text_colour &= 0xFF000000;
        test_draw_text(outstr);

        dbg_text_colour = old_c;
        dbg_text_x = old_x;
        dbg_text_y = old_y;
    }

    test_draw_text(outstr);
}

/*
================
dbg_script_printf

Draws a plain string as debug text without formatting
================
*/
void dbg_script_printf(char *text)
{
    if (!dbg_printf_switch) {
        return;
    }
    if (!text) {
        return;
    }

    test_draw_text(text);
}

/*
================
draw_world_space_aabb

A box along the axes, pos is its lowest corner
================
*/
void draw_world_space_aabb(Vec4 pos, float width, float height, float depth, u_int colour)
{
    short cube_vector_array[72] = {
        0, 0, 0, 1, 0, 0,
        1, 0, 0, 1, 0, 1,
        1, 0, 1, 0, 0, 1,
        0, 0, 1, 0, 0, 0,
        0, 0, 0, 0, 1, 0,
        0, 1, 0, 1, 1, 0,
        1, 1, 0, 1, 1, 1,
        1, 1, 1, 0, 1, 1,
        0, 1, 1, 0, 1, 0,
        1, 0, 0, 1, 1, 0,
        1, 0, 1, 1, 1, 1,
        0, 0, 1, 0, 1, 1
    };
    slong i;
    Vec4 j;
    Vec4 k;

    if (!dbg_line_switch) {
        return;
    }

    j.w = k.w = 1.0f;
    for (i = 0; i < 12; i++) {
        k.x = pos.x + (cube_vector_array[i * 6 + 0] ? width : 0.0f);
        k.y = pos.y + (cube_vector_array[i * 6 + 1] ? height : 0.0f);
        k.z = pos.z + (cube_vector_array[i * 6 + 2] ? depth : 0.0f);
        j.x = pos.x + (cube_vector_array[i * 6 + 3] ? width : 0.0f);
        j.y = pos.y + (cube_vector_array[i * 6 + 4] ? height : 0.0f);
        j.z = pos.z + (cube_vector_array[i * 6 + 5] ? depth : 0.0f);

        draw_world_space_line(k, j, colour, colour);
    }
}

float engine_text_z_pos_inc = -0.0001f;
float engine_text_z_pos_start = 0.4f;

/*
================
reset_engine_text_z_pos

Does nothing
================
*/
void reset_engine_text_z_pos()
{
}

gif_tag_s strip_gif_tag = { 0, 1, 0, 0, 1, 0, 0, 3, 2, 1, 5, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 };
long g_last_blend_mode = -1;
long g_blend_mode = -2;
long g_last_tex_id = -1;
int rob_z = -1;
lbool g_dont_write_z_buffer = 0;

/*
================
draw_screen_space_strip

Draws a screen-space triangle strip, fan or line strip from verts_p with the texture, alpha and shading chosen by flags
================
*/
void draw_screen_space_strip(int tex_id, fe_vert_s *verts_p, int num_tris, int flags)
{
    long num_verts;
    lbool add_tex0and1 = 0;
    lbool textured;
    lbool is_static;
    lbool alpha;
    lbool gouraud;
    lbool is_linestrip;
    long prim;

    if (flags & STRIP_ALSO_LINES) {
        flags &= ~STRIP_ALSO_LINES;
        flags |= STRIP_LINES;
    }

    textured = flags & STRIP_TEXTURED;

    if (textured) {
        is_static = texture_mgr.is_static_texture(tex_id);
    } else {
        is_static = 1;
    }

    alpha = flags >> 1;
    alpha &= 1;
    gouraud = flags >> 2;
    gouraud &= 1;
    is_linestrip = flags >> 3;
    is_linestrip &= 1;

    if (is_linestrip) {
        prim = 2;
    } else if (flags & STRIP_FAN) {
        prim = 5;
    } else {
        prim = 4;
    }

    if (g_dont_write_z_buffer) {
        g_blend_mode = alpha ? BLEND_MODE_ALPHA : BLEND_MODE_ALPHA_NO_DEPTH;
    } else {
        g_blend_mode = alpha ? BLEND_MODE_CUTOUT_ALPHA : BLEND_MODE_SOLID;
    }

    bms_s &bmt = blend_mode_table[g_blend_mode >> 20];
    Vif1_packet &vif1 = render_mgr.get_vif1_dma();      // our name
    long started_direct;
    QWdata q;
    QWdata q2;
    QWdata q3;
    fe_vert_s *v1;

    if (is_linestrip) {
        num_verts = num_tris + 1;
    } else {
        num_verts = num_tris + 2;
    }

    if (textured) {
        if (tex_id != g_last_tex_id) {
            if (!is_static) {
                if (texture_mgr.add_texture_to_list(tex_id)) {
                    render_mgr.add_mskpath3_texture_packet(tex_id, g_blend_mode >> 20);
                    g_last_blend_mode = g_blend_mode;

                    vif1.start_tag(1, 0, NULL);
                    vif1.start_direct();
                    vif1.add_direct_reg(SCE_GS_CLAMP_1, 5);
                    vif1.set_direct_eop();
                    vif1.end_direct();
                    vif1.end_tag();
                } else {
                    add_tex0and1 = 1;
                }
            } else {
                add_tex0and1 = 1;
            }
            g_last_tex_id = tex_id;
        } else {
            add_tex0and1 = 1;
        }
    }

    vif1.start_tag(1, 0, NULL);

    started_direct = 0;
    if (textured && add_tex0and1) {
        u_long tex0;

        vif1.start_direct();
        started_direct = 1;

        if (texture_mgr.has_alpha_channel(tex_id)) {
            tex0 = texture_mgr.get_tex0_registers(tex_id) | bmt.tcc;
        } else {
            tex0 = texture_mgr.get_tex0_registers(tex_id);
        }

        vif1.add_direct_reg(SCE_GS_TEX1_1, texture_mgr.get_tex1_registers(tex_id));
        vif1.add_direct_reg(SCE_GS_TEX0_1, tex0);
    }

    if (!started_direct) {
        vif1.start_direct();
        started_direct = 1;
    }

    vif1.add_direct_reg(SCE_GS_TEST_1, bmt.test);
    vif1.add_direct_reg(SCE_GS_ALPHA_1, bmt.alpha);
    g_last_blend_mode = g_blend_mode;

    if (started_direct) {
        vif1.set_direct_eop();
        vif1.end_direct();
    }

    vif1.align();
    vif1.add_nop(3);
    vif1.add_data(0x51000000 | (u_int) (num_verts * 3 + 1));

    strip_gif_tag.prim = SCE_GS_SET_PRIM(prim, gouraud, textured, 0, alpha, 0, 0, 0, 0);
    strip_gif_tag.nloop = num_verts;

    vif1.add_qword_data(&strip_gif_tag);

    q2.float32[2] = 1.0f;
    q2.ui32[3] = 0;

    q3.ui32[3] = 0x10000;

    v1 = verts_p;

    for (int i = 0; i < num_verts; i++) {
        ulong c;

        q2.float32[0] = v1->tu;
        q2.float32[1] = v1->tv;
        vif1.add_qword_data(&q2);

        c = v1->color;
        q.ui32[2] = (c >> 16) & 0xFF;
        q.ui32[1] = (c >> 8) & 0xFF;
        q.ui32[0] = c & 0xFF;
        q.ui32[3] = c >> 24;
        vif1.add_qword_data(&q);

        q3.ui32[0] = ((int) (v1->position.x * display_mgr.get_scale_x()) + (2048 - (display_mgr.get_width() >> 1))) << 4;
        q3.ui32[1] = ((int) (v1->position.y * display_mgr.get_scale_y()) + (2048 - (display_mgr.get_height() >> 1))) << 4;
        q3.ui32[2] = (u_int) ((float) 0xFFFFFFFF - v1->position.z);
        vif1.add_qword_data(&q3);

        v1++;
    }

    vif1.end_tag();
}

/*
================
draw_world_space_strip

Projects verts_p from world space to the screen and draws them as a triangle strip or line strip
with the texture, alpha and shading chosen by flags
================
*/
void draw_world_space_strip(int tex_id, fe_vert_s *verts_p, int num_tris, int flags)
{
    long num_verts;
    lbool add_tex0and1 = 0;
    lbool textured;
    lbool is_static;
    lbool alpha;
    lbool gouraud;
    lbool is_linestrip;
    long prim;

    if (flags & STRIP_ALSO_LINES) {
        flags &= ~STRIP_ALSO_LINES;
        flags |= STRIP_LINES;
    }

    textured = flags & STRIP_TEXTURED;

    if (textured) {
        is_static = texture_mgr.is_static_texture(tex_id);
    } else {
        is_static = 1;
    }

    alpha = flags >> 1;
    alpha &= 1;
    gouraud = flags >> 2;
    gouraud &= 1;
    is_linestrip = flags >> 3;
    is_linestrip &= 1;
    prim = is_linestrip ? 2 : 4;
    g_blend_mode = alpha ? BLEND_MODE_CUTOUT_ALPHA : BLEND_MODE_SOLID;

    bms_s &bmt = blend_mode_table[g_blend_mode >> 20];
    Vif1_packet &vif1 = render_mgr.get_vif1_dma();      // our name
    long started_direct;
    QWdata q;
    QWdata q2;
    QWdata q3;
    fe_vert_s *v1;

    if (is_linestrip) {
        num_verts = num_tris + 1;
    } else {
        num_verts = num_tris + 2;
    }

    if (textured) {
        if (tex_id != g_last_tex_id) {
            if (!is_static) {
                if (texture_mgr.add_texture_to_list(tex_id)) {
                    render_mgr.add_mskpath3_texture_packet(tex_id, g_blend_mode >> 20);
                    g_last_blend_mode = g_blend_mode;

                    vif1.start_tag(1, 0, NULL);
                    vif1.start_direct();
                    vif1.add_direct_reg(SCE_GS_CLAMP_1, 5);
                    vif1.set_direct_eop();
                    vif1.end_direct();
                    vif1.end_tag();
                } else {
                    add_tex0and1 = 1;
                }
            } else {
                add_tex0and1 = 1;
            }
            g_last_tex_id = tex_id;
        } else {
            add_tex0and1 = 1;
        }
    }

    vif1.start_tag(1, 0, NULL);

    started_direct = 0;
    if (textured && add_tex0and1) {
        u_long tex0;

        vif1.start_direct();
        started_direct = 1;

        if (texture_mgr.has_alpha_channel(tex_id)) {
            tex0 = texture_mgr.get_tex0_registers(tex_id) | bmt.tcc;
        } else {
            tex0 = texture_mgr.get_tex0_registers(tex_id);
        }

        vif1.add_direct_reg(SCE_GS_TEX1_1, texture_mgr.get_tex1_registers(tex_id));
        vif1.add_direct_reg(SCE_GS_TEX0_1, tex0);
    }

    if (!started_direct) {
        vif1.start_direct();
        started_direct = 1;
    }

    vif1.add_direct_reg(SCE_GS_TEST_1, bmt.test);
    vif1.add_direct_reg(SCE_GS_ALPHA_1, bmt.alpha);
    g_last_blend_mode = g_blend_mode;

    if (started_direct) {
        vif1.set_direct_eop();
        vif1.end_direct();
    }

    vif1.align();
    vif1.add_nop(3);
    vif1.add_data(0x51000000 | (u_int) (num_verts * 3 + 1));

    strip_gif_tag.prim = SCE_GS_SET_PRIM(prim, gouraud, textured, 0, alpha, 0, 0, 0, 0);
    strip_gif_tag.nloop = num_verts;

    vif1.add_qword_data(&strip_gif_tag);

    q2.float32[2] = 1.0f;
    q2.ui32[3] = 0;

    q3.ui32[3] = 0x10000;

    v1 = verts_p;

    for (int i = 0; i < num_verts; i++) {
        ulong c;
        sceVu0IVECTOR result;                           // never used

        q2.float32[0] = v1->tu;
        q2.float32[1] = v1->tv;
        vif1.add_qword_data(&q2);

        c = v1->color;
        q.ui32[2] = (c >> 16) & 0xFF;
        q.ui32[1] = (c >> 8) & 0xFF;
        q.ui32[0] = c & 0xFF;
        q.ui32[3] = c >> 24;
        vif1.add_qword_data(&q);

        v1++;

        verts_p[i].position.w = 1.0f;
        sceVu0RotTransPers((int *) vif1.skip_qwords(1), camera_mgr.get_world_to_screen_matrix(), &verts_p[i].position.x, 0);
    }

    vif1.end_tag();
}

float da_scale = 25.0f;

/*
================
draw_world_space_down_arrow

Draws a pulsing triangle pointing down at pos, facing the camera
================
*/
void draw_world_space_down_arrow(Vec4 &pos)
{
    Matrix *mat_p = (Matrix *) &camera_mgr.get_world_to_camera_matrix();
    fe_vert_s verts[3];
    float s;
    float c;
    ulong colour;

    s = sinf(app_timer.get_total_time() * da_scale * geom3d::PI / 180.0f) * 126.0f + 128.0f;
    c = cosf(app_timer.get_total_time() * da_scale * geom3d::PI / 180.0f) * 126.0f + 128.0f;

    colour = (ulong) s | 0x00500000 | ((ulong) c << 8);

    verts[0].color = colour | 0x80000000;
    verts[1].color = colour | 0x40000000;
    verts[2].color = colour | 0x40000000;

    Vec3 x;
    Vec3 y;

    x.x = mat_p->m_elements.m_4x4[0][0];
    x.y = mat_p->m_elements.m_4x4[1][0];
    x.z = mat_p->m_elements.m_4x4[2][0];

    y.x = mat_p->m_elements.m_4x4[0][1];
    y.y = mat_p->m_elements.m_4x4[1][1];
    y.z = mat_p->m_elements.m_4x4[2][1];

    x *= 5.0f;
    y *= -20.0f;

    verts[0].position = pos;
    verts[1].position = pos + y - x;
    verts[2].position = pos + y + x;

    draw_world_space_strip(0, verts, 1, STRIP_ALPHA | STRIP_GOURAUD);
}

float bar_w = 30.0f;
float bar_h = 3.5f;
ulong bar_colour = 1627389951;
float x_bar = 20.0f;
float y_bar = 2.5f;
float max_bar_distance = 100.0f;
float bar_range_distance = 0.0f;

/*
================
draw_world_space_bar

Draws a camera-facing bar at pos split at value (0 to 1) between the full_id and empty_id textures
================
*/
void draw_world_space_bar(int full_id, int empty_id, float value, Vec4 &pos)
{
    Matrix *mat_p = (Matrix *) &camera_mgr.get_world_to_camera_matrix();
    Vec3 cam_pos = camera_mgr.get_current_camera().get_pos();
    float dist_to_pos;                                  // never read
    float new_w;
    float new_h;

    // guess: both numbers. The size was meant to depend on the distance, but nothing uses it
    dist_to_pos = pos.distance(cam_pos) * 0.01f;
    if (dist_to_pos > 1.0f) {
        dist_to_pos = 1.0f;
    }
    new_w = bar_w;
    new_h = bar_h;
    fe_vert_s verts[4];

    verts[0].color = verts[1].color = verts[2].color = verts[3].color = bar_colour;

    Vec3 x;
    Vec3 y;
    Vec3 x2;

    x.x = mat_p->m_elements.m_4x4[0][0];
    x.y = mat_p->m_elements.m_4x4[1][0];
    x.z = mat_p->m_elements.m_4x4[2][0];

    y.x = mat_p->m_elements.m_4x4[0][1];
    y.y = mat_p->m_elements.m_4x4[1][1];
    y.z = mat_p->m_elements.m_4x4[2][1];

    x2 = x;

    x *= new_w * 0.5f;
    x2 *= new_w * value;
    y *= new_h * 0.5f;

    x.length();
    y.length();

    verts[0].position = pos - y - x;
    verts[1].position = pos - y - x + x2;
    verts[2].position = pos + y - x;
    verts[3].position = pos + y - x + x2;

    verts[0].tu = 0.0f;
    verts[0].tv = 0.0f;
    verts[1].tu = value;
    verts[1].tv = 0.0f;
    verts[2].tu = 0.0f;
    verts[2].tv = 1.0f;
    verts[3].tu = value;
    verts[3].tv = 1.0f;

    draw_world_space_strip(full_id, verts, 2, STRIP_TEXTURED | STRIP_ALPHA | STRIP_GOURAUD);

    verts[0].position = pos - y - x + x2;
    verts[1].position = pos - y + x;
    verts[2].position = pos + y - x + x2;
    verts[3].position = pos + y + x;

    verts[0].tu = value;
    verts[0].tv = 0.0f;
    verts[1].tu = 1.0f;
    verts[1].tv = 0.0f;
    verts[2].tu = value;
    verts[2].tv = 1.0f;
    verts[3].tu = 1.0f;
    verts[3].tv = 1.0f;

    draw_world_space_strip(empty_id, verts, 2, STRIP_TEXTURED | STRIP_ALPHA | STRIP_GOURAUD);
}

float bubble_w = 16.0f;
float bubble_h = 16.0f;
ulong bubble_colour = 0xF0404040;
float max_bubble_distance = 500.0f;
float bubble_range_distance = 0.4f;

/*
================
draw_thought_bubble

Draws a camera-facing thought bubble with texture bubble_id at pos
================
*/
void draw_thought_bubble(int bubble_id, Vec4 &pos)
{
    Matrix *mat_p = (Matrix *) &camera_mgr.get_world_to_camera_matrix();
    Vec3 cam_pos = camera_mgr.get_current_camera().get_pos();
    float dist_to_pos;                                  // never read
    float new_w;
    float new_h;

    // guess: both numbers. The size was meant to depend on the distance, but nothing uses it
    dist_to_pos = pos.distance(cam_pos) * 0.01f;
    if (dist_to_pos > 1.0f) {
        dist_to_pos = 1.0f;
    }
    new_w = bubble_w;
    new_h = bubble_h;
    fe_vert_s verts[4];

    verts[0].color = verts[1].color = verts[2].color = verts[3].color = bubble_colour;

    Vec3 x;
    Vec3 y;
    Vec3 x2;

    x.x = mat_p->m_elements.m_4x4[0][0];
    x.y = mat_p->m_elements.m_4x4[1][0];
    x.z = mat_p->m_elements.m_4x4[2][0];

    y.x = mat_p->m_elements.m_4x4[0][1];
    y.y = mat_p->m_elements.m_4x4[1][1];
    y.z = mat_p->m_elements.m_4x4[2][1];

    x2 = x;

    x *= new_w * 0.5f;
    x2 *= new_w;
    y *= new_h * 0.5f;

    x.length();
    y.length();

    verts[0].position = pos - y - x;
    verts[1].position = pos - y - x + x2;
    verts[2].position = pos + y - x;
    verts[3].position = pos + y - x + x2;

    verts[0].tu = 0.0f;
    verts[0].tv = 0.0f;
    verts[1].tu = 1.0f;
    verts[1].tv = 0.0f;
    verts[2].tu = 0.0f;
    verts[2].tv = 1.0f;
    verts[3].tu = 1.0f;
    verts[3].tv = 1.0f;

    draw_world_space_strip(bubble_id, verts, 2, STRIP_TEXTURED | STRIP_ALPHA | STRIP_GOURAUD);
}
