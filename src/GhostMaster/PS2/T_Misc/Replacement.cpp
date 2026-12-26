// Replacement.cpp -- the game's own versions of functions of the C and C++ libraries: new and delete take their memory from the game's heap, and the
// functions for files go to the file manager

#include "types.h"
#include "functions.h"
#include "globals.h"
#include "library.h"
#include "FileMgr.h"

del_s delete_table[16384];

/*
================
memset

Fills count bytes at dest with c. Zeros in whole quadwords at an aligned address, the usual case, are written 16 bytes at a time.
================
*/
void *memset(void *dest, int c, size_t count)
{
    if (count == 0) {
        return dest;
    }

    if (((u_int) dest & 15) == 0 && ((count & 15) == 0 & c == 0)) {    // the single & does the same as && here
        QWdata arse;

        count >>= 4;

        arse.ul128 = 0;

        asm volatile(
            "   lq      $6, %2\n"
            "1: sq      $6, 0(%0)\n"
            "   addiu   %0, %0, 16\n"
            "   addi    %1, %1, -1\n"
            "   bne     $0, %1, 1b\n"
            : "+r" (dest), "+r" (count) : "m" (arse) : "$6");
    } else {
        u_char *chr_p = (u_char *) dest;

        while (count--) {
            *chr_p++ = c;
        }
    }

    return dest;    // BUG: after the quick way this is the end of the memory, because the loop above has moved dest
}

/*
================
memcpy

Copies count bytes; 16 bytes at a time if both addresses and the count allow it.
================
*/
void *memcpy(void *dest, const void *src, size_t count)
{
    if (count == 0) {
        return dest;
    }

    if (((u_int) dest & 15) == 0 && ((u_int) src & 15) == 0 && (count & 15) == 0) {
        u_long dest_p = (u_long) dest;

        count >>= 4;

        asm volatile(
            "1: lq      $6, 0(%1)\n"
            "   sq      $6, 0(%0)\n"
            "   addiu   %0, %0, 16\n"
            "   addiu   %1, %1, 16\n"
            "   addi    %2, %2, -1\n"
            "   bne     $0, %2, 1b\n"
            : "+r" (dest_p), "+r" (src), "+r" (count) : : "$6");
    } else {
        u_char *sour_p = (u_char *) src;
        u_char *dest_p = (u_char *) dest;

        while (count--) {
            *dest_p++ = *sour_p++;
        }
    }

    return dest;
}

char *global_new_name_p = NULL;

lbool is_new_operator = 0;

/*
================
__builtin_new

The operator new: takes the memory from the heap for it. global_new_name_p gives the piece a name for the heap's lists, if somebody set it.
================
*/
void *__builtin_new(size_t size)
{
    char *name_p;
    void *mem_p;    // our name

    is_new_operator = !global_new_name_p;
    name_p = global_new_name_p ? global_new_name_p : (char *) "GlobalNew";

    mem_p = global_new_heap.allocate(name_p, size);
    is_new_operator = 0;
    return mem_p;
}

/*
================
__builtin_delete

The operator delete: gives the memory back to the heap of the operator new.
================
*/
void __builtin_delete(void *mem_p)
{
    global_new_heap.free(mem_p);
}

/*
================
__builtin_vec_new

The operator new[]: as new, with another name for the heap's lists.
================
*/
void *__builtin_vec_new(size_t size)
{
    char *name_p;
    void *mem_p;    // our name

    is_new_operator = !global_new_name_p;
    name_p = global_new_name_p ? global_new_name_p : (char *) "GlobalNew[]";

    mem_p = global_new_heap.allocate(name_p, size);
    is_new_operator = 0;
    return mem_p;
}

int num_deletes = 0;

/*
================
__builtin_vec_delete

The operator delete[]: as delete.
================
*/
void __builtin_vec_delete(void *mem_p)
{
    global_new_heap.free(mem_p);
}

/*
================
ffile_size

Returns the size of an open file. A FILE pointer of the game is the number of the file manager's handle plus one, so that NULL still means an error.
================
*/
int ffile_size(FILE *file_p)
{
    return file_mgr.get_file_size((int) file_p - 1);
}

/*
================
fopen

Opens a file through the file manager. A drive in front of the name is left out; a "w" in the mode opens the file for writing. NULL if it fails.
================
*/
FILE *fopen(char *filename, char *mode)
{
    char *name_p;
    fm_flags_e flags;
    int file_handle;

    char *drive_p;    // our name

    name_p = filename;

    drive_p = strstr(filename, ":\\");
    if (drive_p) {
        name_p = drive_p + 2;
    }

    if (strstr(mode, "w") || strstr(mode, "W")) {
        flags = FM_CREATE_AND_READ_WRITE;
    } else {
        flags = FM_READ_ONLY;
    }

    file_handle = file_mgr.open_file(name_p, flags);
    if (file_handle < 0) {
        return NULL;
    }

    return (FILE *) (file_handle + 1);
}

/*
================
fclose

Closes a file.
================
*/
int fclose(FILE *stream)
{
    return file_mgr.close_file((int) stream - 1);
}

/*
================
fread

Reads count elements of size bytes. Returns the number of bytes, not of elements.
================
*/
size_t fread(void *buffer, size_t size, size_t count, FILE *stream)
{
    return file_mgr.read_file((int) stream - 1, buffer, size * count);
}

/*
================
fseek

Moves the place in the file where the next fread starts.
================
*/
int fseek(FILE *stream, long offset, int origin)
{
    int mode;

    switch (origin) {
        case SEEK_CUR:
            mode = 1;
            break;

        case SEEK_END:
            mode = 2;
            break;

        case SEEK_SET:
            mode = 0;
            break;
    }

    return file_mgr.seek_file((int) stream - 1, offset, mode);
}

/*
================
ftell

Returns the place in the file where the next fread starts.
================
*/
long ftell(FILE *stream)
{
    return file_mgr.tell_file((int) stream - 1);
}

/*
================
stristr

Looks for a text in another one without minding capitals in search_p. Returns the start of search_p, not of the place where it was found, or NULL.
================
*/
char *stristr(char *search_p, char *find_p)
{
    int len;
    int find_len;
    int i2;

    len = strlen(search_p);
    find_len = strlen(find_p);
    i2 = 0;

    for (int i = 0; i < len; i++) {
        if (find_p[i2] == search_p[i] || toupper(find_p[i2]) == search_p[i]) {
            i2++;
        } else {
            i2 = 0;
        }

        if (i2 == find_len) {
            return search_p;
        }
    }

    return NULL;
}
