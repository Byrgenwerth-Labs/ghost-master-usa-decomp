// heap.cpp -- heaps that keep their list of blocks apart from the memory itself, so that they can also manage memory the processor doesn't see.
// The used and the free blocks are lists of nodes. References are pointers of the game that a node knows and corrects when its block moves

#include "types.h"
#include "functions.h"
#include "globals.h"
#include "library.h"

#define HEAP_MARK 0x534D48    // our name: "HMS", which HeapNode::set_test_pointer writes behind each block

// The names of both macros are ours: the original has all of either on one line, in 38 functions.
// Reports an error of the heaps. Without a function for it the program stops here
#define HEAP_SHUT_DOWN(text) \
    if (heap_manager.m_shut_down_fp) { \
        heap_manager.m_shut_down_fp(text); \
    } else { \
        while (true) { \
        } \
    }

// Stops the program when the heap, or the manager of all heaps, isn't set up yet
#define CHECK_HEAP() \
    if (m_type == HEAP_NOT_INITIALISED) { \
        HEAP_SHUT_DOWN("Heap Not Initialised Yet") \
    } \
    if (!heap_manager.m_initialised) { \
        HEAP_SHUT_DOWN("Heap Manager Not Installed.") \
    }

static char *global_heap_name_p = NULL;
static char *no_free_nodes_error_p = "Can't Allocate Memory in Heap (No Free Nodes Left)";
static char *cant_increase_error_p = "Can't Be Increased.";
static char heap_shut_down_string[512];

HeapManager heap_manager;

/*
================
allocate_cpu_mem

Allocates memory from the C library, aligned to align_in_bytes, which has to be a power of 2. It can't be freed: the address is moved,
and the old one is lost
================
*/
static void *allocate_cpu_mem(ulong size, ulong align_in_bytes)
{
    ulong *address_p;
    ulong real_p;

    size += sizeof(ulong);

    address_p = (ulong *) dbg_malloc(0, size + align_in_bytes, 106, __FILE__, NULL);
    if (!address_p) {
        return NULL;
    }

    real_p = (ulong) address_p;
    if ((ulong) address_p & (align_in_bytes - 1)) {
        real_p += (align_in_bytes - (ulong) address_p) & (align_in_bytes - 1);
    }
    *address_p = real_p;

    return (void *) real_p;
}

/*
================
HeapManager::HeapManager
================
*/
HeapManager::HeapManager()
{
    memset(this, 0, sizeof(HeapManager));
}

/*
================
HeapManager::~HeapManager
================
*/
HeapManager::~HeapManager()
{
    int i;

    for (i = 0; i < m_max_heaps; i++) {
        if (m_heaps_pp[i]) {
            m_heaps_pp[i]->kill();
            m_heaps_pp[i] = NULL;
        }
    }
}

/*
================
HeapManager::initialise

Makes room for max heaps. debug_fp shows a line of a report, sd_fp stops the program with an error
================
*/
void HeapManager::initialise(ulong max, void (*debug_fp)(char *), void (*sd_fp)(char *))
{
    if (!m_initialised) {
        ulong table_mem_size;

        m_initialised = 1;
        m_number_of_heaps = 0;
        m_max_heaps = max;
        m_debug_print_fp = debug_fp;
        m_shut_down_fp = sd_fp;

        table_mem_size = max * sizeof(Heap *);
        if (table_mem_size & 0xFF) {
            table_mem_size = (table_mem_size + 256) & ~0xFF;
        }

        m_heaps_pp = (Heap **) allocate_cpu_mem(table_mem_size, 64);
        if (!m_heaps_pp) {
            HEAP_SHUT_DOWN("Can't Allocate Memory For Heap Manager")
        }
        memset(m_heaps_pp, 0, table_mem_size);
    }
}

/*
================
HeapManager::display_summary

Puts a line together for each heap, with "ER" when a block has written beyond its end, and one with the sums. The release doesn't show them
================
*/
void HeapManager::display_summary()
{
    int i;
    HeapNode *node_p;
    char message[200];
    ulong total1;
    ulong total2;
    ulong total3;
    int err;
    Heap *heap_p;    // our name

    total1 = total2 = total3 = 0;

    for (i = 0; i < m_max_heaps; i++) {
        if (m_heaps_pp[i]) {
            heap_p = m_heaps_pp[i];
            err = 0;
            node_p = &heap_p->m_used_head;
            while (node_p->m_next_p) {
                node_p = node_p->m_next_p;
                if (heap_p->m_type == HEAP_USER_MEM_TYPE_CPU) {
                    if (node_p->get_test_pointer() != HEAP_MARK) {
                        err |= 1;
                    }
                }
            }

            sprintf(message, "%s Size %5dk - Used %5dk - Free %5dk %s", err ? "ER" : "..", heap_p->m_size >> 10,
                    heap_p->m_used_head.m_size >> 10, heap_p->m_free_head.m_size >> 10, heap_p->m_description);

            total1 += heap_p->m_size;
            total2 += heap_p->m_used_head.m_size;
            total3 += heap_p->m_free_head.m_size;
        }
    }

    sprintf(message, "  Total %5dk - Used %5dk - Free %5dk", total1 >> 10, total2 >> 10, total3 >> 10);
}

/*
================
HeapManager::check_integrity
================
*/
void HeapManager::check_integrity(char *description_p)
{
    for (int i = 0; i < m_max_heaps; i++) {
        if (m_heaps_pp[i]) {
            m_heaps_pp[i]->check_integrity(description_p);
        }
    }
}

/*
================
Heap::Heap
================
*/
Heap::Heap()
{
    memset(this, 0, sizeof(Heap));
}

/*
================
Heap::~Heap
================
*/
Heap::~Heap()
{
}

/*
================
Heap::kill

Takes the heap out of the manager's table, and frees its memory when that isn't the processor's. The processor's memory stays allocated
================
*/
void Heap::kill()
{
    int i;

    for (i = 0; i < heap_manager.m_max_heaps; i++) {
        if (heap_manager.m_heaps_pp[i] == this) {
            switch (m_type) {
            case HEAP_NOT_INITIALISED:
            case HEAP_USER_MEM_TYPE_CPU:
                break;
            case HEAP_USER_MEM_TYPE_NOT_CPU:
                m_free_user_memory_fp(m_used_head.m_address_p);
                break;
            }

            heap_manager.m_heaps_pp[i] = NULL;
            heap_manager.m_number_of_heaps--;
            break;
        }
    }
}

/*
================
Heap::align_size

Rounds s up to a multiple of alignment, which has to be a power of 2
================
*/
ulong Heap::align_size(ulong s, ulong alignment)
{
    ulong mask;

    CHECK_HEAP()

    mask = alignment - 1;
    if (s & mask) {
        s = (s + alignment) & ~mask;
    }

    return s;
}

/*
================
Heap::fragmented
================
*/
lbool Heap::fragmented()
{
    CHECK_HEAP()

    return m_number_of_free_nodes != 1;
}

