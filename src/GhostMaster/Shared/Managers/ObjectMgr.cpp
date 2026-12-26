// ObjectMgr.cpp -- the objects of a level: takes them in and out, runs and draws them, and finds them by handle, class or name

#include "types.h"
#include "functions.h"
#include "globals.h"
#include "library.h"
#include "AppTimer.h"
#include "List.h"
#include "entity.h"
#include "objectmgr.h"
#include "Object.h"
#include "logging.h"

lbool user_changed_current_object = 0;
int last_current_object = -1;
int current_display_object = 0;
static Entity *qsort_entityptr_nodes[256];

ObjectMgr object_mgr;

/*
================
ObjectMgr::ObjectMgr

Slot 0 stays free, so that no object has the handle 0
================
*/
ObjectMgr::ObjectMgr()
{
    memset(m_obj_table, 0, sizeof(m_obj_table));
    m_num_objs = 0;
    m_free_slot = 0;
    m_obj_table[0].slot_use_count = 1;
    m_free_slot = 1;
}

/*
================
ObjectMgr::~ObjectMgr
================
*/
ObjectMgr::~ObjectMgr()
{
}

/*
================
ObjectMgr::init
================
*/
void ObjectMgr::init()
{
}

/*
================
ObjectMgr::execute

One step of every object that wants one: those with a frequency only after that much time, unless they are entities
that were seen in the last frame. An object doesn't run twice in one step of the game
================
*/
void ObjectMgr::execute()
{
    obj_list_node *node_p;
    Object *obj_p;
    float time = app_timer.get_total_time();
    lbool entity_visible;
    const ulong num_gameloops = app_timer.get_num_gameloops();    // our name

    clean();
    node_p = m_obj_list.Head();
    while (!m_obj_list.IsEnd(node_p)) {
        obj_p = node_p->Item;
        if (m_paused && !(obj_p->m_flags & OBJ_FLAG_NOT_PAUSABLE)) {
            node_p = node_p->Next;
            continue;
        }

        if (!(obj_p->m_flags & OBJ_FLAG_REMOVE_ME) && (num_gameloops == 0 || obj_p->m_last_exec_gameloop != num_gameloops)) {
            obj_p->infinite_execute();
            if (obj_p->is_kind_of(&Entity::m_classEntity)) {
                entity_visible = ((Entity *) obj_p)->get_last_gameloop_visible() == num_gameloops - 1;
            } else {
                entity_visible = 0;
            }
            if (obj_p->m_exec_freq == 0.0f || entity_visible) {
                obj_p->execute();
                obj_p->m_last_exec_gameloop = num_gameloops;
                obj_p->m_last_exec_time = time;
            } else if (obj_p->m_exec_freq > 0.0f) {
                if (time - obj_p->m_last_exec_time >= obj_p->m_exec_freq) {
                    obj_p->execute();
                    obj_p->m_last_exec_gameloop = num_gameloops;
                    obj_p->m_last_exec_time = time;
                }
            }
        }
        node_p = node_p->Next;
    }
}

/*
================
qsort_entity_compare

For qsort(): the nearest to the camera comes first
================
*/
static int qsort_entity_compare(const void *entity1_pp, const void *entity2_pp)
{
    if ((*(Entity **) entity1_pp)->get_dist_to_cam() > (*(Entity **) entity2_pp)->get_dist_to_cam()) {
        return 1;
    }
    return -1;
}

/*
================
ObjectMgr::render_entities

Draws the entities that the camera sees, the nearest first. infinite_render() is called for all of them.
There is no test for more than 256 entities in sight, as many as qsort_entityptr_nodes takes
================
*/
void ObjectMgr::render_entities()
{
    Object *obj_p = get_first_object_of_class(&Entity::m_classEntity);
    int i = 0;
    int num_entities;

    while (obj_p) {
        Entity *entity_p = (Entity *) obj_p;              // our name

        if (!entity_p->test_flag(ENT_FLAG_ENT_HIDDEN)) {
            if (test_sphere_frustum_intersection(entity_p->get_rendered_centre(), entity_p->get_rendered_radius()) != INTER_OUTSIDE) {
                qsort_entityptr_nodes[i++] = entity_p;
            }
        }
        obj_p = get_next_object_of_class(obj_p, &Entity::m_classEntity);
    }
    num_entities = i;
    qsort(qsort_entityptr_nodes, num_entities, sizeof(Entity *), qsort_entity_compare);
    for (i = 0; i < num_entities; i++) {
        qsort_entityptr_nodes[i]->render();
    }
    obj_p = get_first_object_of_class(&Entity::m_classEntity);
    while (obj_p) {
        Entity *entity_p = (Entity *) obj_p;              // our name

        entity_p->infinite_render();
        obj_p = get_next_object_of_class(obj_p, &Entity::m_classEntity);
    }
}

/*
================
ObjectMgr::render_objects

Draws the objects that are no entities
================
*/
void ObjectMgr::render_objects()
{
    obj_list_node *node_p = m_obj_list.Head();
    Object *obj_p;

    while (!m_obj_list.IsEnd(node_p)) {
        obj_p = node_p->Item;
        if (!obj_p->is_kind_of(&Entity::m_classEntity)) {
            obj_p->render();
            obj_p->infinite_render();
        }
        node_p = node_p->Next;
    }
}

