// Matrix.h -- 4 x 4 matrices in the order of OpenGL
#ifndef MATRIX_H
#define MATRIX_H

#include "types.h"

inline Matrix::Matrix()
{
    do_glLoadIdentity();
}

inline Matrix::~Matrix()
{
}

inline Matrix &Matrix::operator=(const Matrix &matrix)
{
    memcpy(this, &matrix, sizeof(Matrix));
    return *this;
}

inline void Matrix::do_glLoadIdentity()
{
    m_elements.m_4x4[0][0] = m_elements.m_4x4[1][1] = m_elements.m_4x4[2][2] = m_elements.m_4x4[3][3] = 1.0f;

    m_elements.m_4x4[0][1] = m_elements.m_4x4[0][2] = m_elements.m_4x4[0][3] =
    m_elements.m_4x4[1][0] = m_elements.m_4x4[1][2] = m_elements.m_4x4[1][3] =
    m_elements.m_4x4[2][0] = m_elements.m_4x4[2][1] = m_elements.m_4x4[2][3] =
    m_elements.m_4x4[3][0] = m_elements.m_4x4[3][1] = m_elements.m_4x4[3][2] = 0.0f;
}

// Puts the other matrix in front of this one: a point goes through it first
inline void Matrix::do_glMultMatrixf(const Matrix &matrix)
{
    ulong i;
    ulong j;
    Matrix result;

    for (i = 0; i < 16; i += 4) {
        for (j = 0; j < 4; j++) {
            result.m_elements.m_16[i + j] = matrix.m_elements.m_16[i] * m_elements.m_16[j] +
                    matrix.m_elements.m_16[i + 1] * m_elements.m_16[4 + j] +
                    matrix.m_elements.m_16[i + 2] * m_elements.m_16[8 + j] +
                    matrix.m_elements.m_16[i + 3] * m_elements.m_16[12 + j];
        }
    }
    *this = result;
}

inline void Matrix::do_glScalef(const Vec3 &scale)
{
    int_scale(scale);
}

inline void Matrix::do_glRotatef(float degrees, const Vec3 &axis)
{
    int_rotate(degrees, axis);
}

inline Matrix Matrix::transposed()
{
    Matrix result;

    for (int i = 0; i < 4; i++) {
        for (int j = 0; j < 4; j++) {
            result.m_elements.m_4x4[i][j] = m_elements.m_4x4[j][i];
        }
    }
    return result;
}

inline void Matrix::transpose()
{
    *this = transposed();
}

// Looks from the_from to the_at. The matrix has to be the identity before, as in OpenGL
inline void Matrix::do_gluLookAt(const Vec3 &the_from, const Vec3 &the_at, const Vec3 &the_up)
{
    int_lookat(the_from, the_at, the_up);
}

// Works out the inverse matrix by turning a copy of this one into the identity, row by row. Returns 1, also when there is none
inline lbool Matrix::r_gluInvertMatrixf(Matrix &inverse)
{
    int i;
    int j;
    int k;
    int swap;
    float t;
    Matrix temp;

    temp = *this;
    inverse.do_glLoadIdentity();

    for (i = 0; i < 4; i++) {
        // the largest element of this column
        swap = i;
        for (j = i + 1; j < 4; j++) {
            if ((temp.m_elements.m_4x4[j][i] > 0.0f ? temp.m_elements.m_4x4[j][i] : -temp.m_elements.m_4x4[j][i])
                > (temp.m_elements.m_4x4[i][i] > 0.0f ? temp.m_elements.m_4x4[i][i] : -temp.m_elements.m_4x4[i][i])) {
                swap = j;
            }
        }

        if (swap != i) {
            for (k = 0; k < 4; k++) {
                t = temp.m_elements.m_4x4[i][k];
                temp.m_elements.m_4x4[i][k] = temp.m_elements.m_4x4[swap][k];
                temp.m_elements.m_4x4[swap][k] = t;

                t = inverse.m_elements.m_16[i * 4 + k];
                inverse.m_elements.m_16[i * 4 + k] = inverse.m_elements.m_16[swap * 4 + k];
                inverse.m_elements.m_16[swap * 4 + k] = t;
            }
        }

        if (temp.m_elements.m_4x4[i][i] == 0.0f) {
            // nothing under this test in the release
        }
        t = temp.m_elements.m_4x4[i][i];

        for (k = 0; k < 4; k++) {
            temp.m_elements.m_4x4[i][k] /= t;
            inverse.m_elements.m_16[i * 4 + k] /= t;
        }
        for (j = 0; j < 4; j++) {
            if (j != i) {
                t = temp.m_elements.m_4x4[j][i];
                for (k = 0; k < 4; k++) {
                    temp.m_elements.m_4x4[j][k] -= temp.m_elements.m_4x4[i][k] * t;
                    inverse.m_elements.m_16[j * 4 + k] -= inverse.m_elements.m_16[i * 4 + k] * t;
                }
            }
        }
    }
    return 1;
}

// Exchanges rows and columns of the rotation, for the programs of the vector unit. The place isn't changed
inline void Matrix::to_bobspace()
{
    {
        float xchg_m_temp = m_elements.m_4x4[0][1];
        m_elements.m_4x4[0][1] = m_elements.m_4x4[1][0];
        m_elements.m_4x4[1][0] = xchg_m_temp;
    }
    {
        float xchg_m_temp = m_elements.m_4x4[0][2];
        m_elements.m_4x4[0][2] = m_elements.m_4x4[2][0];
        m_elements.m_4x4[2][0] = xchg_m_temp;
    }
    {
        float xchg_m_temp = m_elements.m_4x4[1][2];
        m_elements.m_4x4[1][2] = m_elements.m_4x4[2][1];
        m_elements.m_4x4[2][1] = xchg_m_temp;
    }
}

#endif
