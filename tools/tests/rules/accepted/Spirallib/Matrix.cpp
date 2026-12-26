// Matrix.cpp -- example for tools/rules.c: an empty if in an optimised file, with an entry in accepted.csv. The function matches with it and not without it
#include "types.h"
#include "functions.h"
#include "globals.h"
#include "library.h"
#include "Matrix.h"
#include "Vector.h"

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
        if (augmented[i][i] == 0.0) {    //! R17
            // nothing under this test in the release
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
