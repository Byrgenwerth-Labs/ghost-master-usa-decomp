// GhostPower.cpp -- what all powers of the ghosts share: how one begins, what it costs, whom it finds, and the spells that it sends

#include "types.h"
#include "functions.h"
#include "globals.h"
#include "library.h"
#include "names.h"
#include "Vector.h"
#include "Matrix.h"
#include "Object.h"
#include "entity.h"
#include "Actor.h"
#include "GhostPower.h"
#include "MiniFindpath.h"
#include "objectmgr.h"
#include "GFXSystem.h"
#include "Ribbon.h"
#include "logging.h"

ghost_power_table_t ghost_power_table[50] = {
    { 0, POWER_TYPE_NONE, 0.0f, "NONE", NULL },
    { 1, POWER_TYPE_TAMPER, 8.0f, "Cut Lights", NULL },
    { 6, POWER_TYPE_TAMPER, 28.0f, "Sparks", NULL },
    { 1, POWER_TYPE_CHASE, 8.0f, "Howl", NULL },
    { 2, POWER_TYPE_CHASE, 12.0f, "Thunderclap", NULL },
    { 1, POWER_TYPE_CHASE, 8.0f, "Twisted Vines", NULL },
    { 3, POWER_TYPE_CHASE, 16.0f, "Footsteps", NULL },
    { 1, POWER_TYPE_CHASE, 8.0f, "Swarm", NULL },
    { 1, POWER_TYPE_ATTRACT, 8.0f, "Flower Power", flower_power_callback },
    { 4, POWER_TYPE_TAMPER, 20.0f, "Strange", NULL },
    { 3, POWER_TYPE_TAMPER, 16.0f, "Tremor", NULL },
    { 5, POWER_TYPE_CHASE, 24.0f, "Chase", NULL },
    { 6, POWER_TYPE_TAMPER, 28.0f, "North Wind", NULL },
    { 5, POWER_TYPE_RESIST, 36.0f, "Frozen Stiff", frozen_stiff_callback },
    { 6, POWER_TYPE_RESIST, 28.0f, "Fireball", fireball_callback },
    { 1, POWER_TYPE_ATTRACT, 8.0f, "Leak", leak_callback },
    { 2, POWER_TYPE_ATTRACT, 12.0f, "Stench", stench_callback },
    { 3, POWER_TYPE_CHASE, 16.0f, "Blood", NULL },
    { 3, POWER_TYPE_RESIST, 24.0f, "Shape Shifter", NULL },
    { 4, POWER_TYPE_RESIST, 30.0f, "Dance Macabre", dance_macabre_callback },
    { 3, POWER_TYPE_CHASE, 16.0f, "Fools Errand", NULL },
    { 2, POWER_TYPE_RESIST, 18.0f, "Faint", faint_callback },
    { 3, POWER_TYPE_MIND, 16.0f, "Reveal", NULL },
    { 3, POWER_TYPE_TAMPER, 16.0f, "Door A Jar", NULL },
    { 3, POWER_TYPE_MIND, 16.0f, "Sleep", sleep_callback },
    { 3, POWER_TYPE_CHASE, 16.0f, "Wake", NULL },
    { 3, POWER_TYPE_CHASE, 16.0f, "Scare", NULL },
    { 4, POWER_TYPE_ATTRACT, 20.0f, "MagicAttract", magic_attract_callback },
    { 5, POWER_TYPE_ATTRACT, 24.0f, "SwapPlaces", NULL },
    { 3, POWER_TYPE_ATTRACT, 16.0f, "Laughter", NULL },
    { 3, POWER_TYPE_TAMPER, 16.0f, "BlowFuse", NULL },
    { 4, POWER_TYPE_TAMPER, 20.0f, "BanzaiStrange", NULL },
    { 6, POWER_TYPE_MIND, 28.0f, "Brainwave", brainwave_callback },
    { 8, POWER_TYPE_RESIST, 54.0f, "Kinesis", NULL },
    { 1, POWER_TYPE_MIND, 8.0f, "Chillout", chillout_callback },
    { 3, POWER_TYPE_MIND, 16.0f, "Swallowed Up", swallowed_up_callback },
    { 6, POWER_TYPE_CHASE, 28.0f, "Secret Door", NULL },
    { 1, POWER_TYPE_RESIST, 12.0f, "Apparition", apparition_callback },
    { 6, POWER_TYPE_TAMPER, 28.0f, "Blackout", NULL },
    { 5, POWER_TYPE_MIND, 24.0f, "Charm", charm_callback },
    { 8, POWER_TYPE_ATTRACT, 36.0f, "The Calling", NULL },
    { 3, POWER_TYPE_NONE, 16.0f, "Wasps", NULL },
    { 3, POWER_TYPE_NONE, 16.0f, "Witch", NULL },
    { 3, POWER_TYPE_NONE, 16.0f, "StayKold", NULL },
    { 3, POWER_TYPE_NONE, 16.0f, "Terror", NULL },
    { 3, POWER_TYPE_NONE, 16.0f, "Belief", NULL },
    { 3, POWER_TYPE_NONE, 16.0f, "Place", NULL },
    { 3, POWER_TYPE_NONE, 16.0f, "Move", NULL },
    { 3, POWER_TYPE_NONE, 16.0f, "Bench", NULL },
    { 3, POWER_TYPE_NONE, 16.0f, "Goto", NULL }
};

