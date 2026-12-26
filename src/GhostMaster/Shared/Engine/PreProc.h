// PreProc.h -- replaces the names that a script defines
#ifndef PREPROC_H
#define PREPROC_H

#include "types.h"
#include "Parse.h"

inline lbool PreprocFile::output_overfloat()
{
    return m_current_output_buffer_size >= m_max_output_buffer_size;
}

inline DefineSymbol::DefineSymbol()
{
    m_flags = 0;
}

#endif
