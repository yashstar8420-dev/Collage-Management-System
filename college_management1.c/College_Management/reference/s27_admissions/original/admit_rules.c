
#include "admit.h"

int admit_is_documents_complete(int application_id)
{
    MYSQL_RES *result;
    MYSQL_ROW row;
    char query[500];

    if (conn == NULL || application_id <= 0)
    {
        printf("Invalid database connection or application ID.\n");
        return 0;
    }

    snprintf(query, sizeof(query),
        "SELECT COUNT(*), "
        "SUM(CASE WHEN is_submitted = TRUE "
        "AND is_verified = TRUE THEN 1 ELSE 0 END) "
        "FROM application_documents "
        "WHERE application_id = %d",
        application_id);

    if (mysql_query(conn, query) != 0)
    {
        printf("Document check failed: %s\n", mysql_error(conn));
        return 0;
    }

    result = mysql_store_result(conn);

    if (result == NULL)
    {
        printf("Could not read document information.\n");
        return 0;
    }

    row = mysql_fetch_row(result);

    if (row == NULL)
    {
        mysql_free_result(result);
        return 0;
    }

    int total_documents = atoi(row[0]);
    int verified_documents = row[1] == NULL ? 0 : atoi(row[1]);

    mysql_free_result(result);

    if (total_documents == 0)
    {
        printf("No document records have been added.\n");
        return 0;
    }

    if (total_documents != verified_documents)
    {
        printf("Some documents are missing or not verified.\n");
        return 0;
    }

    printf("All recorded documents are submitted and verified.\n");
    return 1;
}

int admit_is_eligible(int application_id)
{
    MYSQL_RES *result;
    MYSQL_ROW row;
    char query[300];

    if (conn == NULL || application_id <= 0)
    {
        printf("Invalid database connection or application ID.\n");
        return 0;
    }

    snprintf(query, sizeof(query),
        "SELECT status FROM applications WHERE id = %d",
        application_id);

    if (mysql_query(conn, query) != 0)
    {
        printf("Eligibility check failed: %s\n", mysql_error(conn));
        return 0;
    }

    result = mysql_store_result(conn);

    if (result == NULL)
    {
        printf("Could not read application information.\n");
        return 0;
    }

    row = mysql_fetch_row(result);

    if (row == NULL)
    {
        printf("Application not found.\n");
        mysql_free_result(result);
        return 0;
    }

    int application_complete = strcmp(row[0], "COMPLETE") == 0;

    mysql_free_result(result);

    if (!application_complete)
    {
        printf("Application is incomplete and cannot enter review.\n");
        return 0;
    }

    if (!admit_is_documents_complete(application_id))
    {
        printf("Application failed the document verification rule.\n");
        return 0;
    }

    printf("Application passed the eligibility checks.\n");
    return 1;
}