/*
================
Heap::find_used_heap_node_by_name
================
*/
HeapNode *Heap::find_used_heap_node_by_name(char *name)
{
    HeapNode *node_p;

    CHECK_HEAP()

    node_p = &m_used_head;
    while (node_p->m_next_p) {
        node_p = node_p->m_next_p;
        if (strcmp(node_p->m_name, name) == 0) {
            return node_p;
        }
    }

    return NULL;
}

/*
================
Heap::hfree_all_by_name

Frees every block of this name and returns how many there were
================
*/
slong Heap::hfree_all_by_name(char *name)
{
    int count;
    HeapNode *node_p;

    CHECK_HEAP()

    count = 0;
    while ((node_p = find_used_heap_node_by_name(name)) != NULL) {
        free(node_p->m_address_p);
        count++;
    }

    return count;
}

/*
================
Heap::initialise

Sets the heap up with room for max_nodes blocks and max_ref_pointers references, and puts it into the manager's table. The processor's memory
is allocated here. For memory of another kind the three functions are needed, which allocate, free and move it
================
*/
void Heap::initialise(heap_type_e required_type, ulong required_size, int max_nodes, int max_ref_pointers, char *name,
        void *(*allocate_user_fp)(ulong), void (*free_user_fp)(void *), void (*move_user_fp)(void *, void *, ulong), ulong align)
{
    ubyte *cpu_block_p = NULL;
    ubyte *not_cpu_block_p = NULL;
    int i;
    HeapNode *node_p;
    ubyte *user_memory_p;
    ubyte *heap_ref_list_p;
    ubyte *heap_node_list_p;
    ulong real_heap_size;
    ulong bits_in_alignment = 0;
    ulong a = align;
    ulong extra_for_test_pointer = sizeof(Heap *);

    while (a) {
        bits_in_alignment += a & 1;
        a >>= 1;
    }
    if (align == 0 || bits_in_alignment != 1) {
        HEAP_SHUT_DOWN("Memory Alignment Must Be > 0 And a Power of 2")
    }
    m_type = required_type;
    m_alignment_in_bytes = align;

    // The pointer behind the memory needs the alignment, too
    if (align > sizeof(Heap *)) {
        extra_for_test_pointer = align;
    }
    m_size = required_size + extra_for_test_pointer;
    m_size = align_size(m_size, align);

    switch (m_type) {
    case HEAP_USER_MEM_TYPE_CPU:
        real_heap_size = m_size + max_ref_pointers * sizeof(HeapReference) + max_nodes * sizeof(HeapNode);
        real_heap_size = align_size(real_heap_size, 4096);
        cpu_block_p = (ubyte *) allocate_cpu_mem(real_heap_size, m_alignment_in_bytes);
        if (!cpu_block_p) {
            sprintf(heap_shut_down_string, "Can't Allocate CPU Memory (For Heap '%s')", name);
            HEAP_SHUT_DOWN(heap_shut_down_string)
        }
        not_cpu_block_p = NULL;
        m_allocate_user_memory_fp = NULL;
        m_free_user_memory_fp = NULL;
        m_move_user_memory_fp = NULL;
        memset(cpu_block_p, 0, real_heap_size);
        break;
    case HEAP_USER_MEM_TYPE_NOT_CPU:
        real_heap_size = max_ref_pointers * sizeof(HeapReference) + max_nodes * sizeof(HeapNode);
        real_heap_size = align_size(real_heap_size, 4096);
        cpu_block_p = (ubyte *) allocate_cpu_mem(real_heap_size, m_alignment_in_bytes);
        if (!cpu_block_p) {
            sprintf(heap_shut_down_string, "Can't Allocate CPU Memory (For Heap '%s')", name);
            HEAP_SHUT_DOWN(heap_shut_down_string)
        }
        if (!allocate_user_fp || !free_user_fp || !move_user_fp) {
            sprintf(heap_shut_down_string,
                    "Must Pass Heap Constructor An Allocate, Free And Move Fuction For None CPU Memory (For Heap '%s')", name);
            HEAP_SHUT_DOWN(heap_shut_down_string)
        }
        m_allocate_user_memory_fp = allocate_user_fp;
        m_free_user_memory_fp = free_user_fp;
        m_move_user_memory_fp = move_user_fp;
        not_cpu_block_p = (ubyte *) m_allocate_user_memory_fp(m_size);
        break;
    default:
        sprintf(heap_shut_down_string, "Illegal Heap Type For Heap '%s'", name);
        HEAP_SHUT_DOWN(heap_shut_down_string)
        break;
    }

    if (!cpu_block_p) {
        sprintf(heap_shut_down_string, "Can't Allocate CPU Menory For Heap '%s'", name);
        HEAP_SHUT_DOWN(heap_shut_down_string)
    }
    if (m_type == HEAP_USER_MEM_TYPE_NOT_CPU) {
        if (!not_cpu_block_p) {
            sprintf(heap_shut_down_string, "User Allocate Function Returned NULL For Heap '%s'", name);
            HEAP_SHUT_DOWN(heap_shut_down_string)
        }
    }

    // The processor's block: the memory to hand out with a pointer behind it that check_integrity looks at, the nodes, the references
    switch (m_type) {
    case HEAP_USER_MEM_TYPE_CPU:
        user_memory_p = cpu_block_p;
        cpu_block_p += m_size;
        m_test_p = (Heap **) cpu_block_p;
        cpu_block_p += extra_for_test_pointer;
        *m_test_p = this;
        break;
    case HEAP_USER_MEM_TYPE_NOT_CPU:
        user_memory_p = not_cpu_block_p;
        m_test_p = NULL;
        break;
    }

    heap_node_list_p = cpu_block_p;
    cpu_block_p += max_nodes * sizeof(HeapNode);
    memset(heap_node_list_p, 0, max_nodes * sizeof(HeapNode));
    if (max_ref_pointers) {
        heap_ref_list_p = cpu_block_p;
        memset(heap_ref_list_p, 0, max_ref_pointers * sizeof(HeapReference));
    } else {
        heap_ref_list_p = NULL;
    }

    for (i = 0; i < heap_manager.m_max_heaps; i++) {
        if (!heap_manager.m_heaps_pp[i]) {
            heap_manager.m_heaps_pp[i] = this;

            m_min_valid_address_p = user_memory_p;
            m_max_valid_address_p = user_memory_p + (m_size - 1);
            m_description = name;

            m_number_of_list_nodes = max_nodes;
            m_linked_list_p = (HeapNode *) heap_node_list_p;
            m_max_number_of_ref_nodes = max_ref_pointers;
            m_ref_list_p = (HeapReference *) heap_ref_list_p;

            m_used_head.m_type = HT_HEAD;
            m_used_head.m_prev_p = NULL;
            m_used_head.m_next_p = NULL;
            m_used_head.m_address_p = user_memory_p;
            m_used_head.m_size = 0;
            m_number_of_used_nodes = 0;
            global_heap_name_p = "Used Head";
            if (global_heap_name_p) {
                memcpy(m_used_head.m_name, global_heap_name_p, sizeof(m_used_head.m_name));
                m_used_head.m_name[sizeof(m_used_head.m_name) - 1] = 0;
            } else {
                m_used_head.m_name[0] = 0;
            }
            global_heap_name_p = NULL;

            // All of the memory is one free block
            m_free_head.m_type = HT_HEAD;
            m_free_head.m_next_p = get_free_list_node();
            m_free_head.m_prev_p = NULL;
            m_free_head.m_address_p = user_memory_p;
            m_free_head.m_size = m_size;
            m_number_of_free_nodes = 1;
            global_heap_name_p = "Free Head";
            if (global_heap_name_p) {
                memcpy(m_free_head.m_name, global_heap_name_p, sizeof(m_free_head.m_name));
                m_free_head.m_name[sizeof(m_free_head.m_name) - 1] = 0;
            } else {
                m_free_head.m_name[0] = 0;
            }
            global_heap_name_p = NULL;

            node_p = m_free_head.m_next_p;
            node_p->m_size = m_size;
            node_p->m_type = HT_FREE;
            node_p->m_address_p = user_memory_p;
            node_p->m_prev_p = &m_free_head;
            node_p->m_next_p = NULL;

            heap_manager.m_number_of_heaps++;
            return;
        }
    }
    sprintf(heap_shut_down_string, "Reached Maximum Number Of Heap Allocating Heap '%s'. Current Max = %d", name, heap_manager.m_max_heaps);
    HEAP_SHUT_DOWN(heap_shut_down_string)
}

