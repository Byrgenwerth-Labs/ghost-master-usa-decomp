// DebugInfo.cpp -- the pages of debug information on the screen, their switches and the keys for them

#include "types.h"
#include "functions.h"
#include "globals.h"
#include "library.h"
#include "names.h"
#include "TextureMgr.h"
#include "Vector.h"
#include "SceneGraph.h"
#include "CameraMgr.h"
#include "BaseCamera.h"
#include "RenderMgr.h"
#include "game.h"
#include "List.h"
#include "Object.h"
#include "heap.h"
#include "Profile.h"
#include "MiniFindpath.h"
#include "CheatMgr.h"

int dbg_printf_switch = 1;
int dbg_line_switch = 1;
int dbg_draw_world_switch = 1;
int dbg_draw_body_as_skeleton = 0;
int dbg_render_characters = 1;
int dbg_fully_light_body = 0;
int dbg_save_game = 0;
int dbg_screen_shot = 0;
int dbg_render_splines = 0;
int dbg_draw_triggers = 0;
int dbg_draw_shadows = 1;
int dbg_draw_sprite_switch = 1;
int dbg_draw_collision = 0;
int dbg_reset_level = 0;
int dbg_destruct_all = 0;
int dbg_reload_psys = 0;
int dbg_draw_rendered_radii = 0;
int dbg_trigger_template = 0;
int dbg_gib_all = 0;
int dbg_dynamic_light_switch = 1;
int dbg_show_findpath = 0;
int dbg_show_findpath_trigger = 0;
int dbg_render_force = 0;
int dbg_obj_mode = 0;
int dbg_bg_meshes = 0;
int dbg_texture_upload = 1;
int dbg_skip_level = 0;
int dbg_malloc_dump = 0;
int dbg_object_mgr_dump = 0;
int dbg_subdiv_as_wireframe = 1;
int dbg_gfx_on_off = 1;
static sw_key_s sw_tab[32] = {
    { 80, &dbg_printf_switch, "Debug Printing" },
    { 67, &dbg_render_characters, "Render Characters" },
    { 70, &dbg_fully_light_body, "Fully light body" },
    { 84, &dbg_texture_upload, "Tex Upload On/Off" },
    { 54, &dbg_save_game, "Save Game" },
    { 82, &dbg_subdiv_as_wireframe, "Show Sub-Divided Tris as Wireframe" },
    { 90, &dbg_render_splines, "Draw splines" },
    { 66, &dbg_draw_collision, "Draw Collision" },
    { 65, &dbg_reset_level, "Reset level" },
    { 81, &dbg_destruct_all, "Destruct all" },
    { 78, &dbg_reload_psys, "Reload particle systems" },
    { 73, &dbg_draw_rendered_radii, "Draw Entity Rendered Radii" },
    { 48, &dbg_trigger_template, "Trigger Template" },
    { 49, &dbg_screen_shot, "Screen shot" },
    { 50, &g_pause_ai, "Pause all AIs" },
    { 51, &dbg_gib_all, "Dump Texture Mgr List To File" },
    { 52, &dbg_malloc_dump, "Dump Malloc Info To File" },
    { 53, &dbg_object_mgr_dump, "Dump Object List To File" },
    { 57, &dbg_skip_level, "Skip Level" },
    { 83, &dbg_draw_body_as_skeleton, "Draw Body as Skeleton" },
    { 85, &dbg_draw_sprite_switch, "Draw Sprites" },
    { 88, &dbg_draw_shadows, "Draw Shadows" },
    { 76, &dbg_line_switch, "Debug Line Drawing" },
    { 87, &dbg_draw_world_switch, "Draw World" },
    { 74, &dbg_dynamic_light_switch, "Dynamic Lights" },
    { 75, &dbg_show_findpath_trigger, "Show Findpath" },
    { 89, &dbg_render_force, "Render Force" },
    { 79, &dbg_obj_mode, "Object Display Mode" },
    { 77, &dbg_bg_meshes, "Show BG Mesh Info" },
    { 71, &dbg_gfx_on_off, "Draw GFX On/Off" },
    { -1, NULL, "" }
};
static float text_size = 8.0f;
u_int number_of_verts = 0;
u_int number_of_strips = 0;
float test_x = 0.0f;
float test_y = 0.0f;
float test_z = 0.0f;
mon_entry_s monitor_entries[32] = { { MON_END } };
int current_debug_edit_number = 0;
unsigned int debug_edit_numbers[8] = { 128, 128, 128, 128 };
u_long edit_blend_alpha_a = 0;
u_long edit_blend_alpha_b = 0;
u_long edit_blend_alpha_c = 0;
u_long edit_blend_alpha_d = 0;
u_long edit_blend_alpha_fix = 128;
u_long edit_alpha_test_ate = 1;
u_long edit_alpha_test_atst = 7;
u_long edit_alpha_test_aref = 0;
u_long edit_alpha_test_afail = 0;
u_long edit_alpha_test_date = 0;
u_long edit_alpha_test_datm = 0;
u_long edit_alpha_test_zte = 1;
u_long edit_alpha_test_ztst = 3;

