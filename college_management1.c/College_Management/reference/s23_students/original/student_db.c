#include "student.h"
#include <mysql.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Helpers from student_rules.c */
const char *student_status_to_string(StudentLifecycle state);
StudentLifecycle student_status_from_string(const char *str);

/* Action 1 helper: Find an existing student by application_id (prevents duplicate conversion) */
StudentStatusCode student_db_find_by_app_id(MYSQL *conn, int application_id, Student *out) {
    MYSQL_STMT *stmt;
    MYSQL_BIND param[1];
    MYSQL_BIND result[9];
    const char *sql =
        "SELECT id, application_id, roll_no, name, IFNULL(phone,''), IFNULL(email,''), "
        "department_id, entry_year, status FROM students WHERE application_id = ?";

    int id = 0, app_id = 0, dept_id = 0, entry_year = 0;
    char roll_no[STU_ROLL_LEN] = {0};
    char name[STU_NAME_LEN] = {0};
    char phone[STU_PHONE_LEN] = {0};
    char email[STU_EMAIL_LEN] = {0};
    char status_str[24] = {0};
    unsigned long lens[9] = {0};
    int fetch_rc;

    if (conn == NULL || out == NULL || application_id <= 0) {
        return STU_ERR_INVALID;
    }

    stmt = mysql_stmt_init(conn);
    if (stmt == NULL) return STU_ERR_DB;

    if (mysql_stmt_prepare(stmt, sql, (unsigned long)strlen(sql)) != 0) {
        mysql_stmt_close(stmt);
        return STU_ERR_DB;
    }

    memset(param, 0, sizeof(param));
    param[0].buffer_type = MYSQL_TYPE_LONG;
    param[0].buffer = &application_id;
    mysql_stmt_bind_param(stmt, param);

    if (mysql_stmt_execute(stmt) != 0) {
        mysql_stmt_close(stmt);
        return STU_ERR_DB;
    }

    memset(result, 0, sizeof(result));
    result[0].buffer_type = MYSQL_TYPE_LONG;
    result[0].buffer = &id;

    result[1].buffer_type = MYSQL_TYPE_LONG;
    result[1].buffer = &app_id;

    result[2].buffer_type = MYSQL_TYPE_STRING;
    result[2].buffer = roll_no;
    result[2].buffer_length = sizeof(roll_no);
    result[2].length = &lens[2];

    result[3].buffer_type = MYSQL_TYPE_STRING;
    result[3].buffer = name;
    result[3].buffer_length = sizeof(name);
    result[3].length = &lens[3];

    result[4].buffer_type = MYSQL_TYPE_STRING;
    result[4].buffer = phone;
    result[4].buffer_length = sizeof(phone);
    result[4].length = &lens[4];

    result[5].buffer_type = MYSQL_TYPE_STRING;
    result[5].buffer = email;
    result[5].buffer_length = sizeof(email);
    result[5].length = &lens[5];

    result[6].buffer_type = MYSQL_TYPE_LONG;
    result[6].buffer = &dept_id;

    result[7].buffer_type = MYSQL_TYPE_LONG;
    result[7].buffer = &entry_year;

    result[8].buffer_type = MYSQL_TYPE_STRING;
    result[8].buffer = status_str;
    result[8].buffer_length = sizeof(status_str);
    result[8].length = &lens[8];

    mysql_stmt_bind_result(stmt, result);
    mysql_stmt_store_result(stmt);

    fetch_rc = mysql_stmt_fetch(stmt);
    mysql_stmt_close(stmt);

    if (fetch_rc == MYSQL_NO_DATA) {
        return STU_ERR_NOT_FOUND;
    }
    if (fetch_rc != 0 && fetch_rc != MYSQL_DATA_TRUNCATED) {
        return STU_ERR_DB;
    }

    out->id = id;
    out->application_id = app_id;
    strncpy(out->roll_no, roll_no, STU_ROLL_LEN - 1);
    out->roll_no[STU_ROLL_LEN - 1] = '\0';
    strncpy(out->name, name, STU_NAME_LEN - 1);
    out->name[STU_NAME_LEN - 1] = '\0';
    strncpy(out->phone, phone, STU_PHONE_LEN - 1);
    out->phone[STU_PHONE_LEN - 1] = '\0';
    strncpy(out->email, email, STU_EMAIL_LEN - 1);
    out->email[STU_EMAIL_LEN - 1] = '\0';
    out->department_id = dept_id;
    out->entry_year = entry_year;
    out->status = student_status_from_string(status_str);

    return STU_OK;
}

