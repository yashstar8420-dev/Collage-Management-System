#include "account.h"
#include <mysql.h>
#include <stdbool.h>
#include <limits.h>

/* =================================
   DATABASE CONNECTION
   ================================= */

MYSQL *connection = NULL;

int account_db_connect(void)
{
    if (connection != NULL)
        return ACCOUNT_SUCCESS;

    connection = mysql_init(NULL);

    if (connection == NULL)
    {
        printf("MySQL initialization failed.\n");
        return ACCOUNT_DATABASE_ERROR;
    }

    if (mysql_real_connect(
            connection,
            "localhost",
            "root",
            "REPLACE_WITH_ENV_PASSWORD",
            "college_lab",
            3306,
            NULL,
            0) == NULL)
    {
        fprintf(stderr, "Database connection failed: %s\n",
                mysql_error(connection));

        mysql_close(connection);
        connection = NULL;

        return ACCOUNT_DATABASE_ERROR;
    }

    printf("Connected to college_lab successfully!\n");
    return ACCOUNT_SUCCESS;
}

/* =================================
   DATABASE DISCONNECTION
   ================================= */

void account_db_disconnect(void)
{
    if (connection != NULL)
    {
        mysql_close(connection);
        connection = NULL;
        printf("Database disconnected.\n");
    }
}

/* =================================
   SEARCH ACCOUNT BY ALIAS
   ================================= */

int account_db_find_by_alias(
    const char *alias,
    Account *result)
{
    MYSQL_STMT *stmt;
    MYSQL_BIND param[1], output[6];

    int id = 0;
    int student_id = 0;
    int faculty_id = 0;

    char role[20] = {0};
    char status[20] = {0};

    unsigned long alias_length;
    unsigned long role_length = 0;
    unsigned long status_length = 0;

    bool student_null = false;
    bool faculty_null = false;

    if (connection == NULL || alias == NULL || result == NULL)
        return ACCOUNT_INVALID_INPUT;

    stmt = mysql_stmt_init(connection);

    if (stmt == NULL)
        return ACCOUNT_DATABASE_ERROR;

    const char *query =
        "SELECT id, alias, student_id, faculty_id, role, status "
        "FROM accounts WHERE alias = ?";

    if (mysql_stmt_prepare(stmt, query,
                           (unsigned long)strlen(query)) != 0)
        goto db_error;

    memset(param, 0, sizeof(param));

    alias_length = (unsigned long)strlen(alias);

    param[0].buffer_type = MYSQL_TYPE_STRING;
    param[0].buffer = (void *)alias;
    param[0].buffer_length = alias_length;
    param[0].length = &alias_length;

    if (mysql_stmt_bind_param(stmt, param) != 0 ||
        mysql_stmt_execute(stmt) != 0 ||
        mysql_stmt_store_result(stmt) != 0)
        goto db_error;

    if (mysql_stmt_num_rows(stmt) == 0)
    {
        mysql_stmt_close(stmt);
        return ACCOUNT_NOT_FOUND;
    }

    memset(output, 0, sizeof(output));

    output[0].buffer_type = MYSQL_TYPE_LONG;
    output[0].buffer = &id;

    output[1].buffer_type = MYSQL_TYPE_STRING;
    output[1].buffer = result->alias;
    output[1].buffer_length = sizeof(result->alias);

    output[2].buffer_type = MYSQL_TYPE_LONG;
    output[2].buffer = &student_id;
    output[2].is_null = &student_null;

    output[3].buffer_type = MYSQL_TYPE_LONG;
    output[3].buffer = &faculty_id;
    output[3].is_null = &faculty_null;

    output[4].buffer_type = MYSQL_TYPE_STRING;
    output[4].buffer = role;
    output[4].buffer_length = sizeof(role);
    output[4].length = &role_length;

    output[5].buffer_type = MYSQL_TYPE_STRING;
    output[5].buffer = status;
    output[5].buffer_length = sizeof(status);
    output[5].length = &status_length;

    if (mysql_stmt_bind_result(stmt, output) != 0)
        goto db_error;

    int fetch_result = mysql_stmt_fetch(stmt);

    if (fetch_result != 0 &&
        fetch_result != MYSQL_DATA_TRUNCATED)
        goto db_error;

    role[sizeof(role) - 1] = '\0';
    status[sizeof(status) - 1] = '\0';
    result->alias[MAX_ALIAS - 1] = '\0';

    result->id = id;
    result->student_id = student_null ? 0 : student_id;
    result->faculty_id = faculty_null ? 0 : faculty_id;

    if (strcmp(role, "STUDENT") == 0)
        result->role = ROLE_STUDENT;
    else if (strcmp(role, "FACULTY") == 0)
        result->role = ROLE_FACULTY;
    else if (strcmp(role, "ADMIN") == 0)
        result->role = ROLE_ADMIN;
    else
        goto db_error;

    if (strcmp(status, "ACTIVE") == 0)
        result->status = STATUS_ACTIVE;
    else if (strcmp(status, "SUSPENDED") == 0)
        result->status = STATUS_SUSPENDED;
    else if (strcmp(status, "INACTIVE") == 0)
        result->status = STATUS_INACTIVE;
    else
        goto db_error;

    mysql_stmt_close(stmt);
    return ACCOUNT_SUCCESS;

db_error:
    fprintf(stderr, "Find account by alias error: %s\n",
            mysql_stmt_error(stmt));
    mysql_stmt_close(stmt);
    return ACCOUNT_DATABASE_ERROR;
}

