// MeshDma.h -- examples for tools/rules.c: functions that are nothing but a cast. The class has the first one, though no code of it was left; the second one is made up
#ifndef MESHDMA_H
#define MESHDMA_H

#include "types.h"

inline QWdata *MeshDma::get_dma_p()
{
    return (QWdata *) &this[1];    //! R19
}

// our name
inline QWdata *packets_of(MeshDma *mesh_p)    //! R7
{
    return (QWdata *) &mesh_p[1];    //! R17 match
}

#endif