/*
================
Heap::heap_shut_down

Stops the program with an error and the name of the heap
================
*/
void Heap::heap_shut_down(char *string)
{
    char heap_shut_mess[512];

    sprintf(heap_shut_mess, "With '%s'\n%s\n", m_description, string);
    HEAP_SHUT_DOWN(heap_shut_mess)
}

/*
================
Heap::adjust_heap_reference_pointer

Corrects a pointer into a block that has moved from old_base_p to new_address_p
================
*/
void Heap::adjust_heap_reference_pointer(void **address_pp, void *old_base_p, void *new_address_p)
{
    ulong address_offset;

    CHECK_HEAP()

    address_offset = (ulong) *address_pp - (ulong) old_base_p;
    *address_pp = (ubyte *) new_address_p + address_offset;
}

/*
================
Heap::find_next_free_node

The first free node from list_p on, or NULL
================
*/
HeapNode *Heap::find_next_free_node(HeapNode *list_p)
{
    CHECK_HEAP()

    do {
        if (list_p->m_type == HT_FREE) {
            return list_p;
        }
        if (list_p->m_next_p) {
            list_p = list_p->m_next_p;
        } else {
            break;
        }
    } while (true);

    return NULL;
}

/*
================
Heap::ref_node_exists

Whether the node knows this reference already
================
*/
lbool Heap::ref_node_exists(HeapNode *node_p, void **ref_pp)
{
    HeapReference *ref_node_p;

    CHECK_HEAP()

    ref_node_p = node_p->m_first_reference_p;
    while (ref_node_p) {
        if (ref_node_p->m_ref_pp == ref_pp) {
            return 1;
        }
        ref_node_p = ref_node_p->m_next_p;
    }

    return 0;
}

/*
================
Heap::set_node_name
================
*/
void Heap::set_node_name(void *mem_p, char *name_p)
{
    HeapNode *node_p = find_used_node_by_address(mem_p);

    if (node_p) {
        node_p->set_name(name_p);
    }
}

/*
================
Heap::swap_adjacent_nodes

Exchanges two neighbours of a list, node1_p being the first
================
*/
void Heap::swap_adjacent_nodes(HeapNode *node1_p, HeapNode *node2_p)
{
    HeapNode *temp_node_p;

    CHECK_HEAP()

    if (!node1_p || !node2_p) {
        sprintf(heap_shut_down_string, "NULL Argument Passed To 'Heap::swap_adjacent_nodes' For Heap '%s'", m_description);
        HEAP_SHUT_DOWN(heap_shut_down_string)
    }

    if (node1_p->m_prev_p) {
        node1_p->m_prev_p->m_next_p = node2_p;
    }
    if (node2_p->m_next_p) {
        node2_p->m_next_p->m_prev_p = node1_p;
    }

    temp_node_p = node2_p->m_next_p;

    node2_p->m_next_p = node1_p;
    node2_p->m_prev_p = node1_p->m_prev_p;

    node1_p->m_prev_p = node2_p;
    node1_p->m_next_p = temp_node_p;
}

/*
================
Heap::sort_heap_list

Sorts the nodes behind list_p by address or by size, the smallest first
================
*/
void Heap::sort_heap_list(HeapNode *list_p, heap_node_sort_e mode)
{
    int finished;
    HeapNode *current_p;
    HeapNode *next_p;

    CHECK_HEAP()

    if (list_p->m_next_p && list_p->m_next_p->m_next_p) {
        switch (mode) {
        case BY_NODE_SIZE:
            do {
                current_p = list_p->m_next_p;
                next_p = current_p->m_next_p;
                finished = 1;
                do {
                    if (current_p->m_size > next_p->m_size) {
                        swap_adjacent_nodes(current_p, next_p);
                        finished = 0;
                    }
                    current_p = current_p->m_next_p;
                    if (!current_p) {
                        break;
                    }
                    next_p = current_p->m_next_p;
                } while (next_p);
            } while (!finished);
            break;
        case BY_NODE_ADDRESS:
            do {
                current_p = list_p->m_next_p;
                next_p = current_p->m_next_p;
                finished = 1;
                do {
                    if (current_p->m_address_p > next_p->m_address_p) {
                        swap_adjacent_nodes(current_p, next_p);
                        finished = 0;
                    }
                    current_p = current_p->m_next_p;
                    if (!current_p) {
                        break;
                    }
                    next_p = current_p->m_next_p;
                } while (next_p);
            } while (!finished);
            break;
        }
    }
}

/*
================
Heap::insert_node_into_list

Puts the node behind list_p
================
*/
void Heap::insert_node_into_list(HeapNode *node_to_insert_p, HeapNode *list_p)
{
    HeapNode *temp_p;

    CHECK_HEAP()

    node_to_insert_p->m_prev_p = list_p;
    node_to_insert_p->m_next_p = list_p->m_next_p;

    temp_p = list_p->m_next_p;
    list_p->m_next_p = node_to_insert_p;
    if (temp_p) {
        temp_p->m_prev_p = node_to_insert_p;
    }
}

/*
================
Heap::remove_node_from_list
================
*/
void Heap::remove_node_from_list(HeapNode *node_p)
{
    HeapNode *prev_p;
    HeapNode *next_p;

    CHECK_HEAP()

    node_p->m_type = HT_VOID;

    prev_p = node_p->m_prev_p;
    next_p = node_p->m_next_p;

    if (prev_p) {
        prev_p->m_next_p = next_p;
    }
    if (next_p) {
        next_p->m_prev_p = prev_p;
    }

    node_p->m_prev_p = NULL;
    node_p->m_next_p = NULL;
}

