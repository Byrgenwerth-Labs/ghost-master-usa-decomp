// ScriptObject.cpp -- what a level's script can do: change its state, send messages, make sounds, effects and enemies

#include "types.h"
#include "functions.h"
#include "globals.h"
#include "library.h"
#include "names.h"
#include "ScriptObject.h"
#include "Vector.h"
#include "game.h"
#include "LevelData.h"
#include "entity.h"
#include "List.h"
#include "BaseDisplayMgr.h"
#include "MiniFindpath.h"
#include "logging.h"

/*
================
ScriptObject::ScriptObject
================
*/
ScriptObject::ScriptObject()
{
    reset();
}

/*
================
ScriptObject::~ScriptObject
================
*/
ScriptObject::~ScriptObject()
{
}

/*
================
ScriptObject::operator new
================
*/
void *ScriptObject::operator new(size_t num_bytes)
{
    return dbg_malloc(0, num_bytes, 101, __FILE__, NULL);
}

/*
================
ScriptObject::operator delete
================
*/
void ScriptObject::operator delete(void *address_p)
{
    dbg_free(address_p);
}

/*
================
ScriptObject::reset
================
*/
void ScriptObject::reset()
{
    m_handle = 0;
    m_force_state_change = false;
    m_delete = false;
    m_state = 0;
    m_next_state = 0;
    m_active = false;
    m_last_message_type = MSG_Null;
}

/*
================
ScriptObject::debug_text

Like printf, to the part of the screen that belongs to the scripts
================
*/
void ScriptObject::debug_text(char *text, ...)
{
    char outstr[2048];
    va_list args;                                         // our name

    va_start(args, text);
    vsprintf(outstr, text, args);
    va_end(args);
    dbg_script_printf(outstr);
}

/*
================
ScriptObject::set_name

A name of 32 characters or more is cut off and then has no end
================
*/
void ScriptObject::set_name(const char *name)
{
    strncpy(m_name, name, sizeof(m_name));
}

/*
================
ScriptObject::display_debug_info
================
*/
void ScriptObject::display_debug_info()
{
    dbg_printf("name = %s\n", m_name);
    dbg_printf("   state:        %s\n", get_debug_state_string());
    dbg_printf("   last message: %s\n", get_script_message_string(m_last_message_type));
}

/*
================
ScriptObject::execute

One step of the script: it sends itself the message for it. Always returns true
================
*/
bool ScriptObject::execute()
{
    script_mgr.send_immediate_message(MSG_SYSTEM_Execute, m_handle, m_handle, NULL);
    return true;
}

/*
================
ScriptObject::set_state

The script goes to this state when its present message is dealt with, also when it is in it already
================
*/
void ScriptObject::set_state(ulong state)
{
    m_force_state_change = true;
    m_next_state = state;
}

/*
================
ScriptObject::activate

Starts the script. Once it runs, nothing happens
================
*/
void ScriptObject::activate()
{
    if (!m_active) {
        script_mgr.send_immediate_message(MSG_SYSTEM_Init, m_handle, m_handle, NULL);
        m_active = true;
    }
}

/*
================
ScriptObject::send_delayed_message_to_self

Only the scripts' own messages may be sent, not those of the system and the game
================
*/
void ScriptObject::send_delayed_message_to_self(sm_type_e msg_type, int delay)
{
    if (msg_type & (MSG_IS_SYSTEM | MSG_IS_GAME)) {
        SHUT_DOWN_WITH(268, "Trying to send SYSTEM or GAME message\n\n  %s\n\nfrom script\n\n  %s\n\nOnly MSG_SCRIPT_ messages are allowed!\n",
                get_script_message_string(msg_type), m_name);
    }
    script_mgr.send_delayed_message(msg_type, delay, m_handle, m_handle);
}

/*
================
ScriptObject::send_immediate_message

To the script with this name. Only the scripts' own messages may be sent
================
*/
void ScriptObject::send_immediate_message(sm_type_e msg_type, const char *receiver_p)
{
    if (msg_type & (MSG_IS_SYSTEM | MSG_IS_GAME)) {
        SHUT_DOWN_WITH(284, "Trying to send SYSTEM or GAME message\n\n  %s\n\nfrom script\n\n  %s\n\nOnly MSG_SCRIPT_ messages are allowed!\n",
                get_script_message_string(msg_type), m_name);
    }
    script_mgr.send_immediate_message(msg_type, m_handle, receiver_p);
}

/*
================
ScriptObject::send_delayed_message

To the script with this name. Only the scripts' own messages may be sent
================
*/
void ScriptObject::send_delayed_message(sm_type_e msg_type, int delay, const char *receiver_p)
{
    if (msg_type & (MSG_IS_SYSTEM | MSG_IS_GAME)) {
        SHUT_DOWN_WITH(300, "Trying to send SYSTEM or GAME message\n\n  %s\n\nfrom script\n\n  %s\n\nOnly MSG_SCRIPT_ messages are allowed!\n",
                get_script_message_string(msg_type), m_name);
    }
    script_mgr.send_delayed_message(msg_type, delay, m_handle, receiver_p);
}

/*
================
ScriptObject::set_last_message_type

Remembered for display_debug_info(). Messages of the system aren't: every step sends one
================
*/
void ScriptObject::set_last_message_type(sm_type_e msg_type)
{
    if (!(msg_type & MSG_IS_SYSTEM)) {
        m_last_message_type = msg_type;
    }
}

