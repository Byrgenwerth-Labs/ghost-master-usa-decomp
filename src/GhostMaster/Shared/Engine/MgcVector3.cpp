// MgcVector3.cpp -- vectors of three floats for Magic Software's intersection tests (obbtri.cpp). The game's own vectors are in Vector.h

#include "types.h"
#include "functions.h"
#include "globals.h"
#include "library.h"

MgcVector3 MgcVector3::ZERO(0.0, 0.0, 0.0);
MgcVector3 MgcVector3::UNIT_X(1.0, 0.0, 0.0);
MgcVector3 MgcVector3::UNIT_Y(0.0, 1.0, 0.0);
MgcVector3 MgcVector3::UNIT_Z(0.0, 0.0, 1.0);

/*
================
MgcVector3::MgcVector3

Leaves the members as they are, so that a large array costs nothing.
================
*/
MgcVector3::MgcVector3()
{
}

/*
================
MgcVector3::MgcVector3
================
*/
MgcVector3::MgcVector3(MgcReal fX, MgcReal fY, MgcReal fZ)
{
    x = fX;
    y = fY;
    z = fZ;
}

/*
================
MgcVector3::MgcVector3
================
*/
MgcVector3::MgcVector3(float *afCoordinate)
{
    x = afCoordinate[0];
    y = afCoordinate[1];
    z = afCoordinate[2];
}

/*
================
MgcVector3::MgcVector3
================
*/
MgcVector3::MgcVector3(const MgcVector3 &rkVector)
{
    x = rkVector.x;
    y = rkVector.y;
    z = rkVector.z;
}

/*
================
MgcVector3::MgcVector3

From one of the game's vectors, without its fourth float.
================
*/
MgcVector3::MgcVector3(const Vec4 &shVector)
{
    x = shVector.x;
    y = shVector.y;
    z = shVector.z;
}

/*
================
MgcVector3::MgcVector3
================
*/
MgcVector3::MgcVector3(const Vec3 &shVector)
{
    x = shVector.x;
    y = shVector.y;
    z = shVector.z;
}

/*
================
MgcVector3::operator[]

0 is x, 1 y and 2 z: the three lie one behind the other. i isn't checked.
================
*/
MgcReal &MgcVector3::operator[](int i) const
{
    return (MgcReal &) *(&x + i);
}

/*
================
MgcVector3::operator MgcReal *
================
*/
MgcVector3::operator MgcReal *()
{
    return &x;
}

/*
================
MgcVector3::operator=
================
*/
MgcVector3 &MgcVector3::operator=(const MgcVector3 &rkVector)
{
    x = rkVector.x;
    y = rkVector.y;
    z = rkVector.z;
    return *this;
}

/*
================
MgcVector3::operator==
================
*/
bool MgcVector3::operator==(const MgcVector3 &rkVector) const
{
    return x == rkVector.x && y == rkVector.y && z == rkVector.z;
}

/*
================
MgcVector3::operator!=
================
*/
bool MgcVector3::operator!=(const MgcVector3 &rkVector) const
{
    return x != rkVector.x || y != rkVector.y || z != rkVector.z;
}

/*
================
MgcVector3::operator+
================
*/
MgcVector3 MgcVector3::operator+(const MgcVector3 &rkVector) const
{
    MgcVector3 kSum;

    kSum.x = x + rkVector.x;
    kSum.y = y + rkVector.y;
    kSum.z = z + rkVector.z;
    return kSum;
}

/*
================
MgcVector3::operator-
================
*/
MgcVector3 MgcVector3::operator-(const MgcVector3 &rkVector) const
{
    MgcVector3 kDiff;

    kDiff.x = x - rkVector.x;
    kDiff.y = y - rkVector.y;
    kDiff.z = z - rkVector.z;
    return kDiff;
}

/*
================
MgcVector3::operator*
================
*/
MgcVector3 MgcVector3::operator*(MgcReal fScalar) const
{
    MgcVector3 kProd;

    kProd.x = fScalar * x;
    kProd.y = fScalar * y;
    kProd.z = fScalar * z;
    return kProd;
}

/*
================
MgcVector3::operator-

The vector in the opposite direction.
================
*/
MgcVector3 MgcVector3::operator-() const
{
    MgcVector3 kNeg;

    kNeg.x = -x;
    kNeg.y = -y;
    kNeg.z = -z;
    return kNeg;
}

/*
================
operator*
================
*/
MgcVector3 operator*(MgcReal fScalar, const MgcVector3 &rkVector)
{
    MgcVector3 kProd;

    kProd.x = fScalar * rkVector.x;
    kProd.y = fScalar * rkVector.y;
    kProd.z = fScalar * rkVector.z;
    return kProd;
}

/*
================
MgcVector3::operator+=
================
*/
MgcVector3 &MgcVector3::operator+=(const MgcVector3 &rkVector)
{
    x += rkVector.x;
    y += rkVector.y;
    z += rkVector.z;
    return *this;
}

/*
================
MgcVector3::operator-=
================
*/
MgcVector3 &MgcVector3::operator-=(const MgcVector3 &rkVector)
{
    x -= rkVector.x;
    y -= rkVector.y;
    z -= rkVector.z;
    return *this;
}

