// vrview.cpp -- the same with it: accepted.csv has the number of the places

#include "types.h"
#include "functions.h"
#include "globals.h"
#include "library.h"

sceGsDBuff db;
int pixel_storage = 0;
int frame_1 = 0;
int quit = 0;
int x = 0;
int y = 0;

/*
================
view_vram
================
*/
int view_vram()
{
    int frame_cnt;                                      // never used

    *(u_long *) &db.disp[0].dispfb = SCE_GS_SET_DISPFB(frame_1, 640 / 64, pixel_storage, x, y);
    *(u_long *) &db.disp[1].dispfb = SCE_GS_SET_DISPFB(frame_1, 640 / 64, pixel_storage, x, y);
    return 0;
}
