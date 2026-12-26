// Matrix.cpp -- 4 x 4 matrices in the order of OpenGL. The short functions are in Matrix.h
//
// m_4x4[0][0] to [2][2] turn and scale, m_4x4[3][0] to [3][2] move. The functions with gl in their names work like OpenGL's: what they do
// happens to a point before everything that the matrix did already

#include "types.h"
#include "functions.h"
#include "globals.h"
#include "library.h"
#include "Matrix.h"
#include "Vector.h"

/*
================
Matrix::Matrix
================
*/
Matrix::Matrix(const Matrix &matrix)
{
    *this = matrix;
}

/*
================
Matrix::Matrix

From its sixteen numbers, one row after the other
================
*/
Matrix::Matrix(float m0, float m1, float m2, float m3, float m4, float m5, float m6, float m7,
        float m8, float m9, float m10, float m11, float m12, float m13, float m14, float m15)
{
    m_elements.m_4x4[0][0] = m0;
    m_elements.m_4x4[0][1] = m1;
    m_elements.m_4x4[0][2] = m2;
    m_elements.m_4x4[0][3] = m3;
    m_elements.m_4x4[1][0] = m4;
    m_elements.m_4x4[1][1] = m5;
    m_elements.m_4x4[1][2] = m6;
    m_elements.m_4x4[1][3] = m7;
    m_elements.m_4x4[2][0] = m8;
    m_elements.m_4x4[2][1] = m9;
    m_elements.m_4x4[2][2] = m10;
    m_elements.m_4x4[2][3] = m11;
    m_elements.m_4x4[3][0] = m12;
    m_elements.m_4x4[3][1] = m13;
    m_elements.m_4x4[3][2] = m14;
    m_elements.m_4x4[3][3] = m15;
}

/*
================
Matrix::do_glTranslatef
================
*/
void Matrix::do_glTranslatef(float x, float y, float z)
{
    int_translate(Vec3(x, y, z));
}

/*
================
Matrix::do_glScalef
================
*/
void Matrix::do_glScalef(float x, float y, float z)
{
    int_scale(Vec3(x, y, z));
}

/*
================
Matrix::do_glRotatef

Turns around the axis (x, y, z), which can have any length but 0
================
*/
void Matrix::do_glRotatef(float degrees, float x, float y, float z)
{
    int_rotate(degrees, Vec3(x, y, z));
}

/*
================
Matrix::do_gluLookAt

The view of a camera at from that looks to at, with up at the top of the picture
================
*/
void Matrix::do_gluLookAt(float from_x, float from_y, float from_z, float at_x, float at_y, float at_z, float up_x, float up_y, float up_z)
{
    int_lookat(Vec3(from_x, from_y, from_z), Vec3(at_x, at_y, at_z), Vec3(up_x, up_y, up_z));
}

/*
================
Matrix::int_translate
================
*/
void Matrix::int_translate(const Vec3 &vec)
{
    float new_row[4];
    ulong i;

    for (i = 0; i < 4; i++) {
        new_row[i] = m_elements.m_16[i] * vec.x +
                m_elements.m_16[4 + i] * vec.y +
                m_elements.m_16[8 + i] * vec.z +
                m_elements.m_16[12 + i];
    }

    for (i = 0; i < 4; i++) {
        m_elements.m_16[12 + i] = new_row[i];
    }
}

/*
================
Matrix::int_scale
================
*/
void Matrix::int_scale(const Vec3 &vec)
{
    ulong i;

    for (i = 0; i < 4; i++) {
        m_elements.m_16[i] *= vec.x;
        m_elements.m_16[4 + i] *= vec.y;
        m_elements.m_16[8 + i] *= vec.z;
    }
}

