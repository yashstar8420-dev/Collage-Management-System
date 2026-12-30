
#include "bus.h"

int bus_valid_capacity(int capacity)
{
    if (capacity <= 0)
    {
        return BUS_INVALID;
    }

    return BUS_SUCCESS;
}
