// NobFile.cpp -- the game's archives: many files in one (.NOB), and a table of them (.FAT) that stays in the memory. All files are read through the one
// handle of the archive, so only the file that was opened or sought last can be read

#include "types.h"
#include "functions.h"
#include "globals.h"
#include "library.h"
#include "logging.h"
#include "FileMgr.h"

fat_nob_s *main_nob_p;

/*
================
init_nob_file

Reads the table of an archive and opens the archive itself. name_p is its name without an ending; it is turned into capitals.
================
*/
fat_nob_s *init_nob_file(char *name_p)
{
    char filename[64];
    int file_p;
    fat_nob_s *nob_file_p;

    strupr(name_p);
    sprintf(filename, "%s.FAT", name_p);
    file_p = file_mgr.open_file(filename, FM_READ_ONLY);

    if (file_p < 0) {
        SHUT_DOWN_WITH(87, "Error Opening '%s' Nob File Fat Info", filename)
    }

    const int size = file_mgr.get_file_size(file_p);    // our name

    nob_file_p = (fat_nob_s *) dbg_malloc(0, size, 91, __FILE__, "NobFile");

    file_mgr.read_file(file_p, nob_file_p, size);
    file_mgr.close_file(file_p);

    nob_file_p->fat_p = (nob_file_s *) (nob_file_p + 1);    // the table follows, and then the names
    nob_file_p->file_manage_handle = -1;
    nob_file_p->name_buffer_p = (char *) nob_file_p + nob_file_p->number_of_files * sizeof(nob_file_s) + sizeof(fat_nob_s);

    sprintf(filename, "%s.NOB", name_p);
    nob_file_p->file_manage_handle = file_mgr.open_file(filename, FM_READ_ONLY);

    if (nob_file_p->file_manage_handle < 0) {
        SHUT_DOWN_WITH(109, "Can't Open Nob File '%s'", filename)
    }

    return nob_file_p;
}

/*
================
kill_nob_file

Closes an archive and gives the memory of its table back.
================
*/
void kill_nob_file(fat_nob_s *nob_file_p)
{
    if (nob_file_p) {
        file_mgr.close_file(nob_file_p->file_manage_handle);
        dbg_free(nob_file_p);
    }
}

/*
================
find_nob_file_in_fat

Returns the entry of a file in the archive's table, or NULL. name_p is turned into capitals.
================
*/
nob_file_s *find_nob_file_in_fat(fat_nob_s *nob_file_p, char *name_p)
{
    nob_file_s *nob_p;

    strupr(name_p);

    nob_p = nob_file_p->fat_p;
    for (int i = 0; i < nob_file_p->number_of_files; i++) {
        if (strcmp(&nob_file_p->name_buffer_p[nob_p->name_index], name_p) == 0) {
            return nob_p;
        }
        nob_p++;
    }

    return NULL;
}

/*
================
open_nob_file_no_shutdown

Goes to the start of a file in the archive. Returns its entry, or NULL if it isn't there.
================
*/
nob_file_s *open_nob_file_no_shutdown(fat_nob_s *nob_file_p, char *name_p)
{
    nob_file_s *nob_p;

    nob_p = find_nob_file_in_fat(nob_file_p, name_p);

    if (nob_p) {
        nob_p->fat_head_p = nob_file_p;
        file_mgr.seek_file(nob_file_p->file_manage_handle, nob_p->sector * 2048, SEEK_SET);
        return nob_p;
    }

    return NULL;
}

/*
================
open_nob_file

The same, but a file that isn't there stops the game.
================
*/
nob_file_s *open_nob_file(fat_nob_s *nob_file_p, char *name_p)
{
    nob_file_s *file_p;

    file_p = open_nob_file_no_shutdown(nob_file_p, name_p);
    if (!file_p) {
        SHUT_DOWN_WITH(219, "Nob File '%s' Not Found", name_p)
    }

    return file_p;
}

/*
================
read_nob_file

Reads num_elements pieces of element_size bytes. Returns the number of bytes.
================
*/
int read_nob_file(void *buffer_p, u_int num_elements, u_int element_size, nob_file_s *file_p)
{
    return file_mgr.real_read_file(file_p->fat_head_p->file_manage_handle, buffer_p, num_elements * element_size);
}

/*
================
seek_nob_file_relative

Goes on by offset bytes.
================
*/
int seek_nob_file_relative(int offset, nob_file_s *file_p)
{
    return file_mgr.seek_file(file_p->fat_head_p->file_manage_handle, offset, SEEK_CUR);
}

/*
================
seek_nob_file_from_end

Goes to a place counted from the last byte of the file.
================
*/
int seek_nob_file_from_end(int offset, nob_file_s *file_p)
{
    return seek_nob_file_absolute(file_p->size_in_bytes - 1 + offset, file_p);
}

/*
================
seek_nob_file_absolute

Goes to a place counted from the start of the file.
================
*/
int seek_nob_file_absolute(u_int file_pos, nob_file_s *file_p)
{
    return file_mgr.seek_file(file_p->fat_head_p->file_manage_handle, file_p->sector * 2048 + file_pos, SEEK_SET);
}

/*
================
close_nob_file

Nothing to do: the archive stays open.
================
*/
void close_nob_file(nob_file_s *file_p)
{
}
