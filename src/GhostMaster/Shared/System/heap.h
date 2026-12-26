// heap.h -- the heaps of the program, by their numbers
#ifndef HEAP_H
#define HEAP_H

#include "types.h"

inline int HeapManager::get_number_of_heaps()
{
    return m_number_of_heaps;
}

inline Heap *HeapManager::get_heap_number(int number)
{
    return m_heaps_pp[number];
}

#endif