/* =================================
   SEARCH ACCOUNT BY ID
   ================================= */

int account_db_find_by_id(int account_id, Account *result)
{
    MYSQL_STMT *stmt;
    MYSQL_BIND param[1], output[6];

    int id = 0;
    int student_id = 0;
    int faculty_id = 0;

    char alias[MAX_ALIAS] = {0};
    char role[20] = {0};
    char status[20] = {0};

    bool student_null = false;
    bool faculty_null = false;

    if (connection == NULL || account_id <= 0 || result == NULL)
        return ACCOUNT_INVALID_INPUT;

    stmt = mysql_stmt_init(connection);

    if (stmt == NULL)
        return ACCOUNT_DATABASE_ERROR;

    const char *query =
        "SELECT id, alias, student_id, faculty_id, role, status "
        "FROM accounts WHERE id = ?";

    if (mysql_stmt_prepare(stmt, query,
                           (unsigned long)strlen(query)) != 0)
        goto db_error;

    memset(param, 0, sizeof(param));

    param[0].buffer_type = MYSQL_TYPE_LONG;
    param[0].buffer = &account_id;

    if (mysql_stmt_bind_param(stmt, param) != 0 ||
        mysql_stmt_execute(stmt) != 0)
        goto db_error;

    memset(output, 0, sizeof(output));

    output[0].buffer_type = MYSQL_TYPE_LONG;
    output[0].buffer = &id;

    output[1].buffer_type = MYSQL_TYPE_STRING;
    output[1].buffer = alias;
    output[1].buffer_length = sizeof(alias);

    output[2].buffer_type = MYSQL_TYPE_LONG;
    output[2].buffer = &student_id;
    output[2].is_null = &student_null;

    output[3].buffer_type = MYSQL_TYPE_LONG;
    output[3].buffer = &faculty_id;
    output[3].is_null = &faculty_null;

    output[4].buffer_type = MYSQL_TYPE_STRING;
    output[4].buffer = role;
    output[4].buffer_length = sizeof(role);

    output[5].buffer_type = MYSQL_TYPE_STRING;
    output[5].buffer = status;
    output[5].buffer_length = sizeof(status);

    if (mysql_stmt_bind_result(stmt, output) != 0 ||
        mysql_stmt_store_result(stmt) != 0)
        goto db_error;

    int fetch_result = mysql_stmt_fetch(stmt);

    if (fetch_result == MYSQL_NO_DATA)
    {
        mysql_stmt_close(stmt);
        return ACCOUNT_NOT_FOUND;
    }

    if (fetch_result != 0 &&
        fetch_result != MYSQL_DATA_TRUNCATED)
        goto db_error;

    alias[MAX_ALIAS - 1] = '\0';
    role[sizeof(role) - 1] = '\0';
    status[sizeof(status) - 1] = '\0';

    result->id = id;
    strcpy(result->alias, alias);

    result->student_id = student_null ? 0 : student_id;
    result->faculty_id = faculty_null ? 0 : faculty_id;

    if (strcmp(role, "STUDENT") == 0)
        result->role = ROLE_STUDENT;
    else if (strcmp(role, "FACULTY") == 0)
        result->role = ROLE_FACULTY;
    else if (strcmp(role, "ADMIN") == 0)
        result->role = ROLE_ADMIN;
    else
        goto db_error;

    if (strcmp(status, "ACTIVE") == 0)
        result->status = STATUS_ACTIVE;
    else if (strcmp(status, "SUSPENDED") == 0)
        result->status = STATUS_SUSPENDED;
    else if (strcmp(status, "INACTIVE") == 0)
        result->status = STATUS_INACTIVE;
    else
        goto db_error;

    mysql_stmt_close(stmt);
    return ACCOUNT_SUCCESS;

db_error:
    fprintf(stderr, "Find account by ID error: %s\n",
            mysql_stmt_error(stmt));
    mysql_stmt_close(stmt);
    return ACCOUNT_DATABASE_ERROR;
}

