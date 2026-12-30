#include "student.h"
#include <mysql.h>
#include <stdio.h>
#include <string.h>

/* Helpers from student_rules.c */
StudentStatusCode student_rule_can_change_status(StudentLifecycle current,
                                                 StudentLifecycle target,
                                                 int active_enrolments);
const char *student_status_to_string(StudentLifecycle state);

/* Helpers from student_core.c */
MYSQL *student_core_get_connection(void);

/* Helpers from student_db.c */
StudentStatusCode student_db_log_edit(MYSQL *conn, int student_id, const char *field_name,
                                      const char *old_val, const char *new_val);
StudentStatusCode student_db_update_status(MYSQL *conn, int student_id,
                                           const char *old_status, const char *new_status);

/*
 * Partner hook for Student 28 (Course registration).
 * During standalone testing, student_test.c can set a simulated active count
 * or replace this lookup when integrating with s28_reg.
 */
static int g_mock_active_enrolments = 0;

void student_flow_set_mock_enrolments(int count) {
    g_mock_active_enrolments = (count < 0) ? 0 : count;
}

static int query_partner_active_enrolments(int student_id, char *blocker_out, size_t blocker_size) {
    (void)student_id;
    if (g_mock_active_enrolments > 0 && blocker_out != NULL && blocker_size > 0) {
        snprintf(blocker_out, blocker_size,
                 "Cannot archive: %d active course enrolment(s) found in module 28.",
                 g_mock_active_enrolments);
    }
    return g_mock_active_enrolments;
}

/* Action 4: Stage a field edit onto the unsaved EditStack for old-value preview */
StudentStatusCode student_flow_stage_edit(EditStack *stack, int student_id,
                                          const char *field_name,
                                          const char *old_val, const char *new_val,
                                          const char *timestamp) {
    if (stack == NULL || student_id <= 0 || field_name == NULL ||
        old_val == NULL || new_val == NULL) {
        return STU_ERR_INVALID;
    }
    if (strcmp(old_val, new_val) == 0) {
        return STU_OK; /* No change to stage */
    }
    return edit_stack_push(stack, student_id, field_name, old_val, new_val, timestamp);
}

/* Action 4: Format a preview of the most recent unsaved edit (old -> new) */
StudentStatusCode student_flow_preview_top_edit(const EditStack *stack,
                                                char *out_buf, size_t out_size) {
    if (stack == NULL || out_buf == NULL || out_size == 0) {
        return STU_ERR_INVALID;
    }
    if (stack->top == NULL) {
        snprintf(out_buf, out_size, "No unsaved edits.");
        return STU_ERR_NOT_FOUND;
    }
    snprintf(out_buf, out_size, "[Student %d] %s: '%s' -> '%s'",
             stack->top->student_id,
             stack->top->field_name,
             stack->top->old_value,
             stack->top->new_value);
    return STU_OK;
}

/* Action 4: Undo the most recent unsaved edit from the stack */
StudentStatusCode student_flow_undo_edit(EditStack *stack, EditStackNode *undone_out) {
    if (stack == NULL) {
        return STU_ERR_INVALID;
    }
    return edit_stack_pop(stack, undone_out);
}

/* Action 4: Commit all staged edits on the stack into student_edits */
StudentStatusCode student_flow_commit_edits(MYSQL *conn, EditStack *stack, int *out_committed) {
    EditStackNode item;
    int committed = 0;

    if (conn == NULL || stack == NULL) {
        return STU_ERR_INVALID;
    }

    while (stack->top != NULL) {
        if (edit_stack_pop(stack, &item) != STU_OK) {
            break;
        }
        if (student_db_log_edit(conn, item.student_id, item.field_name,
                                item.old_value, item.new_value) != STU_OK) {
            if (out_committed != NULL) {
                *out_committed = committed;
            }
            return STU_ERR_DB;
        }
        committed++;
    }

    if (out_committed != NULL) {
        *out_committed = committed;
    }
    return STU_OK;
}

/* Action 5: Validate and update a student's lifecycle state */
StudentStatusCode student_flow_change_status(MYSQL *conn, int student_id,
                                             StudentLifecycle current,
                                             StudentLifecycle target,
                                             char *blocker_summary, size_t summary_size) {
    int active_enrolments = 0;
    StudentStatusCode rc;

    if (conn == NULL || student_id <= 0) {
        return STU_ERR_INVALID;
    }

    if (target == STU_STATE_ARCHIVED) {
        active_enrolments = query_partner_active_enrolments(student_id, blocker_summary, summary_size);
    }

    rc = student_rule_can_change_status(current, target, active_enrolments);
    if (rc != STU_OK) {
        return rc;
    }

    return student_db_update_status(conn, student_id,
                                    student_status_to_string(current),
                                    student_status_to_string(target));
}

/* Public contract function from student.h: Archive a student (checks module 28 first) */
StudentStatusCode student_archive(int student_id, char *blocker_summary, size_t summary_size) {
    MYSQL *conn = student_core_get_connection();
    if (student_id <= 0) {
        return STU_ERR_INVALID;
    }
    if (conn == NULL) {
        if (blocker_summary != NULL && summary_size > 0) {
            snprintf(blocker_summary, summary_size, "Database connection unavailable.");
        }
        return STU_ERR_DB;
    }
    return student_flow_change_status(conn, student_id, STU_STATE_ACTIVE,
                                      STU_STATE_ARCHIVED, blocker_summary, summary_size);
}

/* Action 6: Build a chronological profile summary combining partner lookups */
StudentStatusCode student_flow_build_profile_summary(const Student *stu,
                                                     int active_enrolments,
                                                     long balance_paise,
                                                     char *out_buf, size_t out_size) {
    long rupees;
    long paise;

    if (stu == NULL || out_buf == NULL || out_size == 0) {
        return STU_ERR_INVALID;
    }

    rupees = balance_paise / 100;
    paise = balance_paise % 100;
    if (paise < 0) paise = -paise;

    snprintf(out_buf, out_size,
             "Student ID: %d | Roll: %s | Name: %s | Cohort: %d | Status: %s | "
             "Active Enrolments (M28): %d | Fee Balance (M33): Rs %ld.%02ld",
             stu->id, stu->roll_no, stu->name, stu->entry_year,
             student_status_to_string(stu->status),
             active_enrolments, rupees, paise);

    return STU_OK;
}
