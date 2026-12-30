
#include "bus.h"

MYSQL *bus_connect(void)
{
    MYSQL *db = mysql_init(NULL);

    const char *user = getenv("BUS_DB_USER");
    const char *password = getenv("BUS_DB_PASSWORD");

    if (db == NULL)
    {
        printf("MySQL initialization failed.\n");
        return NULL;
    }

    if (user == NULL || password == NULL)
    {
        printf("Set database environment variables.\n");
        mysql_close(db);
        return NULL;
    }

    if (mysql_real_connect(
            db,
            "localhost",
            user,
            password,
            "college_lab",
            3306,
            NULL,
            0) == NULL)
    {
        printf("Connection failed: %s\n",
               mysql_error(db));

        mysql_close(db);
        return NULL;
    }

    printf("Connected to MySQL successfully!\n");

    return db;
}

void bus_disconnect(MYSQL *db)
{
    if (db != NULL)
    {
        mysql_close(db);
    }
}
