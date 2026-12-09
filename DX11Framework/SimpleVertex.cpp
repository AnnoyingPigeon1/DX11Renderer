#include "SimpleVertex.h"

bool SimpleVertex::operator<(const SimpleVertex other) const
{
    return memcmp((void*)this, (void*)&other, sizeof(SimpleVertex)) > 0;
}
