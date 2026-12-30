
#include "bus.h"

void bus_seat_report(MYSQL *db)
{
    MYSQL_RES *result;
    MYSQL_ROW row;

    const char *sql =
        "SELECT t.id, t.vehicle, t.capacity, "
        "COUNT(p.id), t.capacity - COUNT(p.id) "
        "FROM trips t "
        "LEFT JOIN passes p "
        "ON t.id = p.trip_id "
        "AND p.status = 'CONFIRMED' "
        "GROUP BY t.id, t.vehicle, t.capacity";

    if (mysql_query(db, sql) != 0)
    {
        printf("Error: %s\n", mysql_error(db));
        return;
    }

    result = mysql_store_result(db);

    if (result == NULL)
        return;

    printf("\n--- SEAT USAGE REPORT ---\n");

    printf("%-8s %-20s %-10s %-10s %-10s\n",
           "Trip ID", "Vehicle", "Capacity",
           "Booked", "Available");

    while ((row = mysql_fetch_row(result)) != NULL)
    {
        printf("%-8s %-20s %-10s %-10s %-10s\n",
               row[0], row[1], row[2],
               row[3], row[4]);
    }

    mysql_free_result(result);
}