/*
================
MgcVector3::operator*=
================
*/
MgcVector3 &MgcVector3::operator*=(MgcReal fScalar)
{
    x *= fScalar;
    y *= fScalar;
    z *= fScalar;
    return *this;
}

/*
================
MgcVector3::SquaredLength
================
*/
MgcReal MgcVector3::SquaredLength() const
{
    return x * x + y * y + z * z;
}

/*
================
MgcVector3::Dot
================
*/
MgcReal MgcVector3::Dot(const MgcVector3 &rkVector) const
{
    return x * rkVector.x + y * rkVector.y + z * rkVector.z;
}

/*
================
MgcVector3::operator/

A division by 0 gives INFINITY in all three.
================
*/
MgcVector3 MgcVector3::operator/(MgcReal fScalar) const
{
    MgcVector3 kQuot;

    if (fScalar != 0.0) {
        MgcReal fInvScalar = 1.0 / fScalar;

        kQuot.x = fInvScalar * x;
        kQuot.y = fInvScalar * y;
        kQuot.z = fInvScalar * z;
        return kQuot;
    } else {
        return MgcVector3(MgcMath::INFINITY, MgcMath::INFINITY, MgcMath::INFINITY);
    }
}

/*
================
MgcVector3::operator/=

A division by 0 gives INFINITY in all three.
================
*/
MgcVector3 &MgcVector3::operator/=(MgcReal fScalar)
{
    if (fScalar != 0.0) {
        MgcReal fInvScalar = 1.0 / fScalar;

        x *= fInvScalar;
        y *= fInvScalar;
        z *= fInvScalar;
    } else {
        x = MgcMath::INFINITY;
        y = MgcMath::INFINITY;
        z = MgcMath::INFINITY;
    }
    return *this;
}

/*
================
MgcVector3::Length
================
*/
MgcReal MgcVector3::Length() const
{
    return MgcMath::Sqrt(x * x + y * y + z * z);
}

/*
================
MgcVector3::Unitize

Gives the vector the length 1 and returns the length it had. One that isn't longer than fTolerance stays as it is, and the result is 0.
================
*/
MgcReal MgcVector3::Unitize(MgcReal fTolerance)
{
    MgcReal fLength = Length();

    if (fLength > fTolerance) {
        MgcReal fInvLength = 1.0 / fLength;

        x *= fInvLength;
        y *= fInvLength;
        z *= fInvLength;
    } else {
        fLength = 0.0;
    }
    return fLength;
}

/*
================
MgcVector3::Cross
================
*/
MgcVector3 MgcVector3::Cross(const MgcVector3 &rkVector) const
{
    MgcVector3 kCross;

    kCross.x = y * rkVector.z - z * rkVector.y;
    kCross.y = z * rkVector.x - x * rkVector.z;
    kCross.z = x * rkVector.y - y * rkVector.x;
    return kCross;
}

/*
================
MgcVector3::UnitCross

The cross product with the length 1.
================
*/
MgcVector3 MgcVector3::UnitCross(const MgcVector3 &rkVector) const
{
    MgcVector3 kCross;

    kCross.x = y * rkVector.z - z * rkVector.y;
    kCross.y = z * rkVector.x - x * rkVector.z;
    kCross.z = x * rkVector.y - y * rkVector.x;
    kCross.Unitize(1e-06f);
    return kCross;
}

/*
================
MgcVector3::Orthonormalize

Makes the three vectors of the array perpendicular to each other and gives them the length 1 (Gram-Schmidt): each loses what it has
in the direction of those in front of it. The first one keeps its direction.
================
*/
void MgcVector3::Orthonormalize(MgcVector3 *akVector)
{
    MgcReal fDot0;                                        // our name
    MgcReal fDot1;

    akVector[0].Unitize(1e-06f);

    fDot0 = akVector[0].Dot(akVector[1]);
    akVector[1] -= fDot0 * akVector[0];
    akVector[1].Unitize(1e-06f);

    fDot1 = akVector[1].Dot(akVector[2]);
    fDot0 = akVector[0].Dot(akVector[2]);
    akVector[2] -= fDot0 * akVector[0] + fDot1 * akVector[1];
    akVector[2].Unitize(1e-06f);
}

/*
================
MgcVector3::GenerateOrthonormalBasis

Finds rkU and rkV so that they and rkW are perpendicular to each other and have the length 1.
bUnitLengthW says that rkW has the length 1 already.
================
*/
void MgcVector3::GenerateOrthonormalBasis(MgcVector3 &rkU, MgcVector3 &rkV, MgcVector3 &rkW, bool bUnitLengthW)
{
    if (!bUnitLengthW) {
        rkW.Unitize(1e-06f);
    }

    // The component that is left out isn't the only large one, so rkU can't become 0
    if (MgcMath::Abs(rkW.x) >= MgcMath::Abs(rkW.y) && MgcMath::Abs(rkW.x) >= MgcMath::Abs(rkW.z)) {
        rkU.x = -rkW.y;
        rkU.y = rkW.x;
        rkU.z = 0.0;
    } else {
        rkU.x = 0.0;
        rkU.y = rkW.z;
        rkU.z = -rkW.y;
    }

    rkU.Unitize(1e-06f);
    rkV = rkW.Cross(rkU);
}