/*
================
Heap::remove_heap_reference_node

Takes one reference away from the node
================
*/
void Heap::remove_heap_reference_node(HeapNode *node_p, void **ref_pp)
{
    HeapReference *ref_node_p;
    HeapReference *prev_node_p;

    CHECK_HEAP()

    ref_node_p = node_p->m_first_reference_p;
    prev_node_p = NULL;
    while (ref_node_p) {
        if (ref_node_p->m_ref_pp == ref_pp) {
            char string[128];

            if (prev_node_p) {
                prev_node_p->m_next_p = ref_node_p->m_next_p;
            } else {
                node_p->m_first_reference_p = ref_node_p->m_next_p;
            }

            ref_node_p->m_ref_pp = NULL;
            sprintf(string, "Removed Ref Node @ Address %p For Node '%s'", ref_pp, node_p->m_name);

            m_number_of_used_ref_nodes--;
            return;
        }
        prev_node_p = ref_node_p;
        ref_node_p = ref_node_p->m_next_p;
    }
}

/*
================
Heap::remove_all_reference_nodes
================
*/
void Heap::remove_all_reference_nodes(HeapNode *node_p)
{
    HeapReference *temp_node_p;

    CHECK_HEAP()

    while (node_p->m_first_reference_p) {
        temp_node_p = node_p->m_first_reference_p->m_next_p;
        node_p->m_first_reference_p->m_next_p = NULL;
        node_p->m_first_reference_p->m_ref_pp = NULL;
        node_p->m_first_reference_p = temp_node_p;

        m_number_of_used_ref_nodes--;
    }
}

/*
================
Heap::add_reference_to_heap_node

From now on the pointer at ref_pp is corrected when the block of this node moves
================
*/
void Heap::add_reference_to_heap_node(HeapNode *heap_link_p, void **ref_pp)
{
    HeapReference *temp_heap_ref_p;

    CHECK_HEAP()

    if (ref_node_exists(heap_link_p, ref_pp)) {
        sprintf(heap_shut_down_string, "Duplicate Ref. For '%s'", heap_link_p->m_name);
        return;
    }

    temp_heap_ref_p = heap_link_p->m_first_reference_p;
    heap_link_p->m_first_reference_p = get_free_reference_node();
    heap_link_p->m_first_reference_p->m_ref_pp = ref_pp;
    heap_link_p->m_first_reference_p->m_next_p = temp_heap_ref_p;
}

/*
================
Heap::free_node

Frees a block. It is joined with the free blocks in front of it and behind it
================
*/
void Heap::free_node(HeapNode *used_node_p)
{
    HeapNode *after_used_node_p;
    HeapNode *before_used_node_p;
    HeapNode *free_node_p;
    void *address_after_used_p;
    void *address_after_free_p;

    CHECK_HEAP()

    if (!used_node_p) {
        heap_shut_down("NULL Heap Node Pointer Passed To 'Heap::free_node'");
    }
    if (used_node_p->m_type != HT_USED) {
        heap_shut_down("Trying to Free Memory Node, Which is Not Tagged As Used.");
    }

    remove_all_reference_nodes(used_node_p);
    remove_node_from_list(used_node_p);

    m_free_head.m_size += used_node_p->m_size;
    m_used_head.m_size -= used_node_p->m_size;
    m_number_of_used_nodes--;

    address_after_used_p = (ubyte *) used_node_p->m_address_p + used_node_p->m_size;

    free_node_p = &m_free_head;
    before_used_node_p = after_used_node_p = NULL;
    while (free_node_p->m_next_p) {
        free_node_p = free_node_p->m_next_p;
        address_after_free_p = (ubyte *) free_node_p->m_address_p + free_node_p->m_size;

        if (!before_used_node_p && used_node_p->m_address_p == address_after_free_p) {
            before_used_node_p = free_node_p;
        }
        if (!after_used_node_p && free_node_p->m_address_p == address_after_used_p) {
            after_used_node_p = free_node_p;
        }
        if (after_used_node_p && before_used_node_p) {
            break;
        }
    }

    if (!after_used_node_p && !before_used_node_p) {
        add_link_to_free_list(used_node_p);
        m_number_of_free_nodes++;
        return;
    }

    if (before_used_node_p) {
        before_used_node_p->m_size += used_node_p->m_size;
        used_node_p = before_used_node_p;
    }

    if (after_used_node_p) {
        after_used_node_p->m_address_p = used_node_p->m_address_p;
        after_used_node_p->m_size += used_node_p->m_size;
        if (before_used_node_p) {
            remove_node_from_list(used_node_p);
            m_number_of_free_nodes--;
        }
    }
}

/*
================
Heap::modify_node_references

Corrects the references of a node whose block is about to move to new_address_p. One that lies in the block itself moves with it
================
*/
void Heap::modify_node_references(HeapNode *node_p, void *new_address_p)
{
    HeapReference *ref_node_p;
    int offset;
    int node_start;
    int node_end;
    int ref_address;

    CHECK_HEAP()

    if (node_p->m_first_reference_p) {
        ref_node_p = node_p->m_first_reference_p;
        node_start = (int) node_p->m_address_p;
        node_end = node_p->m_size - 1 + node_start;
        do {
            offset = (int) *ref_node_p->m_ref_pp - node_start;
            *ref_node_p->m_ref_pp = (void *) ((int) new_address_p + offset);

            ref_address = (int) ref_node_p->m_ref_pp;
            if (ref_address >= node_start && ref_address <= node_end) {
                offset = ref_address - node_start;
                ref_node_p->m_ref_pp = (void **) ((int) new_address_p + offset);

                sprintf(heap_shut_down_string, "Ref. Node For '%s' is in it's own memory block", node_p->m_name);
            }
            ref_node_p = ref_node_p->m_next_p;
        } while (ref_node_p);
    }
}

/*
================
Heap::get_free_list_node

A node that isn't in a list
================
*/
HeapNode *Heap::get_free_list_node()
{
    int count;
    HeapNode *list_p;

    CHECK_HEAP()

    count = m_number_of_list_nodes;
    list_p = m_linked_list_p;
    while (count--) {
        if (list_p->m_type == HT_VOID) {
            return list_p;
        }
        list_p++;
    }

    heap_shut_down("Maximum Number of Nodes in Heap Exceeded.");
    return NULL;
}

/*
================
Heap::address_exists

Whether mem_p is a block of this heap
================
*/
lbool Heap::address_exists(void *mem_p)
{
    if (!mem_p) {
        return 0;
    }

    return find_used_node_by_address(mem_p) != NULL;
}

/*
================
Heap::find_used_node_by_address
================
*/
HeapNode *Heap::find_used_node_by_address(void *address_p)
{
    HeapNode *node_p;

    CHECK_HEAP()

    node_p = &m_used_head;
    while (node_p->m_next_p) {
        node_p = node_p->m_next_p;
        if (node_p->m_address_p == address_p) {
            return node_p;
        }
    }

    return NULL;
}

