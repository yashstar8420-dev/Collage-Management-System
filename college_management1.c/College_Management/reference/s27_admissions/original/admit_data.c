
#include "admit.h"

void admit_display(void)
{
    MYSQL_RES *result;
    MYSQL_ROW row;

    if (conn == NULL)
    {
        printf("Database is not connected.\n");
        return;
    }

    printf("\n========== ADMISSION APPLICATIONS ==========\n");

    if (mysql_query(conn,
        "SELECT id, application_ref, applicant_name, "
        "department_id, intake, docs_ok, submitted_at, status "
        "FROM applications ORDER BY submitted_at ASC") != 0)
    {
        printf("Unable to retrieve applications: %s\n",
               mysql_error(conn));
        return;
    }

    result = mysql_store_result(conn);

    if (result == NULL)
    {
        printf("Unable to read application records: %s\n",
               mysql_error(conn));
        return;
    }

    if (mysql_num_rows(result) == 0)
    {
        printf("No applications found.\n");
        mysql_free_result(result);
        return;
    }

    printf("\n");
    printf("%-5s %-18s %-22s %-10s %-12s %-12s\n",
           "ID", "REFERENCE", "APPLICANT",
           "DEPT ID", "INTAKE", "DOC STATUS");

    printf("--------------------------------------------------------------------------\n");

    while ((row = mysql_fetch_row(result)) != NULL)
    {
        printf("%-5s %-18s %-22s %-10s %-12s %-12s\n",
               row[0],
               row[1],
               row[2],
               row[3],
               row[4],
               (atoi(row[5]) == 1) ? "COMPLETE" : "INCOMPLETE");
        
        printf("      Submitted: %s | Application Status: %s\n",
               row[6], row[7]);
    }

    printf("--------------------------------------------------------------------------\n");

    mysql_free_result(result);

    printf("Application records displayed successfully.\n");
}