/*
================
Matrix::int_rotate
================
*/
void Matrix::int_rotate(float degrees, const Vec3 &vec)
{
    Matrix matrix;
    float rads;
    float cos_val;
    float sin_val;
    float ab, bc, ca;
    float t;
    float av[4];
    float axis[4];
    float oolength;

    av[0] = vec.x;
    av[1] = vec.y;
    av[2] = vec.z;
    av[3] = 0.0f;

    oolength = 1.0f / sqrtf(av[0] * av[0] + av[1] * av[1] + av[2] * av[2]);
    axis[0] = av[0] * oolength;
    axis[1] = av[1] * oolength;
    axis[2] = av[2] * oolength;
    axis[3] = 0.0f;

    rads = degrees * 3.1415927f / 180.0f;

    sin_val = sinf(rads);
    cos_val = cosf(rads);

    ab = axis[0] * axis[1] * (1.0f - cos_val);
    bc = axis[1] * axis[2] * (1.0f - cos_val);
    ca = axis[2] * axis[0] * (1.0f - cos_val);

    matrix.m_elements.m_4x4[0][3] = matrix.m_elements.m_4x4[1][3] = matrix.m_elements.m_4x4[2][3] =
    matrix.m_elements.m_4x4[3][0] = matrix.m_elements.m_4x4[3][1] = matrix.m_elements.m_4x4[3][2] = 0.0f;
    matrix.m_elements.m_4x4[3][3] = 1.0f;

    t = axis[0] * axis[0];
    matrix.m_elements.m_4x4[0][0] = t + cos_val * (1.0f - t);
    matrix.m_elements.m_4x4[2][1] = bc - axis[0] * sin_val;
    matrix.m_elements.m_4x4[1][2] = bc + axis[0] * sin_val;

    t = axis[1] * axis[1];
    matrix.m_elements.m_4x4[1][1] = t + cos_val * (1.0f - t);
    matrix.m_elements.m_4x4[2][0] = ca + axis[1] * sin_val;
    matrix.m_elements.m_4x4[0][2] = ca - axis[1] * sin_val;

    t = axis[2] * axis[2];
    matrix.m_elements.m_4x4[2][2] = t + cos_val * (1.0f - t);
    matrix.m_elements.m_4x4[1][0] = ab - axis[2] * sin_val;
    matrix.m_elements.m_4x4[0][1] = ab + axis[2] * sin_val;

    do_glMultMatrixf(matrix);
}

/*
================
Matrix::int_lookat
================
*/
void Matrix::int_lookat(const Vec3 &the_from, const Vec3 &the_at, const Vec3 &the_up)
{
    Vec3 forward;
    Vec3 up;
    Vec3 side;
    Matrix matrix;

    forward = the_at - the_from;
    up = the_up;

    forward.normalize();
    up.normalize();

    side = forward.cross(up);
    side.normalize();

    up = side.cross(forward);

    matrix.m_elements.m_4x4[0][0] = side.x;
    matrix.m_elements.m_4x4[1][0] = side.y;
    matrix.m_elements.m_4x4[2][0] = side.z;
    matrix.m_elements.m_4x4[3][0] = 0.0f;

    matrix.m_elements.m_4x4[0][1] = up.x;
    matrix.m_elements.m_4x4[1][1] = up.y;
    matrix.m_elements.m_4x4[2][1] = up.z;
    matrix.m_elements.m_4x4[3][1] = 0.0f;

    matrix.m_elements.m_4x4[0][2] = -forward.x;
    matrix.m_elements.m_4x4[1][2] = -forward.y;
    matrix.m_elements.m_4x4[2][2] = -forward.z;
    matrix.m_elements.m_4x4[3][2] = 0.0f;

    matrix.m_elements.m_4x4[0][3] = matrix.m_elements.m_4x4[1][3] = matrix.m_elements.m_4x4[2][3] = 0.0f;
    matrix.m_elements.m_4x4[3][3] = 1.0f;

    do_glMultMatrixf(matrix);
    int_translate(-the_from);
}

