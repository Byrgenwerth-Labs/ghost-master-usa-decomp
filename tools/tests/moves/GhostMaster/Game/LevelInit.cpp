// The high half of an address gets into its register by a `move` (0x1DF7F0), and another high half of the same variable stands between: the tools have to find the right one (selftest.sh, "moves")

#include "types.h"
#include "functions.h"
#include "globals.h"
#include "library.h"
#include "Vector.h"
#include "Object.h"
#include "Actor.h"
#include "npc.h"
#include "BaseAI.h"
#include "entity.h"
#include "game.h"
#include "Objective.h"
#include "BaseBody.h"
#include "List.h"
#include "MiniFindpath.h"



void level_init_summoners_folly()
{
    Npc *human_p;

    preload_character_resources("Lucky", 1);
    preload_character_resources("Moonscream", 1);
    preload_character_resources("Weatherwitch", 1);
    preload_character_resources("Scarecrow", 1);
    preload_character_resources("Whirlweird", 1);
    preload_character_resources("Darkling", 1);
    preload_character_resources("FratGeek2", 0);
    preload_character_resources("Professor", 0);
    load_char_anim_bank("RESEARCHERB");
    load_char_anim_bank("RESEARCHERA");

    memcpy(&ghosts[0], &ghost_lucky, sizeof(ghost_s));
    memcpy(&ghosts[1], &ghost_scarecrow, sizeof(ghost_s));
    memcpy(&ghosts[2], &ghost_whirlweird, sizeof(ghost_s));
    memcpy(&ghosts[3], &ghost_moonscream, sizeof(ghost_s));
    memcpy(&ghosts[4], &ghost_weatherwitch, sizeof(ghost_s));
    num_ghosts = 5;
    max_ghosts = 5;

    // the Weatherwitch, a ghost that the player has to free
    {
        Npc *ghost_p;
        DynamicLight *light_p;

        ghost_p = new Npc;
        ghost_p->set_name(ghosts[4].name);
        object_mgr.add_object(ghost_p);
        ghost_p->init(ghosts[4].name, Vec3(-600.0f, -50.0f, 260.0f), 1, 8.0f, NULL, 1, NULL);
        ghosts[4].npc_handle = ghost_p->get_handle();

        Vec4 colour(0.0f, 255.0f, 0.0f, 1.0f);
        light_p = new DynamicLight;
        light_p->set_name("GLight1");
        object_mgr.add_object(light_p);
        light_p->init(2, (Vec4 &) ghost_p->get_pos(), 100.0f, colour, 0x80000000);
        ghost_p->add_child_entity(*light_p);

        Vec4 colour2(128.0f, 64.0f, 64.0f, 1.0f);
        light_p = new DynamicLight;
        light_p->set_name("GLight2");
        object_mgr.add_object(light_p);
        light_p->init(3, (Vec4 &) ghost_p->get_pos(), 100.0f, colour2, 0x80000000);
        ghost_p->add_child_entity(*light_p);

        ghost_p->set_flag(0x60);
        ghost_p->set_fade(0.0f);
        ghost_p->set_fade_data(0.01f, 0.0f, 0.6f);

        Vec3 dir = ghost_p->get_dir();
        dir.rotate(220.0f, Vec4(0.0f, 1.0f, 0.0f, 0.0f));
        ghost_p->set_dir(dir);

        // onto the floor
        Vec3 ghost_pos = ghost_p->get_pos();
        Vec4 pos = ghost_p->get_pos();
        Vec4 pos2 = pos;
        Vec4 intersection;

        pos.y += 20.0f;
        pos2.y -= 20.0f;

        FindpathStatus *findpath_p = ghost_p->get_findpath_p();    // our name
        if (findpath_p) {
            FpFace *fpface = findpath_p->find_findpath_face_below_points_i(pos, pos2, &intersection);
            if (fpface) {
                zone_polygon_s *zone_poly_p = fpface->zone_poly_p;

                ghost_pos.y = zone_poly_p->centroid.y;
                ghost_p->set_pos(ghost_pos);
            }
        }
    }
    num_ghosts = 4;

    memcpy(&humans[0], &human_Sarah, sizeof(human_s));
    humans[0].health = 100.0f;
    humans[0].resistance = 20.0f;
    for (int i = 0; i < 10; i++) {
        humans[0].talk_count[i] = 30.0f + get_frandom_number(0.0f, 5.0f);
    }

    memcpy(&humans[1], &human_Richard, sizeof(human_s));
    humans[1].health = 100.0f;
    humans[1].resistance = 20.0f;
    for (int i = 0; i < 10; i++) {
        humans[1].talk_count[i] = 30.0f + get_frandom_number(0.0f, 5.0f);
    }

    memcpy(&humans[2], &human_Bruce, sizeof(human_s));
    humans[2].health = 100.0f;
    humans[2].resistance = 20.0f;
    for (int i = 0; i < 10; i++) {
        humans[2].talk_count[i] = 30.0f + get_frandom_number(0.0f, 5.0f);
    }

    memcpy(&humans[3], &human_Sanchez, sizeof(human_s));
    humans[3].health = 100.0f;
    humans[3].resistance = 20.0f;
    for (int i = 0; i < 10; i++) {
        humans[3].talk_count[i] = 30.0f + get_frandom_number(0.0f, 5.0f);
    }
    num_humans = 4;

    Vec4 point0(-530.0f, -60.0f, -980.0f, 0.0f);

    human_p = new Npc;
    human_p->set_name("ResearcherA");
    object_mgr.add_object(human_p);
    human_p->init("ResearcherA", point0, 1, 8.0f, "Human", 1, NULL);
    humans[0].npc_handle = human_p->get_handle();
    human_p->create_shadow(SHADOW_TYPE_DISC);
    human_p->set_affinity_table(summoners_girl8_affinities, 4);
    human_p->set_like_todo_table(summoners_girl8_like_todos, 4);
    human_p->set_like_todo_first_table(summoners_first_todos, 5);
    humans[human_p->m_panel_index].bored = 180.0f;
    humans[human_p->m_panel_index].bored_factor = 0.75f;
    humans[human_p->m_panel_index].toilet = 2;
    humans[human_p->m_panel_index].hungry = 300.0f;
    humans[human_p->m_panel_index].thought_bubble_id = bubble_spraycan_id;
    strcpy(humans[human_p->m_panel_index].thought_bubble_glow_item, "LOD0_11O_R7_INSECTISIDE");
    humans[human_p->m_panel_index].cando_floor_check = -2;      // only what is on the same floor

    human_p = new Npc;
    human_p->set_name("ResearcherB");
    object_mgr.add_object(human_p);
    human_p->init("ResearcherB", point0, 1, 8.0f, "Human", 1, NULL);
    humans[1].npc_handle = human_p->get_handle();
    human_p->create_shadow(SHADOW_TYPE_DISC);
    human_p->set_affinity_table(summoners_boy1_affinities, 3);
    human_p->set_like_todo_table(summoners_boy1_like_todos, 6);
    human_p->set_like_todo_first_table(summoners_first_todos, 5);
    humans[human_p->m_panel_index].bored = 120.0f;
    humans[human_p->m_panel_index].bored_factor = 0.75f;
    humans[human_p->m_panel_index].toilet = 1;
    humans[human_p->m_panel_index].hungry = 180.0f;
    humans[human_p->m_panel_index].cando_floor_check = -2;

    human_p = new Npc;
    human_p->set_name("ResearcherC");
    object_mgr.add_object(human_p);
    human_p->init("ResearcherC", point0, 1, 8.0f, "Human", 1, NULL);
    humans[2].npc_handle = human_p->get_handle();
    human_p->create_shadow(SHADOW_TYPE_DISC);
    human_p->set_affinity_table(summoners_boy2_affinities, 4);
    human_p->set_like_todo_table(summoners_boy2_like_todos, 6);
    human_p->set_like_todo_first_table(summoners_bruce_first_todos, 6);
    humans[human_p->m_panel_index].bored = 180.0f;
    humans[human_p->m_panel_index].bored_factor = 0.75f;
    humans[human_p->m_panel_index].toilet = 1;
    humans[human_p->m_panel_index].hungry = 240.0f;
    humans[human_p->m_panel_index].thought_bubble_id = bubble_key_id;
    strcpy(humans[human_p->m_panel_index].thought_bubble_glow_item, "KEY01");
    humans[human_p->m_panel_index].cando_floor_check = -2;

    human_p = new Npc;
    human_p->set_name("FilmStudentC");
    object_mgr.add_object(human_p);
    human_p->init("FilmStudentC", point0, 1, 8.0f, "Human", 1, NULL);
    humans[3].npc_handle = human_p->get_handle();
    human_p->create_shadow(SHADOW_TYPE_DISC);
    human_p->set_affinity_table(summoners_boy3_affinities, 4);
    human_p->set_like_todo_table(summoners_boy3_like_todos, 6);
    human_p->set_like_todo_first_table(summoners_first_todos, 5);
    humans[human_p->m_panel_index].bored = 60.0f;
    humans[human_p->m_panel_index].bored_factor = 0.75f;
    humans[human_p->m_panel_index].toilet = 1;
    humans[human_p->m_panel_index].hungry = 120.0f;
    humans[human_p->m_panel_index].thought_bubble_id = bubble_book_id;
    strcpy(humans[human_p->m_panel_index].thought_bubble_glow_item, "OLDBOOK");
    humans[human_p->m_panel_index].cando_floor_check = -2;

    current_floor = 2;
    sound_mgr.play_music_stream("level_start_1", true);
    display_plasm = 0;
    max_plasm = global_max_plasm;
    plasm = 3;
    plasm_level_regen = 3;

    // the wasps' nest becomes an object of its own, so that the wasps can come out of it
    {
        Sector *check_sector_p = get_sector_from_floor_and_room(1, 9);
        if (check_sector_p) {
            for (int i = 0; i < check_sector_p->m_num_objects; i++) {
                GeometryObject &object = check_sector_p->m_objects_p[i];    // our name

                if (stristr(object.m_name, "HIVE")) {
                    GeomObj *go_p;
                    Vec3 pos = object.m_centre;

                    go_p = new GeomObj;
                    go_p->set_name(object.m_name);
                    object_mgr.add_object(go_p);
                    go_p->init(pos, object.m_name);
                    object.m_flags &= ~1u;                 // the level doesn't draw it any more
                    summoners_wasp_nest = go_p->get_handle();
                    init_wasps((Actor *) object_mgr.get_object_ptr(summoners_wasp_nest), POWER_WASPS, 1, 9);
                }
            }
        }
    }

    // the light at the trap doors
    Vec4 colour(220.0f, 220.0f, 220.0f, 1.0f);
    Vec4 trap_door_pos(100.0f, -20.0f, 400.0f, 1.0f);
    DynamicLight *light_p;

    light_p = new DynamicLight;
    light_p->set_name("Light");
    object_mgr.add_object(light_p);
    light_p->init(4, trap_door_pos, 130.0f, colour, 0);
    summoners_light_handle = light_p->get_handle();
    summoners_trap_doors.init();

    hours_before_midnight = 3;
    g_panel_p->load_ghost_human_panel_level_resources();
    preload_panel_human_icon(human_Krauss, 1);
    preload_panel_human_icon(human_Norris, 1);
}