#define LAST_ADDRESS 0x70003FFF    // our name: the end of the scratchpad, the last memory that the program can read

/*
================
get_debug_alpha

Returns the value for the GS's ALPHA register that is set in the blend editor (display mode 20).
================
*/
u_long get_debug_alpha()
{
    return SCE_GS_SET_ALPHA(edit_blend_alpha_a, edit_blend_alpha_b, edit_blend_alpha_c, edit_blend_alpha_d, edit_blend_alpha_fix);
}

/*
================
get_debug_alpha_test

Returns the value for the GS's TEST register that is set in the edit_alpha_test variables.
================
*/
u_long get_debug_alpha_test()
{
    return SCE_GS_SET_TEST(edit_alpha_test_ate, edit_alpha_test_atst, edit_alpha_test_aref, edit_alpha_test_afail, edit_alpha_test_date,
        edit_alpha_test_datm, edit_alpha_test_zte, edit_alpha_test_ztst);
}

/*
================
draw_bar

Does nothing in the release.
================
*/
void draw_bar(int start_word, int word_size, u_int colour)
{
}

/*
================
Heap::draw_node_graph

Does nothing in the release.
================
*/
void Heap::draw_node_graph(void *t_p)
{
}

int ed_blen_var = 0;
char *ed_blen_alpha[3] = { "AA_SOURCE", "AA_DEST", "AA_FIX" };
char *ed_blen_colour[3] = { "AC_SOURCE", "AC_DEST", "AC_ZERO" };
int browse_tex_id = -1;

/*
================
show_browse_texture

Draws the texture that is chosen in the texture browser (display mode 7) in the middle of the screen, with its name and size.
================
*/
void show_browse_texture()
{
    float w;
    float h;

    if (browse_tex_id < 0) {
        return;
    }

    w = texture_mgr.get_texture_width(browse_tex_id);
    h = texture_mgr.get_texture_height(browse_tex_id);

    dbg_printf("\nTexture %d\n", browse_tex_id);
    dbg_printf("%s\n", texture_mgr.get_texture_name(browse_tex_id));
    dbg_printf("%0.0fx%0.0f\n", w, h);

    if (texture_mgr.has_alpha_channel(browse_tex_id)) {
        dbg_printf("Has Alpha Channel\n");
    }

    while (w > 256.0f || h > 256.0f) {
        w *= 0.5f;
        h *= 0.5f;
    }

    Vec4 v1;
    Vec4 v2;

    v1.x = (640.0f - w) * 0.5f;
    v1.y = (448.0f - h) * 0.5f;
    v1.z = 0.004f;
    v1.w = 1.0f;

    v2 = v1;
    v2.x = v1.x + w;
    v2.y = v1.y + h;

    fe_vert_s verts[4];

    verts[0].position.x = v1.x;
    verts[0].position.y = v1.y;
    verts[0].position.z = 0.004f;
    verts[0].tu = 0.0f;
    verts[0].tv = 0.0f;

    verts[1].position.x = v2.x;
    verts[1].position.y = v1.y;
    verts[1].position.z = 0.004f;
    verts[1].tu = 1.0f;
    verts[1].tv = 0.0f;

    verts[2].position.x = v1.x;
    verts[2].position.y = v2.y;
    verts[2].position.z = 0.004f;
    verts[2].tu = 0.0f;
    verts[2].tv = 1.0f;

    verts[3].position.x = v2.x;
    verts[3].position.y = v2.y;
    verts[3].position.z = 0.004f;
    verts[3].tu = verts[3].tv = 1.0f;

    verts[0].color = verts[1].color = verts[2].color = verts[3].color = 0x80FFFFFF;

    draw_screen_space_strip(browse_tex_id, verts, 2, STRIP_TEXTURED | STRIP_ALPHA);
}

