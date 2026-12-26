// waveform.cpp -- waves over time (sine, sawtooth, square, triangle and noise) that move the textures and colours of the shaders

#include "types.h"
#include "functions.h"
#include "globals.h"
#include "library.h"
#include "geom3d.h"

// All waves repeat after a time of 1, except for the noise

/*
================
wave_eval_flat
================
*/
static float wave_eval_flat(float t)
{
    return 0.0f;
}

/*
================
wave_eval_sin
================
*/
static float wave_eval_sin(float t)
{
    t *= geom3d::TWICE_PI;
    return sinf(t);
}

/*
================
wave_eval_sawtooth

Rises from 0 to 1
================
*/
static float wave_eval_sawtooth(float t)
{
    return fmod(t, 1.0);
}

/*
================
wave_eval_square

-1 in the first half of the time, 1 in the second
================
*/
static float wave_eval_square(float t)
{
    return fmod(ABS(t), 1.0) < 0.5 ? -1.0f : 1.0f;
}

/*
================
wave_eval_triangle

Meant to fall from 1 to -1 and to rise again. BUG: ABS has no brackets round its argument, so the first half
of the time goes from -3 to -5
================
*/
static float wave_eval_triangle(float t)
{
    return ABS(fmod(t, 1.0) - 0.5) * 4.0 - 1.0;
}

/*
================
wave_eval_white_noise

A random number from -1 to 1, the same one for the same time. It sets the start of rand() for everybody else, too
================
*/
static float wave_eval_white_noise(float t)
{
    float test;

    test = t * 1234.5678f;
    test *= 0xDEADBEEF;

    srand((unsigned int) test);

    return (float) rand() * 2.0f / RAND_MAX - 1.0f;
}

/*
================
wave_eval_noise

A wave that changes smoothly and never repeats. Each octave more adds a finer one of half the height
================
*/
static float wave_eval_noise(float t, int num_octaves)
{
    float n = 0.0f;
    ulong oct = 1;
    float mult = 1.0f;

    while (oct <= (ulong) num_octaves) {
        n += mult * noise_mgr.noise1(oct * t);
        mult *= 0.5f;
        oct++;
    }

    return n;
}

/*
================
wave_eval_noise1
================
*/
static float wave_eval_noise1(float t)
{
    return wave_eval_noise(t, 1);
}

/*
================
wave_eval_noise2
================
*/
static float wave_eval_noise2(float t)
{
    return wave_eval_noise(t, 2);
}

/*
================
wave_eval_noise3
================
*/
static float wave_eval_noise3(float t)
{
    return wave_eval_noise(t, 3);
}

/*
================
wave_eval_noise4
================
*/
static float wave_eval_noise4(float t)
{
    return wave_eval_noise(t, 4);
}

/*
================
Waveform::Waveform
================
*/
Waveform::Waveform()
{
    init(WAVETYPE_FLAT, 0.0f, 0.0f, 0.0f, 0.0f);
}

/*
================
Waveform::Waveform
================
*/
Waveform::Waveform(wavetype_e type, float freq, float amplitude, float phase, float bias)
{
    init(type, freq, amplitude, phase, bias);
}

/*
================
Waveform::init

The wave is amplitude * wave(t * freq + phase) + bias
================
*/
void Waveform::init(wavetype_e type, float freq, float amplitude, float phase, float bias)
{
    m_freq = freq;
    m_amplitude = amplitude;
    m_phase = phase;
    m_bias = bias;

    switch (m_type = type) {
    case WAVETYPE_SIN:
        m_eval_fp = wave_eval_sin;
        break;
    case WAVETYPE_SAWTOOTH:
        m_eval_fp = wave_eval_sawtooth;
        break;
    case WAVETYPE_SQUARE:
        m_eval_fp = wave_eval_square;
        break;
    case WAVETYPE_TRIANGLE:
        m_eval_fp = wave_eval_triangle;
        break;
    case WAVETYPE_WHITE_NOISE:
        m_eval_fp = wave_eval_white_noise;
        break;
    case WAVETYPE_NOISE1:
        m_eval_fp = wave_eval_noise1;
        break;
    case WAVETYPE_NOISE2:
        m_eval_fp = wave_eval_noise2;
        break;
    case WAVETYPE_NOISE3:
        m_eval_fp = wave_eval_noise3;
        break;
    case WAVETYPE_NOISE4:
        m_eval_fp = wave_eval_noise4;
        break;
    case WAVETYPE_FLAT:
    default:
        m_eval_fp = wave_eval_flat;
        break;
    }
}