Runtimeinfo GhostPower::m_classGhostPower = { "GhostPower", &Object::m_classObject };

/*
================
GhostPower::get_runtime_info
================
*/
Runtimeinfo *GhostPower::get_runtime_info() const
{
    return &m_classGhostPower;
}

/*
================
init_ghost_power

Starts a power of parent_p in a room: takes its price from the plasm, creates the power's object and notes it in the room, which has
place for 16. out_handle gets the object's handle. Witches and StayKold pay nothing, and their power works in the room where they
stand; StayKold's always in room 1 of floor 2. Returns 0 when the power can't start here
================
*/
lbool init_ghost_power(Actor *parent_p, power_e power_type, int floor, int room, int &out_handle)
{
    GhostPower *power_p;
    power_e *pow_p;

    if (power_type != POWER_WITCH && power_type != POWER_STAYKOLD) {
        plasm -= ghost_power_table[power_type].power;

        if (parent_p) {
            ghost_s *ghost_p = &ghosts[parent_p->m_panel_index];
            int find_power = -1;

            for (int i = 0; i < ghost_p->num_powers; i++) {
                if (ghost_p->power_p[i].power_type == power_type) {
                    find_power = i;
                }
            }
            if (find_power == -1) {
                SHUT_DOWN("Error init_ghost_power finding power!!!\n", 170);
            }
        }

        global_who_scared = -1;
        global_ghost_scared = -1;
        global_scared = 0;
        global_do_a_power = 10;
    } else {
        if (power_type != POWER_STAYKOLD) {
            FindpathStatus *fp_p = parent_p->get_findpath_p();    // our name

            if (fp_p) {
                floor = fp_p->get_face_on_floor();
                room = fp_p->get_face_on_room();
            }
        } else {
            floor = 2;
            room = 1;
        }
    }

    switch (power_type) {
    case POWER_CUT_LIGHTS:
        power_p = new PowerCutLights;
        power_p->set_name("CutLights");
        object_mgr.add_object(power_p);
        if (!((PowerCutLights *) power_p)->init(parent_p, power_type, floor, room)) {
            object_mgr.remove_object(power_p, __FILE__, 211, 0);
            return 0;
        }
        break;
    case POWER_FROZEN_STIFF:
        power_p = new PowerFrozenStiff;
        power_p->set_name("FrozenStiff");
        object_mgr.add_object(power_p);
        if (!((PowerFrozenStiff *) power_p)->init(parent_p, power_type, floor, room)) {
            object_mgr.remove_object(power_p, __FILE__, 225, 0);
            return 0;
        }
        break;
    case POWER_SPARKS:
        power_p = new PowerSparks;
        power_p->set_name("Sparks");
        object_mgr.add_object(power_p);
        if (!((PowerSparks *) power_p)->init(parent_p, power_type, floor, room)) {
            object_mgr.remove_object(power_p, __FILE__, 239, 0);
            return 0;
        }
        break;
    case POWER_FIREBALL:
        power_p = new PowerFireball;
        power_p->set_name("Fireball");
        object_mgr.add_object(power_p);
        if (!((PowerFireball *) power_p)->init(parent_p, power_type, floor, room)) {
            object_mgr.remove_object(power_p, __FILE__, 253, 0);
            return 0;
        }
        break;
    case POWER_STAYKOLD:
        power_p = new PowerStayKold;
        power_p->set_name("StayKold");
        object_mgr.add_object(power_p);
        if (!((PowerStayKold *) power_p)->init(parent_p, power_type, floor, room)) {
            object_mgr.remove_object(power_p, __FILE__, 267, 0);
            return 0;
        }
        break;
    case POWER_BLACKOUT:
        power_p = new PowerBlackout;
        power_p->set_name("Blackout");
        object_mgr.add_object(power_p);
        if (!((PowerBlackout *) power_p)->init(parent_p, power_type, floor, room)) {
            object_mgr.remove_object(power_p, __FILE__, 281, 0);
            return 0;
        }
        break;
    case POWER_HOWL:
        power_p = new PowerHowl;
        power_p->set_name("Howl");
        object_mgr.add_object(power_p);
        if (!((PowerHowl *) power_p)->init(parent_p, power_type, floor, room)) {
            object_mgr.remove_object(power_p, __FILE__, 295, 0);
            return 0;
        }
        break;
    case POWER_FAINT:
        power_p = new PowerFaint;
        power_p->set_name("Faint");
        object_mgr.add_object(power_p);
        if (!((PowerFaint *) power_p)->init(parent_p, power_type, floor, room)) {
            object_mgr.remove_object(power_p, __FILE__, 309, 0);
            return 0;
        }
        break;
    case POWER_FLOWER:
        power_p = new PowerFlower;
        power_p->set_name("FlowerPower");
        object_mgr.add_object(power_p);
        if (!((PowerFlower *) power_p)->init(parent_p, power_type, floor, room)) {
            object_mgr.remove_object(power_p, __FILE__, 323, 0);
            return 0;
        }
        break;
    case POWER_THUNDERCLAP:
        power_p = new PowerThunderclap;
        power_p->set_name("Thunderclap");
        object_mgr.add_object(power_p);
        if (!((PowerThunderclap *) power_p)->init(parent_p, power_type, floor, room)) {
            object_mgr.remove_object(power_p, __FILE__, 337, 0);
            return 0;
        }
        break;
    case POWER_STRANGE:
        power_p = new PowerStrange;
        power_p->set_name("Strange");
        object_mgr.add_object(power_p);
        if (!((PowerStrange *) power_p)->init(parent_p, power_type, floor, room)) {
            object_mgr.remove_object(power_p, __FILE__, 351, 0);
            return 0;
        }
        break;
    case POWER_BANZAI_STRANGE:
        power_p = new PowerBanzaiStrange;
        power_p->set_name("Strange");
        object_mgr.add_object(power_p);
        if (!((PowerBanzaiStrange *) power_p)->init(parent_p, power_type, floor, room)) {
            object_mgr.remove_object(power_p, __FILE__, 365, 0);
            return 0;
        }
        break;
    case POWER_TREMOR:
        power_p = new PowerTremor;
        power_p->set_name("Tremor");
        object_mgr.add_object(power_p);
        if (!((PowerTremor *) power_p)->init(parent_p, power_type, floor, room)) {
            object_mgr.remove_object(power_p, __FILE__, 379, 0);
            return 0;
        }
        break;
    case POWER_SWARM:
        power_p = new PowerSwarm;
        power_p->set_name("Swarm");
        object_mgr.add_object(power_p);
        if (!((PowerSwarm *) power_p)->init(parent_p, power_type, floor, room)) {
            object_mgr.remove_object(power_p, __FILE__, 393, 0);
            return 0;
        }
        break;
    case POWER_VINES:
        power_p = new PowerVines;
        power_p->set_name("TwistedVines");
        object_mgr.add_object(power_p);
        if (!((PowerVines *) power_p)->init(parent_p, power_type, floor, room)) {
            object_mgr.remove_object(power_p, __FILE__, 407, 0);
            return 0;
        }
        break;
    case POWER_FOOTSTEPS:
        power_p = new PowerFootSteps;
        power_p->set_name("FootSteps");
        object_mgr.add_object(power_p);
        if (!((PowerFootSteps *) power_p)->init(parent_p, power_type, floor, room)) {
            object_mgr.remove_object(power_p, __FILE__, 421, 0);
            return 0;
        }
        break;
    case POWER_LEAK:
        power_p = new PowerLeak;
        power_p->set_name("Leak");
        object_mgr.add_object(power_p);
        if (!((PowerLeak *) power_p)->init(parent_p, power_type, floor, room)) {
            object_mgr.remove_object(power_p, __FILE__, 435, 0);
            return 0;
        }
        break;
    case POWER_STENCH:
        power_p = new PowerStench;
        power_p->set_name("Stench");
        object_mgr.add_object(power_p);
        if (!((PowerStench *) power_p)->init(parent_p, power_type, floor, room)) {
            object_mgr.remove_object(power_p, __FILE__, 449, 0);
            return 0;
        }
        break;
    case POWER_MAGIC_ATTRACT:
        power_p = new PowerMagicAttract;
        power_p->set_name("MagicAttract");
        object_mgr.add_object(power_p);
        if (!((PowerMagicAttract *) power_p)->init(parent_p, power_type, floor, room)) {
            object_mgr.remove_object(power_p, __FILE__, 463, 0);
            return 0;
        }
        break;
    case POWER_SWAP_PLACES:
        power_p = new PowerSwapPlaces;
        power_p->set_name("SwapPlaces");
        object_mgr.add_object(power_p);
        if (!((PowerSwapPlaces *) power_p)->init(parent_p, power_type, floor, room)) {
            object_mgr.remove_object(power_p, __FILE__, 477, 0);
            return 0;
        }
        break;
    case POWER_LAUGHTER:
        power_p = new PowerLaughter;
        power_p->set_name("Laughter");
        object_mgr.add_object(power_p);
        if (!((PowerLaughter *) power_p)->init(parent_p, power_type, floor, room)) {
            object_mgr.remove_object(power_p, __FILE__, 492, 0);
            return 0;
        }
        break;
    case POWER_BLOW_FUSE:
        power_p = new PowerBlowFuse;
        power_p->set_name("BlowFuse");
        object_mgr.add_object(power_p);
        if (!((PowerBlowFuse *) power_p)->init(parent_p, power_type, floor, room)) {
            object_mgr.remove_object(power_p, __FILE__, 506, 0);
            return 0;
        }
        break;
    case POWER_BRAINWAVE:
        power_p = new PowerBrainwave;
        power_p->set_name("Brainwave");
        object_mgr.add_object(power_p);
        if (!((PowerBrainwave *) power_p)->init(parent_p, power_type, floor, room)) {
            object_mgr.remove_object(power_p, __FILE__, 520, 0);
            return 0;
        }
        break;
    case POWER_NORTH_WIND:
        power_p = new PowerNorthWind;
        power_p->set_name("NorthWind");
        object_mgr.add_object(power_p);
        if (!((PowerBrainwave *) power_p)->init(parent_p, power_type, floor, room)) {    // BUG: the class of another power. Both do the same
            object_mgr.remove_object(power_p, __FILE__, 534, 0);
            return 0;
        }
        break;
    case POWER_DANCE_MACABRE:
        power_p = new PowerDanceMacabre;
        power_p->set_name("DanceMacabre");
        object_mgr.add_object(power_p);
        if (!((PowerDanceMacabre *) power_p)->init(parent_p, power_type, floor, room)) {
            object_mgr.remove_object(power_p, __FILE__, 548, 0);
            return 0;
        }
        break;
    case POWER_CHILLOUT:
        power_p = new PowerChillout;
        power_p->set_name("Chillout");
        object_mgr.add_object(power_p);
        if (!((PowerChillout *) power_p)->init(parent_p, power_type, floor, room)) {
            object_mgr.remove_object(power_p, __FILE__, 562, 0);
            return 0;
        }
        break;
    case POWER_SWALLOWED_UP:
        power_p = new PowerSwallowedUp;
        power_p->set_name("SwallowedUp");
        object_mgr.add_object(power_p);
        if (!((PowerSwallowedUp *) power_p)->init(parent_p, power_type, floor, room)) {
            object_mgr.remove_object(power_p, __FILE__, 576, 0);
            return 0;
        }
        break;
    case POWER_WASPS:
        power_p = new PowerWasps;
        power_p->set_name("Wasps");
        object_mgr.add_object(power_p);
        if (!((PowerWasps *) power_p)->init(parent_p, power_type, floor, room)) {
            object_mgr.remove_object(power_p, __FILE__, 591, 0);
            return 0;
        }
        break;
    case POWER_SECRET_DOOR:
        power_p = new PowerSecretDoor;
        power_p->set_name("SecretDoor");
        object_mgr.add_object(power_p);
        if (!((PowerSecretDoor *) power_p)->init(parent_p, power_type, floor, room)) {
            object_mgr.remove_object(power_p, __FILE__, 605, 0);
            return 0;
        }
        break;
    case POWER_KINESIS:
        power_p = new PowerKinesis;
        power_p->set_name("Kinesis");
        object_mgr.add_object(power_p);
        if (!((PowerKinesis *) power_p)->init(parent_p, power_type, floor, room)) {
            object_mgr.remove_object(power_p, __FILE__, 619, 0);
            return 0;
        }
        break;
    case POWER_APPARITION:
        power_p = new PowerApparition;
        power_p->set_name("Kinesis");
        object_mgr.add_object(power_p);
        if (!((PowerApparition *) power_p)->init(parent_p, power_type, floor, room)) {
            object_mgr.remove_object(power_p, __FILE__, 633, 0);
            return 0;
        }
        break;
    case POWER_SLEEP:
        power_p = new PowerSleep;
        power_p->set_name("Sleep");
        object_mgr.add_object(power_p);
        if (!((PowerSleep *) power_p)->init(parent_p, power_type, floor, room)) {
            object_mgr.remove_object(power_p, __FILE__, 647, 0);
            return 0;
        }
        break;
    case POWER_WITCH:
        power_p = new PowerWitch;
        power_p->set_name("WitchPow");
        object_mgr.add_object(power_p);
        if (!((PowerWitch *) power_p)->init(parent_p, power_type, floor, room)) {
            object_mgr.remove_object(power_p, __FILE__, 661, 0);
            return 0;
        }
        break;
    case POWER_CHARM:
        power_p = new PowerCharm;
        power_p->set_name("Charm");
        object_mgr.add_object(power_p);
        if (!((PowerCharm *) power_p)->init(parent_p, power_type, floor, room)) {
            object_mgr.remove_object(power_p, __FILE__, 675, 0);
            return 0;
        }
        break;
    case POWER_THE_CALLING:
        power_p = new PowerTheCalling;
        power_p->set_name("TheCalling");
        object_mgr.add_object(power_p);
        if (!((PowerTheCalling *) power_p)->init(parent_p, power_type, floor, room)) {
            object_mgr.remove_object(power_p, __FILE__, 689, 0);
            return 0;
        }
        break;
    case POWER_A_DOOR_AJAR:
        power_p = new PowerADoorAjar;
        power_p->set_name("A_Door_Ajar");
        object_mgr.add_object(power_p);
        if (!((PowerADoorAjar *) power_p)->init(parent_p, power_type, floor, room)) {
            object_mgr.remove_object(power_p, __FILE__, 703, 0);
            return 0;
        }
        break;
    default:
        printf("Unhandled Ghost Power Type!\n");
        return 0;
    }

    power_p->set_power(ghost_power_table[power_type].power);
    out_handle = power_p->get_handle();

    pow_p = current_scene_p->floors_p[floor].rooms_p[room].active_ghost_powers;
    for (int i = 0; i < 16; i++) {
        if (*pow_p == POWER_NONE) {
            *pow_p = power_type;
            power_p->set_room_power_handle(pow_p);

            current_scene_p->floors_p[floor].rooms_p[room].active_power_ghosts[i] = parent_p->m_panel_index |
                    parent_p->m_ghost_or_human << 16;

            Vec3 pos = parent_p->get_pos();

            current_scene_p->floors_p[floor].rooms_p[room].active_power_position[i] = pos;

            current_scene_p->floors_p[floor].rooms_p[room].num_active_powers++;
            break;
        }
        pow_p++;
    }
    return 1;
}

