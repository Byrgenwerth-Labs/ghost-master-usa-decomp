// List.h -- a doubly linked list of values. m_Head and m_Tail are elements without a value of their own: the first real one is m_Head.Next
#ifndef LIST_H
#define LIST_H

#include "types.h"

// ---------------------------------------------------------------- an element

template <class T> inline List<T>::Element::Element()
{
    m_priority = 0;
}

template <class T> inline List<T>::Element::Element(Element *NextItem, Element *PrevItem)
{
    Next = NextItem;
    Prev = PrevItem;
}

template <class T> inline List<T>::Element::Element(const T &TheItem, Element *NextItem, Element *PrevItem)
{
    Item = TheItem;
    Next = NextItem;
    Prev = PrevItem;
}

template <class T> inline List<T>::Element::~Element()
{
}

// Takes the element out of its list and deletes it. Returns its value
template <class T> inline T List<T>::Element::Remove()
{
    T TheItem = Item;

    Prev->Next = Next;
    Next->Prev = Prev;
    delete this;
    return TheItem;
}

template <class T> inline List<T>::Element *List<T>::Element::InsertNext(const T &Item, int priority)
{
    Element *New = new Element(Item, Next, this);

    New->m_priority = priority;
    Next->Prev = New;
    Next = New;
    return New;
}

template <class T> inline List<T>::Element *List<T>::Element::InsertPrev(const T &Item, int priority)
{
    Element *New = new Element(Item, this, Prev);

    New->m_priority = priority;
    Prev->Next = New;
    Prev = New;
    return New;
}

// An element behind this one, whose value isn't set yet
template <class T> inline T *List<T>::Element::NewNext()
{
    Element *New = new Element(Next, this);

    Next->Prev = New;
    Next = New;
    return &New->Item;
}

// ---------------------------------------------------------------- the list

template <class T> inline List<T>::Element *List<T>::Head() const
{
    return m_Head.Next;
}

template <class T> inline List<T>::Element *List<T>::Tail() const
{
    return m_Tail.Prev;
}

template <class T> inline bool List<T>::IsEnd(const Element *El) const
{
    return El == &m_Tail;
}

template <class T> inline List<T>::Element *List<T>::AddToHead(const T &Item)
{
    return m_Head.InsertNext(Item, 0);
}

template <class T> inline List<T>::Element *List<T>::AddToTail(const T &Item)
{
    return m_Tail.InsertPrev(Item, 0);
}

// The lowest priority comes first; among equals the one that was added first
template <class T> inline List<T>::Element *List<T>::AddSorted(const T &Item, int priority)
{
    Element *current_p;

    if (IsEmpty()) {
        return m_Head.InsertNext(Item, priority);
    }

    current_p = Head();
    while (!IsEnd(current_p)) {
        if (priority < current_p->m_priority) {
            return current_p->InsertPrev(Item, priority);
        }
        current_p = current_p->Next;
    }
    return m_Tail.InsertPrev(Item, priority);
}

template <class T> List<T>::List()
{
    m_Head.Next = &m_Tail;
    m_Head.Prev = NULL;
    m_Tail.Next = NULL;
    m_Tail.Prev = &m_Head;
}

template <class T> List<T>::~List()
{
    Reset();
}

template <class T> int List<T>::No() const
{
    int No = 0;
    Element *Current = Head();

    while (!IsEnd(Current)) {
        Current = Current->Next;
        No++;
    }
    return No;
}

template <class T> bool List<T>::IsEmpty() const
{
    return IsEnd(Head());
}

// Deletes every element, but not what the values point to
template <class T> void List<T>::Reset()
{
    Element *Current = Head();

    while (!IsEnd(Current)) {
        Element *DeleteMe = Current;
        Current = Current->Next;
        delete DeleteMe;
    }
    m_Head.Next = &m_Tail;
    m_Head.Prev = NULL;
    m_Tail.Next = NULL;
    m_Tail.Prev = &m_Head;
}

// Makes room for a value at the head of the list and returns it. The caller sets it
template <class T> T *List<T>::New()
{
    return m_Head.NewNext();
}

template <class T> T List<T>::RemoveHead()
{
    T Return = Head()->Item;

    Head()->Remove();
    return Return;
}

template <class T> inline T List<T>::RemoveTail()
{
    T Return = Tail()->Item;

    Tail()->Remove();
    return Return;
}

// Removes the first element with this value. false when there is none
template <class T> bool List<T>::RemoveItem(const T &Item) const
{
    Element *Current = Head();

    while (!IsEnd(Current)) {
        if (Current->Item == Item) {
            Current->Remove();
            return true;
        }
        Current = Current->Next;
    }
    return false;
}

#endif
