#include "faculty.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

static int g_tests_run = 0;
static int g_tests_passed = 0;

#define CHECK(cond, msg) do { \
    g_tests_run++; \
    if (cond) { \
        g_tests_passed++; \
    } else { \
        fprintf(stderr, "[FAIL] %s:%d: %s\n", __FILE__, __LINE__, msg); \
    } \
} while (0)

static void test_rules_validation(void) {
    printf("\n--- Running test_rules_validation ---\n");
    CHECK(fac_is_blank_or_null(NULL) == 1, "NULL is blank");
    CHECK(fac_is_blank_or_null("") == 1, "empty string is blank");
    CHECK(fac_is_blank_or_null("   \t\n ") == 1, "whitespace is blank");
    CHECK(fac_is_blank_or_null("FAC01") == 0, "non-blank is not blank");

    CHECK(fac_valid_status("active") == 1, "active valid");
    CHECK(fac_valid_status("on_leave") == 1, "on_leave valid");
    CHECK(fac_valid_status("inactive") == 1, "inactive valid");
    CHECK(fac_valid_status("retired") == 0, "retired invalid");
    CHECK(fac_valid_status(NULL) == 0, "NULL status invalid");

    CHECK(fac_valid_date_format("2026-12-17") == 1, "2026-12-17 valid date");
    CHECK(fac_valid_date_format("2024-02-29") == 1, "leap day 2024-02-29 valid");
    CHECK(fac_valid_date_format("2025-02-29") == 0, "non-leap 2025-02-29 invalid");
    CHECK(fac_valid_date_format("2026-13-01") == 0, "month 13 invalid");
    CHECK(fac_valid_date_format("2026-00-10") == 0, "month 00 invalid");
    CHECK(fac_valid_date_format("2026-12-32") == 0, "day 32 invalid");
    CHECK(fac_valid_date_format("17-12-2026") == 0, "wrong order invalid");
    CHECK(fac_valid_date_format(NULL) == 0, "NULL date invalid");

    CHECK(fac_valid_hour_limit(18) == 1, "hour limit 18 valid");
    CHECK(fac_valid_hour_limit(1) == 1, "hour limit 1 valid");
    CHECK(fac_valid_hour_limit(60) == 1, "hour limit 60 valid");
    CHECK(fac_valid_hour_limit(0) == 0, "hour limit 0 invalid");
    CHECK(fac_valid_hour_limit(61) == 0, "hour limit 61 invalid");

    CHECK(fac_valid_hours_week(6) == 1, "hours_week 6 valid");
    CHECK(fac_valid_hours_week(0) == 0, "hours_week 0 invalid");
    CHECK(fac_valid_hours_week(-3) == 0, "hours_week -3 invalid");
    CHECK(fac_valid_hours_week(41) == 0, "hours_week 41 invalid");

    CHECK(fac_valid_department_id(1) == 1, "dept 1 valid");
    CHECK(fac_valid_department_id(0) == 0, "dept 0 invalid");
    CHECK(fac_valid_course_id(101) == 1, "course 101 valid");
    CHECK(fac_valid_course_id(0) == 0, "course 0 invalid");

    FacultyMember valid_m = { 1, "F001", "Prof. Test", 1, "M.Tech", 18, "active" };
    CHECK(fac_valid_member(&valid_m) == 1, "valid member passes");

    FacultyMember bad_code = { 2, "   ", "Prof. Test", 1, "M.Tech", 18, "active" };
    CHECK(fac_valid_member(&bad_code) == 0, "blank code fails");

    FacultyMember bad_name = { 3, "F003", "", 1, "M.Tech", 18, "active" };
    CHECK(fac_valid_member(&bad_name) == 0, "empty name fails");

    FacultyMember bad_dept = { 4, "F004", "Prof. Test", 0, "M.Tech", 18, "active" };
    CHECK(fac_valid_member(&bad_dept) == 0, "zero dept fails");

    FacultyMember bad_cap = { 5, "F005", "Prof. Test", 1, "M.Tech", 75, "active" };
    CHECK(fac_valid_member(&bad_cap) == 0, "over-cap hour limit fails");

    for (int r = 0; r <= 6; r++) {
        CHECK(fac_rule_summary_text(r) != NULL, "rule text non-null");
    }
}

