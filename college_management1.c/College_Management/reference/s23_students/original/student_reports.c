#include "student.h"
#include <mysql.h>
#include <stdio.h>
#include <string.h>

/*
 * Report 1: Cohort size (number of students grouped by entry_year)
 */
StudentStatusCode student_report_cohort_size(MYSQL *conn, char *out_buf, size_t out_size, int *out_total) {
    MYSQL_RES *res;
    MYSQL_ROW row;
    const char *sql =
        "SELECT entry_year, COUNT(*) AS cohort_count "
        "FROM students "
        "GROUP BY entry_year "
        "ORDER BY entry_year ASC";
    size_t used = 0;
    int total = 0;

    if (conn == NULL || out_buf == NULL || out_size == 0) {
        return STU_ERR_INVALID;
    }
    out_buf[0] = '\0';

    if (mysql_query(conn, sql) != 0) {
        snprintf(out_buf, out_size, "Error running cohort size report.");
        return STU_ERR_DB;
    }

    res = mysql_store_result(conn);
    if (res == NULL) {
        return STU_ERR_DB;
    }

    used += (size_t)snprintf(out_buf + used, out_size - used,
                             "=== Report 1: Cohort Size ===\n");

    while ((row = mysql_fetch_row(res)) != NULL && used < out_size - 64) {
        const char *year_str = row[0] ? row[0] : "N/A";
        int count = row[1] ? atoi(row[1]) : 0;
        total += count;
        used += (size_t)snprintf(out_buf + used, out_size - used,
                                 "Year %s: %d student(s)\n", year_str, count);
    }

    snprintf(out_buf + used, out_size - used, "Total Students: %d\n", total);
    mysql_free_result(res);

    if (out_total != NULL) {
        *out_total = total;
    }
    return STU_OK;
}

/*
 * Report 2: Paused students (lists roll_no, name, and entry_year)
 */
StudentStatusCode student_report_paused(MYSQL *conn, char *out_buf, size_t out_size, int *out_total) {
    MYSQL_RES *res;
    MYSQL_ROW row;
    const char *sql =
        "SELECT roll_no, name, entry_year "
        "FROM students "
        "WHERE status = 'paused' "
        "ORDER BY name ASC, roll_no ASC";
    size_t used = 0;
    int total = 0;

    if (conn == NULL || out_buf == NULL || out_size == 0) {
        return STU_ERR_INVALID;
    }
    out_buf[0] = '\0';

    if (mysql_query(conn, sql) != 0) {
        snprintf(out_buf, out_size, "Error running paused students report.");
        return STU_ERR_DB;
    }

    res = mysql_store_result(conn);
    if (res == NULL) {
        return STU_ERR_DB;
    }

    used += (size_t)snprintf(out_buf + used, out_size - used,
                             "=== Report 2: Paused Students ===\n");

    while ((row = mysql_fetch_row(res)) != NULL && used < out_size - 128) {
        const char *roll = row[0] ? row[0] : "";
        const char *name = row[1] ? row[1] : "";
        const char *year = row[2] ? row[2] : "";
        total++;
        used += (size_t)snprintf(out_buf + used, out_size - used,
                                 "%s | %s (Cohort %s)\n", roll, name, year);
    }

    if (total == 0 && used < out_size - 40) {
        used += (size_t)snprintf(out_buf + used, out_size - used, "No paused students.\n");
    }
    snprintf(out_buf + used, out_size - used, "Total Paused: %d\n", total);
    mysql_free_result(res);

    if (out_total != NULL) {
        *out_total = total;
    }
    return STU_OK;
}

/*
 * Report 3: Missing contacts (students missing phone or email)
 */
StudentStatusCode student_report_missing_contacts(MYSQL *conn, char *out_buf, size_t out_size, int *out_total) {
    MYSQL_RES *res;
    MYSQL_ROW row;
    const char *sql =
        "SELECT roll_no, name, IFNULL(phone,''), IFNULL(email,'') "
        "FROM students "
        "WHERE phone IS NULL OR phone = '' OR email IS NULL OR email = '' "
        "ORDER BY name ASC, roll_no ASC";
    size_t used = 0;
    int total = 0;

    if (conn == NULL || out_buf == NULL || out_size == 0) {
        return STU_ERR_INVALID;
    }
    out_buf[0] = '\0';

    if (mysql_query(conn, sql) != 0) {
        snprintf(out_buf, out_size, "Error running missing contacts report.");
        return STU_ERR_DB;
    }

    res = mysql_store_result(conn);
    if (res == NULL) {
        return STU_ERR_DB;
    }

    used += (size_t)snprintf(out_buf + used, out_size - used,
                             "=== Report 3: Missing Contacts ===\n");

    while ((row = mysql_fetch_row(res)) != NULL && used < out_size - 128) {
        const char *roll  = row[0] ? row[0] : "";
        const char *name  = row[1] ? row[1] : "";
        const char *phone = (row[2] && row[2][0] != '\0') ? row[2] : "MISSING";
        const char *email = (row[3] && row[3][0] != '\0') ? row[3] : "MISSING";
        total++;
        used += (size_t)snprintf(out_buf + used, out_size - used,
                                 "%s | %s | Phone: %s | Email: %s\n",
                                 roll, name, phone, email);
    }

    if (total == 0 && used < out_size - 48) {
        used += (size_t)snprintf(out_buf + used, out_size - used, "All contacts complete.\n");
    }
    snprintf(out_buf + used, out_size - used, "Total Missing Contacts: %d\n", total);
    mysql_free_result(res);

    if (out_total != NULL) {
        *out_total = total;
    }
    return STU_OK;
}
