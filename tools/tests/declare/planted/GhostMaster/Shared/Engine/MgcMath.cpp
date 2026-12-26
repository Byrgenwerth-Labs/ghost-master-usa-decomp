// MgcMath.cpp -- examples for compare.py and match: static members with mistakes. Each marked one must be reported, and no other. The class is a changed copy of the one in
// types.h, which would refuse such definitions
#define MgcMath MgcMath_of_types_h
#include "types.h"
#undef MgcMath

class MgcMath {
public:
    static const MgcReal INFINITY;
    static const MgcReal PI[2];
    static const MgcReal THREE_PI;
};

const MgcReal MgcMath::INFINITY = 1.0f;    //! DECLARE _7MgcMath$INFINITY: initial value: 0x3f800000 at byte 0, original has 0x7f7fffff
const MgcReal MgcMath::PI[2] = {0.0f, 0.0f};    //! DECLARE _7MgcMath$PI: has 8 bytes, original has 4
const MgcReal MgcMath::THREE_PI = 9.424778f;    //! DECLARE _7MgcMath$THREE_PI: the original has no such name here
