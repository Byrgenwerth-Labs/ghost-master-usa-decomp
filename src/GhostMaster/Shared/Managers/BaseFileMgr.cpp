// BaseFileMgr.cpp -- reading a whole file into new memory, the same on every machine

#include "types.h"
#include "functions.h"
#include "globals.h"
#include "library.h"
#include "logging.h"

// In the flags of read_file and validate_header: an error stops the game
#define FM_FATAL 2    // our name

/*
================
BaseFileMgr::save_file

Writes a whole file. Only a line for the log says that it isn't there on the PS2.
================
*/
bool BaseFileMgr::save_file(char *filename_p, char *file_type_p, void *data_p, slong data_size)
{
    LOG_FORMAT(234, "PSX2: save_file %s NYI", filename_p)

    return false;
}

/*
================
BaseFileMgr::read_file

Is meant to read a whole file into new memory, with a 0 behind it, and to give the caller the address in *data_pp. Returns the size, or
-1 if something goes wrong and FM_FATAL isn't in the flags. It can't work, see below; the game never calls it.
================
*/
int BaseFileMgr::read_file(char *filename_p, void **data_pp, ulong flags)
{
    int file;
    slong file_size;

    file = open_file(filename_p, FM_READ_ONLY);

    if (file < 0) {
        if (flags & FM_FATAL) {
            SHUT_DOWN_WITH(258, "Couldn't open file %s", filename_p)
        }
        LOG_FORMAT(260, "Couldn't open file %s", filename_p)
        return -1;
    }

    file_size = get_file_size(file);

    data_pp = (void **) dbg_malloc(0, file_size + 1, 267, __FILE__, NULL);    // BUG: this should be *data_pp

    if (read_file(file, *data_pp, file_size) != file_size) {
        if (flags & FM_FATAL) {
            SHUT_DOWN_WITH(274, "Failed to read %i bytes from file %s", file_size, filename_p)
        }
        LOG_FORMAT(276, "Failed to read %i bytes from file %s", file_size, filename_p)
        if (close_file(file)) {
            LOG_TEXT("Help! Couldn't close file handle after failed read", 279)
        }
        return -1;
    }

    if (close_file(file)) {
        if (flags & FM_FATAL) {
            SHUT_DOWN_WITH(288, "Help! Couldn't close file handle for %s after read", filename_p)
        }
        LOG_FORMAT(290, "Help! Couldn't close file handle for %s after read", filename_p)
    }

    ((char *) *data_pp)[file_size] = 0;
    return file_size;
}

/*
================
BaseFileMgr::validate_header

Does the file begin with the four letters of its type? They stand at the end of the head that all of the game's own files have.
================
*/
bool BaseFileMgr::validate_header(char *filename_p, data_check_s *header_p, char *file_type_p, ulong flags)
{
    int i;

    for (i = 0; i < 4; i++) {
        if (header_p->file_id[i] != file_type_p[i]) {
            printf("Dodgy file ID in file %s: Expected '%s' and got '%s' \n", filename_p, file_type_p, header_p->file_id);
            if (flags & FM_FATAL) {
                SHUT_DOWN_WITH(322, "Dodgy file id in file %s", filename_p)
            }
            return false;
        }
    }

    return true;
}