/*
================
Matrix::invert

The inverse, by Gauss and Jordan: the matrix and the identity stand side by side, and the steps that turn the first into the identity turn
the second into the inverse. BUG: the rotation goes in with rows and columns exchanged, the translation doesn't. So the translation of the
result is only right when the matrix doesn't rotate
================
*/
Matrix Matrix::invert() const
{
    Matrix invert_matrix;
    double augmented[8][4];                                      // the column comes first, then the row
    slong i;
    slong j;
    slong k;
    slong pivot;
    lbool pivot_ok;
    double scale;
    double temp;

    augmented[0][0] = m_elements.m_4x4[0][0];
    augmented[1][0] = m_elements.m_4x4[0][1];
    augmented[2][0] = m_elements.m_4x4[0][2];
    augmented[3][0] = m_elements.m_4x4[3][0];

    augmented[0][1] = m_elements.m_4x4[1][0];
    augmented[1][1] = m_elements.m_4x4[1][1];
    augmented[2][1] = m_elements.m_4x4[1][2];
    augmented[3][1] = m_elements.m_4x4[3][1];

    augmented[0][2] = m_elements.m_4x4[2][0];
    augmented[1][2] = m_elements.m_4x4[2][1];
    augmented[2][2] = m_elements.m_4x4[2][2];
    augmented[3][2] = m_elements.m_4x4[3][2];

    augmented[0][3] = m_elements.m_4x4[0][3];
    augmented[1][3] = m_elements.m_4x4[1][3];
    augmented[2][3] = m_elements.m_4x4[2][3];
    augmented[3][3] = m_elements.m_4x4[3][3];

    augmented[4][0] = 1.0;
    augmented[5][0] = 0.0;
    augmented[6][0] = 0.0;
    augmented[7][0] = 0.0;

    augmented[4][1] = 0.0;
    augmented[5][1] = 1.0;
    augmented[6][1] = 0.0;
    augmented[7][1] = 0.0;

    augmented[4][2] = 0.0;
    augmented[5][2] = 0.0;
    augmented[6][2] = 1.0;
    augmented[7][2] = 0.0;

    augmented[4][3] = 0.0;
    augmented[5][3] = 0.0;
    augmented[6][3] = 0.0;
    augmented[7][3] = 1.0;

    // Everything below the diagonal becomes 0
    for (i = 0; i < 4; i++) {
        // A row whose number in this column isn't 0 comes up
        pivot_ok = 0;
        for (j = i; j < 4 && !pivot_ok; j++) {
            if (augmented[i][j] != 0.0) {
                pivot = j;
                pivot_ok = 1;
            }
        }

        for (j = 0; j < 8; j++) {
            temp = augmented[j][i];
            augmented[j][i] = augmented[j][pivot];
            augmented[j][pivot] = temp;
        }

        for (j = i + 1; j < 4; j++) {
            scale = augmented[i][j] / augmented[i][i];
            for (k = 0; k < 8; k++) {
                augmented[k][j] -= augmented[k][i] * scale;
            }
        }
    }

    // And everything above it
    for (i = 3; i > 0; i--) {
        for (j = i - 1; j >= 0; j--) {
            scale = augmented[i][j] / augmented[i][i];
            for (k = 0; k < 8; k++) {
                augmented[k][j] -= augmented[k][i] * scale;
            }
        }
    }

    // The diagonal itself becomes 1
    for (i = 0; i < 4; i++) {
        if (augmented[i][i] == 0.0) {
            // nothing under this test in the release. guess: that it was an if
        }
        scale = 1.0 / augmented[i][i];
        for (j = 0; j < 8; j++) {
            augmented[j][i] *= scale;
        }
    }

    invert_matrix.m_elements.m_4x4[0][0] = augmented[4][0];
    invert_matrix.m_elements.m_4x4[0][1] = augmented[5][0];
    invert_matrix.m_elements.m_4x4[0][2] = augmented[6][0];
    invert_matrix.m_elements.m_4x4[3][0] = augmented[7][0];

    invert_matrix.m_elements.m_4x4[1][0] = augmented[4][1];
    invert_matrix.m_elements.m_4x4[1][1] = augmented[5][1];
    invert_matrix.m_elements.m_4x4[1][2] = augmented[6][1];
    invert_matrix.m_elements.m_4x4[3][1] = augmented[7][1];

    invert_matrix.m_elements.m_4x4[2][0] = augmented[4][2];
    invert_matrix.m_elements.m_4x4[2][1] = augmented[5][2];
    invert_matrix.m_elements.m_4x4[2][2] = augmented[6][2];
    invert_matrix.m_elements.m_4x4[3][2] = augmented[7][2];

    invert_matrix.m_elements.m_4x4[0][3] = augmented[4][3];
    invert_matrix.m_elements.m_4x4[1][3] = augmented[5][3];
    invert_matrix.m_elements.m_4x4[2][3] = augmented[6][3];
    invert_matrix.m_elements.m_4x4[3][3] = augmented[7][3];

    return invert_matrix;
}

/*
================
Matrix::operator*

The matrix that does what mat does and then what this one does. The last column of both isn't read, and is 0, 0, 0, 1 in the result
================
*/
Matrix Matrix::operator*(const Matrix &mat)
{
    Matrix result;
    ulong i;
    ulong j;

    for (i = 0; i < 3; i++) {
        for (j = 0; j < 3; j++) {
            result.m_elements.m_4x4[j][i] = m_elements.m_4x4[j][0] * mat.m_elements.m_4x4[0][i] +
                    m_elements.m_4x4[j][1] * mat.m_elements.m_4x4[1][i] +
                    m_elements.m_4x4[j][2] * mat.m_elements.m_4x4[2][i];
        }
    }

    result.m_elements.m_4x4[3][0] = m_elements.m_4x4[0][0] * mat.m_elements.m_4x4[3][0] +
            m_elements.m_4x4[0][1] * mat.m_elements.m_4x4[3][1] +
            m_elements.m_4x4[0][2] * mat.m_elements.m_4x4[3][2] +
            m_elements.m_4x4[3][0];
    result.m_elements.m_4x4[3][1] = m_elements.m_4x4[1][0] * mat.m_elements.m_4x4[3][0] +
            m_elements.m_4x4[1][1] * mat.m_elements.m_4x4[3][1] +
            m_elements.m_4x4[1][2] * mat.m_elements.m_4x4[3][2] +
            m_elements.m_4x4[3][1];
    result.m_elements.m_4x4[3][2] = m_elements.m_4x4[2][0] * mat.m_elements.m_4x4[3][0] +
            m_elements.m_4x4[2][1] * mat.m_elements.m_4x4[3][1] +
            m_elements.m_4x4[2][2] * mat.m_elements.m_4x4[3][2] +
            m_elements.m_4x4[3][2];

    return result;
}