/*
================
print_debug_info

Shows one page of debug information on the screen, takes the keys that belong to it, and does what the switches ask for. The tabulator key turns to
the next page, the space bar goes back to none. Right and down or left and up with the left control key change the size of the text.
================
*/
void print_debug_info()
{
    static int heap_number = 0;
    static int display_mode = 0;
    static int last_display_mode = -1;    // never read
    static int id = 0;    // never used
    static int prof_handle = 0;
    static int prof_index = 0;
    static float hyp = 0.0f;
    int i;
    int key;
    int mod_keys = 0;
    sw_key_s *s_p;
    char name[512];
    char title[256];

    browse_tex_id = -1;

    key = input_mgr.get_key(system_input_handle, &mod_keys);

    dbg_text_set_colour(DBG_WHITE);

    // the size of the text
    if (mod_keys & MOD_KEY_LEFT_CTRL) {
        switch (key) {
            case GET_KEY_EDIT_RIGHT_ARROW:
            case GET_KEY_EDIT_DOWN_ARROW:
                text_size += 0.25f;
                if (text_size > 32.0f) {
                    text_size = 32.0f;
                }
                break;
            case GET_KEY_EDIT_LEFT_ARROW:
            case GET_KEY_EDIT_UP_ARROW:
                text_size -= 0.25f;
                if (text_size < 1.0f) {
                    text_size = 1.0f;
                }
                break;
        }
        key = 0;
    }
    dbg_text_set_size(text_size);

    if (dbg_show_findpath_trigger) {
        dbg_show_findpath_trigger = 0;

        dbg_show_findpath++;
        if (dbg_show_findpath >= 3) {
            dbg_show_findpath = 0;
        }
    }

    if (dbg_show_findpath) {
        if (g_scene_graph.get_findpath_p()) {
            g_scene_graph.get_findpath_p()->debug_draw();
            draw_waypoints();
        }
    }

    switch (display_mode) {
        u_int val;

        case 0:
        case 5:
            break;

        case 2:    // the doors
            debug_draw_doors();
            break;

        case 3: {    // where the camera looks at, and the findpath below that place
            if (camera_mgr.current_camera_valid()) {
                static int actor_index = 0;
                static float dist = 250.0f;

                Vec4 pos = camera_mgr.get_current_camera().get_pos();
                pos += camera_mgr.get_current_camera().get_dir() * dist;

                dbg_printf("Distance From Cam  %0.2f\n", dist);
                dbg_printf("World Position     %0.2f, %0.2f, %0.2f\n", pos.x, pos.y, pos.z);
                draw_world_space_sphere(pos, 10.0f, NULL);

                Vec4 intersection;
                Vec4 start = pos;
                Vec4 end = pos;
                end.y -= 200.0f;
                FpFace *face_p = find_findpath_face_intersection(start, end, intersection);

                if (face_p) {
                    dbg_printf("Floor              %d\n", face_p->zone_poly_p->floor);
                    dbg_printf("Room               %d\n", face_p->zone_poly_p->room);

                    draw_world_space_sphere(intersection, 5.0f, NULL);

                    Vec4 *verts_p = g_scene_graph.get_findpath_p()->verts_p;

                    for (int j = 0; j < face_p->number_of_vertices - 1; j++) {
                        Vec4 &v1 = verts_p[face_p->vertex_offset_p[j]];    // our name
                        Vec4 &v2 = verts_p[face_p->vertex_offset_p[j + 1]];    // our name
                        draw_world_space_line(v1, v2, DBG_RED, DBG_RED, 0);
                    }
                    draw_world_space_line(verts_p[face_p->vertex_offset_p[0]], verts_p[face_p->vertex_offset_p[face_p->number_of_vertices - 1]],
                        DBG_RED, DBG_RED, 0);

                    draw_world_space_sphere(intersection, 5.0f, NULL);

                    {
                        Vec4 up_bit = intersection;
                        up_bit.y += 30.0f;

                        draw_world_space_line(intersection, up_bit, DBG_RED, DBG_RED, 0);
                    }

                    dbg_printf("Fp Intersection    %0.2f, %0.2f, %0.2f\n", intersection.x, intersection.y, intersection.z);
                }

                switch (key) {
                    case GET_KEY_EDIT_UP_ARROW:
                        actor_index--;
                        break;
                    case GET_KEY_EDIT_DOWN_ARROW:
                        actor_index++;
                        break;
                }

                if (face_p) {
                    if (actor_index >= num_ghosts + num_humans) {
                        actor_index = 0;
                    }
                    if (actor_index < 0) {
                        actor_index = num_ghosts + num_humans - 1;
                    }

                    Actor *actor_p;

                    if (actor_index < num_humans) {
                        int cnt = actor_index;    // our name
                        actor_p = (Actor *) object_mgr.get_object_ptr(humans[cnt].npc_handle);
                    } else {
                        int cnt = actor_index - num_humans;
                        actor_p = (Actor *) object_mgr.get_object_ptr(ghosts[cnt].npc_handle);
                    }

                    if (actor_p) {
                        dbg_printf("Press Left CTRL To Move '%s' To Intesection Point", actor_p->get_name());

                        if (mod_keys & MOD_KEY_LEFT_CTRL) {
                            Vec3 delta = intersection - actor_p->get_pos();
                            actor_p->move_by(delta);
                        }
                    } else {
                        dbg_printf("Invalid Object Handle! For This Actor\n");
                    }
                }
            }
            break;
        }

        case 6: {    // the two frame buffers, small
            fe_vert_s verts[4];
            int id;
            float w;
            float h;
            float x1;
            float y1;
            float x2;
            float y2;

            id = fb_tex_ids[0];

            w = texture_mgr.get_texture_width(id) / 4;
            h = texture_mgr.get_texture_height(id) / 4;

            x1 = 64.0f;
            y1 = 300.0f;

            x2 = x1 + w;
            y2 = y1 + h;

            verts[0].position.x = x1;
            verts[0].position.y = y1;
            verts[0].position.z = 0.004f;
            verts[0].tu = 0.0f;
            verts[0].tv = 0.0f;

            verts[1].position.x = x2;
            verts[1].position.y = y1;
            verts[1].position.z = 0.004f;
            verts[1].tu = 0.625f;
            verts[1].tv = 0.0f;

            verts[2].position.x = x1;
            verts[2].position.y = y2;
            verts[2].position.z = 0.004f;
            verts[2].tu = 0.0f;
            verts[2].tv = 0.875f;

            verts[3].position.x = x2;
            verts[3].position.y = y2;
            verts[3].position.z = 0.004f;
            verts[3].tu = 0.625f;
            verts[3].tv = 0.875f;

            verts[0].color = verts[1].color = verts[2].color = verts[3].color = 0x80808080;

            draw_screen_space_strip(id, verts, 2, STRIP_TEXTURED | STRIP_ALPHA);

            id = fb_tex_ids[1];
            x1 = 416.0f;
            x2 = x1 + w;

            verts[0].position.x = x1;
            verts[0].position.y = y1;
            verts[0].position.z = 0.004f;
            verts[0].tu = 0.0f;
            verts[0].tv = 0.0f;

            verts[1].position.x = x2;
            verts[1].position.y = y1;
            verts[1].position.z = 0.004f;
            verts[1].tu = 0.625f;
            verts[1].tv = 0.0f;

            verts[2].position.x = x1;
            verts[2].position.y = y2;
            verts[2].position.z = 0.004f;
            verts[2].tu = 0.0f;
            verts[2].tv = 0.875f;

            verts[3].position.x = x2;
            verts[3].position.y = y2;
            verts[3].position.z = 0.004f;
            verts[3].tu = 0.625f;
            verts[3].tv = 0.875f;

            verts[0].color = verts[1].color = verts[2].color = verts[3].color = 0x80808080;

            draw_screen_space_strip(id, verts, 2, STRIP_TEXTURED | STRIP_ALPHA);
            break;
        }

        case 7: {    // the textures one by one: show_browse_texture draws what is chosen here
            static int current_texture_id = 0;
            int count = 640;

            // BUG: when there is no texture at all, count ends at -1, not at 0
            while (!texture_mgr.is_valid_texture(current_texture_id)) {
                current_texture_id++;
                if (current_texture_id >= 640) {
                    current_texture_id = 0;
                }
                if (count-- == 0) {
                    break;
                }
            }

            if (count == 0) {
                dbg_printf("No Textures\n");
                break;
            }

            browse_tex_id = current_texture_id;

            switch (key) {
                case GET_KEY_EDIT_LEFT_ARROW:
                    current_texture_id--;
                    break;
                case GET_KEY_EDIT_RIGHT_ARROW:
                    current_texture_id++;
                    break;
            }
            break;
        }

        case 17:    // what was drawn
            render_mgr.debug_display();
            break;

        case 4: {    // how large the findpath is
            FindpathGraph *findpath_p = g_scene_graph.get_findpath_p();    // our name

            if (findpath_p) {
                dbg_printf("%d Faces\n", findpath_p->num_faces);
                dbg_printf("%d Verts\n", findpath_p->num_verts);
                dbg_printf("%d Zone Polygons\n", findpath_p->no_of_zone_polygons);
                dbg_printf("\n");

                dbg_printf("%d Connecting Edges\n", findpath_p->no_of_connecting_edges);
                dbg_printf("%d Step Edges\n", findpath_p->no_of_step_edges);
                dbg_printf("%d Unconnected Edges\n", findpath_p->no_of_unconnected_edges);
                dbg_printf("%d Wall Edges\n", findpath_p->no_of_wall_edges);
            }
            break;
        }

        case 18: {    // the objects
            static int obj_num = 0;
            int num_objects = object_mgr.display_object_list(obj_num);

            switch (key) {
                case GET_KEY_EDIT_UP_ARROW:
                    obj_num--;
                    if (obj_num < -1) {
                        obj_num = num_objects - 1;
                    }
                    break;
                case GET_KEY_EDIT_DOWN_ARROW:
                    obj_num++;
                    if (obj_num >= num_objects) {
                        obj_num = -1;
                    }
                    break;
            }
            break;
        }

        case 12: {    // the scripts
            static int script_num = -1;
            int num_scripts = script_mgr.display_script_list(script_num);

            switch (key) {
                case GET_KEY_EDIT_UP_ARROW:
                    script_num--;
                    if (script_num < -1) {
                        script_num = num_scripts - 1;
                    }
                    break;
                case GET_KEY_EDIT_DOWN_ARROW:
                    script_num++;
                    if (script_num >= num_scripts) {
                        script_num = -1;
                    }
                    break;
            }
            break;
        }

        case 8: {    // the memory
            u_int used;
            u_int free;
            u_int stack;
            u_int stack_size;
            u_int exe_size_including_bss;
            u_int bss_size;

            used = get_used_memory();
            free = get_free_memory();

            get_stack_memory(stack, stack_size);

            get_exe_size(exe_size_including_bss, bss_size);

            dbg_printf("\n");
            dbg_printf("Memory Used = %dBytes (%dKb) (%0.2fMb)\n", used, used / 1024, used / (1024.0f * 1024.0f));
            dbg_printf("Memory Free = %dBytes (%dKb) (%0.2fMb)\n", free, free / 1024, free / (1024.0f * 1024.0f));
            dbg_printf("Stack       = %dBytes (%x08 - %x08)\n", stack_size, stack, stack + (stack_size - 1));
            dbg_printf("Exe         = %dBytes (%0.2fKb)\n", exe_size_including_bss, exe_size_including_bss / 1024.0f);
            dbg_printf("Bss         = %dBytes (%0.2fKb)\n", bss_size, bss_size / 1024.0f);

            dbg_printf("\n\n\n\n\n\n");

            dbg_printf("\n\n\n%0.2fKb MipMap Memory Used\n", total_mipmap_memory / 1024.0f);
            break;
        }

        case 19:    // eight numbers for tests
            switch (key) {
                case GET_KEY_EDIT_LEFT_ARROW:
                    debug_edit_numbers[current_debug_edit_number]--;
                    break;
                case GET_KEY_EDIT_RIGHT_ARROW:
                    debug_edit_numbers[current_debug_edit_number]++;
                    break;
            }

            for (int i = 0; i < 8; i++) {
                if (i == current_debug_edit_number) {
                    dbg_text_set_colour(DBG_GREEN);
                    dbg_printf("%d = %d\n", i, debug_edit_numbers[i]);
                } else {
                    dbg_text_set_colour(DBG_WHITE);
                    dbg_printf("%d = %d\n", i, debug_edit_numbers[i]);
                }
            }

            switch (key) {
                case GET_KEY_EDIT_DOWN_ARROW:
                    current_debug_edit_number++;
                    if (current_debug_edit_number >= 8) {
                        current_debug_edit_number = 7;
                    }
                    break;
                case GET_KEY_EDIT_UP_ARROW:
                    current_debug_edit_number--;
                    if (current_debug_edit_number < 0) {
                        current_debug_edit_number = 0;
                    }
                    break;
            }
            break;

        case 20:    // the editor for the blending
            switch (ed_blen_var) {
                case 0:
                    val = edit_blend_alpha_a;
                    break;
                case 1:
                    val = edit_blend_alpha_b;
                    break;
                case 2:
                    val = edit_blend_alpha_c;
                    break;
                case 3:
                    val = edit_blend_alpha_d;
                    break;
                case 4:
                    val = edit_blend_alpha_fix;
                    break;
            }

            if (ed_blen_var == 0) {
                dbg_text_set_colour(DBG_GREEN);
            } else {
                dbg_text_set_colour(DBG_WHITE);
            }
            dbg_printf("A   %s\n", ed_blen_colour[edit_blend_alpha_a]);

            if (ed_blen_var == 1) {
                dbg_text_set_colour(DBG_GREEN);
            } else {
                dbg_text_set_colour(DBG_WHITE);
            }
            dbg_printf("B   %s\n", ed_blen_colour[edit_blend_alpha_b]);

            if (ed_blen_var == 2) {
                dbg_text_set_colour(DBG_GREEN);
            } else {
                dbg_text_set_colour(DBG_WHITE);
            }
            dbg_printf("C   %s\n", ed_blen_alpha[edit_blend_alpha_c]);

            if (ed_blen_var == 3) {
                dbg_text_set_colour(DBG_GREEN);
            } else {
                dbg_text_set_colour(DBG_WHITE);
            }
            dbg_printf("D   %s\n", ed_blen_colour[edit_blend_alpha_d]);

            if (ed_blen_var == 4) {
                dbg_text_set_colour(DBG_GREEN);
            } else {
                dbg_text_set_colour(DBG_WHITE);
            }
            dbg_printf("FIX %04x\n", edit_blend_alpha_fix);

            dbg_text_set_colour(DBG_WHITE);

            switch (key) {
                case GET_KEY_EDIT_LEFT_ARROW:
                    val--;
                    break;
                case GET_KEY_EDIT_RIGHT_ARROW:
                    val++;
                    break;
            }

            if (ed_blen_var == 4) {
                if (val > 255) {
                    val = 0;
                }
            } else {
                if (val > 2) {
                    val = 0;
                }
            }

            switch (ed_blen_var) {
                case 0:
                    edit_blend_alpha_a = val;
                    break;
                case 1:
                    edit_blend_alpha_b = val;
                    break;
                case 2:
                    edit_blend_alpha_c = val;
                    break;
                case 3:
                    edit_blend_alpha_d = val;
                    break;
                case 4:
                    edit_blend_alpha_fix = val;
                    break;
            }

            switch (key) {
                case GET_KEY_EDIT_DOWN_ARROW:
                    ed_blen_var++;
                    if (ed_blen_var >= 5) {
                        ed_blen_var = 4;
                    }
                    break;
                case GET_KEY_EDIT_UP_ARROW:
                    ed_blen_var--;
                    if (ed_blen_var < 0) {
                        ed_blen_var = 0;
                    }
                    break;
            }
            break;

        case 22:    // the variables in monitor_entries
            dbg_printf("Monitor\n");
            dbg_printf("-------\n");
            dbg_printf("\n");

            for (i = 0; monitor_entries[i].type != MON_END; i++) {
                switch (monitor_entries[i].type) {
                    case MON_FLOAT:
                        sprintf(name, "%f", *monitor_entries[i].data.f_p);
                        break;
                    case MON_I:
                        sprintf(name, "%d", *monitor_entries[i].data.i_p);
                        break;
                    case MON_UI:
                        sprintf(name, "%d", *monitor_entries[i].data.iu_p);
                        break;
                }

                memset(title, ' ', sizeof(title));
                sprintf(title, "%s", monitor_entries[i].name_p);
                title[strlen(monitor_entries[i].name_p)] = ' ';

                sprintf(&title[24], "%s\n", name);
                dbg_printf(title);
            }
            break;

        case 13: {    // the resources
            static float pos = 0.0f;

            dbg_text_set_pos(0.0f, pos, 0.04f);
            resource_mgr.debug_draw();

            switch (key) {
                case GET_KEY_EDIT_HOME:
                    pos += 0.0f;
                    break;
                case GET_KEY_EDIT_PAGE_UP:
                    pos += 64.0f;
                    break;
                case GET_KEY_EDIT_PAGE_DOWN:
                    pos -= 64.0f;
                    break;
                case GET_KEY_EDIT_DOWN_ARROW:
                    pos -= 8.0f;
                    break;
                case GET_KEY_EDIT_UP_ARROW:
                    pos += 8.0f;
                    break;
            }

            if (pos >= 0.0f) {
                pos = 0.0f;
            }
            break;
        }

        case 14:    // the profiler's bar alone
            profiler.display(prof_handle, 0, 0);
            break;

        case 15: {    // the profiler with its text
            static int frames = 3;
            int num;

            profiler.set_num_display_frames(frames);

            switch (key) {
                case GET_KEY_EDIT_PAGE_UP:
                    frames++;
                    if (frames > 10) {
                        frames = 10;
                    }
                    break;
                case GET_KEY_EDIT_PAGE_DOWN:
                    frames--;
                    if (frames <= 0) {
                        frames = 1;
                    }
                    break;
                case GET_KEY_EDIT_LEFT_ARROW:
                    prof_handle--;
                    break;
                case GET_KEY_EDIT_RIGHT_ARROW:
                    prof_handle++;
                    break;
                case GET_KEY_EDIT_UP_ARROW:
                    prof_index--;
                    break;
                case GET_KEY_EDIT_DOWN_ARROW:
                    prof_index++;
                    break;
            }

            if (mod_keys == MOD_KEY_RIGHT_SHIFT) {
                profiler.reset_max_times();
            }

            if (prof_handle < 0) {
                prof_handle = 0;
            }
            if (prof_handle >= profiler.get_number_of_handles()) {
                prof_handle = profiler.get_number_of_handles() - 1;
            }

            num = 0;
            for (i = 0; i < profiler.get_number_of_profiles(); i++) {
                if (profiler.get_log_entry(i).handle == prof_handle) {
                    num++;
                }
            }

            if (prof_index < 0) {
                prof_index = 0;
            }
            if (prof_index >= num) {
                prof_index = num - 1;
            }

            profiler.display(prof_handle, 1, prof_index);

            dbg_printf("\n\nPress R-SHIFT To Reset Max");
            break;
        }

        case 16: {    // the lists for the graphics chip
            Vif1_packet &vif = render_mgr.get_vif1_dma();    // our name

            vif.draw_debug_info("Render Manager VIF1 World DMA List", 16.0f);
            draw_line_vif.draw_debug_info("W-Space Line VIF1 World DMA List", 96.0f);
            break;
        }

        case 21: {    // the memory as numbers. It begins with this function
            static u_int address = (u_int) print_debug_info;
            static u_int width = 16;
            static u_int height = 16;
            u_int disp_size = width * height;

            hex_dump((void *) address, disp_size, width);

            switch (key) {
                case GET_KEY_EDIT_PAGE_UP:
                    address -= disp_size;
                    break;
                case GET_KEY_EDIT_PAGE_DOWN:
                    address += disp_size;
                    break;
                case GET_KEY_EDIT_LEFT_ARROW:
                    address--;
                    break;
                case GET_KEY_EDIT_RIGHT_ARROW:
                    address++;
                    break;
                case GET_KEY_EDIT_DOWN_ARROW:
                    address += width;
                    break;
                case GET_KEY_EDIT_UP_ARROW:
                    address -= width;
                    break;
            }
            break;
        }

        case 9:    // the heaps
            heap_manager.display_summary();
            break;

        case 10: {    // the blocks of one heap
            int number_of_heaps = heap_manager.get_number_of_heaps();
            Heap *heap_p = heap_manager.get_heap_number(heap_number);

            dbg_text_set_pos(0.0f, hyp, 0.04f);
            sprintf(title, "%0.2fKb Free%s", heap_p->get_free_memory() / 1024.0f, heap_p->fragmented() ? " (Fragmented)" : "");
            heap_p->send_to_debugger(title);

            switch (key) {
                case GET_KEY_EDIT_HOME:
                    hyp += 0.0f;
                    break;
                case GET_KEY_EDIT_PAGE_UP:
                    hyp += 64.0f;
                    break;
                case GET_KEY_EDIT_PAGE_DOWN:
                    hyp -= 64.0f;
                    break;
                case GET_KEY_EDIT_LEFT_ARROW:
                    if (heap_number != 0) {
                        heap_number--;
                    }
                    break;
                case GET_KEY_EDIT_RIGHT_ARROW:
                    if (heap_number != number_of_heaps - 1) {
                        heap_number++;
                    }
                    break;
                case GET_KEY_EDIT_DOWN_ARROW:
                    hyp -= 8.0f;
                    break;
                case GET_KEY_EDIT_UP_ARROW:
                    hyp += 8.0f;
                    break;
            }

            if (hyp >= 0.0f) {
                hyp = 0.0f;
            }
            break;
        }

        case 1:    // the switches and their keys
            dbg_printf("\n");
            dbg_printf("KEYBOARD HELP\n");
            dbg_printf("-------------\n");
            dbg_printf("\n");

            s_p = sw_tab;
            while (s_p->key) {
                if (s_p->key > 0) {
                    dbg_printf("%c - (%d) %s\n", s_p->key, *s_p->switch_p, s_p->help_p);
                } else {
                    dbg_printf("\n");
                }
                s_p++;
            }
            dbg_printf("\n");
            break;

        case 11:    // the shadows
            dbg_printf("Shadow Info\n");
            debug_draw_shadow_texture();

            dbg_printf("\n%d BG Shadow Objects\n", num_shadow_bg_objects);
            dbg_printf("%d BG Shadow Meshes\n", num_shadow_bg_meshes);

            num_shadow_bg_meshes = 0;
            num_shadow_bg_objects = 0;
            break;

        default:
            display_mode = 0;
            break;
    }

    last_display_mode = display_mode;

    switch (key) {
        case ' ':
            display_mode = 0;
            key = 0;
            break;
        case GET_KEY_TAB:
            display_mode++;
            key = 0;
            break;
    }

    // what the switches ask for
    if (dbg_obj_mode) {
        display_mode = 18;
        dbg_obj_mode = 0;
    }

    if (dbg_screen_shot) {
        display_mgr.screen_shot();
        dbg_screen_shot = 0;
    }

    if (dbg_gib_all) {
        static int num = 0;
        char name[256];

        sprintf(name, "TextureMgr%d.txt", num++);
        texture_mgr.dump_texture_list_to_file(name);
        dbg_gib_all = 0;
    }

    if (dbg_skip_level) {
        dbg_skip_level = 0;
        request_next_level();
    }

    if (dbg_trigger_template) {
        if (game.get_level_number() != LEVEL_FRONTEND) {
            for (int floor = 0; floor < current_scene_p->num_floors; floor++) {
                for (int rm = 0; rm < current_scene_p->floors_p[floor].num_rooms; rm++) {
                    if (rm >= 0) {
                        if (floor < current_scene_p->num_floors) {
                            Room *const room_p = &current_scene_p->floors_p[floor].rooms_p[rm];    // our name

                            room_p->light_on ^= 1;
                            room_p->set_light_state(room_p->light_on);
                        }
                    }
                }
            }
        } else {
            Vec3 pos = camera_mgr.get_current_camera().get_pos();
            pos += camera_mgr.get_current_camera().get_dir() * 100.0f;

            init_effect("BatHit", pos, NULL);
        }
        dbg_trigger_template = 0;
    }

    if (dbg_reset_level) {
        game.get_world().reset_level();
        dbg_reset_level = 0;
    }

    if (dbg_destruct_all) {
        game.get_world().destruct_level();
        dbg_destruct_all = 0;
    }

    if (dbg_reload_psys) {
        game.get_world().reset_gfx();

        fx_script_resources.kill_all();
        template_resources.kill_all();

        dbg_reload_psys = 0;
    }

    if (dbg_object_mgr_dump) {
        object_mgr.dump_object_list_to_file();
        dbg_object_mgr_dump = 0;
    }

    if (dbg_malloc_dump) {
        dbg_mallocs_to_file();
        dbg_malloc_dump = 0;
    }

    // the switches themselves
    s_p = sw_tab;
    while (key && s_p->key) {
        if (s_p->key > 0) {
            if (key == s_p->key) {
                *s_p->switch_p = !*s_p->switch_p;
                key = 0;
            }
        }
        s_p++;
    }
}

