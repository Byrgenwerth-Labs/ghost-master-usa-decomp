// ResourceMgr.cpp -- files in memory that several users share: one list of all of them (ResourceManager), and for each kind of file a set that knows
// how to load and to free it (BaseResourceSet). Each file counts its users

#include "types.h"
#include "functions.h"
#include "globals.h"
#include "library.h"
#include "logging.h"
#include "ResourceMgr.h"

// ResourceManager::m_global_resource_flags. Nothing in the game sets them
#define RES_MGR_DONT_COUNT 1    // our name: users aren't counted
#define RES_MGR_REMOVE_UNUSED 2    // our name: a file goes at once when its last user has gone

static bool resource_manager_installed = 0;
ResourceManager resource_mgr;

/*
================
ResourceManager::initialise

Makes the list, all of it empty.
================
*/
void ResourceManager::initialise(int max_resources)
{
    m_max_resources = max_resources;
    m_resource_list_p = (Resource *) dbg_malloc(0, max_resources * sizeof(Resource), 54, __FILE__, "Resource List");

    m_global_resource_flags = 0;

    memset(m_resource_list_p, 0, max_resources * sizeof(Resource));
    m_number_of_resources = 0;
    resource_manager_installed = true;
}

/*
================
ResourceManager::get_free_resource

Returns an empty entry of the list. A full list stops the game.
================
*/
Resource *ResourceManager::get_free_resource()
{
    int count = get_max_resources();
    Resource *resource_p = get_resource_list_p();

    while (count--) {
        if (!resource_p->get_address()) {
            return resource_p;
        }

        resource_p++;
    }

    SHUT_DOWN("Out Of Resource Nodes.\nIncrease 'ResourceManager::m_max_resources'", 92)
    return NULL;
}

/*
================
ResourceManager::debug_draw

Writes the list to the screen, for the programmers.
================
*/
void ResourceManager::debug_draw()
{
    static char *free_strategy_strings[3] = { "NEVER", "SCENE_NT_USED", "WHEN_QUIT_GAME" };
    int count;
    Resource *resource_p;

    dbg_printf("\n");
    dbg_printf("*******************************\n");
    dbg_printf("*  Contents of Resource List (%d Resources)\n", m_number_of_resources);
    dbg_printf("*******************************\n");

    count = resource_mgr.get_max_resources();
    resource_p = resource_mgr.get_resource_list_p();
    while (count--) {
        if (resource_p->get_address()) {
            dbg_printf("%s 0x%08x(%d) - %s\n", free_strategy_strings[resource_p->get_free_strategy()], resource_p->get_address(),
                       resource_p->get_used_count(), resource_p->get_filename());
        }
        resource_p++;
    }

    dbg_printf("*******************************\n");
    dbg_printf("\n");
}

/*
================
ResourceManager::check_integrity

Stops the game if an entry has an address that can't be right. location_p says where in the program this was asked.
================
*/
void ResourceManager::check_integrity(char *location_p)
{
    int count;
    Resource *resource_p;
    static char error[200];

    m_global_resource_flags = 0;

    count = resource_mgr.get_max_resources();
    resource_p = resource_mgr.get_resource_list_p();
    while (count) {
        if (resource_p->get_address()) {
            if ((u_int) resource_p->get_address() < 0xFFFFF || (u_int) resource_p->get_address() > 0xFFFFFFF) {
                sprintf(error, "Resource '%s' : Invalid Address (%8x)\n%s", resource_p->get_filename(), resource_p->get_address(), location_p);
                SHUT_DOWN(error, 166)
            }
        }

        count--;
        resource_p++;
    }
}

/*
================
ResourceManager::free_between_scene_resources

Between two levels: removes the files without users that need not stay.
================
*/
void ResourceManager::free_between_scene_resources()
{
    int count = resource_mgr.get_max_resources();
    Resource *resource_p = resource_mgr.get_resource_list_p();

    while (count--) {
        if (resource_p->get_address()) {
            if (resource_p->get_free_strategy() == RES_FREE_BETWEEN_SCENE_IF_NOT_USED) {
                if (resource_p->get_used_count() == 0) {
                    resource_p->m_set_p->remove_resource(resource_p);
                }
            }
        }
        resource_p++;
    }
}

