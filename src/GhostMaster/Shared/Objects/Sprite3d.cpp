// Sprite3d.cpp -- pictures in the level that always face the camera, in up to 16 layers

#include "types.h"
#include "functions.h"
#include "globals.h"
#include "library.h"
#include "names.h"
#include "Vector.h"
#include "Target.h"
#include "entity.h"
#include "CameraMgr.h"
#include "Matrix.h"
#include "List.h"
#include "Sprite3d.h"
#include "MiniFindpath.h"

Runtimeinfo Sprite3d::m_classSprite3d = { "Sprite3d", &Entity::m_classEntity };

/*
================
Sprite3d::get_runtime_info
================
*/
Runtimeinfo *Sprite3d::get_runtime_info() const
{
    return &m_classSprite3d;
}

/*
================
new_sprite3d
================
*/
Sprite3d *new_sprite3d()
{
    Vec3 pos(0.0f, 0.0f, 0.0f);
    Sprite3d *sprite_p;

    sprite_p = new Sprite3d;
    sprite_p->set_name("Sprite3d");
    object_mgr.add_object(sprite_p);
    sprite_p->init(pos);
    return sprite_p;
}

/*
================
Sprite3d::Sprite3d
================
*/
Sprite3d::Sprite3d()
{
    m_num_layers = 0;
}

/*
================
Sprite3d::~Sprite3d
================
*/
Sprite3d::~Sprite3d()
{
}

/*
================
Sprite3d::execute

Follows the target
================
*/
void Sprite3d::execute()
{
    Vec3 pos = get_pos();
    Vec3 new_pos = m_target.get_pos() + m_base_offset;

    new_pos -= pos;
    move_by(new_pos);
    set_rendered_centre_and_radius((Vec4 &) get_pos(), 10.0f);
}

/*
================
Sprite3d::render

Draws the layers one behind the other, each a little nearer to the camera
================
*/
void Sprite3d::render()
{
    if (m_target.get_actor() && !m_target.get_actor()->in_focus()) {
        return;
    }

    Vec4 base_pos = (Vec4 &) get_pos();
    fe_vert_s verts[4];
    Vec3 x_axis;
    Vec3 y_axis;
    Vec3 z_axis;
    Vec3 x;
    Vec3 y;
    sceVu0FMATRIX &camera_matrix = camera_mgr.get_world_to_camera_matrix();    // our name

    x_axis.x = camera_matrix[0][0];
    x_axis.y = camera_matrix[1][0];
    x_axis.z = camera_matrix[2][0];

    y_axis.x = camera_matrix[0][1];
    y_axis.y = camera_matrix[1][1];
    y_axis.z = camera_matrix[2][1];

    z_axis.x = -camera_matrix[0][2];
    z_axis.y = -camera_matrix[1][2];
    z_axis.z = -camera_matrix[2][2];

    for (int i = 0; i < m_num_layers; i++) {
        sprite3d_layer_s &layer = m_layers[i];            // our name

        verts[0].color = verts[1].color = verts[2].color = verts[3].color = layer.colour;

        x = x_axis * (layer.size.x * 0.5f);
        y = y_axis * (layer.size.y * 0.5f);

        Vec3 pos = base_pos + x_axis * layer.offset.x + y_axis * layer.offset.y;

        verts[0].position = pos - y - x;
        verts[1].position = pos - y + x;

        verts[2].position = pos + y - x;
        verts[3].position = pos + y + x;

        verts[0].tu = layer.uvs[0].x;
        verts[0].tv = layer.uvs[0].y;

        verts[1].tu = layer.uvs[1].x;
        verts[1].tv = layer.uvs[0].y;

        verts[2].tu = layer.uvs[0].x;
        verts[2].tv = layer.uvs[1].y;

        verts[3].tu = layer.uvs[1].x;
        verts[3].tv = layer.uvs[1].y;

        draw_world_space_strip(layer.tex_id, verts, 2, STRIP_TEXTURED | STRIP_ALPHA | STRIP_GOURAUD);

        base_pos += z_axis * 0.2f;
    }
}

/*
================
Sprite3d::add_layer

Another picture with the place, the size and the part of the texture that the last layer has
================
*/
lbool Sprite3d::add_layer(int tex_id, ulong colour)
{
    lbool ret;

    if (m_num_layers) {
        sprite3d_layer_s &layer = m_layers[m_num_layers - 1];    // our name

        ret = add_layer(tex_id, layer.offset.x, layer.offset.y, layer.size.x, layer.size.y, layer.uvs[0].x, layer.uvs[0].y,
                layer.uvs[1].x, layer.uvs[1].y, colour);
    } else {
        ret = add_layer(tex_id, 0.0f, 0.0f, -1.0f, -1.0f, 0.0f, 0.0f, 1.0f, 1.0f, colour);
    }
    return ret;
}

/*
================
Sprite3d::add_layer

xo and yo move the picture on the screen. A negative w or h stands for the size of the texture. 0 when there are 16 layers
================
*/
lbool Sprite3d::add_layer(int tex_id, float xo, float yo, float w, float h, float u1, float v1, float u2, float v2, ulong colour)
{
    if (m_num_layers == 16) {
        return 0;
    }

    sprite3d_layer_s &layer = m_layers[m_num_layers];

    layer.colour = colour;

    layer.uvs[0].x = u1;
    layer.uvs[0].y = v1;
    layer.uvs[1].x = u2;
    layer.uvs[1].y = v2;

    layer.offset.x = xo;
    layer.offset.y = yo;

    layer.tex_id = tex_id;

    layer.size.x = w < 0.0f ? texture_mgr.get_texture_width(tex_id) : w;
    layer.size.y = h < 0.0f ? texture_mgr.get_texture_height(tex_id) : h;

    m_num_layers++;
    return 1;
}

/*
================
Sprite3d::set_target
================
*/
void Sprite3d::set_target(Actor *actor_p, int limb_index)
{
    m_target.set(actor_p, limb_index, 1.0f);
}

/*
================
Sprite3d::set_target
================
*/
void Sprite3d::set_target(Entity *entity_p)
{
    m_target.set(entity_p, NULL);
}

/*
================
Sprite3d::init
================
*/
void Sprite3d::init(Matrix &matrix)
{
    Entity::init("Sprite3d", matrix);
}

/*
================
Sprite3d::init
================
*/
void Sprite3d::init(Vec3 &pos)
{
    Matrix matrix;

    matrix.do_glLoadIdentity();
    matrix.set_translation(pos);
    init(matrix);
}

/*
================
Sprite3d::display_debug_info
================
*/
int Sprite3d::display_debug_info()
{
    Entity::display_debug_info();
    return 0;
}
