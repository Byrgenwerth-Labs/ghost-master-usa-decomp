// Array.h -- a table that grows when something is added. Its items lie behind one another, so a pointer to one is only good until the next Add() or Resize()
#ifndef ARRAY_H
#define ARRAY_H

#include "types.h"
#include "File.h"

template <class T> Array<T>::Array()
{
    m_NoItems = 0;
    m_NoAllocated = 0;
    m_AllocationSize = 1;
    m_Item = NULL;
}

template <class T> Array<T>::~Array()
{
    RemoveAll();
}

template <class T> Array<T> &Array<T>::operator=(const Array<T> &rCopy)
{
    if (&rCopy != this) {
        if (m_NoAllocated < rCopy.m_NoAllocated) {
            RemoveAll();
            m_NoAllocated = rCopy.m_NoAllocated;
            m_AllocationSize = rCopy.m_AllocationSize;
            m_Item = new T[m_NoAllocated];
        }
        m_NoItems = rCopy.m_NoItems;
        for (int i = 0; i < m_NoItems; i++) {
            m_Item[i] = rCopy.m_Item[i];
        }
    }
    return *this;
}

template <class T> int Array<T>::No() const
{
    return m_NoItems;
}

template <class T> T &Array<T>::operator[](int Element)
{
    return m_Item[Element];
}

// Forgets the items, but keeps the memory
template <class T> void Array<T>::Reset()
{
    m_NoItems = 0;
}

template <class T> void Array<T>::RemoveAll()
{
    if (m_Item) {
        m_NoAllocated = 0;
        delete [] m_Item;
        m_Item = NULL;
    }
    Reset();
}

// Sets the number of items. New ones have the values of their constructor
template <class T> void Array<T>::Resize(int NoItems)
{
    if (NoItems > m_NoAllocated) {
        if (m_AllocationSize == 1) {
            m_NoAllocated = NoItems;
        } else {
            do {
                m_NoAllocated += m_AllocationSize;
            } while (m_NoAllocated <= NoItems);
        }

        if (m_NoAllocated > 0) {
            T *NewArray = new T[m_NoAllocated];

            if (m_Item) {
                for (int i = 0; i < m_NoItems; i++) {
                    NewArray[i] = m_Item[i];
                }
                delete [] m_Item;
            }
            m_Item = NewArray;
        } else {
            if (m_Item) {
                delete [] m_Item;
            }
            m_Item = NULL;
        }
    }
    m_NoItems = NoItems;
}

// Returns the number of the new item
template <class T> ulong Array<T>::Add(const T &Instance)
{
    if (m_NoItems >= m_NoAllocated) {
        T *NewArray;

        m_NoAllocated += m_AllocationSize;
        NewArray = new T[m_NoAllocated];
        for (int i = 0; i < m_NoItems; i++) {
            NewArray[i] = m_Item[i];
        }
        if (m_Item) {
            delete [] m_Item;
        }
        m_Item = NewArray;
    }
    m_Item[m_NoItems] = Instance;
    return m_NoItems++;
}

// Reads what SaveBlock() has written: the number of items, and all of them in one piece. Leaves room for some more
template <class T> void Array<T>::LoadBlock(File &TheFile, int ExtraItemsToAllocate)
{
    int NoItems;

    RemoveAll();
    NoItems = TheFile.ReadInt();
    Resize(NoItems + ExtraItemsToAllocate);
    Resize(NoItems);
    if (NoItems > 0) {
        TheFile.ReadBytes((ubyte *) m_Item, NoItems * sizeof(T));
    }
}

template <class T> void Array<T>::SaveBlock(File &TheFile) const
{
    TheFile.WriteInt(No());
    if (No() > 0) {
        TheFile.WriteBytes((ubyte *) m_Item, No() * sizeof(T));
    }
}

#endif
