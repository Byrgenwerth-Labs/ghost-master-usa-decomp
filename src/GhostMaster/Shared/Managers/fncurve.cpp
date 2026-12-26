// fncurve.cpp -- a curve through up to 16 nodes: how a value of a particle system changes over a time

#include "types.h"
#include "functions.h"
#include "globals.h"
#include "library.h"
#include "Vector.h"

/*
================
FnCurve::FnCurve

A new curve has the value 1 at all times
================
*/
FnCurve::FnCurve()
{
    m_type = fncurve_max_value;
    m_num_nodes = 2;
    m_loop_freq = 0.0f;
    m_min = 0.0f;
    m_max = 1.0f;
    m_nodes[0].x = 0.0f;
    m_nodes[0].y = 1.0f;
    m_nodes[1].x = 1.0f;
    m_nodes[1].y = 1.0f;
}

/*
================
FnCurve::~FnCurve
================
*/
FnCurve::~FnCurve()
{
}
