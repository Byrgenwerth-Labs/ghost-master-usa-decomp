// NoiseMgr.cpp -- noise: random numbers that change smoothly along a line, over a plane or in space. The algorithm and its code are Ken Perlin's

#include "types.h"
#include "functions.h"
#include "globals.h"
#include "library.h"
#include "AppTimer.h"
#include "NoiseMgr.h"

NoiseMgr noise_mgr;

// The numbers 0 to 255 in a random order, and a random direction for each. All tables stand there twice, so that an index can go beyond 255
static int p[256 + 256 + 2];
static float g3[256 + 256 + 2][3];
static float g2[256 + 256 + 2][2];
static float g1[256 + 256 + 2];

/*
================
NoiseMgr::bias

Bends a value between 0 and 1: 0.5 becomes b, 0 and 1 stay
================
*/
float NoiseMgr::bias(float a, float b)
{
    return pow(a, log(b) / log(0.5));
}

/*
================
NoiseMgr::gain

Moves a value between 0 and 1 away from the middle or towards it: with b above 0.5 to the ends. 0, 0.5 and 1 stay
================
*/
float NoiseMgr::gain(float a, float b)
{
    float p = log(1.0f - b) / log(0.5);

    if (a < 0.001f) {
        return 0.0f;
    } else if (a > 1.0f - 0.001f) {
        return 1.0f;
    }

    if (a < 0.5f) {
        return pow(2.0f * a, p) / 2.0;
    } else {
        return 1.0 - pow(2.0f * (1.0f - a), p) / 2.0;
    }
}

/*
================
NoiseMgr::noise

The noise at the place vec, which has len coordinates: 0 to 3
================
*/
float NoiseMgr::noise(float *vec, int len)
{
    switch (len) {
    case 0:
        return 0.0f;
    case 1:
        return noise1(vec[0]);
    case 2:
        return noise2(vec);
    default:
        return noise3(vec);
    }
}

/*
================
NoiseMgr::turbulence

Adds up the noise at this place in all frequencies from freq downwards. Each has a weight of 1 / frequency
================
*/
float NoiseMgr::turbulence(float *v, float freq)
{
    float t;
    float vec[3];

    for (t = 0.0f; freq >= 1.0f; freq /= 2.0f) {
        vec[0] = freq * v[0];
        vec[1] = freq * v[1];
        vec[2] = freq * v[2];
        t += ABS(noise3(vec)) / freq;                         // works the noise out twice
    }
    return t;
}

static int start = 1;                                   // the tables aren't filled yet

/*
================
NoiseMgr::noise1
================
*/
float NoiseMgr::noise1(float arg)
{
    int bx0;
    int bx1;
    float rx0;
    float rx1;
    float sx;
    float t;
    float u;
    float v;
    float vec[1];

    vec[0] = arg;
    if (start) {
        start = 0;
        init();
    }

    t = vec[0] + 4096.0f;
    bx0 = ((int) t) & 0xFF;
    bx1 = (bx0 + 1) & 0xFF;
    rx0 = t - (int) t;
    rx1 = rx0 - 1.0f;

    sx = rx0 * rx0 * (3.0f - 2.0f * rx0);

    u = rx0 * g1[p[bx0]];
    v = rx1 * g1[p[bx1]];

    return u + sx * (v - u);
}

/*
================
NoiseMgr::noise2

Mixes what the directions at the four corners of the square around the place give
================
*/
float NoiseMgr::noise2(float *vec)
{
    int bx0;
    int bx1;
    int by0;
    int by1;
    int b00;
    int b10;
    int b01;
    int b11;
    float rx0;
    float rx1;
    float ry0;
    float ry1;
    float *q;
    float sx;
    float sy;
    float a;
    float b;
    float t;
    float u;
    float v;
    int i;
    int j;

    if (start) {
        start = 0;
        init();
    }

    t = vec[0] + 4096.0f;
    bx0 = (int) t & 0xFF;
    bx1 = (bx0 + 1) & 0xFF;
    rx0 = t - (int) t;
    rx1 = rx0 - 1.0f;

    t = vec[1] + 4096.0f;
    by0 = (int) t & 0xFF;
    by1 = (by0 + 1) & 0xFF;
    ry0 = t - (int) t;
    ry1 = ry0 - 1.0f;

    i = p[bx0];
    j = p[bx1];

    b00 = p[i + by0];
    b10 = p[j + by0];
    b01 = p[i + by1];
    b11 = p[j + by1];

    sx = rx0 * rx0 * (3.0f - 2.0f * rx0);
    sy = ry0 * ry0 * (3.0f - 2.0f * ry0);

    q = g2[b00];
    u = rx0 * q[0] + ry0 * q[1];
    q = g2[b10];
    v = rx1 * q[0] + ry0 * q[1];
    a = u + sx * (v - u);

    q = g2[b01];
    u = rx0 * q[0] + ry1 * q[1];
    q = g2[b11];
    v = rx1 * q[0] + ry1 * q[1];
    b = u + sx * (v - u);

    return a + sy * (b - a);
}

/*
================
NoiseMgr::noise3
================
*/
float NoiseMgr::noise3(const Vec4 &v)
{
    float vec[3];

    vec[0] = v.x;
    vec[1] = v.y;
    vec[2] = v.z;

    return noise3(vec);
}