static void test_core_actions(void) {
    printf("\n--- Running test_core_actions ---\n");
    faculty_data_reset();
    CHECK(faculty_get_count() == 0, "initial count is 0");

    FacultyMember m1 = { 0, "FAC001", "Dr. R. Sharma", 1, "Ph.D.", 12, "active" };
    int id1 = 0;
    FacStatus st = faculty_appoint(&m1, &id1);
    CHECK(st == FAC_OK && id1 == 1, "appoint FAC001 returns FAC_OK with id 1");
    CHECK(faculty_get_count() == 1, "faculty count is 1");

    /* Duplicate code rejected */
    FacultyMember dup = { 0, "FAC001", "Duplicate Name", 1, "M.Sc.", 15, "active" };
    int id_dup = 0;
    CHECK(faculty_appoint(&dup, &id_dup) == FAC_ERR_CONFLICT, "duplicate code returns FAC_ERR_CONFLICT");

    /* Invalid member rejected */
    FacultyMember inv = { 0, "", "No Code", 1, "M.Sc.", 15, "active" };
    CHECK(faculty_appoint(&inv, NULL) == FAC_ERR_INVALID_INPUT, "invalid member returns FAC_ERR_INVALID_INPUT");

    /* Allocate within limit */
    int total_hrs = 0;
    CHECK(faculty_allocate(id1, 101, "Sem1", 6, &total_hrs) == FAC_OK, "allocate 6h course 101");
    CHECK(total_hrs == 6, "total hours is 6");

    CHECK(faculty_allocate(id1, 102, "Sem1", 6, &total_hrs) == FAC_OK, "allocate 6h course 102");
    CHECK(total_hrs == 12, "total hours reaches 12");

    /* Over limit rejected */
    CHECK(faculty_allocate(id1, 103, "Sem1", 1, &total_hrs) == FAC_ERR_CONFLICT, "exceeding 12h limit returns FAC_ERR_CONFLICT");

    /* Allocate to missing faculty rejected */
    CHECK(faculty_allocate(999, 101, "Sem1", 4, NULL) == FAC_ERR_NOT_FOUND, "missing faculty returns FAC_ERR_NOT_FOUND");

    /* Unavailable date */
    int avail_flag = 0;
    CHECK(faculty_available(id1, "2026-12-20", "Leave", &avail_flag) == FAC_OK, "record unavailable date");
    CHECK(avail_flag == -1, "out_is_available set to -1");
    CHECK(faculty_available(id1, "bad-date", "Leave", NULL) == FAC_ERR_INVALID_INPUT, "bad date rejected");
    CHECK(faculty_available(999, "2026-12-20", "Leave", NULL) == FAC_ERR_NOT_FOUND, "missing faculty leave rejected");

    /* Lookup by code */
    FacultyMember found;
    memset(&found, 0, sizeof(found));
    CHECK(faculty_find_by_code("FAC001", &found) == FAC_OK, "find FAC001");
    CHECK(strcmp(found.name, "Dr. R. Sharma") == 0, "found name matches");
    CHECK(faculty_find_by_code("NOPE", &found) == FAC_ERR_NOT_FOUND, "missing code not found");
    CHECK(faculty_find_by_code("", &found) == FAC_ERR_INVALID_INPUT, "empty code invalid");

    /* Status & limit & profile updates */
    CHECK(faculty_set_status(id1, "on_leave") == FAC_OK, "set status on_leave");
    CHECK(faculty_set_status(id1, "bad_st") == FAC_ERR_INVALID_INPUT, "bad status rejected");
    CHECK(faculty_set_hour_limit(id1, 20) == FAC_OK, "set hour limit 20");
    CHECK(faculty_set_hour_limit(id1, 0) == FAC_ERR_INVALID_INPUT, "invalid hour limit rejected");
    CHECK(faculty_update_qualification(id1, "Ph.D. Computer Science") == FAC_OK, "update qualification");
    CHECK(faculty_rename_member(id1, "Dr. R. K. Sharma") == FAC_OK, "rename member");
    CHECK(faculty_count_by_status("on_leave") == 1, "1 member on_leave");
    CHECK(faculty_total_system_hours("Sem1") == 12, "12 total hours in Sem1");
}

