// Image.cpp -- pictures in the menus: grids of textures, fixed UVs, and deformable sprites

#include "types.h"
#include "functions.h"
#include "globals.h"
#include "library.h"
#include "names.h"
#include "MiniFindpath.h"
#include "Vector.h"
#include "geom3d.h"
#include "../Items/Item.h"
#include "Image.h"
#include "Animator.h"
#include "List.h"

/*
================
ImageTextures::ImageTextures

An image may be cut into columns x rows textures. NULL for one without a picture
================
*/
ImageTextures::ImageTextures(const char *name_p, int columns, int rows)
{
    m_texture_ids_p = NULL;
    m_name_p = NULL;

    set(name_p, columns, rows);
}

/*
================
ImageTextures::set

Changes the picture; NULL takes it away. rows is -1 when there are as many as columns
================
*/
void ImageTextures::set(const char *name_p, int columns, int rows)
{
    if (m_name_p && name_p && strcasecmp(m_name_p, name_p) == 0) {
        return;
    }

    if (m_texture_ids_p) {
        free();
    }

    m_name_p = (char *) name_p;
    m_columns = columns;
    m_rows = rows == -1 ? columns : rows;

    if (name_p) {
        load(name_p);
    }
}

/*
================
ImageTextures::load

One texture is the file name_p itself, several have the letters a, b, c and so on behind it, row by row
================
*/
void ImageTextures::load(const char *name_p)
{
    m_name_p = (char *) name_p;
    m_texture_ids_p = (int *) dbg_malloc(0, m_rows * m_columns * sizeof(int), 113, __FILE__, (char *) name_p);

    for (int i = 0; i < m_rows * m_columns; i++) {
        char filename[128];

        if (m_rows == 1 && m_columns == 1) {
            strcpy(filename, name_p);
        } else {
            sprintf(filename, "%s%c", name_p, 'a' + i);
        }
        strcat(filename, ".tif");

        m_texture_ids_p[i] = texture_mgr.load_texture(filename, 0, false, NULL);
    }
}

/*
================
ImageTextures::render
================
*/
void ImageTextures::render(const Vec3 &pos, const Vec3 &size, const ItemColour &colour, VertexDeformer vertex_deformer)
{
    if (vertex_deformer) {
        render_deformable(pos, size, colour, vertex_deformer);
        return;
    }

    int *texture_ids_p = m_texture_ids_p;
    Vec4 pv1;
    Vec4 pv2;

    pv1.z = pv2.z = pos.z;
    Vec3 pos2 = pos;
    int height_inc = (int) (size.y / m_rows);

    for (int i = 0; i < m_rows; i++) {
        int width_inc;

        pos2.x = pos.x;
        width_inc = (int) (size.x / m_columns);
        for (int j = 0; j < m_columns; j++) {
            int texture_id = *texture_ids_p++;

            pv1.x = pos2.x;
            pos2.x += width_inc;
            pv2.x = pos2.x;
            pv1.y = pos2.y;
            pv2.y = pos2.y + height_inc;

            draw_panel_sprite_raw(pv1, pv2, colour.get_platform_adjusted_argb(), texture_id);
        }
        pos2.y += height_inc;
    }
}

/*
================
ImageTextures::render_fixed_uvs

Draws only the part of the first texture between m_uv1 and m_uv2
================
*/
void ImageTextures::render_fixed_uvs(const Vec3 &pos, const Vec3 &size, const ItemColour &colour)
{
    Vec4 pv1;
    Vec4 pv2;

    pv1.z = pv2.z = pos.z;
    pv1.x = pos.x;
    pv1.y = pos.y;
    pv2.x = pos.x + size.x;
    pv2.y = pos.y + size.y;

    draw_panel_sprite_raw_uv(pv1, pv2, colour.get_platform_adjusted_argb(), m_texture_ids_p[0], m_uv1, m_uv2);
}

/*
================
ImageTextures::render_deformable

As render, but vertex_deformer may move every corner of a net over the picture
================
*/
void ImageTextures::render_deformable(const Vec3 &pos, const Vec3 &size, const ItemColour &colour, VertexDeformer vertex_deformer)
{
    int *texture_ids_p = m_texture_ids_p;
    Vec3 pos2 = pos;
    int height_inc = (int) (size.y / m_rows);

    for (int i = 0; i < m_rows; i++) {
        int width_inc = (int) (size.x / m_columns);
        Vec3 size(width_inc, height_inc, 0.0f);

        pos2.x = pos.x;
        for (int j = 0; j < m_columns; j++) {
            int texture_id = *texture_ids_p++;

            render_deformable_sprite(pos2, size, colour.get_platform_adjusted_argb(), texture_id, vertex_deformer, 0.0f);
            pos2.x += width_inc;
        }
        pos2.y += height_inc;
    }
}

/*
================
ImageTextures::free
================
*/
void ImageTextures::free()
{
    if (m_texture_ids_p) {
        for (int i = 0; i < m_rows * m_columns; i++) {
            texture_mgr.free_texture(m_texture_ids_p[i]);
        }
        dbg_free(m_texture_ids_p);
        m_texture_ids_p = NULL;
    }
}