/* =================================
   UPDATE ACCOUNT STATUS
   ================================= */

int account_db_update_status(
    int account_id,
    AccountStatus new_status)
{
    MYSQL_STMT *stmt;
    MYSQL_BIND bind[2];

    const char *status;

    if (connection == NULL || account_id <= 0)
        return ACCOUNT_INVALID_INPUT;

    switch (new_status)
    {
        case STATUS_ACTIVE:
            status = "ACTIVE";
            break;
        case STATUS_SUSPENDED:
            status = "SUSPENDED";
            break;
        case STATUS_INACTIVE:
            status = "INACTIVE";
            break;
        default:
            return ACCOUNT_INVALID_INPUT;
    }

    stmt = mysql_stmt_init(connection);

    if (stmt == NULL)
        return ACCOUNT_DATABASE_ERROR;

    const char *query =
        "UPDATE accounts SET status = ? WHERE id = ?";

    if (mysql_stmt_prepare(stmt, query,
                           (unsigned long)strlen(query)) != 0)
        goto db_error;

    memset(bind, 0, sizeof(bind));

    bind[0].buffer_type = MYSQL_TYPE_STRING;
    bind[0].buffer = (void *)status;
    bind[0].buffer_length = (unsigned long)strlen(status);

    bind[1].buffer_type = MYSQL_TYPE_LONG;
    bind[1].buffer = &account_id;

    if (mysql_stmt_bind_param(stmt, bind) != 0 ||
        mysql_stmt_execute(stmt) != 0)
        goto db_error;

    if (mysql_stmt_affected_rows(stmt) == 0)
    {
        mysql_stmt_close(stmt);
        return ACCOUNT_NOT_FOUND;
    }

    mysql_stmt_close(stmt);
    return ACCOUNT_SUCCESS;

db_error:
    fprintf(stderr, "Update status error: %s\n",
            mysql_stmt_error(stmt));
    mysql_stmt_close(stmt);
    return ACCOUNT_DATABASE_ERROR;
}

/* =================================
   UPDATE ACCOUNT ROLE
   ================================= */

