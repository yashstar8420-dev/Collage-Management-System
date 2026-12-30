#include "account.h"
#include <mysql.h>

extern MYSQL *connection;

/* =================================
   REPORT 1: USERS PER ROLE
   ================================= */

int account_report_users_per_role(void)
{
    MYSQL_RES *result;
    MYSQL_ROW row;

    if (connection == NULL)
        return ACCOUNT_DATABASE_ERROR;

    if (mysql_query(connection,
        "SELECT role, COUNT(*) AS total "
        "FROM accounts GROUP BY role") != 0)
        return ACCOUNT_DATABASE_ERROR;

    result = mysql_store_result(connection);

    if (result == NULL)
        return ACCOUNT_DATABASE_ERROR;

    printf("\n========== USERS PER ROLE ==========\n");
    printf("%-20s %s\n", "ROLE", "TOTAL USERS");

    while ((row = mysql_fetch_row(result)) != NULL)
    {
        printf("%-20s %s\n", row[0], row[1]);
    }

    mysql_free_result(result);

    return ACCOUNT_SUCCESS;
}


/* =================================
   REPORT 2: DENIALS BY SCREEN
   ================================= */

int account_report_denials_by_screen(void)
{
    MYSQL_RES *result;
    MYSQL_ROW row;

    if (connection == NULL)
        return ACCOUNT_DATABASE_ERROR;

    if (mysql_query(connection,
        "SELECT module_no, COUNT(*) AS total "
        "FROM access_log "
        "WHERE outcome LIKE 'DENIED%' "
        "GROUP BY module_no ORDER BY module_no") != 0)
        return ACCOUNT_DATABASE_ERROR;

    result = mysql_store_result(connection);

    if (result == NULL)
        return ACCOUNT_DATABASE_ERROR;

    printf("\n========== DENIALS BY SCREEN ==========\n");
    printf("%-20s %s\n", "MODULE NUMBER", "DENIALS");

    while ((row = mysql_fetch_row(result)) != NULL)
    {
        printf("%-20s %s\n", row[0], row[1]);
    }

    mysql_free_result(result);

    return ACCOUNT_SUCCESS;
}


/* =================================
   REPORT 3: INACTIVE ACCOUNTS
   ================================= */

int account_report_inactive_accounts(void)
{
    MYSQL_RES *result;
    MYSQL_ROW row;

    if (connection == NULL)
        return ACCOUNT_DATABASE_ERROR;

    if (mysql_query(connection,
        "SELECT id, alias, role, status "
        "FROM accounts "
        "WHERE status <> 'ACTIVE' "
        "ORDER BY id") != 0)
        return ACCOUNT_DATABASE_ERROR;

    result = mysql_store_result(connection);

    if (result == NULL)
        return ACCOUNT_DATABASE_ERROR;

   printf("\n============= INACTIVE ACCOUNTS =============\n\n");

printf("%-6s %-22s %-12s %-12s\n",
       "ID", "ALIAS", "ROLE", "STATUS");

printf("-------------------------------------------------------\n");

while ((row = mysql_fetch_row(result)) != NULL)
{
    printf("%-6s %-22s %-12s %-12s\n",
           row[0],
           row[1],
           row[2],
           row[3]);
}

printf("-------------------------------------------------------\n");
    while ((row = mysql_fetch_row(result)) != NULL)
    {
        printf("%-10s %-25s %-15s %-15s\n",
               row[0], row[1], row[2], row[3]);
    }

    mysql_free_result(result);

    return ACCOUNT_SUCCESS;
}