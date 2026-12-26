// LoadIcon.cpp -- the turning icon while something is loaded, which the vertical blank draws

#include "types.h"
#include "functions.h"
#include "globals.h"
#include "library.h"
#include "names.h"
#include "TextureMgr.h"
#include "DisplayMgr.h"

lbool loading_icon_thread_running = false;
float icon_x = 574.0f;
float icon_y = 388.0f;
float icon_w = 60.0f;
float icon_h = 50.0f;
int icon_tex_w = 0;
int icon_tex_h = 0;
int load_icon_tex_id = -1;
int icon_bm = BLEND_MODE_ALPHA;
long vsync_count = 0;
unsigned int icon_pos_x[2];
unsigned int icon_pos_y[2];
u_long icon_tex0;
u_long icon_tex1;
unsigned int icon_u_table[60];

/*
================
setup_loading_icon

Works out what loading_icon_display draws with: the texture's registers, the corners in sixteenths of a pixel, and half the width of
the icon for each of the 60 pictures of a turn
================
*/
void setup_loading_icon()
{
    load_icon_tex_id = texture_mgr.load_texture("StandAloneTex\\StartUpDvd.tga", false, true, NULL);

    icon_tex_w = texture_mgr.get_texture_width(load_icon_tex_id);
    icon_tex_h = texture_mgr.get_texture_height(load_icon_tex_id);

    icon_tex0 = texture_mgr.get_tex0_registers(load_icon_tex_id);
    icon_tex1 = texture_mgr.get_tex0_registers(load_icon_tex_id);       // BUG: tex0 again

    for (int i = 0; i < 60; i++) {
        int v = (int) (icon_w * 0.5f * cosf(i * 6.0f * (3.142f / 180.0f))) >> 1;

        icon_u_table[i] = v < 0 ? -v : v;
    }

    icon_pos_x[0] = ((int) (icon_x * display_mgr.get_scale_x()) + (2048 - (display_mgr.get_width() >> 1))) << 4;
    icon_pos_y[0] = ((int) (icon_y * display_mgr.get_scale_y()) + (2048 - (display_mgr.get_height() >> 1))) << 4;

    icon_pos_x[1] = ((int) ((icon_x + icon_w) * display_mgr.get_scale_x()) + (2048 - (display_mgr.get_width() >> 1))) << 4;
    icon_pos_y[1] = ((int) ((icon_y + icon_h) * display_mgr.get_scale_y()) + (2048 - (display_mgr.get_height() >> 1))) << 4;

    loading_icon_thread_running = true;
}

/*
================
kill_loading_icon
================
*/
void kill_loading_icon()
{
    loading_icon_thread_running = false;
    texture_mgr.free_texture(load_icon_tex_id);
    load_icon_tex_id = -1;
}

/*
================
vsync_callback

Called at each vertical blank
================
*/
static int vsync_callback(int arg)
{
    if (loading_icon_thread_running) {
        loading_icon_display();
    }

    vsync_count++;
    SYNC();
    EI();
    return 0;
}

/*
================
init_loading_icon
================
*/
void init_loading_icon()
{
    sceGsSyncVCallback(vsync_callback);
}
