// randnum.cpp -- examples for tools/rules.c: planted violations in an optimised file. Each marked line must be reported, and nothing else

#include "types.h"
#include "functions.h"
#include "globals.h"
#include "library.h"

extern int rand();    //! R25
extern AppTimer app_timer;    //! R2 match

template <typename T> T First(T *p)    //! R22
{
    return *p;
}

using namespace std;    //! R22

float set_var_param_plusminus(float mean, float var)    //! R33
{
    return mean + var * (((float) rand() * 2.0f - RAND_MAX) / RAND_MAX);
}

/*
================
get_random_number

0x00235390 is an address of the original, and this example is of 2026-12-25    //! R21
================
*/
slong get_random_number(slong a, slong b)
{
    volatile float norm_rand = (float) rand() / RAND_MAX;    //! R17 match

    return a + (slong) (norm_rand * (b - a));
}

/*
================
get_frandom_number
================
*/
float get_frandom_number(float a, float b)
{
    float norm_rand = (float) rand() / RAND_MAX;

    if (a > b) {    //! R17 match
    }
    return a + norm_rand * (b - a);
}

/*
================
get_random_bool
================
*/
lbool get_random_bool()
{
    int result = rand();    //! R7

    if (result & 1)
        return 1;    //! R35
    return *(int *) ((char *) &app_timer + 4);    //! R4 match
}

/*
================
get_weighted_index
================
*/
slong get_weighted_index(slong count, slong *weight_array)    //! R25
{
    return rand() % count;
}