/* Action 1 & 2: Insert a new student row using parameter binding */
StudentStatusCode student_db_insert(MYSQL *conn, const Student *stu, int *out_new_id) {
    MYSQL_STMT *stmt;
    MYSQL_BIND param[8];
    const char *sql =
        "INSERT INTO students (application_id, roll_no, name, phone, email, department_id, entry_year, status) "
        "VALUES (?, ?, ?, ?, ?, ?, ?, ?)";
    const char *status_str;
    unsigned long roll_len, name_len, phone_len, email_len, status_len;
    int app_id, dept_id, entry_year;

    if (conn == NULL || stu == NULL) {
        return STU_ERR_INVALID;
    }

    status_str = student_status_to_string(stu->status);
    roll_len = (unsigned long)strlen(stu->roll_no);
    name_len = (unsigned long)strlen(stu->name);
    phone_len = (unsigned long)strlen(stu->phone);
    email_len = (unsigned long)strlen(stu->email);
    status_len = (unsigned long)strlen(status_str);
    app_id = stu->application_id;
    dept_id = stu->department_id;
    entry_year = stu->entry_year;

    stmt = mysql_stmt_init(conn);
    if (stmt == NULL) return STU_ERR_DB;

    if (mysql_stmt_prepare(stmt, sql, (unsigned long)strlen(sql)) != 0) {
        mysql_stmt_close(stmt);
        return STU_ERR_DB;
    }

    memset(param, 0, sizeof(param));
    param[0].buffer_type = MYSQL_TYPE_LONG;
    param[0].buffer = &app_id;

    param[1].buffer_type = MYSQL_TYPE_STRING;
    param[1].buffer = (void *)stu->roll_no;
    param[1].buffer_length = roll_len;

    param[2].buffer_type = MYSQL_TYPE_STRING;
    param[2].buffer = (void *)stu->name;
    param[2].buffer_length = name_len;

    param[3].buffer_type = MYSQL_TYPE_STRING;
    param[3].buffer = (void *)stu->phone;
    param[3].buffer_length = phone_len;

    param[4].buffer_type = MYSQL_TYPE_STRING;
    param[4].buffer = (void *)stu->email;
    param[4].buffer_length = email_len;

    param[5].buffer_type = MYSQL_TYPE_LONG;
    param[5].buffer = &dept_id;

    param[6].buffer_type = MYSQL_TYPE_LONG;
    param[6].buffer = &entry_year;

    param[7].buffer_type = MYSQL_TYPE_STRING;
    param[7].buffer = (void *)status_str;
    param[7].buffer_length = status_len;

    mysql_stmt_bind_param(stmt, param);

    if (mysql_stmt_execute(stmt) != 0) {
        unsigned int err = mysql_stmt_errno(stmt);
        mysql_stmt_close(stmt);
        if (err == 1062) return STU_ERR_CONFLICT; /* Duplicate entry */
        return STU_ERR_DB;
    }

    if (out_new_id != NULL) {
        *out_new_id = (int)mysql_stmt_insert_id(stmt);
    }
    mysql_stmt_close(stmt);
    return STU_OK;
}