/*
================
Heap::cleanup

Moves the used blocks together, so that all free memory becomes one block, and returns its size
================
*/
slong Heap::cleanup()
{
    HeapNode *free_node_p;
    HeapNode *current_free_p;
    HeapNode *current_used_p;
    lbool function_moved_memory = 0;

    CHECK_HEAP()

    if (m_number_of_used_nodes && m_free_head.m_next_p) {
        if (m_number_of_free_nodes != 1) {
            // All nodes in one list, in the order of their addresses
            free_node_p = m_free_head.m_next_p;
            while (free_node_p->m_next_p) {
                free_node_p = free_node_p->m_next_p;
            }
            free_node_p->m_next_p = m_used_head.m_next_p;
            m_used_head.m_next_p->m_prev_p = free_node_p;
            sort_heap_list(&m_free_head, BY_NODE_ADDRESS);

            // The first free block changes places with the one behind it, until it is the last
            while ((current_free_p = find_next_free_node(m_free_head.m_next_p)) != NULL && current_free_p->m_next_p) {
                current_used_p = current_free_p->m_next_p;
                switch (current_used_p->m_type) {
                case HT_USED:
                    if (current_free_p->m_address_p == current_used_p->m_address_p) {
                        heap_shut_down("Node Addresses Are Equal.");
                    }
                    if (current_used_p->m_first_reference_p) {
                        modify_node_references(current_used_p, current_free_p->m_address_p);
                    }
                    if (current_used_p->m_move_fp) {
                        function_moved_memory = current_used_p->m_move_fp(this, current_used_p, current_free_p->m_address_p);
                    }
                    if (!function_moved_memory) {
                        switch (m_type) {
                        case HEAP_USER_MEM_TYPE_CPU:
                            memcpy(current_free_p->m_address_p, current_used_p->m_address_p, current_used_p->m_size);
                            break;
                        case HEAP_USER_MEM_TYPE_NOT_CPU:
                            m_move_user_memory_fp(current_free_p->m_address_p, current_used_p->m_address_p, current_used_p->m_size);
                            break;
                        default:
                            heap_shut_down("Illegal Heap Type");
                            break;
                        }
                    }
                    current_used_p->m_address_p = current_free_p->m_address_p;
                    current_used_p->set_test_pointer(m_type);
                    current_free_p->m_address_p = (ubyte *) current_free_p->m_address_p + current_used_p->m_size;
                    swap_adjacent_nodes(current_free_p, current_used_p);
                    break;
                case HT_FREE:
                    current_free_p->m_size += current_used_p->m_size;
                    remove_node_from_list(current_used_p);
                    break;
                default:
                    heap_shut_down("Illegal Heap Node Type In 'Heap::cleanup'");
                    break;
                }
            }

            // Two lists again
            current_free_p = find_next_free_node(m_free_head.m_next_p);
            remove_node_from_list(current_free_p);
            m_used_head.m_next_p = m_free_head.m_next_p;
            m_used_head.m_next_p->m_prev_p = &m_used_head;

            m_used_head.m_size = 0;
            current_used_p = m_used_head.m_next_p;
            while (current_used_p) {
                m_used_head.m_size += current_used_p->m_size;
                current_used_p = current_used_p->m_next_p;
            }

            m_free_head.m_next_p = NULL;
            add_link_to_free_list(current_free_p);
            m_number_of_free_nodes = 1;
            m_free_head.m_size = m_size - m_used_head.m_size;
            m_free_head.m_next_p->m_size = m_free_head.m_size;

            sort_heap_list(&m_used_head, BY_NODE_ADDRESS);
        }
    }

    return m_free_head.m_size;
}

/*
================
Heap::add_link_to_used_list

Puts the node into the list of used blocks, which is sorted by address, and gives it the name that is set for the next node
================
*/
void Heap::add_link_to_used_list(HeapNode *node_to_add_p)
{
    HeapNode *node_p;

    CHECK_HEAP()

    node_to_add_p->m_type = HT_USED;
    node_p = &m_used_head;
    while (node_p) {
        if (!node_p->m_next_p || node_p->m_next_p->m_address_p > node_to_add_p->m_address_p) {
            if (global_heap_name_p) {
                memcpy(node_to_add_p->m_name, global_heap_name_p, sizeof(node_to_add_p->m_name));
                node_to_add_p->m_name[sizeof(node_to_add_p->m_name) - 1] = 0;
            } else {
                node_to_add_p->m_name[0] = 0;
            }
            insert_node_into_list(node_to_add_p, node_p);
            return;
        }
        node_p = node_p->m_next_p;
    }
}

/*
================
Heap::add_link_to_free_list

Puts the node into the list of free blocks, which is sorted by size
================
*/
void Heap::add_link_to_free_list(HeapNode *node_to_add_p)
{
    HeapNode *node_p;

    CHECK_HEAP()

    node_to_add_p->m_type = HT_FREE;
    node_p = &m_free_head;
    while (node_p) {
        if (!node_p->m_next_p || node_p->m_next_p->m_size > node_to_add_p->m_size) {
            insert_node_into_list(node_to_add_p, node_p);
            return;
        }
        node_p = node_p->m_next_p;
    }
}

/*
================
Heap::get_free_reference_node
================
*/
HeapReference *Heap::get_free_reference_node()
{
    int count;
    HeapReference *ret_node_p;

    CHECK_HEAP()

    if (!m_ref_list_p) {
        heap_shut_down("This Heap Has No Reference Nodes.");
    }

    count = m_max_number_of_ref_nodes;
    ret_node_p = m_ref_list_p;
    while (count--) {
        if (!ret_node_p->m_ref_pp) {
            m_number_of_used_ref_nodes++;
            return ret_node_p;
        }
        ret_node_p++;
    }

    heap_shut_down("No Free Reference Nodes Left in Heap.");
    return NULL;
}

/*
================
Heap::get_free_node_smallest

The smallest free block that has room for size bytes, or NULL
================
*/
HeapNode *Heap::get_free_node_smallest(ulong size)
{
    HeapNode *free_node_p;

    CHECK_HEAP()

    free_node_p = m_free_head.m_next_p;
    if (!free_node_p) {
        heap_shut_down(no_free_nodes_error_p);
    }

    while (free_node_p) {
        if (free_node_p->m_size >= size) {
            return free_node_p;
        }
        free_node_p = free_node_p->m_next_p;
    }

    return NULL;
}

/*
================
Heap::get_free_node_largest

The largest free block that has room for size bytes, or NULL
================
*/
HeapNode *Heap::get_free_node_largest(ulong size)
{
    HeapNode *free_node_p;

    CHECK_HEAP()

    free_node_p = m_free_head.m_next_p;
    if (!free_node_p) {
        heap_shut_down(no_free_nodes_error_p);
    }

    while (free_node_p->m_next_p) {
        free_node_p = free_node_p->m_next_p;
    }

    while (free_node_p->m_prev_p) {
        if (free_node_p->m_size >= size) {
            return free_node_p;
        }
        free_node_p = free_node_p->m_prev_p;
    }

    return NULL;
}