/*
================
ResourceManager::free_quit_game_resources

When the player leaves the game: removes the files without users that stay from level to level, and then those that don't.
================
*/
void ResourceManager::free_quit_game_resources()
{
    int count = resource_mgr.get_max_resources();
    Resource *resource_p = resource_mgr.get_resource_list_p();

    while (count--) {
        if (resource_p->get_address()) {
            if (resource_p->get_free_strategy() == RES_FREE_WHEN_QUIT_GAME) {
                if (resource_p->get_used_count() == 0) {
                    resource_p->m_set_p->remove_resource(resource_p);
                }
            }
        }
        resource_p++;
    }

    free_between_scene_resources();
}

/*
================
ResourceManager::kill_all_resources

Removes all files, used or not.
================
*/
void ResourceManager::kill_all_resources()
{
    int count;
    Resource *resource_p;

    m_global_resource_flags = 0;

    count = resource_mgr.get_max_resources();
    resource_p = resource_mgr.get_resource_list_p();
    while (count) {
        if (resource_p->get_address()) {
            resource_p->m_used_count = 0;
            resource_p->m_set_p->remove_resource(resource_p);
        }

        count--;
        resource_p++;
    }
}

/*
================
BaseResourceSet::init

free_strategy says when the files of this set go.
================
*/
void BaseResourceSet::init(resource_free_strategy_e free_strategy)
{
    m_default_free_strategy = free_strategy;
    m_initialised = 1;
}

/*
================
BaseResourceSet::resource_exists

Returns the entry of a file that is loaded already, or NULL. It looks at the files of all sets, not only of this one.
================
*/
Resource *BaseResourceSet::resource_exists(char *name_p)
{
    int count = resource_mgr.get_max_resources();
    int number_count = resource_mgr.get_number_of_resources();
    Resource *resource_p = resource_mgr.get_resource_list_p();
    int name_length;

    name_length = strlen(name_p);

    while (count && number_count) {
        if (resource_p->get_address()) {
            if (name_length == resource_p->m_filename_length && *name_p == resource_p->m_filename[0] && strcmp(name_p, resource_p->m_filename) == 0) {
                return resource_p;
            }
            number_count--;
        }
        count--;
        resource_p++;
    }

    return NULL;
}

/*
================
BaseResourceSet::resource_exists

The same with the address of the file.
================
*/
Resource *BaseResourceSet::resource_exists(void *address_p)
{
    int count = resource_mgr.get_max_resources();
    Resource *resource_p = resource_mgr.get_resource_list_p();

    while (count--) {
        if (resource_p->get_address()) {
            if (resource_p->get_address() == address_p) {
                return resource_p;
            }
        }

        resource_p++;
    }

    return NULL;
}

/*
================
BaseResourceSet::load

Returns the entry of a file and counts one more user of it. A file that isn't in the memory yet is loaded by the set's own load_file.
================
*/
Resource &BaseResourceSet::load(char *name_p)
{
    Resource *resource_p;

    strupr(name_p);

    resource_p = resource_exists(name_p);
    if (resource_p) {
        if (!resource_mgr.test_flags(RES_MGR_DONT_COUNT)) {
            resource_p->m_used_count++;
        }
        return *resource_p;
    }

    resource_p = resource_mgr.get_free_resource();

    resource_p->m_size = 0;
    resource_p->m_set_p = this;
    strcpy(resource_p->m_filename, name_p);
    resource_p->m_filename_length = strlen(name_p);

    if (!resource_mgr.test_flags(RES_MGR_DONT_COUNT)) {
        resource_p->m_used_count = 1;
    } else {
        resource_p->m_used_count = 0;
    }

    resource_p->m_address_p = NULL;

    resource_p->m_free_strategy = m_default_free_strategy;

    load_file(name_p, resource_p);

    if (!resource_p->m_address_p) {
        SHUT_DOWN_WITH(464, "Resource Load Function Must Set Resource Address\nFor File '%s'\n", name_p)
    }

    if (resource_p->m_size == 0) {
        SHUT_DOWN_WITH(469, "Resource Load Function Must Set Resource Size\nFor File '%s'\n", name_p)
    }

    resource_mgr.m_number_of_resources++;

    return *resource_p;
}