/*
================
Image::Image

The item becomes as large as the picture
================
*/
Image::Image(const char *name_p, int columns, int rows) : Item(NULL), m_image_textures(NULL, 1, -1)
{
    set_image(name_p, columns, rows);
    set_area(0.0f, 0.0f, get_image_textures().get_texture_width(0) * get_image_textures().get_num_columns(),
            get_image_textures().get_texture_height(0) * get_image_textures().get_num_rows());
}

/*
================
Image::~Image
================
*/
Image::~Image()
{
}

/*
================
Image::set_image
================
*/
void Image::set_image(const char *name_p, int columns, int rows)
{
    m_image_textures.set(name_p, columns, rows);
}

/*
================
Image::process
================
*/
bool Image::process()
{
    if (!Item::process()) {
        return false;
    }

    return post_process();
}

/*
================
Image::display
================
*/
bool Image::display()
{
    if (!Item::display()) {
        return false;
    }

    VertexDeformer vertex_deformer = test_flag(IMAGE_WAVY) ? wavy_deformer : NULL;
    Vec3 pos = get_client_pos() + get_pos();

    if (test_flag(ITEM_BEHIND)) {
        pos.z = 2621.4f;
    } else {
        pos.z = 655.35f;
    }

    if (test_flag(IMAGE_OVERRIDE_UVS)) {
        m_image_textures.render_fixed_uvs(pos, get_size(), get_colour());
    } else {
        m_image_textures.render(pos, get_size(), get_colour(), vertex_deformer);
    }
    // BUG: returns nothing
}

/*
================
Image::init

Does nothing
================
*/
void Image::init(int id)
{
}

static float g_time = 0.0f;

/*
================
wavy_deformer

Only the wave's time and angles are left of this: nothing moves the corner
================
*/
void wavy_deformer(fe_vert_s &vertex)
{
    float time = g_time;
    float phase_shift;
    float deform_x;
    float deform_y;

    g_time += 0.00025f;
    phase_shift = time * 0.075f;
    deform_x = vertex.tv * geom3d::TWICE_PI + phase_shift;
    deform_y = vertex.tu * geom3d::TWICE_PI * 2.0f + phase_shift;

    sinf(time * 0.025f);
    sinf(deform_x);
    sinf(deform_y);
}

/*
================
setup_vertex
================
*/
void setup_vertex(fe_vert_s &vertex, const Vec3 &pos, ulong colour, float u, float v)
{
    vertex.position = pos;
    vertex.color = colour;
    vertex.tu = u;
    vertex.tv = v;
}

/*
================
rotate_vertex

Turns the corner around 0, 0 and then moves it by rot_centre_pos
================
*/
void rotate_vertex(fe_vert_s &vertex, const Vec3 &rot_centre_pos, float sin_angle, float cos_angle)
{
    vertex.position.x = vertex.position.x * cos_angle - vertex.position.y * sin_angle;
    vertex.position.y = vertex.position.x * sin_angle + vertex.position.y * cos_angle;      // BUG: x is the new one already
    vertex.position += rot_centre_pos;
}

/*
================
render_deformable_sprite

Draws a texture as a net of 16 x 16 pieces, so that it can be bent. angle, in degrees, turns it around its middle
================
*/
void render_deformable_sprite(const Vec3 &position, const Vec3 &size, unsigned int colour, int texure_id,
        VertexDeformer vertex_deformer, float angle)
{
    float rad_angle = angle * geom3d::PI / 180.0f;
    float sin_angle = sinf(rad_angle);
    float cos_angle = cosf(rad_angle);
    float u_inc = 1.0f / 16.0f;
    Vec3 pos_inc;

    pos_inc.x = size.x * u_inc;
    pos_inc.y = size.y * u_inc;

    Vec3 half_size = size * 0.5f;
    Vec3 centre_pos = position + half_size;
    float u;
    float v = 0.0f;
    float v_next;
    Vec3 pos;
    Vec3 pos_next;

    pos.y = -half_size.y;
    pos.z = position.z;

    for (int j = 0; j < 16; j++) {
        u = 0.0f;
        v_next = v + u_inc;
        pos.x = -half_size.x;
        pos_next.y = pos.y + pos_inc.y;

        fe_vert_s vertices[34];
        fe_vert_s *vertex_p = vertices;

        for (int i = 0; i <= 16; i++) {
            pos_next.x = pos.x;

            setup_vertex(*vertex_p, pos, colour, u, v);
            vertex_deformer(*vertex_p);
            rotate_vertex(*vertex_p, centre_pos, sin_angle, cos_angle);
            vertex_p++;

            setup_vertex(*vertex_p, pos_next, colour, u, v_next);
            vertex_deformer(*vertex_p);
            rotate_vertex(*vertex_p, centre_pos, sin_angle, cos_angle);
            vertex_p++;

            u += u_inc;
            pos.x += pos_inc.x;
        }

        draw_screen_space_strip(texure_id, vertices, 32, STRIP_TEXTURED | STRIP_ALPHA | STRIP_GOURAUD);

        v = v_next;
        pos.y = pos_next.y;
    }
}
