// vif1.h -- packets for the vector unit 1 and, through it, the graphics synthesizer
#ifndef VIF1_H
#define VIF1_H

#include "types.h"

inline Vif1_packet::Vif1_packet()
{
    m_qword_size = 0;
    m_last_completed_qwc = 0;
}

// Each of the next three writes one word behind the last one. This one returns its place
inline ulong *Vif1_packet::add_data(unsigned int data)
{
    *m_current_address_p++ = data;
    return m_current_address_p - 1;
}

inline void Vif1_packet::add_float_data(float data)
{
    *(float *) m_current_address_p++ = data;
}

inline void Vif1_packet::add_nop()
{
    *m_current_address_p++ = 0;
}

inline ulong *Vif1_packet::get_current_address()
{
    return m_current_address_p;
}

inline ulong *Vif1_packet::get_base_address()
{
    return m_base_address_p;
}

// MSKPATH3: bit 15 keeps the texture packets of the third path waiting
inline ulong *Vif1_packet::enable_path3_transfer()
{
    return add_data(0x06000000);
}

inline ulong *Vif1_packet::disable_path3_transfer()
{
    return add_data(0x06008000);
}

inline long Vif1_packet::get_last_completed_qwc()
{
    return m_last_completed_qwc;
}

inline long Vif1_packet::get_max_qwc()
{
    return m_qword_size;
}

inline ulong Vif1_packet::get_size_in_bytes()
{
    return (ulong) get_current_address() - (ulong) get_base_address();
}

// Begins numbers for the vector unit's memory. type is the VIF's command for them, 0x6C for four words each; qwc says how many
inline ulong *Vif1_packet::add_unpack(int type, int qwc, bool is_unsigned)
{
    ulong *unpack_p = add_data((type << 24) | (qwc << 16) | (is_unsigned ? 0x4000 : 0) | m_vu_unpack_address);

    m_vu_unpack_address += qwc;
    return unpack_p;
}

inline void Vif1_packet::add_nop(int num_nops)
{
    int i;

    for (i = 0; i < num_nops; i++) {
        add_nop();
    }
}

inline void Vif1_packet::reset_unpack(int address)
{
    m_vu_unpack_address = address;
}

// The same as add_unpack for a command that has its place already: how many numbers follow is only known after them
inline void Vif1_packet::set_unpack(ulong *ee_p, int type, int qwc, bool is_unsigned)
{
    *ee_p = m_vu_unpack_address | (is_unsigned ? 0x4000 : 0) | (qwc << 16) | (type << 24);
}

#endif
