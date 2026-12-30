#include "student.h"
#include <mysql.h>
#include <stdio.h>
#include <string.h>

/* Validation helpers from student_rules.c */
StudentStatusCode student_rule_validate_name(const char *name);
StudentStatusCode student_rule_validate_phone(const char *phone);
StudentStatusCode student_rule_validate_email(const char *email);
StudentStatusCode student_rule_validate_department(int department_id);
StudentStatusCode student_rule_validate_entry_year(int entry_year);
StudentStatusCode student_rule_validate_record(const Student *stu);
int student_rule_is_possible_duplicate(const Student *a, const Student *b);

/* DB helpers from student_db.c */
StudentStatusCode student_db_find_by_app_id(MYSQL *conn, int application_id, Student *out);
StudentStatusCode student_db_insert(MYSQL *conn, const Student *stu, int *out_new_id);
StudentStatusCode student_db_search(MYSQL *conn, const char *query, int entry_year, StudentNode **out_list);

static MYSQL *g_student_conn = NULL;

void student_core_set_connection(MYSQL *conn) {
    g_student_conn = conn;
}

MYSQL *student_core_get_connection(void) {
    return g_student_conn;
}

static void generate_roll_no(int entry_year, int application_id, char *out, size_t out_size) {
    snprintf(out, out_size, "CS%04d-%04d", entry_year, application_id);
}

StudentStatusCode student_core_enroll_full(MYSQL *conn, int application_id, const char *name,
                                           const char *phone, const char *email,
                                           int department_id, int entry_year,
                                           char *out_roll_no, size_t out_size, int *out_student_id) {
    Student existing;
    Student stu;
    StudentStatusCode rc;
    int new_id = 0;

    if (conn == NULL || application_id <= 0 || out_roll_no == NULL || out_size < 16) {
        return STU_ERR_INVALID;
    }

    memset(&existing, 0, sizeof(existing));
    rc = student_db_find_by_app_id(conn, application_id, &existing);
    if (rc == STU_OK) {
        strncpy(out_roll_no, existing.roll_no, out_size - 1);
        out_roll_no[out_size - 1] = '\0';
        if (out_student_id != NULL) {
            *out_student_id = existing.id;
        }
        return STU_OK;
    }
    if (rc != STU_ERR_NOT_FOUND) {
        return rc;
    }

    memset(&stu, 0, sizeof(stu));
    stu.application_id = application_id;
    generate_roll_no(entry_year, application_id, stu.roll_no, sizeof(stu.roll_no));

    if (name != NULL) {
        strncpy(stu.name, name, STU_NAME_LEN - 1);
    }
    if (phone != NULL) {
        strncpy(stu.phone, phone, STU_PHONE_LEN - 1);
    }
    if (email != NULL) {
        strncpy(stu.email, email, STU_EMAIL_LEN - 1);
    }
    stu.department_id = department_id;
    stu.entry_year = entry_year;
    stu.status = STU_STATE_ACTIVE;

    rc = student_rule_validate_record(&stu);
    if (rc != STU_OK) {
        return rc;
    }

    rc = student_db_insert(conn, &stu, &new_id);
    if (rc != STU_OK) {
        return rc;
    }

    strncpy(out_roll_no, stu.roll_no, out_size - 1);
    out_roll_no[out_size - 1] = '\0';
    if (out_student_id != NULL) {
        *out_student_id = new_id;
    }
    return STU_OK;
}

StudentStatusCode student_enroll(int application_id, char *out_roll_no, size_t out_size, int *out_student_id) {
    Student existing;
    StudentStatusCode rc;

    if (g_student_conn == NULL || application_id <= 0 || out_roll_no == NULL || out_size == 0) {
        return STU_ERR_INVALID;
    }

    memset(&existing, 0, sizeof(existing));
    rc = student_db_find_by_app_id(g_student_conn, application_id, &existing);
    if (rc == STU_OK) {
        strncpy(out_roll_no, existing.roll_no, out_size - 1);
        out_roll_no[out_size - 1] = '\0';
        if (out_student_id != NULL) {
            *out_student_id = existing.id;
        }
        return STU_OK;
    }
    return rc;
}

StudentStatusCode student_core_validate_contacts(const char *phone, const char *email,
                                                 int department_id, int entry_year) {
    StudentStatusCode rc;

    rc = student_rule_validate_phone(phone);
    if (rc != STU_OK) return rc;

    rc = student_rule_validate_email(email);
    if (rc != STU_OK) return rc;

    rc = student_rule_validate_department(department_id);
    if (rc != STU_OK) return rc;

    return student_rule_validate_entry_year(entry_year);
}

StudentStatusCode student_search(const char *query, int entry_year, StudentNode **out_list) {
    if (g_student_conn == NULL || out_list == NULL) {
        return STU_ERR_INVALID;
    }
    return student_db_search(g_student_conn, query, entry_year, out_list);
}

int student_core_count_duplicates(const StudentNode *head) {
    const StudentNode *a;
    const StudentNode *b;
    int dup_pairs = 0;

    for (a = head; a != NULL; a = a->next) {
        for (b = a->next; b != NULL; b = b->next) {
            if (student_rule_is_possible_duplicate(&a->data, &b->data)) {
                dup_pairs++;
            }
        }
    }
    return dup_pairs;
}