/*
================
ObjectMgr::shutdown
================
*/
void ObjectMgr::shutdown()
{
    remove_all_objects();
}

/*
================
ObjectMgr::remove_all_objects

At the end of a level. Only the objects with OBJ_FLAG_PERMINENT stay
================
*/
void ObjectMgr::remove_all_objects()
{
    obj_list_node *node_p = m_obj_list.Head();
    obj_list_node *next_node_p;
    Object *obj_p;

    while (!m_obj_list.IsEnd(node_p)) {
        obj_p = node_p->Item;
        next_node_p = node_p->Next;
        if (!(obj_p->m_flags & OBJ_FLAG_PERMINENT)) {
            if (!(obj_p->m_flags & OBJ_FLAG_REMOVE_ME)) {
                object_mgr.remove_object(obj_p, __FILE__, 409, 0);
            }
            delete obj_p;
            node_p->Remove();
        }
        node_p = next_node_p;
    }
}

/*
================
ObjectMgr::find_first_used_slot

-1 when there is no object
================
*/
slong ObjectMgr::find_first_used_slot()
{
    ulong slot = 0;

    while (!m_obj_table[slot].handle) {
        slot++;
        if (slot == 256) {
            return -1;
        }
    }
    return slot;
}

/*
================
ObjectMgr::find_next_free_slot

BUG: without end when all 256 slots are taken
================
*/
void ObjectMgr::find_next_free_slot()
{
    do {
        m_free_slot++;
        if (m_free_slot == 256) {
            m_free_slot = 0;
        }
    } while (m_obj_table[m_free_slot].handle);
}

/*
================
ObjectMgr::add_object

Gives the object its handle: the number of its slot, and above that how often the slot has been used.
So the handle of an object that is gone doesn't lead to the next one in its slot
================
*/
void ObjectMgr::add_object(Object *obj_p)
{
    obj_handle new_handle = (m_obj_table[m_free_slot].slot_use_count << 8) + m_free_slot;

    obj_p->m_handle = new_handle;
    m_obj_table[m_free_slot].object_p = obj_p;
    m_obj_table[m_free_slot].handle = new_handle;
    obj_p->m_object_table_slot = m_free_slot;
    m_obj_list.AddSorted(obj_p, obj_p->m_execute_priority);
    find_next_free_slot();
}

/*
================
ObjectMgr::remove_object

The handle leads nowhere from now on; the object itself goes in the next clean(). file_str_p, who removed it,
is kept for debugging. The last two parameters aren't used
================
*/
void ObjectMgr::remove_object(obj_handle handle, const char *file_str_p, ulong line_number, ulong game_loops)
{
    handle &= 0xFF;
    if (!m_obj_table[handle].handle) {
        return;
    }

    Object *const object_p = m_obj_table[handle].object_p;    // our name

    if (object_p->m_flags & OBJ_FLAG_REMOVE_ME) {
        return;
    }
    object_p->m_flags |= OBJ_FLAG_REMOVE_ME;
    m_obj_table[handle].object_p = NULL;
    m_obj_table[handle].handle = 0;
    m_obj_table[handle].slot_use_count++;
    object_p->shutdown();
    strcpy(m_obj_table[handle].filename, file_str_p);
}

/*
================
ObjectMgr::clean

Deletes the objects that were removed since the last frame
================
*/
void ObjectMgr::clean()
{
    obj_list_node *node_p = m_obj_list.Head();
    obj_list_node *next_node_p;
    Object *obj_p;

    while (!m_obj_list.IsEnd(node_p)) {
        obj_p = node_p->Item;
        next_node_p = node_p->Next;
        if (obj_p->m_flags & OBJ_FLAG_REMOVE_ME) {
            delete obj_p;
            node_p->Remove();
        }
        node_p = next_node_p;
    }
}

/*
================
ObjectMgr::get_object_ptr

NULL when the object is gone
================
*/
Object *ObjectMgr::get_object_ptr(obj_handle handle)
{
    if (!handle) {
        return NULL;
    }
    if (m_obj_table[handle & 0xFF].handle != handle) {
        return NULL;
    }
    return m_obj_table[handle & 0xFF].object_p;
}

/*
================
ObjectMgr::get_first_object

With get_next_object() all objects, in the order of the table. NULL when there is none
================
*/
Object *ObjectMgr::get_first_object()
{
    slong slot = find_first_used_slot();

    if (slot >= 0) {
        return m_obj_table[slot].object_p;
    }
    return NULL;
}

/*
================
ObjectMgr::get_first_object_of_class

Objects of a derived class count, too. NULL when there is none
================
*/
Object *ObjectMgr::get_first_object_of_class(const Runtimeinfo *runtime_info_p)
{
    slong slot = find_first_used_slot();

    if (slot >= 0) {
        if (m_obj_table[slot].object_p->is_kind_of(runtime_info_p)) {
            return m_obj_table[slot].object_p;
        }
        return get_next_object_of_class(m_obj_table[slot].object_p, runtime_info_p);
    }
    return NULL;
}

