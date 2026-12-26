// File.h -- a file that is read from the disc, or from a piece of memory that it has been loaded into
#ifndef FILE_H
#define FILE_H

#include "types.h"
#include "library.h"
#include "globals.h"
#include "FileMgr.h"

// Where a File reads from (File::type)
static const filetype_e FILE_ON_DISC = (filetype_e) 1;          // our name
static const filetype_e FILE_IN_MEMORY = (filetype_e) 2;        // our name

inline File::File()
{
    file_handle = 0;
    mem_p = NULL;
    eom_p = NULL;
    type = (filetype_e) 0;
}

inline File::~File()
{
}

// Only for reading, whatever mode says
inline bool File::Open(char *filename, char *mode)
{
    file_handle = file_mgr.open_file(filename, FM_READ_ONLY);
    if (file_handle >= 0) {
        type = FILE_ON_DISC;
        m_num_bytes = file_mgr.get_file_size(file_handle);
        return true;
    }
    return false;
}

inline bool File::Open(ubyte *memory_p, ulong mem_size)
{
    type = FILE_IN_MEMORY;
    tom_p = memory_p;
    mem_p = memory_p;
    eom_p = &memory_p[mem_size];
    return true;
}

// How many are left to read. Not for a file in memory
inline int File::BytesRemaining()
{
    if (type == FILE_IN_MEMORY) {
        // nothing under this test in the release
    }
    return m_num_bytes;
}

inline void File::Close()
{
    if (type == FILE_ON_DISC) {
        if (file_handle >= 0) {
            file_mgr.close_file(file_handle);
            m_num_bytes = 0;
        }
    }
}

inline int File::ReadInt()
{
    int i;

    switch (type) {
    case FILE_ON_DISC:
        file_mgr.read_file(file_handle, &i, sizeof(int));
        m_num_bytes -= sizeof(int);
        return i;

    case FILE_IN_MEMORY:
        i = *(int *) mem_p;
        mem_p += sizeof(int);
        return i;
    }

    return 0;
}

// The release writes nothing here and in WriteBytes()
inline void File::WriteInt(int i)
{
}

inline float File::ReadFloat()
{
    float f;

    switch (type) {
    case FILE_ON_DISC:
        file_mgr.read_file(file_handle, &f, sizeof(float));
        m_num_bytes -= sizeof(float);
        return f;

    case FILE_IN_MEMORY:
        f = *(float *) mem_p;
        mem_p += sizeof(float);
        return f;
    }

    return 0.0f;
}

inline void File::ReadBytes(ubyte *bytes, int num_bytes)
{
    switch (type) {
    case FILE_ON_DISC:
        file_mgr.read_file(file_handle, bytes, num_bytes);
        m_num_bytes -= num_bytes;
        break;

    case FILE_IN_MEMORY:
        memcpy(bytes, mem_p, num_bytes);
        mem_p += num_bytes;
        break;
    }
}

inline void File::WriteBytes(ubyte *bytes, int num_bytes)
{
}

#endif