/*
================
get_ghost_power

What the power costs that this ghost has chosen in the panel
================
*/
int get_ghost_power(int index)
{
    return ghost_power_table[ghosts[index].power_p[ghosts[index].power_place].power_type].power;
}

/*
================
get_ghost_power_index

What one of the ghost's powers costs
================
*/
int get_ghost_power_index(int index, int power_index)
{
    return ghost_power_table[ghosts[index].power_p[power_index].power_type].power;
}

/*
================
get_ghost_power_type

What kind of power one of the ghost's is. POWER_TYPE_NONE when the ghost has none
================
*/
power_type_e get_ghost_power_type(int index, int power_index)
{
    if (ghosts[index].power_p == NULL) {
        return POWER_TYPE_NONE;
    }

    return ghost_power_table[ghosts[index].power_p[power_index].power_type].type;
}

/*
================
get_ghost_power_recharge

After how many seconds the ghost can use the chosen power again
================
*/
int get_ghost_power_recharge(int index)
{
    return (int) ghost_power_table[ghosts[index].power_p[ghosts[index].power_place].power_type].recharge;
}

/*
================
get_ghost_power_name

The name of the chosen power. Behind the powers the panel has more to choose: Place for a ghost that isn't bound yet, Move and Bench for
one that is
================
*/
char *get_ghost_power_name(int index)
{
    if (ghosts[index].power_place < ghosts[index].num_powers) {
        return ghost_power_table[ghosts[index].power_p[ghosts[index].power_place].power_type].name_p;
    }

    if (ghosts[index].bound == 2) {
        if (ghosts[index].power_place == ghosts[index].num_powers) {
            return ghost_power_table[POWER_MOVE].name_p;
        }
        return ghost_power_table[POWER_BENCH].name_p;
    }

    return ghost_power_table[POWER_PLACE].name_p;
}