/*
================
Heap::free
================
*/
void Heap::free(void *address_p)
{
    HeapNode *used_node_p;

    CHECK_HEAP()

    if (!m_used_head.m_next_p) {
        heap_shut_down("Trying to Free Memory in Heap When Used List is Empty.");
    }

    used_node_p = find_used_node_by_address(address_p);
    if (used_node_p) {
        free_node(used_node_p);
    } else {
        heap_shut_down("Trying to Free Memory in Heap , Which is Not in Used List.");
    }
}

/*
================
Heap::increase

Adds required_size bytes to a block and returns the address of the new part
================
*/
void *Heap::increase(void *address_p, ulong required_size)
{
    HeapNode *node_p;

    CHECK_HEAP()

    node_p = find_used_node_by_address(address_p);
    if (!node_p) {
        sprintf(heap_shut_down_string, "Can't Find Address 0x%08x In 'Heap::increase'", address_p);
        heap_shut_down(heap_shut_down_string);
    }

    return increase(node_p, required_size);
}

/*
================
Heap::increase

The same for a node. The block doesn't move, so the memory behind it has to be free
================
*/
void *Heap::increase(HeapNode *node_p, ulong required_size)
{
    ubyte *block_end_address_p;
    ubyte *return_address_p;
    HeapNode *free_node_p;
    ulong new_size;
    ulong new_real_size;
    ulong old_node_size;

    CHECK_HEAP()

    required_size = align_size(required_size, m_alignment_in_bytes);

    old_node_size = node_p->m_size;
    block_end_address_p = (ubyte *) node_p->m_address_p + old_node_size;
    return_address_p = (ubyte *) node_p->m_address_p + node_p->m_real_size;

    new_real_size = node_p->m_real_size + required_size;
    new_size = align_size(new_real_size + sizeof(ulong), m_alignment_in_bytes);

    if (m_free_head.m_size < new_size - node_p->m_real_size) {
        sprintf(heap_shut_down_string, "Trying To Halloc %d Byte , Only %d Available.", new_size, m_free_head.m_size);
        heap_shut_down(heap_shut_down_string);
    }
    if (!m_free_head.m_next_p) {
        heap_shut_down(no_free_nodes_error_p);
    }

    free_node_p = m_free_head.m_next_p;
    while (true) {
        if (free_node_p->m_address_p == block_end_address_p) {
            if (free_node_p->m_size >= new_size - node_p->m_real_size) {
                if (free_node_p->m_size == new_size - node_p->m_real_size) {
                    remove_node_from_list(free_node_p);
                    m_number_of_free_nodes--;
                } else {
                    free_node_p->m_address_p = (ubyte *) free_node_p->m_address_p + new_size - old_node_size;
                    free_node_p->m_size += old_node_size;
                    free_node_p->m_size -= new_size;
                }

                m_free_head.m_size += old_node_size;
                m_used_head.m_size -= old_node_size;
                m_free_head.m_size -= new_size;
                m_used_head.m_size += new_size;

                node_p->m_size = new_size;
                node_p->m_real_size = new_real_size;
                node_p->set_test_pointer(m_type);
                return return_address_p;
            } else {
                sprintf(heap_shut_down_string,
                        "Used Node '%s' %s\nAdjoining Free Node Not Big Enough\nAdjoining Free Node = %d Bytes, Trying To Increase By %d Bytes",
                        node_p->m_name, cant_increase_error_p, free_node_p->m_size, new_size - node_p->m_real_size);
                heap_shut_down(heap_shut_down_string);
            }
        }

        if (!free_node_p->m_next_p) {
            sprintf(heap_shut_down_string, "Used Node '%s' %s\nNo More Free Nodes or No Adjoining Free Node", node_p->m_name,
                    cant_increase_error_p);
            heap_shut_down(heap_shut_down_string);
        }
        free_node_p = free_node_p->m_next_p;
    }
}

/*
================
Heap::allocate_move

Allocates a block for the functions below. move_fp is called when cleanup moves it; it may be NULL
================
*/
HeapNode *Heap::allocate_move(void *move_fp, ulong required_size)
{
    HeapNode *free_node_p;
    HeapNode *new_node_p;
    ulong real_size;

    CHECK_HEAP()

    real_size = required_size;
    // Four bytes for the mark behind the block
    required_size = align_size(m_type == HEAP_USER_MEM_TYPE_CPU ? required_size + sizeof(ulong) : required_size, m_alignment_in_bytes);

    if (m_free_head.m_size < required_size) {
        sprintf(heap_shut_down_string, "Trying To Halloc %d Byte , Only %d Available.", required_size, m_free_head.m_size);
        heap_shut_down(heap_shut_down_string);
    }

    free_node_p = get_free_node_smallest(required_size);
    if (!free_node_p) {
        sprintf(heap_shut_down_string, "Trying To Halloc %d Byte , Only %d Available.", required_size, m_free_head.m_size);
        if (required_size < m_free_head.m_size) {
            strcat(heap_shut_down_string, "\n** Heap Is Probably Fragmented **");
        }
        heap_shut_down(heap_shut_down_string);
    }

    new_node_p = get_free_list_node();
    new_node_p->m_size = required_size;
    new_node_p->m_real_size = real_size;
    new_node_p->m_address_p = free_node_p->m_address_p;
    new_node_p->m_first_reference_p = NULL;
    new_node_p->m_move_fp = (lbool (*)(Heap *, HeapNode *, void *)) move_fp;
    new_node_p->set_test_pointer(m_type);

    // The block is taken from the start of the free one
    free_node_p->m_size -= required_size;
    if (free_node_p->m_size) {
        free_node_p->m_address_p = (ubyte *) free_node_p->m_address_p + required_size;
    } else {
        remove_node_from_list(free_node_p);
        m_number_of_free_nodes--;
    }

    add_link_to_used_list(new_node_p);

    m_free_head.m_size -= new_node_p->m_size;
    m_used_head.m_size += new_node_p->m_size;
    m_number_of_used_nodes++;

    if ((ubyte *) new_node_p->m_address_p + new_node_p->m_size - 1 > m_max_valid_address_p) {
        heap_shut_down("New Heap Node Address Exceeds Maximum Valid Address For This Heap");
    }

    return new_node_p;
}

/*
================
Heap::allocate
================
*/
void *Heap::allocate(ulong size)
{
    void *address_p;

    CHECK_HEAP()

    global_heap_name_p = "No Name";
    address_p = allocate_move(NULL, size)->m_address_p;
    global_heap_name_p = NULL;

    return address_p;
}

/*
================
Heap::reallocate

Gives a block another size at another address. A block with references can't be changed
================
*/
void *Heap::reallocate(void *old_address_p, ulong new_size)
{
    HeapNode *heap_link_p;
    void *new_address_p;

    heap_link_p = find_used_node_by_address(old_address_p);
    if (heap_link_p->m_first_reference_p) {
        heap_shut_down("Can't Reallocate Memory With References Yet!");
    }

    new_address_p = allocate(heap_link_p->m_name, new_size);
    // BUG: with the old size, so a smaller block overflows
    memcpy(new_address_p, old_address_p, heap_link_p->m_real_size);
    free(old_address_p);

    return new_address_p;
}

