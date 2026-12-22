#ifndef AM64X_SOES_UTYPES_H
#define AM64X_SOES_UTYPES_H

#include <stdint.h>

typedef struct
{
    uint32_t BUTTON;
    uint32_t LED;
} _Objects;

extern _Objects Obj;

#endif
