// Mem.cpp -- allocating and freeing memory with a list of what is in use, for finding what was never freed, and a spare block of 64 KB

#include "types.h"
#include "functions.h"
#include "globals.h"
#include "library.h"
#include "logging.h"

static void *mem_64k_scratchpad_p = NULL;
static lbool mem_64k_scratchpad_in_use = 1;
static dbg_mem_header_s *dbg_mem_blocks_p = NULL;
ulong mem_high_water_mark = 0;
ulong mem_total_alloced = 0;

/*
================
_msize

The size of an allocated block, a function of the PC's library. There is none here, so what is counted with it is wrong
================
*/
int _msize(void *ptr_p)
{
    return 1;
}

/*
================
init_mem

Sets the 64 KB aside that allocate_64k_scratchpad hands out
================
*/
void init_mem()
{
    mem_64k_scratchpad_p = dbg_malloc(0, 64 * 1024, 86, __FILE__, NULL);
    if (mem_64k_scratchpad_p) {
        mem_64k_scratchpad_in_use = 0;
    }
}

/*
================
dump_mem

Lists every block in use with the place that allocated it, and the total
================
*/
void dump_mem()
{
    dbg_mem_header_s *block_p = dbg_mem_blocks_p;
    ulong total_size = 0;

    while (block_p) {
        LOG_FORMAT(113, "   %i bytes from %s:%i", block_p->size, block_p->filename, block_p->line_num)
        total_size += block_p->size;
        block_p = block_p->next_p;
    }

    if (total_size) {
        LOG_FORMAT(120, "TOTAL: %i bytes", total_size)
    }
}

/*
================
shutdown_mem

Frees the spare block and lists what nobody freed
================
*/
void shutdown_mem()
{
    if (mem_64k_scratchpad_p) {
        dbg_free(mem_64k_scratchpad_p);
        mem_64k_scratchpad_p = NULL;
    }
    mem_64k_scratchpad_in_use = 0;

    if (dbg_mem_blocks_p) {
        LOG_TEXT("Found memory leaks:", 147)
        dump_mem();
    }
}

/*
================
allocate_memory_func

Allocates a block and fills it with 0xCC, so that memory used without a value is easy to see. Stops the game when there is none left
================
*/
void allocate_memory_func(void **data_pp, ulong size)
{
    *data_pp = dbg_malloc(0, size, 165, __FILE__, NULL);
    if (!*data_pp) {
        SHUT_DOWN_WITH(169, "malloc %i failed", size)
    }

    memset(*data_pp, 0xCC, size);
}

/*
================
dbg_allocate_memory_func

The same with a header in front of the block, which puts it on the list and keeps the place that asked for it
================
*/
void dbg_allocate_memory_func(void **data_pp, ulong size, char *filename_p, ulong line_num)
{
    void *data_p = dbg_malloc(0, size + sizeof(dbg_mem_header_s), 197, __FILE__, NULL);

    if (!data_p) {
        SHUT_DOWN_WITH(201, "Malloc %i from %s:%i failed", size, filename_p, line_num)
    }

    mem_total_alloced += size;
    mem_high_water_mark = mem_total_alloced < mem_high_water_mark ? mem_high_water_mark : mem_total_alloced;

    *data_pp = (dbg_mem_header_s *) data_p + 1;

    ((dbg_mem_header_s *) data_p)->line_num = line_num;
    ((dbg_mem_header_s *) data_p)->size = size;
    if (strlen(filename_p) >= 32) {
        strcpy(((dbg_mem_header_s *) data_p)->filename, filename_p + strlen(filename_p) - 31);
    } else {
        strcpy(((dbg_mem_header_s *) data_p)->filename, filename_p);
    }

    ((dbg_mem_header_s *) data_p)->prev_p = NULL;
    ((dbg_mem_header_s *) data_p)->next_p = dbg_mem_blocks_p;
    if (dbg_mem_blocks_p) {
        dbg_mem_blocks_p->prev_p = (dbg_mem_header_s *) data_p;
    }
    dbg_mem_blocks_p = (dbg_mem_header_s *) data_p;

    memset(*data_pp, 0xCC, size);
}

/*
================
reallocate_memory_func
================
*/
void reallocate_memory_func(void **data_pp, ulong size)
{
    *data_pp = realloc(*data_pp, size);
}