/*
================
Matrix::normal_multiply

The direction that vec has behind this matrix: it is turned and scaled, not moved. w of the result isn't set
================
*/
Vec4 Matrix::normal_multiply(const Vec4 &vec)
{
    Vec4 result;

    result.x = m_elements.m_4x4[0][0] * vec.x +
            m_elements.m_4x4[0][1] * vec.y +
            m_elements.m_4x4[0][2] * vec.z;

    result.y = m_elements.m_4x4[1][0] * vec.x +
            m_elements.m_4x4[1][1] * vec.y +
            m_elements.m_4x4[1][2] * vec.z;

    result.z = m_elements.m_4x4[2][0] * vec.x +
            m_elements.m_4x4[2][1] * vec.y +
            m_elements.m_4x4[2][2] * vec.z;

    return result;
}

/*
================
Matrix::vector_untransform

Turns a direction back, the opposite of normal_multiply. Only for a matrix that doesn't scale. w of the result isn't set
================
*/
Vec4 Matrix::vector_untransform(const Vec4 &vector)
{
    Vec4 result;

    result.x = m_elements.m_4x4[0][0] * vector.x +
            m_elements.m_4x4[1][0] * vector.y +
            m_elements.m_4x4[2][0] * vector.z;

    result.y = m_elements.m_4x4[0][1] * vector.x +
            m_elements.m_4x4[1][1] * vector.y +
            m_elements.m_4x4[2][1] * vector.z;

    result.z = m_elements.m_4x4[0][2] * vector.x +
            m_elements.m_4x4[1][2] * vector.y +
            m_elements.m_4x4[2][2] * vector.z;

    return result;
}

/*
================
Matrix::get_x_axis
================
*/
void Matrix::get_x_axis(Vec3 &result)
{
    result.set(m_elements.m_4x4[0][0], m_elements.m_4x4[1][0], m_elements.m_4x4[2][0]);
}

/*
================
Matrix::get_y_axis
================
*/
void Matrix::get_y_axis(Vec3 &result)
{
    result.set(m_elements.m_4x4[0][1], m_elements.m_4x4[1][1], m_elements.m_4x4[2][1]);
}

/*
================
Matrix::get_z_axis
================
*/
void Matrix::get_z_axis(Vec3 &result)
{
    result.set(m_elements.m_4x4[0][2], m_elements.m_4x4[1][2], m_elements.m_4x4[2][2]);
}

/*
================
Matrix::get_translation
================
*/
void Matrix::get_translation(Vec3 &result)
{
    result.set(m_elements.m_4x4[3][0], m_elements.m_4x4[3][1], m_elements.m_4x4[3][2]);
}

/*
================
Matrix::set_x_axis
================
*/
void Matrix::set_x_axis(const Vec3 &v)
{
    m_elements.m_4x4[0][0] = v.x;
    m_elements.m_4x4[1][0] = v.y;
    m_elements.m_4x4[2][0] = v.z;
}

/*
================
Matrix::set_y_axis
================
*/
void Matrix::set_y_axis(const Vec3 &v)
{
    m_elements.m_4x4[0][1] = v.x;
    m_elements.m_4x4[1][1] = v.y;
    m_elements.m_4x4[2][1] = v.z;
}

/*
================
Matrix::set_z_axis
================
*/
void Matrix::set_z_axis(const Vec3 &v)
{
    m_elements.m_4x4[0][2] = v.x;
    m_elements.m_4x4[1][2] = v.y;
    m_elements.m_4x4[2][2] = v.z;
}

/*
================
Matrix::set_translation
================
*/
void Matrix::set_translation(const Vec3 &v)
{
    m_elements.m_4x4[3][0] = v.x;
    m_elements.m_4x4[3][1] = v.y;
    m_elements.m_4x4[3][2] = v.z;
}

/*
================
Matrix::make_matrix

The matrix of something at point that looks in this direction, with up roughly above it
================
*/
void Matrix::make_matrix(const Vec3 &point, const Vec3 &direction, const Vec3 &up)
{
    Vec3 side = direction.cross(up);
    Vec3 new_up = side.cross(direction);

    set_z_axis(direction.unit());
    set_x_axis(side.unit());
    set_y_axis(new_up.unit());
    set_translation(point);
}