int account_db_update_role(
    int account_id,
    AccountRole new_role)
{
    MYSQL_STMT *stmt;
    MYSQL_BIND bind[2];

    const char *role;

    if (connection == NULL || account_id <= 0)
        return ACCOUNT_INVALID_INPUT;

    switch (new_role)
    {
        case ROLE_STUDENT:
            role = "STUDENT";
            break;
        case ROLE_FACULTY:
            role = "FACULTY";
            break;
        case ROLE_ADMIN:
            role = "ADMIN";
            break;
        default:
            return ACCOUNT_INVALID_INPUT;
    }

    stmt = mysql_stmt_init(connection);

    if (stmt == NULL)
        return ACCOUNT_DATABASE_ERROR;

    const char *query =
        "UPDATE accounts SET role = ? WHERE id = ?";

    if (mysql_stmt_prepare(stmt, query,
                           (unsigned long)strlen(query)) != 0)
        goto db_error;

    memset(bind, 0, sizeof(bind));

    bind[0].buffer_type = MYSQL_TYPE_STRING;
    bind[0].buffer = (void *)role;
    bind[0].buffer_length = (unsigned long)strlen(role);

    bind[1].buffer_type = MYSQL_TYPE_LONG;
    bind[1].buffer = &account_id;

    if (mysql_stmt_bind_param(stmt, bind) != 0 ||
        mysql_stmt_execute(stmt) != 0)
        goto db_error;

    if (mysql_stmt_affected_rows(stmt) == 0)
    {
        mysql_stmt_close(stmt);
        return ACCOUNT_NOT_FOUND;
    }

    mysql_stmt_close(stmt);
    return ACCOUNT_SUCCESS;

db_error:
    fprintf(stderr, "Update role error: %s\n",
            mysql_stmt_error(stmt));
    mysql_stmt_close(stmt);
    return ACCOUNT_DATABASE_ERROR;
}

/* =================================
   COUNT ACTIVE ADMINISTRATORS
   ================================= */

int account_db_count_active_admins(int *count)
{
    MYSQL_RES *result;
    MYSQL_ROW row;

    if (connection == NULL || count == NULL)
        return ACCOUNT_DATABASE_ERROR;

    const char *query =
        "SELECT COUNT(*) FROM accounts "
        "WHERE role = 'ADMIN' AND status = 'ACTIVE'";

    if (mysql_query(connection, query) != 0)
    {
        fprintf(stderr, "Admin count error: %s\n",
                mysql_error(connection));
        return ACCOUNT_DATABASE_ERROR;
    }

    result = mysql_store_result(connection);

    if (result == NULL)
        return ACCOUNT_DATABASE_ERROR;

    row = mysql_fetch_row(result);

    if (row == NULL)
    {
        mysql_free_result(result);
        return ACCOUNT_DATABASE_ERROR;
    }

    *count = atoi(row[0]);

    mysql_free_result(result);
    return ACCOUNT_SUCCESS;
}

/* =================================
   RECORD ACCOUNT ACTIVITY
   ================================= */

