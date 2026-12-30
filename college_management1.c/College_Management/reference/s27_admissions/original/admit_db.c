
#include "admit.h"
MYSQL *conn = NULL;
int connectDB(void)
{
    conn = mysql_init(NULL);

    if (conn == NULL)
    {
        printf("MySQL initialization failed.\n");
        return 0;
    }

    if (mysql_real_connect(
            conn,
            "localhost",
            "root",
            "REPLACE_WITH_ENV_PASSWORD",
            "s27_admit_db",
            3307,
            NULL,
            0) == NULL)
    {
        printf("Database connection failed: %s\n",
               mysql_error(conn));

        mysql_close(conn);
        conn = NULL;

        return 0;
    }

    printf("Admissions database connected successfully!\n");

    return 1;
}

void closeDB(void)
{
    if (conn != NULL)
    {
        mysql_close(conn);
        conn = NULL;

        printf("Database connection closed.\n");
    }
}
