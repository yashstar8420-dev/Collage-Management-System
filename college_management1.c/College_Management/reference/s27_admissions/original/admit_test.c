
#include "admit.h"

static int admit_test_query(const char *test_name, const char *sql)
{
    MYSQL_RES *result;
    MYSQL_ROW row;

    printf("\nTEST: %s\n", test_name);

    if (mysql_query(conn, sql) != 0)
    {
        printf("RESULT: FAILED\n");
        printf("Reason: %s\n", mysql_error(conn));
        return 0;
    }

    result = mysql_store_result(conn);

    if (result == NULL)
    {
        printf("RESULT: FAILED\n");
        printf("Could not retrieve test result.\n");
        return 0;
    }

    row = mysql_fetch_row(result);

    if (row == NULL || row[0] == NULL)
    {
        printf("RESULT: FAILED\n");
        mysql_free_result(result);
        return 0;
    }

    int passed = atoi(row[0]) > 0;

    mysql_free_result(result);

    if (passed)
    {
        printf("RESULT: PASSED\n");
        return 1;
    }

    printf("RESULT: FAILED\n");
    return 0;
}

void admit_test(void)
{
    int passed_tests = 0;
    int failed_tests = 0;
    int total_tests = 0;

    printf("\n====================================\n");
    printf("       ADMISSIONS MODULE TESTS\n");
    printf("====================================\n");

    if (conn == NULL)
    {
        printf("Database connection is not available.\n");
        printf("Connect to the database before running tests.\n");
        return;
    }

    printf("\nDatabase connection: AVAILABLE\n");

    total_tests++;
    if (admit_test_query(
        "Required Admissions tables",
        "SELECT COUNT(*) = 7 "
        "FROM information_schema.TABLES "
        "WHERE TABLE_SCHEMA = DATABASE() "
        "AND TABLE_NAME IN "
        "('applications', 'decisions', "
        "'application_documents', "
        "'application_reviewers', 'offers', "
        "'intake_waitlist', 'admission_conversions')"))
    {
        passed_tests++;
    }
    else
    {
        failed_tests++;
    }

    total_tests++;
    if (admit_test_query(
        "Application records exist",
        "SELECT COUNT(*) > 0 FROM applications"))
    {
        passed_tests++;
    }
    else
    {
        failed_tests++;
    }

    total_tests++;
    if (admit_test_query(
        "Application references are unique",
        "SELECT COUNT(*) = 0 FROM "
        "(SELECT application_ref FROM applications "
        "GROUP BY application_ref HAVING COUNT(*) > 1) AS duplicates"))
    {
        passed_tests++;
    }
    else
    {
        failed_tests++;
    }

    total_tests++;
    if (admit_test_query(
        "Document records have valid applications",
        "SELECT COUNT(*) = 0 "
        "FROM application_documents d "
        "LEFT JOIN applications a "
        "ON d.application_id = a.id "
        "WHERE a.id IS NULL"))
    {
        passed_tests++;
    }
    else
    {
        failed_tests++;
    }

    total_tests++;
    if (admit_test_query(
        "Each application has at most one reviewer",
        "SELECT COUNT(*) = 0 "
        "FROM (SELECT application_id "
        "FROM application_reviewers "
        "GROUP BY application_id "
        "HAVING COUNT(*) > 1) AS duplicates"))
    {
        passed_tests++;
    }
    else
    {
        failed_tests++;
    }

    total_tests++;
    if (admit_test_query(
        "Decision records have valid applications",
        "SELECT COUNT(*) = 0 "
        "FROM decisions d "
        "LEFT JOIN applications a "
        "ON d.application_id = a.id "
        "WHERE a.id IS NULL"))
    {
        passed_tests++;
    }
    else
    {
        failed_tests++;
    }

    total_tests++;
    if (admit_test_query(
        "Waitlist records have valid applications",
        "SELECT COUNT(*) = 0 "
        "FROM intake_waitlist w "
        "LEFT JOIN applications a "
        "ON w.application_id = a.id "
        "WHERE a.id IS NULL"))
    {
        passed_tests++;
    }
    else
    {
        failed_tests++;
    }

    total_tests++;
    if (admit_test_query(
        "Conversion records have valid applications",
        "SELECT COUNT(*) = 0 "
        "FROM admission_conversions c "
        "LEFT JOIN applications a "
        "ON c.application_id = a.id "
        "WHERE a.id IS NULL"))
    {
        passed_tests++;
    }
    else
    {
        failed_tests++;
    }

    total_tests++;
    if (admit_test_query(
        "Conversion roll numbers are unique",
        "SELECT COUNT(*) = 0 "
        "FROM (SELECT roll_number "
        "FROM admission_conversions "
        "GROUP BY roll_number "
        "HAVING COUNT(*) > 1) AS duplicates"))
    {
        passed_tests++;
    }
    else
    {
        failed_tests++;
    }

    printf("\n====================================\n");
    printf("          TEST SUMMARY\n");
    printf("====================================\n");

    printf("Total tests : %d\n", total_tests);
    printf("Passed      : %d\n", passed_tests);
    printf("Failed      : %d\n", failed_tests);

    if (failed_tests == 0)
    {
        printf("\nAll database checks passed!\n");
    }
    else
    {
        printf("\nSome database checks need attention.\n");
    }

    printf("====================================\n");
}