/*
================
GhostPower::GhostPower
================
*/
GhostPower::GhostPower()
{
    m_type = POWER_NONE;
    m_life = 0;
    m_num_child_handles = 0;
    m_state = 0;
    m_room_power_handle_p = NULL;

    memset(m_child_messages, 0, sizeof(m_child_messages));
    memset(m_child_message_params, 0, sizeof(m_child_message_params));
}

/*
================
GhostPower::set_message

An effect of this power reports something, for example that it has reached its target. get_message takes it
================
*/
void GhostPower::set_message(int child_index, gfx_message_e message_type, void *params_p)
{
    m_child_messages[child_index] = message_type;
    m_child_message_params[child_index] = params_p;
}

/*
================
GhostPower::get_message

Takes the first message that an effect has left, with its parameter. GFX_MESSAGE_NULL when there is none
================
*/
gfx_message_e GhostPower::get_message(void **params_p)
{
    for (int i = 0; i < m_num_child_handles; i++) {
        gfx_message_e ret = m_child_messages[i];

        if (ret != GFX_MESSAGE_NULL) {
            *params_p = m_child_message_params[i];
            m_child_messages[i] = GFX_MESSAGE_NULL;
            return ret;
        }
    }

    *params_p = NULL;
    return GFX_MESSAGE_NULL;
}

