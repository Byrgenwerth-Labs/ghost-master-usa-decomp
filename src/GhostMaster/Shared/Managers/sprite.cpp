// sprite.cpp -- a flat picture that always faces the camera

#include "types.h"
#include "functions.h"
#include "globals.h"
#include "library.h"

/*
================
Sprite::render

Works out the matrix that turns the picture by its angle, if it has one, and puts the sprite into the list of what is drawn
================
*/
void Sprite::render()
{
    if (rotate != 0.0f) {
        float sintheta;
        float costheta;

        sintheta = sinf(rotate);
        costheta = cosf(rotate);

        m_rotation_matrix.m_elements.m_4x4[1][1] = m_rotation_matrix.m_elements.m_4x4[0][0] = costheta;
        m_rotation_matrix.m_elements.m_4x4[0][1] = sintheta;
        m_rotation_matrix.m_elements.m_4x4[1][0] = -sintheta;

        m_rotation_matrix.m_elements.m_4x4[0][2] = m_rotation_matrix.m_elements.m_4x4[0][3] = m_rotation_matrix.m_elements.m_4x4[1][2] =
                m_rotation_matrix.m_elements.m_4x4[1][3] = m_rotation_matrix.m_elements.m_4x4[2][0] = m_rotation_matrix.m_elements.m_4x4[2][1] =
                m_rotation_matrix.m_elements.m_4x4[2][3] = m_rotation_matrix.m_elements.m_4x4[3][0] = m_rotation_matrix.m_elements.m_4x4[3][1] =
                m_rotation_matrix.m_elements.m_4x4[3][2] = 0.0f;
        m_rotation_matrix.m_elements.m_4x4[2][2] = m_rotation_matrix.m_elements.m_4x4[3][3] = 1.0f;
    }

    render_mgr.add_sprite_to_display_list(this);
}
