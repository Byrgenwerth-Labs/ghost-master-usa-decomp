// ResourceMgr.h -- files in memory that several users share, each with a count of its users
#ifndef RESOURCEMGR_H
#define RESOURCEMGR_H

#include "types.h"

inline BaseResourceSet::BaseResourceSet()
{
    m_initialised = 0;
}

inline void BaseResourceSet::free(void *address_p)
{
    free(find_resource_by_address(address_p));
}

inline u_int Resource::get_size()
{
    return m_size;
}

inline void *Resource::get_address()
{
    return m_address_p;
}

inline void Resource::free()
{
    m_set_p->free(this);
}

inline char *Resource::get_filename()
{
    return m_filename;
}

inline resource_free_strategy_e Resource::get_free_strategy()
{
    return m_free_strategy;
}

inline void Resource::set_free_strategy(resource_free_strategy_e strategy)
{
    m_free_strategy = strategy;
}

inline int Resource::get_used_count()
{
    return m_used_count;
}

inline void Resource::zero_used_count()
{
    m_used_count = 0;
}

inline void Resource::set_address(void *address_p)
{
    m_address_p = address_p;
}

inline void Resource::set_size(u_int size)
{
    m_size = size;
}

inline Resource *ResourceManager::get_resource_list_p()
{
    return m_resource_list_p;
}

inline int ResourceManager::get_max_resources()
{
    return m_max_resources;
}

inline int ResourceManager::get_number_of_resources()
{
    return m_number_of_resources;
}

inline int ResourceManager::test_flags(int flags)
{
    return m_global_resource_flags & flags;
}

#endif
