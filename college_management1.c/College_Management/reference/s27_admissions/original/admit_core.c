
#include "admit.h"
#include <time.h>

void admit_apply(void)
{
    char applicant_name[100];
    char intake[30];

    char escaped_name[201];
    char escaped_intake[61];

    char application_ref[40];
    char year[5];

    char query[512];

    int department_id;
    int next_id;

    MYSQL_RES *result;
    MYSQL_ROW row;

    if (conn == NULL)
    {
        printf("Database is not connected.\n");
        return;
    }

    printf("\n===== NEW ADMISSION APPLICATION =====\n");

    printf("Enter applicant name: ");
    fgets(applicant_name, sizeof(applicant_name), stdin);
    applicant_name[strcspn(applicant_name, "\n")] = '\0';

    if (strlen(applicant_name) == 0)
    {
        printf("Applicant name cannot be empty.\n");
        return;
    }

    printf("Enter department ID: ");

    if (scanf("%d", &department_id) != 1)
    {
        printf("Invalid department ID.\n");

        int ch;
        while ((ch = getchar()) != '\n' && ch != EOF)
        {
        }

        return;
    }

    int ch;
    while ((ch = getchar()) != '\n' && ch != EOF)
    {
    }

    if (department_id <= 0)
    {
        printf("Department ID must be positive.\n");
        return;
    }

    printf("Enter intake (example: 2026-2027): ");
    fgets(intake, sizeof(intake), stdin);
    intake[strcspn(intake, "\n")] = '\0';

    if (strlen(intake) == 0)
    {
        printf("Intake cannot be empty.\n");
        return;
    }

    if (mysql_query(conn,
        "SELECT COALESCE(AUTO_INCREMENT, 1) "
        "FROM information_schema.TABLES "
        "WHERE TABLE_SCHEMA = DATABASE() "
        "AND TABLE_NAME = 'applications'") != 0)
    {
        printf("Could not generate application reference: %s\n",
               mysql_error(conn));
        return;
    }

    result = mysql_store_result(conn);

    if (result == NULL)
    {
        printf("Could not read application reference number.\n");
        return;
    }

    row = mysql_fetch_row(result);

    if (row == NULL)
    {
        mysql_free_result(result);
        printf("Could not generate application reference.\n");
        return;
    }

    next_id = atoi(row[0]);

    mysql_free_result(result);

    time_t current_time;
    struct tm *date_info;

    time(&current_time);
    date_info = localtime(&current_time);

    if (date_info == NULL)
    {
        printf("Could not read the current date.\n");
        return;
    }

    strftime(year, sizeof(year), "%Y", date_info);

    snprintf(application_ref, sizeof(application_ref),
             "ADM%s-%03d", year, next_id);

    mysql_real_escape_string(
        conn, escaped_name, applicant_name, strlen(applicant_name));

    mysql_real_escape_string(
        conn, escaped_intake, intake, strlen(intake));

    snprintf(query, sizeof(query),
        "INSERT INTO applications "
        "(application_ref, applicant_name, department_id, intake) "
        "VALUES ('%s', '%s', %d, '%s')",
        application_ref,
        escaped_name,
        department_id,
        escaped_intake);

    if (mysql_query(conn, query) != 0)
    {
        printf("Application could not be saved: %s\n",
               mysql_error(conn));
        return;
    }

    printf("\nApplication created successfully!\n");
    printf("Application Reference: %s\n", application_ref);
    printf("Applicant Name: %s\n", applicant_name);
    printf("Department ID: %d\n", department_id);
    printf("Intake: %s\n", intake);
    printf("Initial Status: INCOMPLETE\n");
}
