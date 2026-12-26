// MeshDma.h -- a mesh as the DMA sends it: this head, a DMA tag, and the packets for the vector unit
#ifndef MESHDMA_H
#define MESHDMA_H

#include "types.h"

inline void MeshDma::set_num_unpack(long num_unpacks)
{
    m_num_unpacks = num_unpacks;
}

// The packets stand right behind the object
inline QWdata *MeshDma::get_dma_p()
{
    return (QWdata *) &this[1];
}

#endif