/*
================
Waveform::get_at
================
*/
float Waveform::get_at(float t)
{
    t *= m_freq;
    t += m_phase;
    return m_eval_fp(t) * m_amplitude + m_bias;
}

/*
================
Waveform::is_constant

Does the wave always have this value?
================
*/
bool Waveform::is_constant(float constant)
{
    if (m_type == WAVETYPE_FLAT && m_bias == constant) {
        return true;
    }

    return false;
}

/*
================
Waveform::deserialise

Reads what serialise() has written
================
*/
void Waveform::deserialise(FILE *file_p)
{
    wavetype_e type;
    float freq;
    float amplitude;
    float phase;
    float bias;

    fscanf(file_p, " Waveform ( type = %i , freq = %f , amplitude = %f , phase = %f , bias = %f ) ", &type, &freq, &amplitude, &phase, &bias);
    init(type, freq, amplitude, phase, bias);
}

/*
================
Waveform::deserialise

Reads a wave out of a text: Waveform(type = 1, freq = 2.0, amplitude = 1.0, phase = 0.0, bias = 0.0). What is missing or wrong isn't noticed
================
*/
void Waveform::deserialise(BaseParser &parser)
{
    wavetype_e type;
    float freq;
    float amplitude;
    float phase;
    float bias;

    parser.skip_white_spaces();

    parser.skip_word("Waveform");
    parser.skip_white_spaces();
    parser.skip_separator('(');
    parser.skip_white_spaces();

    parser.skip_word("type");
    parser.skip_white_spaces();
    parser.skip_separator('=');
    parser.skip_white_spaces();
    parser.get_next_int((ulong &) type);

    parser.skip_white_spaces();
    parser.skip_separator(',');
    parser.skip_white_spaces();

    parser.skip_word("freq");
    parser.skip_white_spaces();
    parser.skip_separator('=');
    parser.skip_white_spaces();
    parser.get_next_float(freq);

    parser.skip_white_spaces();
    parser.skip_separator(',');
    parser.skip_white_spaces();

    parser.skip_word("amplitude");
    parser.skip_white_spaces();
    parser.skip_separator('=');
    parser.skip_white_spaces();
    parser.get_next_float(amplitude);

    parser.skip_white_spaces();
    parser.skip_separator(',');
    parser.skip_white_spaces();

    parser.skip_word("phase");
    parser.skip_white_spaces();
    parser.skip_separator('=');
    parser.skip_white_spaces();
    parser.get_next_float(phase);

    parser.skip_white_spaces();
    parser.skip_separator(',');
    parser.skip_white_spaces();

    parser.skip_word("bias");
    parser.skip_white_spaces();
    parser.skip_separator('=');
    parser.skip_white_spaces();
    parser.get_next_float(bias);

    parser.skip_white_spaces();
    parser.skip_separator(')');
    parser.skip_white_spaces();

    init(type, freq, amplitude, phase, bias);
}

/*
================
Waveform::serialise
================
*/
void Waveform::serialise(FILE *file_p)
{
    fprintf(file_p, "Waveform( type=%i, freq=%f, amplitude=%f, phase=%f, bias=%f )", m_type, m_freq, m_amplitude, m_phase, m_bias);
}
