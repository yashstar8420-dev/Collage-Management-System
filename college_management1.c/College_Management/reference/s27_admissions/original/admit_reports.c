
#include "admit.h"

static void admit_run_report(const char *heading, const char *sql)
{
    MYSQL_RES *result;
    MYSQL_ROW row;
    MYSQL_FIELD *fields;

    int column_count;
    int i;

    printf("\n========== %s ==========\n", heading);

    if (mysql_query(conn, sql) != 0)
    {
        printf("Report query failed: %s\n", mysql_error(conn));
        return;
    }

    result = mysql_store_result(conn);

    if (result == NULL)
    {
        printf("Could not read report results: %s\n",
               mysql_error(conn));
        return;
    }

    column_count = mysql_num_fields(result);
    fields = mysql_fetch_fields(result);

    for (i = 0; i < column_count; i++)
    {
        printf("%-25s", fields[i].name);
    }

    printf("\n");

    for (i = 0; i < column_count; i++)
    {
        printf("-------------------------");
    }

    printf("\n");

    if (mysql_num_rows(result) == 0)
    {
        printf("No records found.\n");
    }

    while ((row = mysql_fetch_row(result)) != NULL)
    {
        for (i = 0; i < column_count; i++)
        {
            printf("%-25s", row[i] == NULL ? "NULL" : row[i]);
        }

        printf("\n");
    }

    mysql_free_result(result);
}

void admit_reports(void)
{
    if (conn == NULL)
    {
        printf("Database is not connected.\n");
        return;
    }

    printf("\n====================================\n");
    printf("       ADMISSIONS REPORTS\n");
    printf("====================================\n");

    admit_run_report(
        "APPLICATIONS BY INTAKE",
        "SELECT "
        "a.intake AS Intake, "
        "COUNT(*) AS Total_Applications, "
        "SUM(CASE WHEN a.status = 'INCOMPLETE' "
        "THEN 1 ELSE 0 END) AS Incomplete_Applications, "
        "SUM(CASE WHEN c.id IS NOT NULL "
        "THEN 1 ELSE 0 END) AS Converted_Applications "
        "FROM applications a "
        "LEFT JOIN admission_conversions c "
        "ON a.id = c.application_id "
        "GROUP BY a.intake "
        "ORDER BY a.intake");

    admit_run_report(
        "INCOMPLETE APPLICATIONS",
        "SELECT "
        "id AS Application_ID, "
        "application_ref AS Reference, "
        "applicant_name AS Applicant, "
        "department_id AS Department_ID, "
        "intake AS Intake, "
        "submitted_at AS Submitted_At "
        "FROM applications "
        "WHERE status = 'INCOMPLETE' "
        "ORDER BY submitted_at ASC");

    admit_run_report(
        "ACCEPTED APPLICATIONS",
        "SELECT "
        "a.application_ref AS Reference, "
        "a.applicant_name AS Applicant, "
        "a.intake AS Intake, "
        "d.reviewer_id AS Reviewer_ID, "
        "d.decided_at AS Decision_Date "
        "FROM applications a "
        "INNER JOIN decisions d "
        "ON a.id = d.application_id "
        "WHERE d.decision_type = 'ACCEPTED' "
        "ORDER BY d.decided_at ASC");

    admit_run_report(
        "STUDENT CONVERSIONS",
        "SELECT "
        "a.application_ref AS Application_Reference, "
        "a.applicant_name AS Applicant, "
        "c.roll_number AS Roll_Number, "
        "c.converted_at AS Conversion_Date "
        "FROM admission_conversions c "
        "INNER JOIN applications a "
        "ON c.application_id = a.id "
        "ORDER BY c.converted_at ASC");

    printf("\nAdmissions reports completed.\n");
}
