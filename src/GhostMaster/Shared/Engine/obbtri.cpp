// obbtri.cpp -- does a triangle touch a box that stands at any angle?

#include "types.h"
#include "functions.h"
#include "globals.h"
#include "library.h"

/*
================
tri_intersects_obb

obb_axis has the three axes of the box one behind the other, obb_extents half of its size along each of them. Returns 0 when the triangle
touches the box, otherwise the number of the axis that separates them. TestTriObb gets a small movement for both, because it's made for things
that move
================
*/
unsigned int tri_intersects_obb(float *tript1, float *tript2, float *tript3, float *obb_centre, float *obb_axis,
        float *obb_extents)
{
    MgcVector3 triVel;
    MgcVector3 A[4];
    MgcVector3 boxVel;
    MgcVector3 tri[3];
    const MgcVector3 *tri_p[3];
    const MgcVector3 *A_p[4];

    tri[0][0] = tript1[0];
    tri[0][1] = tript1[1];
    tri[0][2] = tript1[2];
    tri[1][0] = tript2[0];
    tri[1][1] = tript2[1];
    tri[1][2] = tript2[2];
    tri[2][0] = tript3[0];
    tri[2][1] = tript3[1];
    tri[2][2] = tript3[2];
    tri_p[0] = &tri[0];
    tri_p[1] = &tri[1];
    tri_p[2] = &tri[2];

    A[0][0] = obb_axis[0];
    A[0][1] = obb_axis[1];
    A[0][2] = obb_axis[2];
    A[1][0] = obb_axis[3];
    A[1][1] = obb_axis[4];
    A[1][2] = obb_axis[5];
    A[2][0] = obb_axis[6];
    A[2][1] = obb_axis[7];
    A[2][2] = obb_axis[8];
    A[3][0] = obb_centre[0];
    A[3][1] = obb_centre[1];
    A[3][2] = obb_centre[2];
    A_p[0] = &A[0];
    A_p[1] = &A[1];
    A_p[2] = &A[2];
    A_p[3] = &A[3];

    triVel.x = triVel.y = triVel.z = -0.5f;
    boxVel.x = boxVel.y = boxVel.z = 0.5f;

    return TestTriObb(1.0f, tri_p, triVel, A_p, obb_extents, boxVel);
}

// Each of these is one line in the original, so they were macros. Their names are ours
#define DOT(a, b) (a[0] * b[0] + a[1] * b[1] + a[2] * b[2])
#define SUB(d, a, b) \
    { \
        d[0] = a[0] - b[0]; \
        d[1] = a[1] - b[1]; \
        d[2] = a[2] - b[2]; \
    }
#define CROSS(d, a, b) \
    { \
        d[0] = a[1] * b[2] - a[2] * b[1]; \
        d[1] = a[2] * b[0] - a[0] * b[2]; \
        d[2] = a[0] * b[1] - a[1] * b[0]; \
    }

// Returns result when the value v, which grows by w each second, lies outside of -r to r now and at the time dt, on the same side both times
#define SEPARATED_ABOVE(v, w, r, result) if (v > r && v + dt * w > r) { return result; }
#define SEPARATED_BELOW(v, w, r, result) if (v < -r && v + dt * w < -r) { return result; }

// The triangle covers d, d + e0 and d + e1 on this axis
#define TEST_BOX_AXIS(d, e0, e1, w, r, result) \
    { \
        if (d > r) { \
            float min; \
            if (e0 >= 0.0f) { \
                if (e1 >= 0.0f) { \
                    if (d + dt * w > r) { return result; } \
                } else { \
                    min = d + e1; \
                    SEPARATED_ABOVE(min, w, r, result) \
                } \
            } else if (e1 <= e0) { \
                min = d + e1; \
                SEPARATED_ABOVE(min, w, r, result) \
            } else { \
                min = d + e0; \
                SEPARATED_ABOVE(min, w, r, result) \
            } \
        } else if (d < -r) { \
            float max; \
            if (e0 <= 0.0f) { \
                if (e1 <= 0.0f) { \
                    if (d + dt * w < -r) { return result; } \
                } else { \
                    max = d + e1; \
                    SEPARATED_BELOW(max, w, r, result) \
                } \
            } else if (e0 <= e1) { \
                max = d + e1; \
                SEPARATED_BELOW(max, w, r, result) \
            } else { \
                max = d + e0; \
                SEPARATED_BELOW(max, w, r, result) \
            } \
        } \
    }

