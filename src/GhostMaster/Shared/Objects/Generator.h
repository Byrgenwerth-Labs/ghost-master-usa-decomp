// Generator.h -- a pod that opens and spits out creatures, wave after wave
#ifndef GENERATOR_H
#define GENERATOR_H

#include "types.h"
#include "Body.h"
#include "List.h"

inline Generator::Generator() { m_gen_state = GEN_STATE_INIT; m_data.list_pp = NULL; }

#endif