/* Action 3: Search by roll_no, name prefix, or entry_year into sorted linked list */
StudentStatusCode student_db_search(MYSQL *conn, const char *query, int entry_year, StudentNode **out_list) {
    MYSQL_STMT *stmt;
    MYSQL_BIND param4[4];
    MYSQL_BIND result[9];
    const char *sql =
        "SELECT id, application_id, roll_no, name, IFNULL(phone,''), IFNULL(email,''), "
        "department_id, entry_year, status FROM students "
        "WHERE (roll_no LIKE ? OR name LIKE ?) AND (? = 0 OR entry_year = ?)";
    char like_buf[STU_NAME_LEN + 2];
    unsigned long like_len;

    int id = 0, app_id = 0, dept_id = 0, yr = 0;
    char roll_no[STU_ROLL_LEN] = {0};
    char name[STU_NAME_LEN] = {0};
    char phone[STU_PHONE_LEN] = {0};
    char email[STU_EMAIL_LEN] = {0};
    char status_str[24] = {0};
    unsigned long lens[9] = {0};

    if (conn == NULL || out_list == NULL) {
        return STU_ERR_INVALID;
    }
    *out_list = NULL;

    if (query != NULL && query[0] != '\0') {
        snprintf(like_buf, sizeof(like_buf), "%s%%", query);
    } else {
        strcpy(like_buf, "%");
    }
    like_len = (unsigned long)strlen(like_buf);

    stmt = mysql_stmt_init(conn);
    if (stmt == NULL) return STU_ERR_DB;

    if (mysql_stmt_prepare(stmt, sql, (unsigned long)strlen(sql)) != 0) {
        mysql_stmt_close(stmt);
        return STU_ERR_DB;
    }

    memset(param4, 0, sizeof(param4));
    param4[0].buffer_type = MYSQL_TYPE_STRING;
    param4[0].buffer = like_buf;
    param4[0].buffer_length = like_len;

    param4[1].buffer_type = MYSQL_TYPE_STRING;
    param4[1].buffer = like_buf;
    param4[1].buffer_length = like_len;

    param4[2].buffer_type = MYSQL_TYPE_LONG;
    param4[2].buffer = &entry_year;

    param4[3].buffer_type = MYSQL_TYPE_LONG;
    param4[3].buffer = &entry_year;

    mysql_stmt_bind_param(stmt, param4);

    if (mysql_stmt_execute(stmt) != 0) {
        mysql_stmt_close(stmt);
        return STU_ERR_DB;
    }

    memset(result, 0, sizeof(result));
    result[0].buffer_type = MYSQL_TYPE_LONG;
    result[0].buffer = &id;
    result[1].buffer_type = MYSQL_TYPE_LONG;
    result[1].buffer = &app_id;
    result[2].buffer_type = MYSQL_TYPE_STRING;
    result[2].buffer = roll_no;
    result[2].buffer_length = sizeof(roll_no);
    result[2].length = &lens[2];
    result[3].buffer_type = MYSQL_TYPE_STRING;
    result[3].buffer = name;
    result[3].buffer_length = sizeof(name);
    result[3].length = &lens[3];
    result[4].buffer_type = MYSQL_TYPE_STRING;
    result[4].buffer = phone;
    result[4].buffer_length = sizeof(phone);
    result[4].length = &lens[4];
    result[5].buffer_type = MYSQL_TYPE_STRING;
    result[5].buffer = email;
    result[5].buffer_length = sizeof(email);
    result[5].length = &lens[5];
    result[6].buffer_type = MYSQL_TYPE_LONG;
    result[6].buffer = &dept_id;
    result[7].buffer_type = MYSQL_TYPE_LONG;
    result[7].buffer = &yr;
    result[8].buffer_type = MYSQL_TYPE_STRING;
    result[8].buffer = status_str;
    result[8].buffer_length = sizeof(status_str);
    result[8].length = &lens[8];

    mysql_stmt_bind_result(stmt, result);
    mysql_stmt_store_result(stmt);

    while (mysql_stmt_fetch(stmt) == 0) {
        Student s;
        memset(&s, 0, sizeof(s));
        s.id = id;
        s.application_id = app_id;
        strncpy(s.roll_no, roll_no, STU_ROLL_LEN - 1);
        strncpy(s.name, name, STU_NAME_LEN - 1);
        strncpy(s.phone, phone, STU_PHONE_LEN - 1);
        strncpy(s.email, email, STU_EMAIL_LEN - 1);
        s.department_id = dept_id;
        s.entry_year = yr;
        s.status = student_status_from_string(status_str);

        student_list_insert_sorted(out_list, &s);
    }

    mysql_stmt_close(stmt);
    return STU_OK;
}