// It covers d and d + n
#define TEST_EDGE_AXIS(d, n, w, r, result) \
    { \
        if (d > r) { \
            if (n >= 0.0f) { \
                if (d + dt * w > r) { return result; } \
            } else { \
                float min = d + n; \
                SEPARATED_ABOVE(min, w, r, result) \
            } \
        } else if (d < -r) { \
            if (n <= 0.0f) { \
                if (d + dt * w < -r) { return result; } \
            } else { \
                float max = d + n; \
                SEPARATED_BELOW(max, w, r, result) \
            } \
        } \
    }

/*
================
TestTriObb

Looks for an axis on which a triangle and a box lie apart from each other, both now and at the time dt, when they move with constant speed.
Such an axis can only be the normal of the triangle (1), one of the box's three axes (2 to 4), or at right angles to one of them and to an edge of
the triangle (5 to 13). Returns its number, or 0 when there is none, so when they touch.
A has the axes of the box and its centre, extA half of its size along each of them. After Magic Software
================
*/
unsigned int TestTriObb(float dt, const MgcVector3 **tri, const MgcVector3 &triVel, const MgcVector3 **A, float *extA,
        const MgcVector3 &boxVel)
{
    // How the triangle moves, seen from the box
    MgcVector3 W;
    SUB(W, triVel, boxVel);

    // From the centre of the box to the triangle, two of its edges and its normal
    MgcVector3 D, E[2], N;
    E[0] = *tri[1] - *tri[0];
    E[1] = *tri[2] - *tri[0];
    CROSS(N, E[0], E[1]);
    D = *tri[0] - *A[3];

    // Axis N
    float A0dN = DOT((*A[0]), N);
    float A1dN = DOT((*A[1]), N);
    float A2dN = DOT((*A[2]), N);
    float R = ABS(extA[0] * A0dN) + ABS(extA[1] * A1dN) + ABS(extA[2] * A2dN);
    float NdD = DOT(N, D);
    if (NdD > R) {
        if (NdD + dt * DOT(N, W) > R) {
            return 1;
        }
    } else if (NdD < -R) {
        if (NdD + dt * DOT(N, W) < -R) {
            return 1;
        }
    }

    // Axis A0
    float A0dD = DOT((*A[0]), D);
    float A0dE0 = DOT((*A[0]), E[0]);
    float A0dE1 = DOT((*A[0]), E[1]);
    float A0dW = DOT((*A[0]), W);
    TEST_BOX_AXIS(A0dD, A0dE0, A0dE1, A0dW, extA[0], 2);

    // Axis A1
    float A1dD = DOT((*A[1]), D);
    float A1dE0 = DOT((*A[1]), E[0]);
    float A1dE1 = DOT((*A[1]), E[1]);
    float A1dW = DOT((*A[1]), W);
    TEST_BOX_AXIS(A1dD, A1dE0, A1dE1, A1dW, extA[1], 3);

    // Axis A2
    float A2dD = DOT((*A[2]), D);
    float A2dE0 = DOT((*A[2]), E[0]);
    float A2dE1 = DOT((*A[2]), E[1]);
    float A2dW = DOT((*A[2]), W);
    TEST_BOX_AXIS(A2dD, A2dE0, A2dE1, A2dW, extA[2], 4);

    // Axis A0 x E0
    MgcVector3 A0xE0;
    CROSS(A0xE0, (*A[0]), E[0]);
    float A0xE0dD = DOT(A0xE0, D);
    float A0xE0dW = DOT(A0xE0, W);
    R = ABS(extA[1] * A2dE0) + ABS(extA[2] * A1dE0);
    TEST_EDGE_AXIS(A0xE0dD, A0dN, A0xE0dW, R, 5);

    // Axis A0 x E1
    MgcVector3 A0xE1;
    CROSS(A0xE1, (*A[0]), E[1]);
    float A0xE1dD = DOT(A0xE1, D);
    float A0xE1dW = DOT(A0xE1, W);
    R = ABS(extA[1] * A2dE1) + ABS(extA[2] * A1dE1);
    TEST_EDGE_AXIS(A0xE1dD, -A0dN, A0xE1dW, R, 6);

    // Axis A0 x E2
    float A1dE2 = A1dE1 - A1dE0;
    float A2dE2 = A2dE1 - A2dE0;
    float A0xE2dD = A0xE1dD - A0xE0dD;
    float A0xE2dW = A0xE1dW - A0xE0dW;
    R = ABS(extA[1] * A2dE2) + ABS(extA[2] * A1dE2);
    TEST_EDGE_AXIS(A0xE2dD, -A0dN, A0xE2dW, R, 7);

    // Axis A1 x E0
    MgcVector3 A1xE0;
    CROSS(A1xE0, (*A[1]), E[0]);
    float A1xE0dD = DOT(A1xE0, D);
    float A1xE0dW = DOT(A1xE0, W);
    R = ABS(extA[0] * A2dE0) + ABS(extA[2] * A0dE0);
    TEST_EDGE_AXIS(A1xE0dD, A1dN, A1xE0dW, R, 8);

    // Axis A1 x E1
    MgcVector3 A1xE1;
    CROSS(A1xE1, (*A[1]), E[1]);
    float A1xE1dD = DOT(A1xE1, D);
    float A1xE1dW = DOT(A1xE1, W);
    R = ABS(extA[0] * A2dE1) + ABS(extA[2] * A0dE1);
    TEST_EDGE_AXIS(A1xE1dD, -A1dN, A1xE1dW, R, 9);

    // Axis A1 x E2
    float A0dE2 = A0dE1 - A0dE0;
    float A1xE2dD = A1xE1dD - A1xE0dD;
    float A1xE2dW = A1xE1dW - A1xE0dW;
    R = ABS(extA[0] * A2dE2) + ABS(extA[2] * A0dE2);
    TEST_EDGE_AXIS(A1xE2dD, -A1dN, A1xE2dW, R, 10);

    // Axis A2 x E0
    MgcVector3 A2xE0;
    CROSS(A2xE0, (*A[2]), E[0]);
    float A2xE0dD = DOT(A2xE0, D);
    float A2xE0dW = DOT(A2xE0, W);
    R = ABS(extA[0] * A1dE0) + ABS(extA[1] * A0dE0);
    TEST_EDGE_AXIS(A2xE0dD, A2dN, A2xE0dW, R, 11);

    // Axis A2 x E1
    MgcVector3 A2xE1;
    CROSS(A2xE1, (*A[2]), E[1]);
    float A2xE1dD = DOT(A2xE1, D);
    float A2xE1dW = DOT(A2xE1, W);
    R = ABS(extA[0] * A1dE1) + ABS(extA[1] * A0dE1);
    TEST_EDGE_AXIS(A2xE1dD, -A2dN, A2xE1dW, R, 12);

    // Axis A2 x E2
    float A2xE2dD = A2xE1dD - A2xE0dD;
    float A2xE2dW = A2xE1dW - A2xE0dW;
    R = ABS(extA[0] * A1dE2) + ABS(extA[1] * A0dE2);
    TEST_EDGE_AXIS(A2xE2dD, -A2dN, A2xE2dW, R, 13);

    return 0;
}
