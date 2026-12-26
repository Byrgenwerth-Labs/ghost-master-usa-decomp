// sh_malloc.cpp -- the game's malloc: the C library's with a table of all blocks, for finding overflows and what fills the memory

#include "types.h"
#include "functions.h"
#include "globals.h"
#include "library.h"

int alloc_time = 0;
char footer[4] = "END";
int dbg_malloc_num = 0;
mem_handle_s mem_handles[8192];
struct mallinfo amal;

/*
================
dbg_malloc_check_integrity

Prints every block that has been written beyond its end
================
*/
void dbg_malloc_check_integrity()
{
    for (long i = 0; i < 8192; i++) {
        if (mem_handles[i].addess_p) {
            ulong size = mem_handles[i].size;
            void *address_p = mem_handles[i].addess_p;    // our name

            if (memcmp((char *) address_p + size, footer, sizeof(footer)) != 0) {
                printf("Malloc Memory Overflow: %s\n", mem_handles[i].name);
                printf("Address  %0x08x\n", address_p);
                printf("Size     %0x08x\n", size);
            }
        }
    }
}

/*
================
dbg_malloc_compare

For qsort(): the lowest address comes first
================
*/
int dbg_malloc_compare(const mem_handle_s *node1_p, const mem_handle_s *node2_p)
{
    if (node1_p->addess_p > node2_p->addess_p) {
        return 1;
    }
    return -1;
}

/*
================
dbg_sort_mallocs
================
*/
void dbg_sort_mallocs()
{
    qsort(mem_handles, 8192, sizeof(mem_handle_s), (int (*)(const void *, const void *)) dbg_malloc_compare);
}

/*
================
dbg_mallocs_to_file

Prints a map of the memory: the program, every block, the gaps of more than 256 bytes between them, and the stack
================
*/
void dbg_mallocs_to_file()
{
    char string[1024];
    ulong end;
    ulong *exe_start;
    ulong *exe_end;
    ulong *bss_start;

    dbg_sort_mallocs();

    get_exe_addresses(&exe_start, &exe_end, &bss_start);

    sprintf(string, "Address, %08x, (%8x), Time, %08x - %s", exe_start, (ulong) bss_start - (ulong) exe_start, 0, "** EXECUTABLE **");
    printf("%s\n", string);

    sprintf(string, "Address, %08x, (%8x), Time, %08x - %s", bss_start, (ulong) exe_end - (ulong) bss_start, 0, "** BSS **");
    printf("%s\n", string);

    for (long i = 0; i < 8192; i++) {
        if (mem_handles[i].addess_p) {
            ulong start;
            ulong size;
            mem_handle_s *mem_p;
            ulong next_address;
            ulong gap;

            start = (ulong) mem_handles[i].addess_p;
            size = mem_handles[i].size;
            end = start + size;

            sprintf(string, "Address, %08x, (%8x), Time, %08x - %s", mem_handles[i].addess_p, mem_handles[i].size,
                    mem_handles[i].alloc_time, mem_handles[i].name);
            if (memcmp((void *) end, footer, sizeof(footer)) != 0) {
                strcat(string, " ** OVERFLOW ** ");
            }

            // The next block, or the last one of the table
            mem_p = NULL;
            for (long i2 = i + 1; i2 < 8192; i2++) {
                if (i2 == 8191 || mem_handles[i2].addess_p) {
                    mem_p = &mem_handles[i2];
                    break;
                }
            }

            if (!mem_p) {
                next_address = (ulong) _stack;
                gap = next_address - end;
            } else {
                next_address = (ulong) mem_p->addess_p;
                gap = next_address - end;
            }

            printf("%s\n", string);

            if (gap > 256) {
                start = next_address;    // guess: this statement. BUG: here the gap ends, it begins at end
                sprintf(string, "Address, %08x, (%8x), Time, ???????? - ******** GAP/NOT DBG_MALLOC ********%s", start, gap,
                        gap > 128 * 1024 ? " <------------ ** Big One **" : "");
                printf("%s\n", string);
            }
        }
    }

    sprintf(string, "Address, %08x, (%08x), Time, ???????? - Bottom Of Stack", _stack, _stack_size);
    printf("%s\n", string);

    sprintf(string, "Address, %08x, (%08x), Time, ???????? - ** END OF MEMORY **", (ulong) _stack + (ulong) _stack_size, 0);
    printf("%s\n", string);
}

/*
================
dbg_display_mallocs
================
*/
void dbg_display_mallocs()
{
    dbg_sort_mallocs();

    for (long i = 0; i < 8192; i++) {
        if (mem_handles[i].addess_p) {
            printf("%04d. Address %08x (%08x) - %s\n", i, mem_handles[i].addess_p, mem_handles[i].size, mem_handles[i].name);
        }
    }
}

lbool can_show_error = 1;