/*
================
GhostPower::~GhostPower

Takes the power out of the list of its room
================
*/
GhostPower::~GhostPower()
{
    if (m_room_power_handle_p) {
        *m_room_power_handle_p = POWER_NONE;
        current_scene_p->floors_p[m_floor].rooms_p[m_room].num_active_powers--;
        m_room_power_handle_p = NULL;
    }
}

/*
================
GhostPower::shutdown
================
*/
void GhostPower::shutdown()
{
}

/*
================
GhostPower::render
================
*/
void GhostPower::render()
{
}

/*
================
GhostPower::finished
================
*/
lbool GhostPower::finished()
{
    return 0;
}

/*
================
GhostPower::fetter_has_locator

Can this fetter tell where it is?
================
*/
lbool GhostPower::fetter_has_locator(fetter_s *fetter_p)
{
    // BUG: it looks at m_fetter_p, not at the fetter that it is given
    if (!m_fetter_p->locator_p) {
        printf("*** No Locator For Fetter '%s' ***\n", m_fetter_p->object_p->m_name);
        return 0;
    }
    return 1;
}

/*
================
GhostPower::add_child

Notes an effect of this power. Returns its place in the list, which is also that of its message
================
*/
int GhostPower::add_child(int handle)
{
    m_child_handles[m_num_child_handles++] = handle;
    return m_num_child_handles - 1;
}

