#include "student.h"
#include <mysql.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Helpers from student_core.c, student_flow.c, and student_reports.c */
void student_core_set_connection(MYSQL *conn);
StudentStatusCode student_core_enroll_full(MYSQL *conn, int application_id, const char *name,
                                           const char *phone, const char *email,
                                           int department_id, int entry_year,
                                           char *out_roll_no, size_t out_size, int *out_student_id);
void student_flow_set_mock_enrolments(int count);
StudentStatusCode student_flow_stage_edit(EditStack *stack, int student_id,
                                          const char *field_name,
                                          const char *old_val, const char *new_val,
                                          const char *timestamp);
StudentStatusCode student_flow_preview_top_edit(const EditStack *stack,
                                                char *out_buf, size_t out_size);
StudentStatusCode student_flow_undo_edit(EditStack *stack, EditStackNode *undone_out);
StudentStatusCode student_flow_commit_edits(MYSQL *conn, EditStack *stack, int *out_committed);
StudentStatusCode student_flow_build_profile_summary(const Student *stu,
                                                     int active_enrolments,
                                                     long balance_paise,
                                                     char *out_buf, size_t out_size);
StudentStatusCode student_report_cohort_size(MYSQL *conn, char *out_buf, size_t out_size, int *out_total);
StudentStatusCode student_report_paused(MYSQL *conn, char *out_buf, size_t out_size, int *out_total);
StudentStatusCode student_report_missing_contacts(MYSQL *conn, char *out_buf, size_t out_size, int *out_total);

int main(void) {
    MYSQL *conn;
    const char *host = "localhost";
    const char *user = "root";
    const char *pass = "REPLACE_WITH_ENV_PASSWORD"; 
    const char *db   = "college_lab";

    char roll1[STU_ROLL_LEN] = {0};
    char roll2[STU_ROLL_LEN] = {0};
    char roll3[STU_ROLL_LEN] = {0};
    int id1 = 0, id2 = 0, id3 = 0;

    StudentNode *results = NULL;
    StudentNode *curr = NULL;
    EditStack edits;
    EditStackNode undone;
    char buf[2048];
    int total = 0;
    int committed = 0;
    StudentStatusCode rc;

    conn = mysql_init(NULL);
    if (conn == NULL) {
        fprintf(stderr, "mysql_init() failed\n");
        return 1;
    }

    if (mysql_real_connect(conn, host, user, pass, db, 3306, NULL, 0) == NULL) {
        fprintf(stderr, "MySQL connection failed: %s\n", mysql_error(conn));
        mysql_close(conn);
        return 1;
    }

    student_core_set_connection(conn);
    printf("Connected to MySQL database '%s'.\n", db);

    /* Open module UI banner */
    student_show();

    /* TEST A: Convert one application twice -> reuse original student ID */
    printf("\n--- Test A: Idempotent Application Conversion ---\n");
    rc = student_core_enroll_full(conn, 5001, "Aarav Sharma", "9876543210",
                                  "aarav@college.edu", 1, 2026,
                                  roll1, sizeof(roll1), &id1);
    printf("First convert  (app 5001): rc=%d id=%d roll=%s\n", rc, id1, roll1);

    rc = student_core_enroll_full(conn, 5001, "Aarav Sharma", "9876543210",
                                  "aarav@college.edu", 1, 2026,
                                  roll2, sizeof(roll2), &id2);
    printf("Second convert (app 5001): rc=%d id=%d roll=%s\n", rc, id2, roll2);
    printf("PASS? %s\n", (id1 == id2 && strcmp(roll1, roll2) == 0) ? "YES" : "NO");

    /* TEST B: Two students share a name -> both roll numbers shown sorted */
    printf("\n--- Test B: Duplicate Name Search (Sorted Linked List) ---\n");
    student_core_enroll_full(conn, 5002, "Aarav Sharma", "", "", 1, 2026,
                             roll3, sizeof(roll3), &id3);
    rc = student_search("Aarav", 0, &results);
    printf("Search 'Aarav' rc=%d:\n", rc);
    for (curr = results; curr != NULL; curr = curr->next) {
        printf("  ID=%d | Roll=%s | Name=%s | Phone='%s'\n",
               curr->data.id, curr->data.roll_no, curr->data.name, curr->data.phone);
    }
    student_list_free(&results);

    /* TEST C: Archive a student taking a course -> refuse and show blocker */
    printf("\n--- Test C: Block Archival With Active Enrolment ---\n");
    student_flow_set_mock_enrolments(2);
    rc = student_archive(id1, buf, sizeof(buf));
    printf("Archive rc=%d (expected STU_ERR_CONFLICT=%d)\n", rc, STU_ERR_CONFLICT);
    printf("Message: %s\n", buf);
    student_flow_set_mock_enrolments(0);

    /* TEST D: EditStack preview, undo, and commit */
    printf("\n--- Test D: Unsaved Edit Stack ---\n");
    edit_stack_init(&edits);
    student_flow_stage_edit(&edits, id1, "phone", "9876543210", "9999900000", "2026-12-17");
    student_flow_stage_edit(&edits, id1, "email", "aarav@college.edu", "bad-edit@x.com", "2026-12-17");
    student_flow_preview_top_edit(&edits, buf, sizeof(buf));
    printf("Top staged edit: %s\n", buf);
    student_flow_undo_edit(&edits, &undone);
    printf("Undid field: %s\n", undone.field_name);
    student_flow_commit_edits(conn, &edits, &committed);
    printf("Committed %d edit(s) to student_edits.\n", committed);
    edit_stack_clear(&edits);

    /* TEST E: Three Required Reports */
    printf("\n--- Test E: Reports ---\n");
    student_report_cohort_size(conn, buf, sizeof(buf), &total);
    printf("%s\n", buf);
    student_report_paused(conn, buf, sizeof(buf), &total);
    printf("%s\n", buf);
    student_report_missing_contacts(conn, buf, sizeof(buf), &total);
    printf("%s\n", buf);

    mysql_close(conn);
    printf("All tests finished.\n");
    return 0;
}
