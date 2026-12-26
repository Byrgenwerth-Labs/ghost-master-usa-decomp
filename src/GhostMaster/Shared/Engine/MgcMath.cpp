// MgcMath.cpp -- the mathematics of the C library for MgcReal

#include "library.h"
#include "functions.h"
#include "globals.h"

const MgcReal MgcMath::INFINITY = 3.40282347e+38f;             // the largest float
const MgcReal MgcMath::PI = 4.0 * atan(1.0);
const MgcReal MgcMath::TWO_PI = 2.0 * PI;
const MgcReal MgcMath::HALF_PI = 0.5 * PI;

/*
================
MgcMath::IAbs
================
*/
int MgcMath::IAbs(int iValue)
{
    return iValue >= 0 ? iValue : -iValue;
}

/*
================
MgcMath::ICeil
================
*/
int MgcMath::ICeil(float fValue)
{
    return int(ceil(fValue));
}

/*
================
MgcMath::IFloor
================
*/
int MgcMath::IFloor(float fValue)
{
    return int(floor(fValue));
}

/*
================
MgcMath::ISign
================
*/
int MgcMath::ISign(int iValue)
{
    return iValue > 0 ? 1 : iValue < 0 ? -1 : 0;
}

/*
================
MgcMath::Abs
================
*/
MgcReal MgcMath::Abs(MgcReal fValue)
{
    return fabsf(fValue);
}

/*
================
MgcMath::ACos

A value outside -1 to 1 counts as the nearer of both.
================
*/
MgcReal MgcMath::ACos(MgcReal fValue)
{
    if (-1.0 < fValue) {
        if (fValue < 1.0) {
            return MgcReal(acos(fValue));
        } else {
            return 0.0;
        }
    } else {
        return PI;
    }
}

/*
================
MgcMath::ASin

BUG: outside -1 to 1 the results are the wrong way round: from 1 on it returns -HALF_PI, up to -1 HALF_PI.
================
*/
MgcReal MgcMath::ASin(MgcReal fValue)
{
    if (-1.0 < fValue) {
        if (fValue < 1.0) {
            return MgcReal(asin(fValue));
        } else {
            return -HALF_PI;
        }
    } else {
        return HALF_PI;
    }
}

/*
================
MgcMath::ATan
================
*/
MgcReal MgcMath::ATan(MgcReal fValue)
{
    return MgcReal(atan(fValue));
}

/*
================
MgcMath::ATan2
================
*/
MgcReal MgcMath::ATan2(MgcReal fY, MgcReal fX)
{
    return MgcReal(atan2(fY, fX));
}

/*
================
MgcMath::Ceil
================
*/
MgcReal MgcMath::Ceil(MgcReal fValue)
{
    return MgcReal(ceil(fValue));
}

/*
================
MgcMath::Cos
================
*/
MgcReal MgcMath::Cos(MgcReal fValue)
{
    return MgcReal(cos(fValue));
}

/*
================
MgcMath::Exp
================
*/
MgcReal MgcMath::Exp(MgcReal fValue)
{
    return MgcReal(exp(fValue));
}

/*
================
MgcMath::Floor
================
*/
MgcReal MgcMath::Floor(MgcReal fValue)
{
    return MgcReal(floor(fValue));
}

/*
================
MgcMath::Log
================
*/
MgcReal MgcMath::Log(MgcReal fValue)
{
    return MgcReal(log(fValue));
}

/*
================
MgcMath::Pow
================
*/
MgcReal MgcMath::Pow(MgcReal fBase, MgcReal fExponent)
{
    return MgcReal(pow(fBase, fExponent));
}

/*
================
MgcMath::Sign
================
*/
MgcReal MgcMath::Sign(MgcReal fValue)
{
    if (fValue > 0.0) {
        return 1.0;
    }
    if (fValue < 0.0) {
        return -1.0;
    }
    return 0.0;
}

/*
================
MgcMath::Sin
================
*/
MgcReal MgcMath::Sin(MgcReal fValue)
{
    return MgcReal(sin(fValue));
}

/*
================
MgcMath::Sqr
================
*/
MgcReal MgcMath::Sqr(MgcReal fValue)
{
    return fValue * fValue;
}

/*
================
MgcMath::Sqrt
================
*/
MgcReal MgcMath::Sqrt(MgcReal fValue)
{
    return MgcReal(sqrt(fValue));
}

/*
================
MgcMath::UnitRandom

A random number from 0 to 1.
================
*/
MgcReal MgcMath::UnitRandom()
{
    return MgcReal(rand()) / MgcReal(RAND_MAX);
}

/*
================
MgcMath::SymmetricRandom

A random number from -1 to 1.
================
*/
MgcReal MgcMath::SymmetricRandom()
{
    return 2.0 * MgcReal(rand()) / MgcReal(RAND_MAX) - 1.0;
}