/*
================
Heap::allocate

The same with a name. heap_link_pp gets the node, for the functions that take one
================
*/
void *Heap::allocate(char *name_p, HeapNode **heap_link_pp, ulong size)
{
    CHECK_HEAP()

    global_heap_name_p = name_p;
    *heap_link_pp = allocate_move(NULL, size);
    global_heap_name_p = NULL;

    return (*heap_link_pp)->m_address_p;
}

/*
================
Heap::allocate

The same, and the pointer at ref_pp is corrected whenever the block moves
================
*/
void Heap::allocate(char *name_p, void **ref_pp, ulong size)
{
    HeapNode *heap_link_p;

    CHECK_HEAP()

    global_heap_name_p = name_p;
    heap_link_p = allocate_move(NULL, size);
    global_heap_name_p = NULL;
    add_reference_to_heap_node(heap_link_p, ref_pp);
    *ref_pp = heap_link_p->m_address_p;
}

/*
================
Heap::allocate
================
*/
void *Heap::allocate(char *name_p, ulong size)
{
    HeapNode *heap_link_p;    // our name

    CHECK_HEAP()

    global_heap_name_p = name_p;
    heap_link_p = allocate_move(NULL, size);
    global_heap_name_p = NULL;

    return heap_link_p->m_address_p;
}

/*
================
Heap::free_all
================
*/
void Heap::free_all()
{
    CHECK_HEAP()

    while (m_used_head.m_next_p) {
        free(m_used_head.m_next_p->m_address_p);
    }
}

/*
================
Heap::free_all_used_nodes
================
*/
void Heap::free_all_used_nodes()
{
    HeapNode *node_p;

    CHECK_HEAP()

    while ((node_p = m_used_head.m_next_p) != NULL) {
        free_node(node_p);
    }
}

/*
================
Heap::get_free_memory
================
*/
ulong Heap::get_free_memory()
{
    return m_free_head.m_size;
}

/*
================
Heap::send_to_debugger

Puts a report of the heap together line by line: every used block, every free one and the numbers. The release doesn't show it
================
*/
void Heap::send_to_debugger(char *heading)
{
    HeapNode *node_p;
    int count;
    char message[200];
    char type_chars[5] = "VFUH";
    HeapReference *ref_p;
    char ref_string[8];
    HeapReference *ret_node_p;
    int num_used_ref_nodes;
    int num_free_ref_nodes;

    CHECK_HEAP()

    sprintf(message, "**  Heap '%s' - %s", m_description, heading);

    node_p = &m_used_head;
    while (node_p->m_next_p) {
        node_p = node_p->m_next_p;
        sprintf(message, "%c %s", type_chars[node_p->m_type], node_p->m_name);

        count = 18 - strlen(message);
        if (count > 0) {
            while (count--) {
                strcat(message, " ");
            }
        }

        count = 0;
        ref_p = node_p->m_first_reference_p;
        while (ref_p) {
            ref_p = ref_p->m_next_p;
            count++;
        }
        sprintf(ref_string, "%4d", count);

        if (node_p->m_move_fp) {
            strcat(ref_string, "+");
        } else {
            strcat(ref_string, " ");
        }

        if (m_type == HEAP_USER_MEM_TYPE_CPU) {
            sprintf(message + strlen(message), "%s %s %p %6d", node_p->get_test_pointer() == HEAP_MARK ? "   " : "ERR", ref_string,
                    node_p->m_address_p, node_p->m_size);
        } else {
            sprintf(message + strlen(message), "%s %s %p %6d", "   ", ref_string, node_p->m_address_p, node_p->m_size);
        }
    }

    node_p = &m_free_head;
    while (node_p->m_next_p) {
        node_p = node_p->m_next_p;
        sprintf(message, "%c %s", type_chars[node_p->m_type], node_p->m_name);

        message[15] = 0;
        count = 16 - strlen(message);
        while (count--) {
            strcat(message, " ");
        }
        sprintf(message + strlen(message), "%p %6d", node_p->m_address_p, node_p->m_size);
    }

    sprintf(message, "%8d Bytes Used (%5dk)", m_used_head.m_size, m_used_head.m_size >> 10);
    sprintf(message, "%8d Bytes Free (%5dk)", m_free_head.m_size, m_free_head.m_size >> 10);
    sprintf(message, "%8d Used Nodes", m_number_of_used_nodes);
    sprintf(message, "%8d Free Nodes", m_number_of_free_nodes);
    sprintf(message, "%8d Avialable Nodes", m_number_of_list_nodes);

    num_used_ref_nodes = 0;
    num_free_ref_nodes = 0;
    count = m_max_number_of_ref_nodes;
    ret_node_p = m_ref_list_p;
    while (count--) {
        if (!ret_node_p->m_ref_pp) {
            num_free_ref_nodes++;
        } else {
            num_used_ref_nodes++;
        }
        ret_node_p++;
    }

    sprintf(message, "%8d Used Ref Nodes", num_used_ref_nodes);
    sprintf(message, "%8d Free Ref Nodes", num_free_ref_nodes);
    sprintf(message, "%8d Available Ref Nodes", m_max_number_of_ref_nodes);
}