/* Action 4: Atomically log a field edit into student_edits */
StudentStatusCode student_db_log_edit(MYSQL *conn, int student_id, const char *field_name,
                                      const char *old_val, const char *new_val) {
    MYSQL_STMT *stmt;
    MYSQL_BIND param[4];
    const char *sql =
        "INSERT INTO student_edits (student_id, field_name, old_value, new_value) "
        "VALUES (?, ?, ?, ?)";

    if (conn == NULL || field_name == NULL || old_val == NULL || new_val == NULL) {
        return STU_ERR_INVALID;
    }

    stmt = mysql_stmt_init(conn);
    if (stmt == NULL) return STU_ERR_DB;

    if (mysql_stmt_prepare(stmt, sql, (unsigned long)strlen(sql)) != 0) {
        mysql_stmt_close(stmt);
        return STU_ERR_DB;
    }

    memset(param, 0, sizeof(param));
    param[0].buffer_type = MYSQL_TYPE_LONG;
    param[0].buffer = &student_id;

    param[1].buffer_type = MYSQL_TYPE_STRING;
    param[1].buffer = (void *)field_name;
    param[1].buffer_length = (unsigned long)strlen(field_name);

    param[2].buffer_type = MYSQL_TYPE_STRING;
    param[2].buffer = (void *)old_val;
    param[2].buffer_length = (unsigned long)strlen(old_val);

    param[3].buffer_type = MYSQL_TYPE_STRING;
    param[3].buffer = (void *)new_val;
    param[3].buffer_length = (unsigned long)strlen(new_val);

    mysql_stmt_bind_param(stmt, param);

    if (mysql_stmt_execute(stmt) != 0) {
        mysql_stmt_close(stmt);
        return STU_ERR_DB;
    }

    mysql_stmt_close(stmt);
    return STU_OK;
}

/* Action 4 & 5: Update a student status inside a transaction with edit logging */
StudentStatusCode student_db_update_status(MYSQL *conn, int student_id,
                                           const char *old_status, const char *new_status) {
    MYSQL_STMT *stmt;
    MYSQL_BIND param[2];
    const char *sql = "UPDATE students SET status = ? WHERE id = ?";

    if (conn == NULL || old_status == NULL || new_status == NULL) {
        return STU_ERR_INVALID;
    }

    if (mysql_autocommit(conn, 0) != 0) {
        return STU_ERR_DB;
    }

    stmt = mysql_stmt_init(conn);
    if (stmt == NULL || mysql_stmt_prepare(stmt, sql, (unsigned long)strlen(sql)) != 0) {
        if (stmt) mysql_stmt_close(stmt);
        mysql_rollback(conn);
        mysql_autocommit(conn, 1);
        return STU_ERR_DB;
    }

    memset(param, 0, sizeof(param));
    param[0].buffer_type = MYSQL_TYPE_STRING;
    param[0].buffer = (void *)new_status;
    param[0].buffer_length = (unsigned long)strlen(new_status);

    param[1].buffer_type = MYSQL_TYPE_LONG;
    param[1].buffer = &student_id;

    mysql_stmt_bind_param(stmt, param);

    if (mysql_stmt_execute(stmt) != 0) {
        mysql_stmt_close(stmt);
        mysql_rollback(conn);
        mysql_autocommit(conn, 1);
        return STU_ERR_DB;
    }
    mysql_stmt_close(stmt);

    if (student_db_log_edit(conn, student_id, "status", old_status, new_status) != STU_OK) {
        mysql_rollback(conn);
        mysql_autocommit(conn, 1);
        return STU_ERR_DB;
    }

    mysql_commit(conn);
    mysql_autocommit(conn, 1);
    return STU_OK;
}
