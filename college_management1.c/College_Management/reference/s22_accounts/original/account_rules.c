#include "account.h"
#include <mysql.h>

/* Connection declared in account_db.c */
extern MYSQL *connection;


/* =================================
   CHECK DUPLICATE STUDENT LINK
   ================================= */

static int student_link_exists(int student_id, int account_id)
{
    char query[300];

    snprintf(query, sizeof(query),
        "SELECT id FROM accounts "
        "WHERE student_id = %d "
        "AND status = 'ACTIVE' "
        "AND id <> %d LIMIT 1",
        student_id, account_id);

    if (mysql_query(connection, query) != 0)
        return -1;

    MYSQL_RES *result = mysql_store_result(connection);

    if (result == NULL)
        return -1;

    int exists = mysql_num_rows(result) > 0;

    mysql_free_result(result);

    return exists;
}


/* =================================
   CHECK DUPLICATE FACULTY LINK
   ================================= */

static int faculty_link_exists(int faculty_id, int account_id)
{
    char query[300];

    snprintf(query, sizeof(query),
        "SELECT id FROM accounts "
        "WHERE faculty_id = %d "
        "AND status = 'ACTIVE' "
        "AND id <> %d LIMIT 1",
        faculty_id, account_id);

    if (mysql_query(connection, query) != 0)
        return -1;

    MYSQL_RES *result = mysql_store_result(connection);

    if (result == NULL)
        return -1;

    int exists = mysql_num_rows(result) > 0;

    mysql_free_result(result);

    return exists;
}


/* =================================
   LINK STUDENT ID
   ================================= */

int account_link_student(int account_id, int student_id)
{
    Account account;
    char query[300];
    int duplicate;

    if (account_id <= 0 || student_id <= 0)
        return ACCOUNT_INVALID_INPUT;

    if (connection == NULL)
        return ACCOUNT_DATABASE_ERROR;

    if (account_db_find_by_id(account_id, &account)
        != ACCOUNT_SUCCESS)
        return ACCOUNT_NOT_FOUND;

    if (account.role != ROLE_STUDENT ||
        account.status != STATUS_ACTIVE)
        return ACCOUNT_INVALID_INPUT;

    duplicate = student_link_exists(student_id, account_id);

    if (duplicate == -1)
        return ACCOUNT_DATABASE_ERROR;

    if (duplicate)
        return ACCOUNT_DUPLICATE;

    snprintf(query, sizeof(query),
        "UPDATE accounts SET student_id = %d, faculty_id = NULL "
        "WHERE id = %d AND role = 'STUDENT' AND status = 'ACTIVE'",
        student_id, account_id);

    if (mysql_query(connection, query) != 0)
        return ACCOUNT_DATABASE_ERROR;

    return ACCOUNT_SUCCESS;
}


/* =================================
   LINK FACULTY ID
   ================================= */

int account_link_faculty(int account_id, int faculty_id)
{
    Account account;
    char query[300];
    int duplicate;

    if (account_id <= 0 || faculty_id <= 0)
        return ACCOUNT_INVALID_INPUT;

    if (connection == NULL)
        return ACCOUNT_DATABASE_ERROR;

    if (account_db_find_by_id(account_id, &account)
        != ACCOUNT_SUCCESS)
        return ACCOUNT_NOT_FOUND;

    if (account.role != ROLE_FACULTY ||
        account.status != STATUS_ACTIVE)
        return ACCOUNT_INVALID_INPUT;

    duplicate = faculty_link_exists(faculty_id, account_id);

    if (duplicate == -1)
        return ACCOUNT_DATABASE_ERROR;

    if (duplicate)
        return ACCOUNT_DUPLICATE;

    snprintf(query, sizeof(query),
        "UPDATE accounts SET faculty_id = %d, student_id = NULL "
        "WHERE id = %d AND role = 'FACULTY' AND status = 'ACTIVE'",
        faculty_id, account_id);

    if (mysql_query(connection, query) != 0)
        return ACCOUNT_DATABASE_ERROR;

    return ACCOUNT_SUCCESS;
}