/*
================
NoiseMgr::noise3

Mixes what the directions at the eight corners of the cube around the place give
================
*/
float NoiseMgr::noise3(float *vec)
{
    int bx0;
    int bx1;
    int by0;
    int by1;
    int bz0;
    int bz1;
    int b00;
    int b10;
    int b01;
    int b11;
    float rx0;
    float rx1;
    float ry0;
    float ry1;
    float rz0;
    float rz1;
    float *q;
    float sy;
    float sz;
    float a;
    float b;
    float c;
    float d;
    float t;
    float u;
    float v;
    int i;
    int j;

    if (start) {
        start = 0;
        init();
    }

    t = vec[0] + 4096.0f;
    bx0 = (int) t & 0xFF;
    bx1 = (bx0 + 1) & 0xFF;
    rx0 = t - (int) t;
    rx1 = rx0 - 1.0f;

    t = vec[1] + 4096.0f;
    by0 = (int) t & 0xFF;
    by1 = (by0 + 1) & 0xFF;
    ry0 = t - (int) t;
    ry1 = ry0 - 1.0f;

    t = vec[2] + 4096.0f;
    bz0 = (int) t & 0xFF;
    bz1 = (bz0 + 1) & 0xFF;
    rz0 = t - (int) t;
    rz1 = rz0 - 1.0f;

    i = p[bx0];
    j = p[bx1];

    b00 = p[i + by0];
    b10 = p[j + by0];
    b01 = p[i + by1];
    b11 = p[j + by1];

    t = rx0 * rx0 * (3.0f - 2.0f * rx0);
    sy = ry0 * ry0 * (3.0f - 2.0f * ry0);
    sz = rz0 * rz0 * (3.0f - 2.0f * rz0);

    q = g3[b00 + bz0];
    u = rx0 * q[0] + ry0 * q[1] + rz0 * q[2];
    q = g3[b10 + bz0];
    v = rx1 * q[0] + ry0 * q[1] + rz0 * q[2];
    a = u + t * (v - u);

    q = g3[b01 + bz0];
    u = rx0 * q[0] + ry1 * q[1] + rz0 * q[2];
    q = g3[b11 + bz0];
    v = rx1 * q[0] + ry1 * q[1] + rz0 * q[2];
    b = u + t * (v - u);

    c = a + sy * (b - a);

    q = g3[b00 + bz1];
    u = rx0 * q[0] + ry0 * q[1] + rz1 * q[2];
    q = g3[b10 + bz1];
    v = rx1 * q[0] + ry0 * q[1] + rz1 * q[2];
    a = u + t * (v - u);

    q = g3[b01 + bz1];
    u = rx0 * q[0] + ry1 * q[1] + rz1 * q[2];
    q = g3[b11 + bz1];
    v = rx1 * q[0] + ry1 * q[1] + rz1 * q[2];
    b = u + t * (v - u);

    d = a + sy * (b - a);

    return c + sz * (d - c);
}

/*
================
NoiseMgr::normalize2
================
*/
void NoiseMgr::normalize2(float *v)
{
    float s = sqrtf(v[0] * v[0] + v[1] * v[1]);             // our name

    v[0] = v[0] / s;
    v[1] = v[1] / s;
}

/*
================
NoiseMgr::normalize3
================
*/
void NoiseMgr::normalize3(float *v)
{
    float s = sqrtf(v[0] * v[0] + v[1] * v[1] + v[2] * v[2]);     // our name

    v[0] = v[0] / s;
    v[1] = v[1] / s;
    v[2] = v[2] / s;
}

/*
================
NoiseMgr::init

Fills the tables. The noise calls it by itself the first time
================
*/
void NoiseMgr::init()
{
    int i;
    int j;
    int k;

    for (i = 0; i < 256; i++) {
        p[i] = i;

        g1[i] = (float) (rand() % (256 + 256) - 256) / 256;

        for (j = 0; j < 2; j++) {
            g2[i][j] = (float) (rand() % (256 + 256) - 256) / 256;
        }
        normalize2(g2[i]);

        for (j = 0; j < 3; j++) {
            g3[i][j] = (float) (rand() % (256 + 256) - 256) / 256;
        }
        normalize3(g3[i]);
    }

    // mixes the numbers
    while (--i) {
        k = p[i];
        p[i] = p[j = rand() % 256];
        p[j] = k;
    }

    for (i = 0; i < 256 + 2; i++) {
        p[256 + i] = p[i];
        g1[256 + i] = g1[i];
        for (j = 0; j < 2; j++) {
            g2[256 + i][j] = g2[i][j];
        }
        for (j = 0; j < 3; j++) {
            g3[256 + i][j] = g3[i][j];
        }
    }
}

/*
================
NoiseFloat::get_value

The noise at this moment, from m_num_octaves waves: each one is faster than the one before it and has half its height
================
*/
float NoiseFloat::get_value()
{
    float t;
    float n;
    ulong oct;
    float mult;

    // guess: the time since the start was meant. With the time of one frame the value hardly changes
    t = app_timer.get_frametime_passed_in_seconds() * m_freq_mult + m_seed;
    n = 0.0f;
    oct = 1;
    mult = 1.0f;

    while (oct <= m_num_octaves) {
        n += mult * noise_mgr.noise1(oct * t);
        mult *= 0.5f;
        oct++;
    }

    return n;
}
