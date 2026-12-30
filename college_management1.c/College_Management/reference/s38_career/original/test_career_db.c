#include <stdio.h>
#include "career_db.h"

int main(void)
{
    CareerDB db;
    CareerResult result;

    result = career_db_connect(
        &db,
        "localhost",
        "root",
        "REPLACE_WITH_ENV_PASSWORD",
        "s38_career_db",
        3306
    );

    if (result != CAREER_SUCCESS) {
        printf("Database connection failed!\n");
        return 1;
    }

    result = career_db_log_round(
        &db,
        1,
        "TECHNICAL",
        1,
        "PASSED",
        20
    );

    if (result == CAREER_SUCCESS)
        printf("Interview round logged successfully!\n");
    else
        printf("Round logging failed! Error code: %d\n", result);

    career_db_disconnect(&db);

    return result == CAREER_SUCCESS ? 0 : 1;
}