/*
================
ScriptObject::draw_cutscene_borders

A black border of this height at the top of the screen and at the bottom
================
*/
void ScriptObject::draw_cutscene_borders(int height)
{
    Vec4 pos;

    pos.set(0.0f, 0.0f, 0.1f, 0.0f);
    draw_screen_space_rectangle(pos, display_mgr.get_width(), height, 0, 0, 0, false, 0x80);
    pos.set(0.0f, display_mgr.get_height() - height, 0.1f, 0.0f);
    draw_screen_space_rectangle(pos, display_mgr.get_width(), height, 0, 0, 0, false, 0x80);
}

/*
================
ScriptObject::play_music_stream
================
*/
int ScriptObject::play_music_stream(const char *filename_p, bool looping)
{
    return sound_mgr.play_music_stream(filename_p, looping);
}

/*
================
ScriptObject::play_sfx
================
*/
int ScriptObject::play_sfx(int id)
{
    return sound_mgr.play_sfx(id);
}

/*
================
ScriptObject::play_sfx

The sound comes from this place in the level
================
*/
int ScriptObject::play_sfx(int id, Vec4 pos)
{
    return sound_mgr.play_sfx(id, 1.0f, false, pos);
}

/*
================
ScriptObject::remove_cutscene_camera
================
*/
void ScriptObject::remove_cutscene_camera()
{
    camera_mgr.remove_cutscene_camera();
}

/*
================
ScriptObject::draw_xz_circle

For debugging: a circle on the floor
================
*/
void ScriptObject::draw_xz_circle(Vec4 centre, float radius)
{
    draw_world_space_circle(centre, radius, X, NULL);
}

/*
================
ScriptObject::draw_line

For debugging: a line in the level, in one colour
================
*/
void ScriptObject::draw_line(Vec4 start, Vec4 end, int r, int g, int b)
{
    draw_world_space_line(start, end,
            r + (g << 8) + (b << 16) + (0x80 << 24),
            r + (g << 8) + (b << 16) + (0x80 << 24));
}

/*
================
ScriptObject::load_psys_effect

Reads the effect from the disc without showing it, so that run_psys_effect() finds it in memory
================
*/
void ScriptObject::load_psys_effect(const char *name_p)
{
    Vec4 origin(0.0f, 0.0f, 0.0f, 1.0f);

    load_effect((char *) name_p, origin, 0, NULL);
}

/*
================
ScriptObject::run_psys_effect
================
*/
void ScriptObject::run_psys_effect(const char *name_p, Vec4 pos)
{
    obj_handle handle = run_effect(name_p, pos, NULL);    // our name

    if (!object_mgr.get_object_ptr(handle)) {
        SHUT_DOWN_WITH(476, "run_psys_effect: Object not created for '%s'!", name_p);
    }
}

/*
================
ScriptObject::get_geometry_object_centre

False when the sector has no such object; pos stays as it was then
================
*/
bool ScriptObject::get_geometry_object_centre(const char *sector_p, const char *obj_name_p, Vec4 &pos)
{
    GeometryObject *geom_obj_p = game.get_world().get_level().get_geometry_object_ptr(sector_p, obj_name_p);

    if (geom_obj_p) {
        pos = *geom_obj_p->get_centre_ptr();
        return true;
    }
    return false;
}

/*
================
ScriptObject::destruct_geometry_object

False when the sector has no such object
================
*/
bool ScriptObject::destruct_geometry_object(const char *sector_p, const char *obj_name_p)
{
    GeometryObject *geom_obj_p = game.get_world().get_level().get_geometry_object_ptr(sector_p, obj_name_p);

    if (geom_obj_p) {
        return geom_obj_p->destruct();
    }
    return false;
}

/*
================
ScriptObject::create_enemy

Always returns true
================
*/
bool ScriptObject::create_enemy(const char *enemy_name_p, Vec4 pos)
{
    Enemy *the_enemy_p = new Enemy;

    the_enemy_p->set_name(enemy_name_p);
    object_mgr.add_object(the_enemy_p);
    the_enemy_p->init((char *) enemy_name_p, pos, 1, 30.0f);
    return true;
}

/*
================
ScriptObject::create_demo_redcap

An enemy of 1.6 times the usual size. Always returns false
================
*/
bool ScriptObject::create_demo_redcap(Vec4 pos)
{
    Enemy *the_enemy_p = new Enemy;

    the_enemy_p->set_name("Enemy Object");
    object_mgr.add_object(the_enemy_p);
    the_enemy_p->init("aredcap", pos, 1, 30.0f);
    the_enemy_p->create_shadow(SHADOW_TYPE_DISC);
    the_enemy_p->set_scale(1.6f);
    return false;
}

/*
================
ScriptObject::get_hero_pos
================
*/
void ScriptObject::get_hero_pos(Vec4 &hero_pos)
{
    Hero *hero_p = (Hero *) object_mgr.get_first_object_of_class(&Hero::m_classHero);

    if (!hero_p) {
        SHUT_DOWN("Unable to get hero position! No Hero class in object list!", 590);
    }
    hero_pos = hero_p->get_pos();
}

/*
================
ScriptObject::create_fx_script

Always returns true
================
*/
bool ScriptObject::create_fx_script(const char *name_p, Vec4 pos)
{
    init_effect((char *) name_p, (Vec3 &) pos, NULL);
    return true;
}

/*
================
ScriptObject::num_enemies_less_than
================
*/
lbool ScriptObject::num_enemies_less_than(int num_enemies)
{
    return enemy_list.No() < num_enemies;
}
