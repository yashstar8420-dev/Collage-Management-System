
#include "bus.h"

int main(void)
{
    MYSQL *db = bus_connect();

    if (db == NULL)
    {
        return 1;
    }

    bus_show(db);

    bus_disconnect(db);

    return 0;
}