/*
================
GhostPower::all_child_handles_finished

Are all effects of this power over?
================
*/
lbool GhostPower::all_child_handles_finished()
{
    int i;

    for (i = 0; i < m_num_child_handles; i++) {
        if (object_mgr.get_object_ptr(m_child_handles[i])) {
            return 0;
        }
    }
    return 1;
}

/*
================
GhostPower::kill_all_children
================
*/
void GhostPower::kill_all_children()
{
    int i;

    for (i = 0; i < m_num_child_handles; i++) {
        if (object_mgr.get_object_ptr(m_child_handles[i])) {
            object_mgr.remove_object(m_child_handles[i], __FILE__, 1015, 0);
        }
    }
}

/*
================
GhostPower::find_first_human

Begins a search for the people of a room, who are awake if ignore_sleeping_people is set. NULL when there is none. The search is over, too,
as soon as it meets somebody who stands on no floor
================
*/
Actor *GhostPower::find_first_human(int room, int floor, lbool ignore_sleeping_people)
{
    Actor *actor_p;

    search_floor = floor;
    search_room = room;
    for (search_pos = 0; search_pos < num_humans; search_pos++) {
        if (humans[search_pos].npc_handle && (actor_p = (Actor *) object_mgr.get_object_ptr(humans[search_pos].npc_handle)) != NULL
                && !humans[search_pos].busted) {
            if (!ignore_sleeping_people || humans[search_pos].sleep < 0.00001f) {
                int floor;
                int room;

                floor = actor_p->get_floor();
                room = actor_p->get_room();
                if (floor == -1) {
                    return NULL;
                }
                if (floor == search_floor && room == search_room) {
                    search_pos++;
                    return actor_p;
                }
            }
        }
    }

    return NULL;
}

/*
================
GhostPower::find_first_ghost

Begins a search for the ghosts of a room. One that the player holds or that is flying doesn't count
================
*/
Actor *GhostPower::find_first_ghost(int room, int floor)
{
    Actor *actor_p;

    search_floor = floor;
    search_room = room;
    for (search_pos = 0; search_pos < num_ghosts; search_pos++) {
        if (ghosts[search_pos].npc_handle && (actor_p = (Actor *) object_mgr.get_object_ptr(ghosts[search_pos].npc_handle)) != NULL
                && !actor_p->m_dangle && !ghosts[search_pos].moving) {
            int floor = ghosts[search_pos].floor;
            int room = ghosts[search_pos].room;

            if (floor == -1) {
                return NULL;
            }
            if (floor == search_floor && room == search_room) {
                search_pos++;
                return actor_p;
            }
        }
    }

    return NULL;
}

/*
================
GhostPower::find_next_ghost

Goes on with the search of find_first_ghost
================
*/
Actor *GhostPower::find_next_ghost()
{
    Actor *actor_p = NULL;                                // nothing reads this value

    for (; search_pos < num_ghosts; search_pos++) {
        if (ghosts[search_pos].npc_handle && (actor_p = (Actor *) object_mgr.get_object_ptr(ghosts[search_pos].npc_handle)) != NULL
                && !actor_p->m_dangle && !ghosts[search_pos].moving) {
            int floor = ghosts[search_pos].floor;
            int room = ghosts[search_pos].room;

            if (floor == -1) {
                return NULL;
            }
            if (floor == search_floor && room == search_room) {
                search_pos++;
                return actor_p;
            }
        }
    }

    return NULL;
}

