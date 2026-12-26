// FxScript.h -- scripts of effects: a small language, compiled into numbers and carried out step by step
#ifndef FXSCRIPT_H
#define FXSCRIPT_H

#include "types.h"
#include "Object.h"
#include "Vector.h"
#include "Matrix.h"
#include "ResourceMgr.h"
#include "Parse.h"

inline int FxScript::get_child_handle(int index)
{
    return m_child_handles[index];
}

inline ulong FxScript::get_int()
{
    return *m_pc++;
}

inline float FxScript::get_float()
{
    return *(float *) m_pc++;
}

inline Vec4 &FxScript::get_vec4()
{
    m_pc += 4;
    return *(Vec4 *) (m_pc - 4);
}

inline fxscript_keyword_e FxScript::get_next_instruction()
{
    return (fxscript_keyword_e) *m_pc++;
}

inline Vec4 &FxScript::get_current_offset()
{
    return m_current_offset;
}

// The delay is given in seconds and kept in frames
inline void FxScript::set_delay(float delay)
{
    m_delay = delay * 60.0f;
}

// ---------------------------------------------------------------- FxScriptFile: writes the compiled script

inline void FxScriptFile::write(ulong var)
{
    *m_current_address_p++ = var;
}

inline void FxScriptFile::write(int var)
{
    write((ulong) var);
}

// A float is written with its bits as they are
inline void FxScriptFile::write(float var)
{
    ulong v = *(ulong *) &var;

    write(v);
}

// How many numbers have been written so far
inline ulong FxScriptFile::get_pc_offset()
{
    return m_current_address_p - m_base_address_p;
}

// ---------------------------------------------------------------- FxScriptObjFile: a compiled script

inline int FxScriptObjFile::get_num_resources()
{
    return m_num_resources;
}

inline ulong *FxScriptObjFile::get_base_pc()
{
    return m_base_pc_p;
}

inline char *FxScriptObjFile::get_resource_name(int index)
{
    return m_resource_filenames[index];
}

#endif
