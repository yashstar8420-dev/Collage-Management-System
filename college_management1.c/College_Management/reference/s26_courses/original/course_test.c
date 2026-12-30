
#include "course.h"
#include <time.h>

int main(void)
{
    const char *password = getenv("COURSE_DB_PASSWORD");

    struct Course c;
    struct Offering o;
    const struct Offering *item;

    int confirmed[MAX_OFFERINGS] = {0};
    int results[MAX_OFFERINGS];

    int count;
    int i;
    int test_ok = 0;

    char code[CODE_LENGTH];

    /* Check database password */
    if (password == NULL || password[0] == '\0')
    {
        printf("Set COURSE_DB_PASSWORD in PowerShell before running.\n");
        return 1;
    }

    /* Initialize in-memory data */
    course_data_init();

    /* Connect to MySQL */
    if (course_db_connect(
            "localhost",
            "course_app",
            password,
            "college_management_db",
            3307) != COURSE_SUCCESS)
    {
        goto cleanup;
    }

    printf("MySQL connection successful!\n");

    /* Load existing database records */
    if (course_db_load_all_data() != COURSE_SUCCESS)
    {
        printf("Failed to load database records.\n");
        goto cleanup;
    }

    printf("Database records loaded successfully!\n");

    printf("Courses loaded: %d\n", course_data_get_course_count());
    printf("Offerings loaded: %d\n", course_data_get_offering_count());

    /* =====================================
       TEST 1: CREATE COURSE
       ===================================== */

    memset(&c, 0, sizeof(c));

    snprintf(
        code,
        sizeof(code),
        "CC-%ld-%03d",
        (long)time(NULL),
        rand() % 1000
    );

    snprintf(c.code, sizeof(c.code), "%s", code);
    snprintf(c.title, sizeof(c.title), "Course Catalogue Test");

    c.department_id = 1;
    c.duration_weeks = 12;
    c.status = 1;

    if (course_flow_create_course(&c, 1) != COURSE_SUCCESS)
    {
        printf("Course creation failed.\n");
        printf("Check whether department_id=1 exists.\n");
        goto cleanup;
    }

    printf("\nCourse created successfully. ID: %d\n", c.id);


    /* =====================================
       TEST 2: PUBLISH OFFERING
       ===================================== */

    memset(&o, 0, sizeof(o));

    o.course_id = c.id;

    snprintf(o.term, sizeof(o.term), "Test Term");

    o.fee = 800.00;
    o.capacity = 20;

    snprintf(o.opens_on, sizeof(o.opens_on), "2027-01-01");
    snprintf(o.closes_on, sizeof(o.closes_on), "2027-06-30");

    o.status = 1;

    if (course_flow_publish_offering(&o, 1) != COURSE_SUCCESS)
    {
        printf("Offering publishing failed.\n");
        goto cleanup;
    }

    printf("Offering published successfully. ID: %d\n", o.id);


    /* =====================================
       TEST 3: FEE REVISION
       ===================================== */

    if (course_flow_revise_fee(
            o.id,
            0,
            900.00,
            "2027-02-01") != COURSE_SUCCESS)
    {
        printf("Fee revision failed.\n");
        goto cleanup;
    }

    printf("Fee revision test passed!\n");
    printf("Old fee: 800.00\n");
    printf("New fee: 900.00\n");


    /* =====================================
       TEST 4: OPEN SEATS
       18 CONFIRMED IN 20 SEATS
       EXPECTED RESULT: 2 OPEN SEATS
       ===================================== */

    count = course_data_get_offering_count();

    if (count > MAX_OFFERINGS)
    {
        printf("Offering limit exceeded.\n");
        goto cleanup;
    }

    for (i = 0; i < count; i++)
    {
        item = course_data_get_offering_at(i);

        if (item != NULL && item->id == o.id)
        {
            confirmed[i] = 18;
            break;
        }
    }

    if (i == count)
    {
        printf("New offering not found in memory.\n");
        goto cleanup;
    }

    printf("\nRequired capacity scenario:\n");

    course_report_open_seats(confirmed, count);

    printf("Expected open seats: 2\n");


    /* =====================================
       TEST 5: CAPACITY PROTECTION
       17 SEATS WITH 18 CONFIRMED
       MUST BE REJECTED
       ===================================== */

    if (course_flow_resize_offering(o.id, 17, 18) == COURSE_SUCCESS)
    {
        printf("Capacity protection test failed!\n");
        goto cleanup;
    }

    printf("Capacity protection test passed!\n");
    printf("Capacity reduction to 17 was rejected.\n");


    /* =====================================
       TEST 6: INCREASE CAPACITY
       ===================================== */

    if (course_flow_resize_offering(o.id, 25, 18) != COURSE_SUCCESS)
    {
        printf("Capacity increase failed.\n");
        goto cleanup;
    }

    printf("Capacity increase test passed!\n");


    /* =====================================
       TEST 7: SEARCH OFFERINGS
       ===================================== */

    count = course_core_search_offerings(
        "Course Catalogue Test",
        0,
        5000,
        confirmed,
        course_data_get_offering_count(),
        COURSE_SORT_FEE_ASC,
        results,
        MAX_OFFERINGS
    );

    if (count < 1)
    {
        printf("Offering search test failed.\n");
        goto cleanup;
    }

    printf("Offering search test passed!\n");
    printf("Matching offerings: %d\n", count);


    /* =====================================
       TEST 8: OPEN SEATS REPORT
       ===================================== */

    printf("\nOpen seats report:\n");

    course_report_open_seats(
        confirmed,
        course_data_get_offering_count()
    );


    /* =====================================
       TEST 9: FEE HISTORY REPORT
       ===================================== */

    printf("\nFee history report:\n");

    course_report_fee_changes();


    /* =====================================
       TEST 10: CLOSE OFFERING
       ===================================== */

    if (course_flow_close_offering(o.id) != COURSE_SUCCESS)
    {
        printf("Offering close failed.\n");
        goto cleanup;
    }

    printf("Offering closed successfully!\n");


    /* =====================================
       TEST 11: CLOSED OFFERINGS REPORT
       ===================================== */

    printf("\nClosed offerings report:\n");

    course_report_closed_offerings();


    /* =====================================
       ALL TESTS COMPLETED
       ===================================== */

    test_ok = 1;

    printf("\n====================================\n");
    printf("ALL COURSE CATALOGUE TESTS PASSED!\n");
    printf("====================================\n");


cleanup:

    course_data_cleanup();

    course_db_disconnect();

    printf("\nMySQL connection closed.\n");

    return test_ok ? 0 : 1;
}