/*
================
dbg_reallocate_memory_func

Changes the size of a block with a header. A pointer that is NULL gets a new block
================
*/
void dbg_reallocate_memory_func(void **data_pp, ulong size, char *filename_p, ulong line_num)
{
    void *data_p;
    dbg_mem_header_s *prev_p;
    dbg_mem_header_s *next_p;
    lbool is_head;

    if (!*data_pp) {
        dbg_allocate_memory_func(data_pp, size, filename_p, line_num);
    } else {
        data_p = (dbg_mem_header_s *) *data_pp - 1;

        prev_p = ((dbg_mem_header_s *) data_p)->prev_p;
        next_p = ((dbg_mem_header_s *) data_p)->next_p;
        is_head = data_p == dbg_mem_blocks_p;

        mem_total_alloced -= _msize(data_p) - sizeof(dbg_mem_header_s);
        data_p = realloc(data_p, size + sizeof(dbg_mem_header_s));
        mem_total_alloced += size;
        mem_high_water_mark = mem_total_alloced < mem_high_water_mark ? mem_high_water_mark : mem_total_alloced;

        ((dbg_mem_header_s *) data_p)->line_num = line_num;
        ((dbg_mem_header_s *) data_p)->size = size;
        if (strlen(filename_p) >= 32) {
            strcpy(((dbg_mem_header_s *) data_p)->filename, filename_p + strlen(filename_p) - 31);
        } else {
            strcpy(((dbg_mem_header_s *) data_p)->filename, filename_p);
        }

        // The block may have moved
        if (prev_p) {
            prev_p->next_p = (dbg_mem_header_s *) data_p;
        }
        if (next_p) {
            next_p->prev_p = (dbg_mem_header_s *) data_p;
        }
        if (is_head) {
            dbg_mem_blocks_p = (dbg_mem_header_s *) data_p;
        }

        *data_pp = (dbg_mem_header_s *) data_p + 1;
    }
}

/*
================
free_memory_func

Frees a block, filled with 0xCD, and sets the pointer to NULL
================
*/
void free_memory_func(void **data_pp)
{
    memset(*data_pp, 0xCD, _msize(*data_pp));
    dbg_free(*data_pp);
    *data_pp = NULL;
}

/*
================
dbg_free_memory_func

The same for a block with a header, which leaves the list
================
*/
void dbg_free_memory_func(void **data_pp)
{
    void *data_p = (dbg_mem_header_s *) *data_pp - 1;

    mem_total_alloced -= _msize(data_p) - sizeof(dbg_mem_header_s);

    if (((dbg_mem_header_s *) data_p)->prev_p) {
        ((dbg_mem_header_s *) data_p)->prev_p->next_p = ((dbg_mem_header_s *) data_p)->next_p;
    }
    if (((dbg_mem_header_s *) data_p)->next_p) {
        ((dbg_mem_header_s *) data_p)->next_p->prev_p = ((dbg_mem_header_s *) data_p)->prev_p;
    }
    if (dbg_mem_blocks_p == data_p) {
        dbg_mem_blocks_p = ((dbg_mem_header_s *) data_p)->next_p;
    }

    memset(data_p, 0xCD, _msize(data_p));
    dbg_free(data_p);
    *data_pp = NULL;
}

/*
================
allocate_64k_scratchpad

Hands out the spare block of 64 KB, or allocates one when it is in use
================
*/
void allocate_64k_scratchpad(void **data_pp)
{
    if (mem_64k_scratchpad_in_use || !mem_64k_scratchpad_p) {
        if (mem_64k_scratchpad_in_use) {
            LOG_TEXT("WARNING: Nested use of 64k scratchpad forced a malloc", 383)
        }
        dbg_allocate_memory_func(data_pp, 64 * 1024, __FILE__, 386);
    } else {
        mem_64k_scratchpad_in_use = 1;
        *data_pp = mem_64k_scratchpad_p;
    }
}

/*
================
free_64k_scratchpad

Gives a block of allocate_64k_scratchpad back
================
*/
void free_64k_scratchpad(void **data_pp)
{
    if (*data_pp != mem_64k_scratchpad_p) {
        dbg_free_memory_func(data_pp);
        *data_pp = NULL;
    } else {
        if (!mem_64k_scratchpad_in_use) {
            SHUT_DOWN("Huh?", 420)
        }
        mem_64k_scratchpad_in_use = 0;
        *data_pp = NULL;
    }
}