static void test_flow_and_recovery(void) {
    printf("\n--- Running test_flow_and_recovery ---\n");
    faculty_data_reset();

    FacultyMember m1 = { 0, "F10", "Dr. Alpha", 1, "Ph.D.", 20, "active" };
    FacultyMember m2 = { 0, "F20", "Dr. Beta", 2, "M.Tech", 18, "active" };
    int id1 = 0, id2 = 0;
    CHECK(faculty_appoint(&m1, &id1) == FAC_OK, "appoint m1");
    CHECK(faculty_appoint(&m2, &id2) == FAC_OK, "appoint m2");

    CHECK(faculty_transfer_dept(id1, 2) == FAC_OK, "transfer id1 to dept 2");
    CHECK(faculty_count_by_dept(2) == 2, "dept 2 now has 2 faculty");
    CHECK(faculty_transfer_dept(id1, -5) == FAC_ERR_INVALID_INPUT, "invalid dept transfer fails");
    CHECK(faculty_transfer_dept(999, 2) == FAC_ERR_NOT_FOUND, "missing faculty transfer fails");

    int new_hrs = 0;
    CHECK(faculty_allocate(id1, 301, "Sem1", 8, &new_hrs) == FAC_OK, "allocate 8h to id1");
    CHECK(faculty_allocate(id1, 302, "Sem2", 5, &new_hrs) == FAC_OK, "allocate 5h to id1 in Sem2");

    int sem1_hrs = 0;
    CHECK(faculty_term_hours(id1, "Sem1", &sem1_hrs) == FAC_OK && sem1_hrs == 8, "Sem1 hours is 8");

    int adj_total = 0;
    CHECK(faculty_adjust_assignment_hours(1, 10, &adj_total) == FAC_OK && adj_total == 10, "adjust assignment 1 to 10h");

    int realloc_hrs = 0;
    CHECK(faculty_reallocate_assignment(1, id2, &realloc_hrs) == FAC_OK && realloc_hrs == 10, "reallocate assignment 1 to id2");

    CHECK(faculty_unallocate(1) == FAC_OK, "unallocate assignment 1");
    CHECK(faculty_unallocate(999) == FAC_ERR_NOT_FOUND, "unallocate non-existent assignment returns NOT_FOUND");

    CHECK(faculty_available(id1, "2026-12-25", "Holiday", NULL) == FAC_OK, "block 2026-12-25");
    int is_avail = -1;
    CHECK(faculty_check_date(id1, "2026-12-25", &is_avail) == FAC_OK && is_avail == 0, "2026-12-25 is unavailable (0)");
    CHECK(faculty_check_date(id1, "2026-12-26", &is_avail) == FAC_OK && is_avail == 1, "2026-12-26 is available (1)");
    CHECK(faculty_count_available_on_date("2026-12-25") == 1, "1 faculty available on 2026-12-25");
    CHECK(faculty_find_next_available_id_for_date(2, "2026-12-25") == id2, "id2 is available in dept 2 on 2026-12-25");

    CHECK(faculty_clear_unavailable(id1, "2026-12-25") == FAC_OK, "clear unavailable 2026-12-25");
    CHECK(faculty_check_date(id1, "2026-12-25", &is_avail) == FAC_OK && is_avail == 1, "2026-12-25 now available");

    int removed_cnt = 0;
    CHECK(faculty_available(id1, "2026-12-27", "Seminar", NULL) == FAC_OK, "add 2026-12-27");
    CHECK(faculty_clear_all_unavailable_for_faculty(id1, &removed_cnt) == FAC_OK && removed_cnt == 1, "cleared 1 leave");

    CHECK(faculty_recover_state() == FAC_OK, "recover_state succeeds");
    CHECK(faculty_verify_store_integrity() == 1, "store integrity check passes");
}

static void test_file_and_csv(void) {
    printf("\n--- Running test_file_and_csv ---\n");
    faculty_seed_sample_data();
    CHECK(faculty_get_count() == 6, "seeded 6 faculty");
    CHECK(faculty_save_to_file("faculty_test_store.db") == FAC_OK, "save to flat file");

    int orig_fac = faculty_get_count();
    int orig_asg = faculty_get_assignment_count();
    int orig_unv = faculty_get_unavailable_count();

    faculty_data_reset();
    CHECK(faculty_get_count() == 0, "reset clears store");

    CHECK(faculty_load_from_file("faculty_test_store.db") == FAC_OK, "load from flat file");
    CHECK(faculty_get_count() == orig_fac, "faculty count restored");
    CHECK(faculty_get_assignment_count() == orig_asg, "assignment count restored");
    CHECK(faculty_get_unavailable_count() == orig_unv, "unavailable count restored");

    CHECK(faculty_export_csv("faculty_export.csv") == FAC_OK, "export CSV");
    faculty_data_reset();
    CHECK(faculty_import_csv_faculty("faculty_export.csv") == FAC_OK, "import CSV");
    CHECK(faculty_get_count() == orig_fac, "CSV import restored faculty");
}

