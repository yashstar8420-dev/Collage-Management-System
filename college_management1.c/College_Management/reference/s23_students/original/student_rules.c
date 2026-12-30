#include "student.h"
#include <ctype.h>
#include <string.h>

const char *student_status_to_string(StudentLifecycle state) {
    switch (state) {
        case STU_STATE_ACTIVE:    return "active";
        case STU_STATE_PAUSED:    return "paused";
        case STU_STATE_GRADUATED: return "graduated";
        case STU_STATE_ARCHIVED:  return "archived";
        default:                  return "active";
    }
}

StudentLifecycle student_status_from_string(const char *str) {
    if (str == NULL) return STU_STATE_ACTIVE;
    if (strcmp(str, "paused") == 0)    return STU_STATE_PAUSED;
    if (strcmp(str, "graduated") == 0) return STU_STATE_GRADUATED;
    if (strcmp(str, "archived") == 0)  return STU_STATE_ARCHIVED;
    return STU_STATE_ACTIVE;
}

StudentStatusCode student_rule_validate_name(const char *name) {
    if (name == NULL || strlen(name) < 2) {
        return STU_ERR_INVALID;
    }
    return STU_OK;
}

StudentStatusCode student_rule_validate_phone(const char *phone) {
    size_t i;
    int digits = 0;

    if (phone == NULL || phone[0] == '\0') {
        return STU_OK; /* Optional: missing phone is allowed and shown in Report 3 */
    }
    for (i = 0; phone[i] != '\0'; i++) {
        if (isdigit((unsigned char)phone[i])) {
            digits++;
        } else if (phone[i] != '+' && phone[i] != '-' && phone[i] != ' ') {
            return STU_ERR_INVALID;
        }
    }
    return (digits >= 7 && digits <= 15) ? STU_OK : STU_ERR_INVALID;
}

StudentStatusCode student_rule_validate_email(const char *email) {
    const char *at;
    const char *dot;

    if (email == NULL || email[0] == '\0') {
        return STU_OK; /* Optional: missing email is allowed and shown in Report 3 */
    }
    at = strchr(email, '@');
    if (at == NULL || at == email) {
        return STU_ERR_INVALID;
    }
    dot = strchr(at + 1, '.');
    if (dot == NULL || dot == at + 1 || dot[1] == '\0') {
        return STU_ERR_INVALID;
    }
    return STU_OK;
}

StudentStatusCode student_rule_validate_department(int department_id) {
    return (department_id > 0) ? STU_OK : STU_ERR_INVALID;
}

StudentStatusCode student_rule_validate_entry_year(int entry_year) {
    return (entry_year >= 2000 && entry_year <= 2100) ? STU_OK : STU_ERR_INVALID;
}

StudentStatusCode student_rule_validate_record(const Student *stu) {
    StudentStatusCode rc;
    if (stu == NULL) return STU_ERR_INVALID;

    rc = student_rule_validate_name(stu->name);
    if (rc != STU_OK) return rc;

    rc = student_rule_validate_phone(stu->phone);
    if (rc != STU_OK) return rc;

    rc = student_rule_validate_email(stu->email);
    if (rc != STU_OK) return rc;

    rc = student_rule_validate_department(stu->department_id);
    if (rc != STU_OK) return rc;

    return student_rule_validate_entry_year(stu->entry_year);
}

int student_rule_is_possible_duplicate(const Student *a, const Student *b) {
    if (a == NULL || b == NULL || a->id == b->id) {
        return 0;
    }
    return (strcmp(a->name, b->name) == 0 && a->entry_year == b->entry_year);
}

StudentStatusCode student_rule_can_change_status(StudentLifecycle current,
                                                 StudentLifecycle target,
                                                 int active_enrolments) {
    if (current == STU_STATE_ARCHIVED && target != STU_STATE_ARCHIVED) {
        return STU_ERR_CONFLICT;
    }
    if (target == STU_STATE_ARCHIVED && active_enrolments > 0) {
        return STU_ERR_CONFLICT;
    }
    return STU_OK;
}