int account_log_action(
    int account_id,
    int module_no,
    const char *action,
    const char *outcome)
{
    MYSQL_STMT *stmt;
    MYSQL_BIND bind[4];

    unsigned long action_length;
    unsigned long outcome_length;

    if (connection == NULL ||
        account_id <= 0 ||
        module_no < 0 ||
        action == NULL ||
        outcome == NULL)
        return ACCOUNT_INVALID_INPUT;

    action_length = (unsigned long)strlen(action);
    outcome_length = (unsigned long)strlen(outcome);

    const char *query =
        "INSERT INTO access_log "
        "(account_id, module_no, action, outcome, at_time) "
        "VALUES (?, ?, ?, ?, NOW())";

    stmt = mysql_stmt_init(connection);

    if (stmt == NULL)
        return ACCOUNT_DATABASE_ERROR;

    if (mysql_stmt_prepare(stmt, query,
                           (unsigned long)strlen(query)) != 0)
    {
        fprintf(stderr, "Log prepare error: %s\n",
                mysql_stmt_error(stmt));
        mysql_stmt_close(stmt);
        return ACCOUNT_DATABASE_ERROR;
    }

    memset(bind, 0, sizeof(bind));

    bind[0].buffer_type = MYSQL_TYPE_LONG;
    bind[0].buffer = &account_id;

    bind[1].buffer_type = MYSQL_TYPE_LONG;
    bind[1].buffer = &module_no;

    bind[2].buffer_type = MYSQL_TYPE_STRING;
    bind[2].buffer = (void *)action;
    bind[2].buffer_length = action_length;
    bind[2].length = &action_length;

    bind[3].buffer_type = MYSQL_TYPE_STRING;
    bind[3].buffer = (void *)outcome;
    bind[3].buffer_length = outcome_length;
    bind[3].length = &outcome_length;

    if (mysql_stmt_bind_param(stmt, bind) != 0 ||
        mysql_stmt_execute(stmt) != 0)
    {
        fprintf(stderr, "Log insert error: %s\n",
                mysql_stmt_error(stmt));
        mysql_stmt_close(stmt);
        return ACCOUNT_DATABASE_ERROR;
    }

    mysql_stmt_close(stmt);
    return ACCOUNT_SUCCESS;
}

/* =================================
   RETRIEVE ACCOUNT HISTORY
   ================================= */

int account_db_get_history(
    int account_id,
    int module_no,
    Action **history)
{
    MYSQL_RES *result;
    MYSQL_ROW row;

    Action *new_action;
    Action *current = NULL;

    char query[500];

    if (connection == NULL ||
        account_id <= 0 ||
        module_no < 0 ||
        history == NULL)
        return ACCOUNT_INVALID_INPUT;

    *history = NULL;

    if (module_no == 0)
    {
        snprintf(query, sizeof(query),
            "SELECT account_id, module_no, action, outcome, "
            "DATE_FORMAT(at_time, '%%Y-%%m-%%d %%H:%%i:%%s') "
            "FROM access_log "
            "WHERE account_id = %d "
            "ORDER BY at_time DESC",
            account_id);
    }
    else
    {
        snprintf(query, sizeof(query),
            "SELECT account_id, module_no, action, outcome, "
            "DATE_FORMAT(at_time, '%%Y-%%m-%%d %%H:%%i:%%s') "
            "FROM access_log "
            "WHERE account_id = %d AND module_no = %d "
            "ORDER BY at_time DESC",
            account_id, module_no);
    }

    if (mysql_query(connection, query) != 0)
    {
        fprintf(stderr, "History query error: %s\n",
                mysql_error(connection));
        return ACCOUNT_DATABASE_ERROR;
    }

    result = mysql_store_result(connection);

    if (result == NULL)
    {
        fprintf(stderr, "History result error: %s\n",
                mysql_error(connection));
        return ACCOUNT_DATABASE_ERROR;
    }

    while ((row = mysql_fetch_row(result)) != NULL)
    {
        new_action = calloc(1, sizeof(Action));

        if (new_action == NULL)
        {
            mysql_free_result(result);
            account_free_history(history);
            return ACCOUNT_DATABASE_ERROR;
        }

        new_action->account_id = atoi(row[0]);
        new_action->module_no = atoi(row[1]);

        snprintf(new_action->action,
                 sizeof(new_action->action),
                 "%s", row[2] ? row[2] : "");

        snprintf(new_action->outcome,
                 sizeof(new_action->outcome),
                 "%s", row[3] ? row[3] : "");

        snprintf(new_action->at_time,
                 sizeof(new_action->at_time),
                 "%s", row[4] ? row[4] : "");

        new_action->next = NULL;

        if (*history == NULL)
            *history = new_action;
        else
            current->next = new_action;

        current = new_action;
    }

    mysql_free_result(result);
    return ACCOUNT_SUCCESS;
}