/*
================
BaseResourceSet::remove_resource

Frees a file and empties its entry. A file that is still used stops the game.
================
*/
void BaseResourceSet::remove_resource(Resource *resource_p)
{
    if (resource_p->m_used_count == 0) {
        resource_p->m_set_p->free_file(resource_p->get_address());
        resource_p->m_address_p = NULL;
        resource_p->m_filename[0] = 0;

        resource_mgr.m_number_of_resources--;
    } else {
        SHUT_DOWN_WITH(505, "Triying to Remove Resource '%s'\nWhile Still In Use.", resource_p->m_filename)
    }
}

/*
================
BaseResourceSet::get_total_memory_consumption

Returns the size of all files of this set that go at the same time.
================
*/
ulong BaseResourceSet::get_total_memory_consumption(resource_free_strategy_e free_strategy)
{
    ulong used_mem = 0;
    int count = resource_mgr.get_max_resources();
    Resource *resource_p = resource_mgr.get_resource_list_p();

    while (count--) {
        if (resource_p->m_address_p && resource_p->m_set_p == this && resource_p->m_free_strategy == free_strategy) {
            used_mem += resource_p->m_size;
        }

        resource_p++;
    }

    return used_mem;
}

/*
================
BaseResourceSet::find_first_resource

Returns the first file of this set, or NULL, and remembers the place for find_next_resource_in_set.
================
*/
Resource *BaseResourceSet::find_first_resource()
{
    int count = resource_mgr.get_max_resources();
    Resource *resource_p = resource_mgr.get_resource_list_p();

    while (count--) {
        if (resource_p->get_address()) {
            if (resource_p->m_set_p == this) {
                m_find_count = count;
                m_find_resource_p = resource_p;
                return resource_p;
            }
        }
        resource_p++;
    }

    m_find_resource_p = NULL;
    m_find_count = 0;
    return NULL;
}

/*
================
BaseResourceSet::find_next_resource_in_set

Returns the next file of this set, or NULL.
================
*/
Resource *BaseResourceSet::find_next_resource_in_set()
{
    m_find_resource_p++;

    while (--m_find_count) {    // BUG: the last entry of the list is never looked at
        if (m_find_resource_p->get_address()) {
            if (m_find_resource_p->m_set_p == this) {
                return m_find_resource_p;
            }
        }
        m_find_resource_p++;
    }

    m_find_resource_p = NULL;
    return NULL;
}

/*
================
BaseResourceSet::kill_all

Removes all files of this set, used or not.
================
*/
void BaseResourceSet::kill_all()
{
    Resource *res_p;

    res_p = find_first_resource();

    while (res_p) {
        while (res_p->get_used_count()) {
            res_p->free();
        }
        remove_resource(res_p);
        res_p = find_next_resource_in_set();
    }
}

/*
================
BaseResourceSet::free

Counts one user less. The file stays, unless RES_MGR_REMOVE_UNUSED is set.
================
*/
void BaseResourceSet::free(Resource *resource_p)
{
    switch (resource_p->m_free_strategy) {
        case RES_FREE_NEVER:
        case RES_FREE_BETWEEN_SCENE_IF_NOT_USED:
        case RES_FREE_WHEN_QUIT_GAME:
            if (!resource_mgr.test_flags(RES_MGR_DONT_COUNT)) {
                if (resource_p->m_used_count) {
                    resource_p->m_used_count--;
                    if (resource_p->m_used_count == 0) {
                        if (resource_mgr.test_flags(RES_MGR_REMOVE_UNUSED)) {
                            remove_resource(resource_p);
                        }
                    }
                }
            }
            break;

        default:
            shut_down_game("Illegal Resource Free Strategy in 'BaseResourceSet::free'.");
            break;
    }
}

/*
================
BaseResourceSet::free_resource_by_reference

Does nothing in the release.
================
*/
void BaseResourceSet::free_resource_by_reference(void **ref_pp)
{
}

/*
================
BaseResourceSet::find_resource_by_address

Returns the entry of a file by its address. An address that isn't in the list stops the game.
================
*/
Resource *BaseResourceSet::find_resource_by_address(void *address_p)
{
    int count = resource_mgr.get_max_resources();
    Resource *resource_p = resource_mgr.get_resource_list_p();
    char resource_message[128];

    while (count--) {
        if (resource_p->get_address()) {
            if (resource_p->get_address() == address_p) {
                return resource_p;
            }
        }

        resource_p++;
    }

    sprintf(resource_message, "0x%08x Not Found in Resource List in 'find_resource_by_address'", address_p);
    SHUT_DOWN(resource_message, 738)
    return NULL;
}
