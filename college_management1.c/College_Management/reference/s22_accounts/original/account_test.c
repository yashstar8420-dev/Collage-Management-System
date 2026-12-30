#include "account.h"
#include <stdio.h>
#include <string.h>

static int total_tests = 0;
static int passed_tests = 0;

static void check_result(const char *test_name, int condition)
{
    total_tests++;

    if (condition)
    {
        passed_tests++;
        printf("[PASS] %s\n", test_name);
    }
    else
    {
        printf("[FAIL] %s\n", test_name);
    }
}

/* RUN BASIC VALIDATION TESTS */
void account_run_tests(void)
{
    Account account = {0};

    printf("\n========== ACCOUNT TEST SUITE ==========\n");

    /* Account input tests */
    check_result("Empty alias rejected",
                 account_create(NULL) == ACCOUNT_INVALID_INPUT);

    check_result("Invalid account ID rejected",
                 account_find_by_id(-1, &account) == ACCOUNT_INVALID_INPUT);

    check_result("Null account result rejected",
                 account_find_by_id(1, NULL) == ACCOUNT_INVALID_INPUT);

    check_result("Empty alias identification rejected",
                 account_identify("", &account) == ACCOUNT_INVALID_INPUT);

    /* Permission validation tests */
    check_result("Invalid role rejected",
                 account_set_permission(0, 1, 1, 0) == ACCOUNT_INVALID_INPUT);

    check_result("Invalid module rejected",
                 account_set_permission(ROLE_STUDENT, 0, 1, 0) == ACCOUNT_INVALID_INPUT);

    check_result("Module above limit rejected",
                 account_set_permission(ROLE_STUDENT, MAX_MODULES + 1, 1, 0)
                 == ACCOUNT_INVALID_INPUT);

    check_result("Invalid read value rejected",
                 account_set_permission(ROLE_STUDENT, 1, 2, 0)
                 == ACCOUNT_INVALID_INPUT);

    check_result("Invalid edit value rejected",
                 account_set_permission(ROLE_STUDENT, 1, 1, 2)
                 == ACCOUNT_INVALID_INPUT);

    check_result("Edit without read rejected",
                 account_set_permission(ROLE_STUDENT, 1, 0, 1)
                 == ACCOUNT_INVALID_INPUT);

    /* Role and account validation tests */
    check_result("Invalid role preview rejected",
                 account_preview_role_change(1, 0)
                 == ACCOUNT_INVALID_INPUT);

    check_result("Invalid account role change rejected",
                 account_apply_role_change(-1, ROLE_ADMIN)
                 == ACCOUNT_INVALID_INPUT);

    check_result("Invalid account suspension rejected",
                 account_suspend(-1) == ACCOUNT_INVALID_INPUT);

    check_result("Invalid account reactivation rejected",
                 account_reactivate(-1) == ACCOUNT_INVALID_INPUT);

    check_result("Invalid session start rejected",
                 account_session_start(-1) == ACCOUNT_INVALID_INPUT);

    check_result("Invalid session end rejected",
                 account_session_end(-1) == ACCOUNT_INVALID_INPUT);

    /* History validation tests */
    check_result("Null history list rejected",
                 account_add_recent_action(NULL, NULL)
                 == ACCOUNT_INVALID_INPUT);

    check_result("Null history action rejected",
                 account_add_recent_action(&(Action *){NULL}, NULL)
                 == ACCOUNT_INVALID_INPUT);

    check_result("Invalid history account rejected",
                 account_filter_history(-1, 0)
                 == ACCOUNT_INVALID_INPUT);

    check_result("Invalid history module rejected",
                 account_filter_history(1, -1)
                 == ACCOUNT_INVALID_INPUT);

    check_result("Module above history limit rejected",
                 account_filter_history(1, MAX_MODULES + 1)
                 == ACCOUNT_INVALID_INPUT);

    /* Report and permission boundary tests */
    check_result("Invalid permission role rejected",
                 account_load_permissions(0) == ACCOUNT_INVALID_INPUT);

    check_result("Invalid permission reload rejected",
                 account_reload_permissions(0) == ACCOUNT_INVALID_INPUT);

    check_result("Invalid account deactivation rejected",
                 account_deactivate(-1) == ACCOUNT_INVALID_INPUT);

    check_result("Invalid database account lookup rejected",
                 account_db_find_by_id(-1, &account)
                 == ACCOUNT_INVALID_INPUT);

    printf("\n========== TEST SUMMARY ==========\n");
    printf("Total tests: %d\n", total_tests);
    printf("Passed: %d\n", passed_tests);
    printf("Failed: %d\n", total_tests - passed_tests);
    printf("=================================\n");
}