/*
================
dbg_malloc

Allocates a block and notes it in the table. Without name_p its name is the line and the end of the file's name.
alignment is 0 for the usual one. NULL when there is no memory left
================
*/
void *dbg_malloc(int alignment, int size, int line, char *file_p, char *name_p)
{
    ulong alloc_size;
    void *address_p;

    if (dbg_malloc_num == 0) {
        memset(mem_handles, 0, sizeof(mem_handles));
    }

    for (long i = 0; i < 8192; i++) {
        if (!mem_handles[i].addess_p) {
            void *address_p;

            can_show_error = 1;

            alloc_size = size + sizeof(footer);
            if (!alignment) {
                address_p = malloc(alloc_size);
            } else {
                address_p = memalign(alignment, alloc_size);
            }
            if (!address_p) {
                return NULL;
            }

            memcpy((char *) address_p + size, footer, sizeof(footer));

            mem_handles[i].addess_p = address_p;
            mem_handles[i].size = size;
            mem_handles[i].alloc_time = alloc_time;

            if (name_p) {
                int len = strlen(name_p);

                if (len < 24) {
                    strcpy(mem_handles[i].name, name_p);
                } else {
                    strcpy(mem_handles[i].name, name_p + len - 23);
                }
            } else {
                int len;
                int max;
                char *n_p;
                int len2;

                sprintf(mem_handles[i].name, "(%d)", line);

                len = strlen(mem_handles[i].name);
                max = 24 - len;
                n_p = &mem_handles[i].name[len];
                len2 = strlen(file_p);
                if (len2 <= max - 1) {
                    strcpy(n_p, file_p);
                } else {
                    strcpy(n_p, file_p + len2 - (max - 1));
                }
            }

            dbg_malloc_num++;
            alloc_time++;

            return mem_handles[i].addess_p;
        }
    }

    // The table is full
    if (!alignment) {
        address_p = malloc(size);
    } else {
        address_p = memalign(alignment, size);
    }
    if (!address_p) {
        return NULL;
    }

    if (can_show_error) {
        printf("\n\n\n\n\n\n\n\nNOT ENOUGH DBG MEM HANDLES!!\n\n\n\n\n\n\n\n");
        can_show_error = 0;
    }

    return address_p;
}

/*
================
dbg_free
================
*/
void dbg_free(void *address_p)
{
    if (!address_p) {
        return;
    }

    for (long i = 0; i < 8192; i++) {
        if (mem_handles[i].addess_p && mem_handles[i].addess_p == address_p) {
            mem_handles[i].addess_p = NULL;
            mem_handles[i].size = 0;
            mem_handles[i].name[0] = 0;

            dbg_malloc_num--;
            free(address_p);
            return;
        }
    }

    free(address_p);
    printf("dbg_free Doesn't Know Address %08x\n", address_p);
}

/*
================
get_used_memory
================
*/
unsigned int get_used_memory()
{
    amal = mallinfo();
    return amal.uordblks;
}

/*
================
get_free_memory

What lies between the end of the program and the stack and isn't allocated
================
*/
unsigned int get_free_memory()
{
    u_int ProgEnd;
    u_int StackStart;
    u_int StackSize;
    u_int HeapSize;

    amal = mallinfo();

    ProgEnd = (u_int) _end;
    StackStart = (u_int) _stack;
    StackSize = (u_int) _stack_size;

    // -1 puts the stack at the end of the memory of a development machine
    if (StackStart == 0xFFFFFFFF) {
        StackStart = 128 * 1024 * 1024 - StackSize;
    }

    HeapSize = StackStart - ProgEnd;

    return HeapSize - amal.uordblks;
}

/*
================
get_stack_memory
================
*/
void get_stack_memory(u_int &stack, u_int &stack_size)
{
    stack = (u_int) _stack;
    stack_size = (u_int) _stack_size;
}

/*
================
get_exe_size
================
*/
void get_exe_size(u_int &exe_size_including_bss, u_int &bss_size)
{
    u_int ProgStart;
    u_int ProgEnd;
    u_int BssStart;

    ProgStart = (u_int) ENTRYPOINT;
    ProgEnd = (u_int) _end;
    BssStart = (u_int) _fbss;

    exe_size_including_bss = ProgEnd - ProgStart;
    bss_size = ProgEnd - BssStart;
}

/*
================
get_exe_addresses
================
*/
void get_exe_addresses(u_int **exe_start_pp, u_int **exe_end_pp, u_int **bss_start)
{
    u_int ProgStart;
    u_int ProgEnd;
    u_int BssStart;

    ProgStart = (u_int) ENTRYPOINT;
    ProgEnd = (u_int) _end;
    BssStart = (u_int) _fbss;

    *exe_start_pp = (u_int *) ProgStart;
    *bss_start = (u_int *) BssStart;
    *exe_end_pp = (u_int *) ProgEnd;
}
