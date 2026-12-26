// heap_def.cpp -- the two heaps that the game sets up for itself: one for textures, one for ordinary memory

#include "types.h"
#include "functions.h"
#include "globals.h"
#include "library.h"
#include "DisplayMgr.h"
#include "logging.h"

Heap texture_heap;
Heap global_new_heap;

/*
================
heap_sd

Stops the game with an error of a heap. The heap manager calls it
================
*/
void heap_sd(char *error_p)
{
    SHUT_DOWN(error_p, 135)
}

/*
================
debug_print

Shows a line of the heaps' reports on the screen
================
*/
static void debug_print(char *string_p)
{
    dbg_printf("%s\n", string_p);
}

/*
================
allocate_malloc_memory
================
*/
void *allocate_malloc_memory(ulong size)
{
    return dbg_malloc(0, size, 165, __FILE__, NULL);
}

/*
================
free_malloc_memory
================
*/
void free_malloc_memory(void *address_p)
{
    dbg_free(address_p);
}

/*
================
allocate_texture_memory

The texture heap manages what the pictures leave free of the graphics chip's memory, so there is nothing to allocate:
it begins behind them
================
*/
void *allocate_texture_memory(ulong size)
{
    return (void *) display_mgr.get_base_vram_address();
}

/*
================
free_texture_memory
================
*/
void free_texture_memory(void *address_p)
{
}

/*
================
move_texture_memory
================
*/
void move_texture_memory(void *source_p, void *destination_p, ulong size_in_bytes)
{
}

/*
================
init_heap_manager
================
*/
void init_heap_manager()
{
    heap_manager.initialise(7, debug_print, heap_sd);
}

/*
================
setup_all_heaps
================
*/
void setup_all_heaps()
{
    int texture_memory = display_mgr.get_free_vram();    // our name

    texture_heap.initialise(HEAP_USER_MEM_TYPE_NOT_CPU, texture_memory, 512, 1, "TEXTURE", allocate_texture_memory, free_texture_memory,
            move_texture_memory, 8192);

    global_new_heap.initialise(HEAP_USER_MEM_TYPE_CPU, 2 * 1024 * 1024, 4096, 1, "GlboalNew", allocate_malloc_memory, free_malloc_memory,
            NULL, 16);
}