static void test_ui_forms_reports(void) {
    printf("\n--- Running test_ui_forms_reports ---\n");
    faculty_seed_sample_data();

    faculty_ui_reset_view_state();
    faculty_ui_render_breadcrumb("s24_faculty", "directory", 1);
    faculty_ui_render_quick_index();
    faculty_ui_render_directory(0);
    faculty_ui_next_page();
    faculty_ui_prev_page();
    CHECK(faculty_ui_get_current_page() == 0, "page back to 0");
    faculty_ui_render_search_results("Kulkarni");
    faculty_ui_render_capacity_board();
    faculty_ui_render_menu_scaffold();
    faculty_ui_render_aligned_kv("Module", "s24_faculty", 16);
    faculty_ui_render_separator_block("TEST SEPARATOR");
    faculty_ui_render_status_banner(FAC_OK, "UI checks completed");

    FacultyMember tmpl;
    faculty_forms_sample_member_template(&tmpl, 99, "FAC999", "Prof. Sample", 1, "Ph.D.", 18, "active");
    faculty_forms_preview_member(&tmpl);
    faculty_forms_allocation_preview(1, 310, "Sem1", 4);
    faculty_forms_leave_preview(1, "2026-12-28", "Workshop");
    faculty_forms_transfer_preview(1, 3);
    faculty_forms_detail_view(1);
    faculty_forms_check_date_sheet(1, "2026-12-28");
    faculty_forms_term_load_sheet(1, "Sem1");
    faculty_forms_print_roster_compact();
    faculty_forms_print_assignment_ledger();
    faculty_forms_print_leave_ledger();

    faculty_reports_workload_summary("Sem1");
    faculty_reports_leave_summary();
    faculty_reports_dept_summary();
    faculty_reports_filtered_workload("Sem1", 0, 20);
    faculty_reports_over_capacity_list("Sem1");
    faculty_reports_under_capacity_list("Sem1", 10);
    faculty_reports_leaves_by_department(2);
    faculty_reports_leaves_by_date("2026-12-22");
    faculty_reports_term_comparison("Sem1", "Sem2");
    faculty_reports_status_breakdown();
    faculty_reports_executive_digest("Sem1");

    faculty_print_schedule(1);
    faculty_show();
}

static void test_mysql_integration(void) {
    printf("\n--- Running test_mysql_integration ---\n");
    const char *env_pass = getenv("MYSQL_ROOT_PASSWORD");
    char pass_buf[128] = {0};

    if (env_pass && env_pass[0] != '\0') {
        snprintf(pass_buf, sizeof(pass_buf), "%s", env_pass);
    } else {
        printf("Enter MySQL root password (or press Enter to skip live MySQL test): ");
        fflush(stdout);
        if (fgets(pass_buf, sizeof(pass_buf), stdin) != NULL) {
            pass_buf[strcspn(pass_buf, "\r\n")] = '\0';
        }
    }

    if (pass_buf[0] == '\0') {
        printf("[SKIP] No MySQL password supplied; skipping live MySQL save/load.\n");
        CHECK(fac_status_label(FAC_OK) != NULL, "status label check");
        return;
    }

    fac_db_print_connection_info("localhost", "root", "college_s24_faculty", 3306);
    int ping_ok = fac_db_ping("localhost", "root", pass_buf, "college_s24_faculty", 3306);
    CHECK(ping_ok == 1, "MySQL ping succeeds");

    faculty_seed_sample_data();
    int f_cnt = faculty_get_count();
    int a_cnt = faculty_get_assignment_count();
    int u_cnt = faculty_get_unavailable_count();

    FacStatus save_st = faculty_save_mysql("localhost", "root", pass_buf, "college_s24_faculty", 3306);
    CHECK(save_st == FAC_OK, "faculty_save_mysql returns FAC_OK");

    faculty_data_reset();
    CHECK(faculty_get_count() == 0, "cleared before MySQL load");

    FacStatus load_st = faculty_load_mysql("localhost", "root", pass_buf, "college_s24_faculty", 3306);
    CHECK(load_st == FAC_OK, "faculty_load_mysql returns FAC_OK");
    CHECK(faculty_get_count() == f_cnt, "loaded faculty count matches");
    CHECK(faculty_get_assignment_count() == a_cnt, "loaded assignment count matches");
    CHECK(faculty_get_unavailable_count() == u_cnt, "loaded unavailable count matches");

    int db_fac_rows = fac_db_table_row_count("localhost", "root", pass_buf, "college_s24_faculty", 3306, "faculty_members");
    CHECK(db_fac_rows == f_cnt, "DB table row count matches");

    memset(pass_buf, 0, sizeof(pass_buf));
}

int main(void) {
    test_rules_validation();
    test_core_actions();
    test_flow_and_recovery();
    test_file_and_csv();
    test_ui_forms_reports();
    test_mysql_integration();

    printf("\n========================================\n");
    printf("Tests Passed: %d / %d\n", g_tests_passed, g_tests_run);
    printf("========================================\n");
    return (g_tests_passed == g_tests_run) ? 0 : 1;
}
