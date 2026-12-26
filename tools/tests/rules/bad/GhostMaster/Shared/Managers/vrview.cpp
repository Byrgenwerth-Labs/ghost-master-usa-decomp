// vrview.cpp -- a register of the graphics chip written as a number, without an entry in config/accepted.csv

#include "types.h"
#include "functions.h"
#include "globals.h"
#include "library.h"

sceGsDBuff db;

/*
================
InitGraphics
================
*/
void InitGraphics()
{
    *(u_long *) &db.disp[0].dispfb = 0; //! R4 match
}