/*
================
GhostPower::get_num_humans

Counts the people of a room
================
*/
int GhostPower::get_num_humans(int room_num, int floor_num)
{
    Actor *actor_p = NULL;                                // nothing reads this value
    int num_mortals = 0;

    for (int count = 0; count < num_humans; count++) {
        // BUG: asks whether the person of the search sleeps, not this one
        if (humans[count].npc_handle && (actor_p = (Actor *) object_mgr.get_object_ptr(humans[count].npc_handle)) != NULL
                && !humans[count].busted && humans[search_pos].sleep < 0.00001f) {
            int floor = actor_p->get_floor();
            int room = actor_p->get_room();

            if (floor_num == floor && room_num == room) {
                num_mortals++;
            }
        }
    }

    return num_mortals;
}

/*
================
GhostPower::find_next_human

Goes on with the search of find_first_human
================
*/
Actor *GhostPower::find_next_human(lbool ignore_sleeping_people)
{
    Actor *actor_p = NULL;                                // nothing reads this value

    for (; search_pos < num_humans; search_pos++) {
        if (humans[search_pos].npc_handle && (actor_p = (Actor *) object_mgr.get_object_ptr(humans[search_pos].npc_handle)) != NULL
                && !humans[search_pos].busted) {
            if (!ignore_sleeping_people || humans[search_pos].sleep < 0.00001f) {
                int floor;
                int room;

                floor = actor_p->get_floor();
                room = actor_p->get_room();
                if (floor == -1) {
                    return NULL;
                }
                if (floor == search_floor && room == search_room) {
                    search_pos++;
                    return actor_p;
                }
            }
        }
    }

    return NULL;
}

/*
================
GhostPower::find_first_human_in_scene

Begins a search for the people of the whole level who are awake and whom no power lures yet
================
*/
Actor *GhostPower::find_first_human_in_scene()
{
    Actor *actor_p;

    for (search_pos = 0; search_pos < num_humans; search_pos++) {
        if (humans[search_pos].npc_handle && (actor_p = (Actor *) object_mgr.get_object_ptr(humans[search_pos].npc_handle)) != NULL
                && !humans[search_pos].busted && humans[search_pos].sleep < 0.00001f) {
            if (!actor_p->m_bubble_handle || actor_p->get_bubble_type() != BUBBLE_ATTRACT) {
                search_pos++;
                return actor_p;
            }
        }
    }

    return NULL;
}

/*
================
GhostPower::find_next_human_in_scene

Goes on with the search of find_first_human_in_scene
================
*/
Actor *GhostPower::find_next_human_in_scene()
{
    Actor *actor_p;

    for (; search_pos < num_humans; search_pos++) {
        if (humans[search_pos].npc_handle && (actor_p = (Actor *) object_mgr.get_object_ptr(humans[search_pos].npc_handle)) != NULL
                && !humans[search_pos].busted && humans[search_pos].sleep < 0.00001f) {
            if (!actor_p->m_bubble_handle || actor_p->get_bubble_type() != BUBBLE_ATTRACT) {
                search_pos++;
                return actor_p;
            }
        }
    }

    return NULL;
}

/*
================
GhostPower::trigger_generic_effect

Sends a spell to somebody: ribbons that fly to one of their limbs, through the doors when do_findpath is set. message comes back to
get_message when they arrive. Returns the place of the effect in this power's list
================
*/
int GhostPower::trigger_generic_effect(generic_effect_s &ed, gfx_message_e message, lbool do_findpath)
{
    RibbonEffect *re_p;
    int child_index;

    re_p = new RibbonEffect;
    re_p->set_name("RibbonEffect");
    object_mgr.add_object(re_p);
    re_p->init(*ed.pos_p, (int) ed.max_ribbons, (int) ed.max_segs, (Vec4 &) *ed.target_actor_p, m_parent_handle);
    re_p->set_life(10000);
    re_p->set_fade_in_life(40);
    re_p->set_fade_out_life(20);
    re_p->set_behaviour(RIBBON_B_HOME_IN_WITH_RND);
    re_p->set_width(4.5f);

    re_p->set_target(*ed.target_actor_p, ed.limb, 0.5f);

    re_p->load_texture("StandAloneTex\\pscord3.tga");
    re_p->set_colour(ed.r, ed.g, ed.b, ed.a);
    re_p->set_velocity(ed.velocity);

    child_index = add_child(re_p->get_handle());
    re_p->set_message_pointer(get_handle(), child_index);
    if (do_findpath) {
        re_p->start_mini_findpath();
    }
    re_p->set_message(message);

    return child_index;
}