/*
================
hex_dump

Prints length bytes of the memory at addr, width in each line, first as numbers and then as characters. ** stands for what isn't there.
================
*/
void hex_dump(void *addr, u_int length, u_int width)
{
    ulong count;
    ubyte chr;
    ulong len;
    ulong temp_len;
    ubyte *address_p;
    char temp[512];
    char line[512];

    address_p = (ubyte *) addr;
    len = 0;

    while (len < length) {
        sprintf(line, "%08x ", address_p);

        temp_len = len;
        count = 0;
        while (count != width) {
            if (len >= length || (u_int) &address_p[count] > LAST_ADDRESS) {
                strcat(line, "** ");
            } else {
                chr = address_p[count];
                sprintf(temp, "%02x ", chr);
                strcat(line, temp);
            }
            count++;
            len++;
        }
        len = temp_len;

        count = 0;
        strcat(line, " ");

        while (count != width && len != length) {
            chr = address_p[count];
            if ((u_int) &address_p[count] <= LAST_ADDRESS) {
                if (chr < 32 || chr > 128) {
                    chr = '.';
                }
            }

            sprintf(temp, "%c", chr);
            strcat(line, temp);

            count++;
            len++;
        }

        strcat(line, "\n");
        dbg_printf(line);

        address_p += width;
    }

    dbg_printf("\n");
}