/*
================
Heap::check_integrity

Checks both lists and the marks behind the blocks, and stops the program when something is wrong. A heap that isn't set up is passed over
================
*/
void Heap::check_integrity(char *description_p)
{
    HeapNode *node_p;
    ulong total_used_size;
    ulong total_free_size;
    int total_used_nodes;
    int total_free_nodes;
    char *error_p;

    if (m_type == HEAP_NOT_INITIALISED) {
        return;
    }

    if (m_test_p) {
        if (*m_test_p != this) {
            sprintf(heap_shut_down_string, "%s\nHeader Structure Corrupted.", description_p);
            heap_shut_down(heap_shut_down_string);
        }
    }

    // Warnings that the release doesn't show
    const float used_size = m_used_head.m_size, all_size = m_size;                        // our names
    if (used_size / all_size > 0.9) {
        sprintf(heap_shut_down_string, "%s More Than %d%% Full.", m_description, 90);
    }
    const float used_nodes = m_number_of_used_nodes, all_nodes = m_number_of_list_nodes;    // our names
    if (used_nodes / all_nodes > 0.9) {
        sprintf(heap_shut_down_string, "%s Has Used More Than %d%% Of It's Heap Nodes.", m_description, 90);
    }
    const float used_refs = m_number_of_used_ref_nodes, all_refs = m_max_number_of_ref_nodes;    // our names
    if (used_refs / all_refs > 0.9) {
        sprintf(heap_shut_down_string, "%s Has Used More Than %d%% Of It's Ref Nodes.", m_description, 90);
    }

    total_used_size = 0;
    total_used_nodes = 0;
    if (m_used_head.m_prev_p) {
        sprintf(heap_shut_down_string, "%s\nUsed Head Node Previous Pointer Not Correct.", description_p);
        heap_shut_down(heap_shut_down_string);
    }
    if (m_used_head.m_next_p) {
        if (m_used_head.m_next_p->m_prev_p != &m_used_head) {
            sprintf(heap_shut_down_string, "%s\nUsed Head Node Next Pointer Not Correct.", description_p);
            heap_shut_down(heap_shut_down_string);
        }
    }

    node_p = m_used_head.m_next_p;
    while (node_p) {
        if ((ubyte *) node_p->m_address_p + node_p->m_size >= (ubyte *) m_max_valid_address_p + 1) {
            sprintf(heap_shut_down_string, "%s\nUsed Node '%s': Size > Max Valid Address.", description_p, node_p->m_name);
            heap_shut_down(heap_shut_down_string);
        }

        error_p = test_heap_node_overlap(node_p, description_p);
        if (error_p) {
            heap_shut_down(error_p);
        }

        if (m_type == HEAP_USER_MEM_TYPE_CPU) {
            static ulong poo;    // never read

            poo = node_p->get_test_pointer();
            if (node_p->get_test_pointer() != HEAP_MARK) {
                sprintf(heap_shut_down_string, "%s\nUsed Node '%s' Has Overflowed.", description_p, node_p->m_name);
                heap_shut_down(heap_shut_down_string);
            }
        }

        total_used_size += node_p->m_size;
        total_used_nodes++;

        if (node_p->m_prev_p) {
            if (node_p->m_prev_p->m_next_p != node_p) {
                sprintf(heap_shut_down_string, "%s\nUsed Nodes Previous Pointer Not Correct.", description_p);
                heap_shut_down(heap_shut_down_string);
            }
        }
        if (node_p->m_next_p) {
            if (node_p->m_next_p->m_prev_p != node_p) {
                sprintf(heap_shut_down_string, "%s\nUsed Nodes Next Pointer Not Correct.", description_p);
                heap_shut_down(heap_shut_down_string);
            }
        }

        node_p = node_p->m_next_p;
    }

    if (total_used_nodes != m_number_of_used_nodes) {
        sprintf(heap_shut_down_string, "%s\nUsed Nodes In Header = %d\nUsed Nodes In List   = %d", description_p, m_number_of_used_nodes,
                total_used_nodes);
        heap_shut_down(heap_shut_down_string);
    }
    if (total_used_size != m_used_head.m_size) {
        sprintf(heap_shut_down_string, "%s\nUsed List Head Size   = %d\nTotal Used Node Sizes = %d", description_p, m_used_head.m_size,
                total_used_size);
        heap_shut_down(heap_shut_down_string);
    }

    if (m_free_head.m_prev_p) {
        sprintf(heap_shut_down_string, "%s\nFree Head Node Previous Pointer Not Correct.", description_p);
        heap_shut_down(heap_shut_down_string);
    }
    if (m_free_head.m_next_p) {
        if (m_free_head.m_next_p->m_prev_p != &m_free_head) {
            sprintf(heap_shut_down_string, "%s\nFree Head Node Next Pointer Not Correct.", description_p);
            heap_shut_down(heap_shut_down_string);
        }
    }

    total_free_size = 0;
    total_free_nodes = 0;
    node_p = m_free_head.m_next_p;
    while (node_p) {
        total_free_size += node_p->m_size;
        total_free_nodes++;

        if ((ubyte *) node_p->m_address_p + node_p->m_size > (ubyte *) m_max_valid_address_p + 1) {
            sprintf(heap_shut_down_string, "%s\nFree Node Size > Max Valid Address\nBy %d Bytes.", description_p,
                    ((ubyte *) node_p->m_address_p + node_p->m_size) - ((ubyte *) m_max_valid_address_p + 1));
            heap_shut_down(heap_shut_down_string);
        }

        error_p = test_heap_node_overlap(node_p, description_p);
        if (error_p) {
            heap_shut_down(error_p);
        }

        if (node_p->m_prev_p) {
            if (node_p->m_prev_p->m_next_p != node_p) {
                sprintf(heap_shut_down_string, "%s\nFree Nodes Previous Pointer Not Correct.", description_p);
                heap_shut_down(heap_shut_down_string);
            }
        }
        if (node_p->m_next_p) {
            if (node_p->m_next_p->m_prev_p != node_p) {
                sprintf(heap_shut_down_string, "%s\nFree Nodes Next Pointer Not Correct.", description_p);
                heap_shut_down(heap_shut_down_string);
            }
        }

        node_p = node_p->m_next_p;
    }

    if (total_free_nodes != m_number_of_free_nodes) {
        sprintf(heap_shut_down_string, "%s\nFree Nodes In Header = %d\nFree Nodes In List   = %d", description_p, m_number_of_free_nodes,
                total_free_nodes);
        heap_shut_down(heap_shut_down_string);
    }
    if (total_free_size != m_free_head.m_size) {
        sprintf(heap_shut_down_string, "%s\nFree List Head Size   = %d\nTotal Free Node Sizes = %d", description_p, m_free_head.m_size,
                total_free_size);
        heap_shut_down(heap_shut_down_string);
    }

    if (m_number_of_used_nodes == 0 && m_number_of_free_nodes == 1 && m_free_head.m_next_p
            && m_free_head.m_next_p->m_address_p != m_min_valid_address_p) {
        sprintf(heap_shut_down_string, "%s\nHeap Has 1 Free Node, But It's Address != Minimum Valid Address.", description_p, m_size,
                total_used_size + total_free_size);
        heap_shut_down(heap_shut_down_string);
    }

    if (total_used_size + total_free_size != m_size) {
        sprintf(heap_shut_down_string, "%s\nHeap Size = %d Total Used + Free Node Sizes = %d", description_p, m_size,
                total_used_size + total_free_size);
        heap_shut_down(heap_shut_down_string);
    }
}

/*
================
Heap::test_heap_node_overlap

Would return an error when the block overlaps another one. The release doesn't look
================
*/
char *Heap::test_heap_node_overlap(HeapNode *node_p, char *description_p)
{
    return NULL;
}

/*
================
HeapNode::set_test_pointer

Writes the mark "HMS" behind the block, where the processor can
================
*/
void HeapNode::set_test_pointer(heap_type_e type)
{
    if (type == HEAP_USER_MEM_TYPE_CPU) {
        ubyte *t_p = (ubyte *) m_address_p + m_real_size;

        *t_p++ = 'H';
        *t_p++ = 'M';
        *t_p++ = 'S';
        *t_p = 0;
    }
}

/*
================
HeapNode::get_test_pointer

Reads the mark: HEAP_MARK, unless something has written beyond the end of the block
================
*/
ulong HeapNode::get_test_pointer()
{
    ubyte *t_p;
    ulong id;

    t_p = (ubyte *) m_address_p + m_real_size;

    id = *t_p++;
    id |= *t_p++ << 8;
    id |= *t_p++ << 16;
    id |= *t_p << 24;

    return id;
}

/*
================
HeapNode::set_name
================
*/
void HeapNode::set_name(char *name_p)
{
    strncpy(m_name, name_p, sizeof(m_name) - 1);
    m_name[sizeof(m_name) - 1] = 0;
}