/*
================
GhostPower::trigger_generic_effect

The same with 16 ribbons in the usual red
================
*/
int GhostPower::trigger_generic_effect(Vec3 &pos, Actor &target, int limb, gfx_message_e message, lbool do_findpath)
{
    RibbonEffect *re_p;
    int child_index;

    re_p = new RibbonEffect;
    re_p->set_name("RibbonEffect");
    object_mgr.add_object(re_p);
    re_p->init(pos, 16, 16, (Vec4 &) target, m_parent_handle);
    re_p->set_life(10000);
    re_p->set_fade_in_life(40);
    re_p->set_fade_out_life(20);
    re_p->set_behaviour(RIBBON_B_HOME_IN_WITH_RND);
    re_p->set_width(4.5f);

    re_p->set_target(target, limb, 0.5f);

    re_p->load_texture("StandAloneTex\\pscord3.tga");
    re_p->set_colour(150, 30, 20, 255);

    child_index = add_child(re_p->get_handle());
    re_p->set_message_pointer(get_handle(), child_index);
    if (do_findpath) {
        re_p->start_mini_findpath();
    }
    re_p->set_message(message);

    return child_index;
}

/*
================
GhostPower::trigger_generic_effect

The same in green, to a place
================
*/
int GhostPower::trigger_generic_effect(Vec3 &pos, Vec3 &target, gfx_message_e message, lbool do_findpath)
{
    RibbonEffect *re_p;
    int child_index;

    re_p = new RibbonEffect;
    re_p->set_name("RibbonEffect");
    object_mgr.add_object(re_p);
    re_p->init(pos, 16, 16, (Vec4 &) target, m_parent_handle);
    re_p->set_life(10000);
    re_p->set_fade_in_life(40);
    re_p->set_fade_out_life(20);
    re_p->set_behaviour(RIBBON_B_HOME_IN_WITH_RND);
    re_p->set_width(4.5f);

    re_p->set_target(target, 4.0f);

    re_p->load_texture("StandAloneTex\\pscord3.tga");
    re_p->set_colour(40, 200, 40, 255);

    child_index = add_child(re_p->get_handle());
    re_p->set_message_pointer(get_handle(), child_index);
    if (do_findpath) {
        re_p->start_mini_findpath();
    }
    re_p->set_message(message);

    return child_index;
}

/*
================
init_wasps

Lets the wasps out. They aren't noted in the room, and cost nothing. Returns 0 when it isn't possible
================
*/
lbool init_wasps(Actor *parent_p, power_e power_type, int floor, int room)
{
    PowerWasps *power_p = new PowerWasps;                 // our name

    power_p->set_name("Wasps");
    object_mgr.add_object(power_p);
    if (!power_p->init(parent_p, power_type, floor, room)) {
        object_mgr.remove_object(power_p, __FILE__, 1394, 0);
        return 0;
    }
    return 1;
}

/*
================
is_power_going_off_in_room

Is a power of this kind at work in the room?
================
*/
lbool is_power_going_off_in_room(power_e power_type, int floor, int room)
{
    power_e *pow_p;

    // BUG: lets the number behind the last one pass
    if (current_scene_p->num_floors < floor || current_scene_p->floors_p[floor].num_rooms < room) {
        return 0;
    }

    pow_p = current_scene_p->floors_p[floor].rooms_p[room].active_ghost_powers;
    for (int i = 0; i < 16; i++) {
        if (*pow_p == power_type) {
            return 1;
        }
        pow_p++;
    }
    return 0;
}

/*
================
is_power_going_off_in_scene

Is a power of this kind at work anywhere in the level?
================
*/
lbool is_power_going_off_in_scene(power_e power_type)
{
    for (int floor = 0; floor < current_scene_p->num_floors; floor++) {
        for (int room = 0; room < current_scene_p->floors_p[floor].num_rooms; room++) {
            if (is_power_going_off_in_room(power_type, floor, room)) {
                return 1;
            }
        }
    }
    return 0;
}

/*
================
hide_a_door_ajar_door_and_frame

Hides the door and the frame of the power A Door Ajar, which are parts of the level, and prints where they stand. PowerADoorAjar shows
copies of them where they are needed
================
*/
void hide_a_door_ajar_door_and_frame()
{
    for (int i = 0; i < g_scene_graph.m_num_sectors; i++) {
        Sector *sector_p = g_scene_graph.m_sectors_p[i];

        for (int j = 0; j < sector_p->m_num_objects; j++) {
            GeometryObject &object = sector_p->m_objects_p[j];

            if (strcmp(object.m_name, "LOD0_13O_DOOR_ALP") == 0) {
                Vec3 pos = object.m_centre;

                printf("Door:\n");
                printf("X: %4.1f, Y: %4.1f, Z: %4.1f\n", pos.x, pos.y, pos.z);

                object.m_flags |= GEOM_HIDDEN;
            } else if (strcmp(object.m_name, "LOD0_13O_FRAME_ALP") == 0) {
                Vec3 pos = object.m_centre;

                printf("Frame:\n");
                printf("X: %4.1f, Y: %4.1f, Z: %4.1f\n", pos.x, pos.y, pos.z);

                object.m_flags |= GEOM_HIDDEN;
            }
        }
    }
}