/* =================================
   INSERT NEW ACCOUNT INTO DATABASE
   ================================= */

int account_db_insert_account(const Account *account)
{
    MYSQL_STMT *stmt;
    MYSQL_BIND bind[5];

    char role_text[20];
    char status_text[20];

    unsigned long alias_length;
    unsigned long role_length;
    unsigned long status_length;

    int student_id;
    int faculty_id;

    bool student_null;
    bool faculty_null;

    my_ulonglong new_account_id;

    if (account == NULL || connection == NULL)
        return ACCOUNT_INVALID_INPUT;

    switch (account->role)
    {
        case ROLE_STUDENT:
            strcpy(role_text, "STUDENT");
            break;
        case ROLE_FACULTY:
            strcpy(role_text, "FACULTY");
            break;
        case ROLE_ADMIN:
            strcpy(role_text, "ADMIN");
            break;
        default:
            return ACCOUNT_INVALID_INPUT;
    }

    switch (account->status)
    {
        case STATUS_ACTIVE:
            strcpy(status_text, "ACTIVE");
            break;
        case STATUS_SUSPENDED:
            strcpy(status_text, "SUSPENDED");
            break;
        case STATUS_INACTIVE:
            strcpy(status_text, "INACTIVE");
            break;
        default:
            return ACCOUNT_INVALID_INPUT;
    }

    student_id = account->student_id;
    faculty_id = account->faculty_id;

    student_null = (account->role != ROLE_STUDENT);
    faculty_null = (account->role != ROLE_FACULTY);

    alias_length = (unsigned long)strlen(account->alias);
    role_length = (unsigned long)strlen(role_text);
    status_length = (unsigned long)strlen(status_text);

    stmt = mysql_stmt_init(connection);

    if (stmt == NULL)
        return ACCOUNT_DATABASE_ERROR;

    const char *query =
        "INSERT INTO accounts "
        "(alias, student_id, faculty_id, role, status) "
        "VALUES (?, ?, ?, ?, ?)";

    if (mysql_stmt_prepare(stmt, query,
                           (unsigned long)strlen(query)) != 0)
        goto db_error;

    memset(bind, 0, sizeof(bind));

    bind[0].buffer_type = MYSQL_TYPE_STRING;
    bind[0].buffer = (void *)account->alias;
    bind[0].buffer_length = alias_length;
    bind[0].length = &alias_length;

    bind[1].buffer_type = MYSQL_TYPE_LONG;
    bind[1].buffer = &student_id;
    bind[1].is_null = &student_null;

    bind[2].buffer_type = MYSQL_TYPE_LONG;
    bind[2].buffer = &faculty_id;
    bind[2].is_null = &faculty_null;

    bind[3].buffer_type = MYSQL_TYPE_STRING;
    bind[3].buffer = role_text;
    bind[3].buffer_length = role_length;
    bind[3].length = &role_length;

    bind[4].buffer_type = MYSQL_TYPE_STRING;
    bind[4].buffer = status_text;
    bind[4].buffer_length = status_length;
    bind[4].length = &status_length;

    if (mysql_stmt_bind_param(stmt, bind) != 0 ||
        mysql_stmt_execute(stmt) != 0)
        goto db_error;

    new_account_id = mysql_stmt_insert_id(stmt);

    mysql_stmt_close(stmt);

    if (new_account_id == 0 || new_account_id > INT_MAX)
        return ACCOUNT_DATABASE_ERROR;

    /* Log creation using the ID generated by MySQL */
    return account_log_action(
        (int)new_account_id,
        22,
        "CREATE_ACCOUNT",
        "SUCCESS"
    );

db_error:
    fprintf(stderr, "Account insert error: %s\n",
            mysql_stmt_error(stmt));
    mysql_stmt_close(stmt);
    return ACCOUNT_DATABASE_ERROR;
}