/*
================
ObjectMgr::get_next_object

NULL after the last one. The game stops when object_p has been removed in the meantime
================
*/
Object *ObjectMgr::get_next_object(const Object *object_p)
{
    ulong slot;
    ulong safety_count = 0;

    slot = object_p->m_handle & 0xFF;
    if (m_obj_table[slot].handle != object_p->m_handle) {
        SHUT_DOWN("Oops! Object ptr requested from stale handle", 684);
    }
    do {
        safety_count++;
        slot++;
        if (slot >= 256) {
            return NULL;
        }
        if (m_obj_table[slot].handle) {
            return m_obj_table[slot].object_p;
        }
    } while (safety_count <= 256);
    SHUT_DOWN("No objects in get_next_object??!!", 701);
    return NULL;
}

/*
================
ObjectMgr::get_next_object_of_class

NULL after the last one. The game stops when object_p has been removed in the meantime
================
*/
Object *ObjectMgr::get_next_object_of_class(const Object *object_p, const Runtimeinfo *runtime_info_p)
{
    ulong slot;
    ulong safety_count = 0;

    slot = object_p->m_handle & 0xFF;
    if (m_obj_table[slot].handle != object_p->m_handle) {
        SHUT_DOWN("Oops! Object ptr requested from stale handle", 725);
    }
    do {
        safety_count++;
        slot++;
        if (slot >= 256) {
            return NULL;
        }
        if (m_obj_table[slot].handle && m_obj_table[slot].object_p->is_kind_of(runtime_info_p)) {
            return m_obj_table[slot].object_p;
        }
    } while (safety_count <= 256);
    SHUT_DOWN("No objects in get_next_object??!!", 742);
    return NULL;
}

/*
================
ObjectMgr::free_all_objects

Always returns 1
================
*/
lbool ObjectMgr::free_all_objects()
{
    remove_all_objects();
    return 1;
}

/*
================
ObjectMgr::find_object_by_name

Capitals and small letters are the same. NULL when there is none
================
*/
Object *ObjectMgr::find_object_by_name(char *name_p)
{
    obj_list_node *node_p = m_obj_list.Head();
    Object *obj_p;

    while (!m_obj_list.IsEnd(node_p)) {
        obj_p = node_p->Item;
        if (!strcasecmp(obj_p->m_name, name_p)) {
            return obj_p;
        }
        node_p = node_p->Next;
    }
    return NULL;
}

/*
================
ObjectMgr::display_object_list

For debugging: writes one object to the screen, or all when current_object is -1. The object stays on the screen by its
handle, also when others come or go in front of it. Returns the object's number, or how many there are
================
*/
int ObjectMgr::display_object_list(int current_object)
{
    obj_list_node *node_p;
    Object *obj_p;
    char arse_text[256];
    int object_num = 0;

    if (!get_object_ptr(current_display_object) || last_current_object != current_object) {
        user_changed_current_object = 1;
    }
    if (current_object == -1) {
        sprintf(arse_text, "ALL OBJECTS (%d)", m_obj_list.No());
    } else {
        sprintf(arse_text, "OBJECT: %d", current_object);
    }
    dbg_text_set_colour(DBG_RED);
    dbg_printf("        <<< OBJECT LIST (%s) >>>\n\n\n", arse_text);
    node_p = m_obj_list.Head();
    while (!m_obj_list.IsEnd(node_p)) {
        obj_p = node_p->Item;
        if (current_object == -1) {
            dbg_text_set_tab_pos();
            obj_p->display_debug_info();
        } else {
            if (user_changed_current_object) {
                if (current_object >= 0 && object_num == current_object) {
                    current_display_object = obj_p->get_handle();
                    user_changed_current_object = 0;
                }
            }
            if (!user_changed_current_object && obj_p->get_handle() == current_display_object) {
                dbg_text_set_tab_pos();
                obj_p->display_debug_info();
                break;
            }
        }
        node_p = node_p->Next;
        object_num++;
    }
    last_current_object = current_object;
    return object_num;
}

/*
================
ObjectMgr::dump_object_list_to_file

For debugging: writes the handles and names of all objects to a file, a new one each time
================
*/
void ObjectMgr::dump_object_list_to_file()
{
    obj_list_node *node_p;
    Object *obj_p;
    char line[1024];
    static int file_num = 0;
    char filename[256];
    FILE *file_p;

    sprintf(filename, "ObjectMgr%d.txt", file_num++);
    file_p = fopen(filename, "wb");
    if (!file_p) {
        return;
    }
    sprintf(line, "Contents Of Object List (%d Objects)\r\n\r\n\r\n", m_obj_list.No());
    fwrite(line, 1, strlen(line), file_p);
    node_p = m_obj_list.Head();
    while (!m_obj_list.IsEnd(node_p)) {
        obj_p = node_p->Item;
        sprintf(line, "Handle %08x '%s'\r\n", obj_p->get_handle(), obj_p->m_name);
        fwrite(line, 1, strlen(line), file_p);
        node_p = node_p->Next;
    }
    fclose(file_p);
}
