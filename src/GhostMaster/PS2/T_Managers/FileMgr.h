// FileMgr.h -- files on the disc
#ifndef FILEMGR_H
#define FILEMGR_H

#include "types.h"

// The state of an entry of the table of open files
static const int FMH_FLAG_FREE = 0;
static const int FMH_FLAG_USED = 1;
static const int FMH_FLAG_NOB = 2;
static const int FMH_FLAG_NEED_SEC_UPDATE = 4;

inline void FileMgr::enable_read_error_check()
{
    m_read_error_check_enabled = 1;
}

inline void FileMgr::disable_read_error_check()
{
    m_read_error_check_enabled = 0;
}

inline int FileMgr::get_lsn(int handle)
{
    return m_file_handles[handle].cdvd_handle.lsn;
}

inline int FileMgr::get_file_size(int handle)
{
    return m_file_handles[handle].size;
}

#endif
