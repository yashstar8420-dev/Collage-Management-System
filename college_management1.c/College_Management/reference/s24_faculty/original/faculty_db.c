#include "faculty.h"
#include <mysql.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

const char *fac_status_label(FacStatus st) {
    switch (st) {
        case FAC_OK: return "FAC_OK";
        case FAC_ERR_INVALID_INPUT: return "FAC_ERR_INVALID_INPUT";
        case FAC_ERR_NOT_FOUND: return "FAC_ERR_NOT_FOUND";
        case FAC_ERR_CONFLICT: return "FAC_ERR_CONFLICT";
        case FAC_ERR_DB: return "FAC_ERR_DB";
        case FAC_ERR_FULL: return "FAC_ERR_FULL";
        default: return "FAC_ERR_UNKNOWN";
    }
}

static MYSQL *fac_db_connect(const char *host, const char *user, const char *password,
                              const char *db, unsigned int port) {
    if (fac_is_blank_or_null(host) || fac_is_blank_or_null(user) || fac_is_blank_or_null(db)) {
        return NULL;
    }
    MYSQL *conn = mysql_init(NULL);
    if (!conn) return NULL;

    unsigned int p = (port > 0) ? port : 3306;
    if (mysql_real_connect(conn, host, user, password ? password : "", db, p, NULL, 0) == NULL) {
        fprintf(stderr, "MySQL connection failed: %s\n", mysql_error(conn));
        mysql_close(conn);
        return NULL;
    }
    return conn;
}

int fac_db_ping(const char *host, const char *user, const char *password,
                const char *db, unsigned int port) {
    MYSQL *conn = fac_db_connect(host, user, password, db, port);
    if (!conn) return 0;
    int ok = (mysql_ping(conn) == 0) ? 1 : 0;
    mysql_close(conn);
    return ok;
}

int fac_db_table_row_count(const char *host, const char *user, const char *password,
                          const char *db, unsigned int port, const char *table_name) {
    if (fac_is_blank_or_null(table_name)) return -1;
    if (strcmp(table_name, "faculty_members") != 0 &&
        strcmp(table_name, "teaching_assignments") != 0 &&
        strcmp(table_name, "unavailable_dates") != 0) {
        return -1;
    }

    MYSQL *conn = fac_db_connect(host, user, password, db, port);
    if (!conn) return -1;

    char query[256];
    snprintf(query, sizeof(query), "SELECT COUNT(*) FROM %s", table_name);
    if (mysql_query(conn, query) != 0) {
        mysql_close(conn);
        return -1;
    }
    MYSQL_RES *res = mysql_store_result(conn);
    if (!res) {
        mysql_close(conn);
        return -1;
    }
    MYSQL_ROW row = mysql_fetch_row(res);
    int count = (row && row[0]) ? atoi(row[0]) : -1;
    mysql_free_result(res);
    mysql_close(conn);
    return count;
}

static int fac_exec_escaped_insert_faculty(MYSQL *conn, const FacultyMember *m) {
    char esc_code[65], esc_name[257], esc_qual[257], esc_status[65];
    mysql_real_escape_string(conn, esc_code, m->code, (unsigned long)strlen(m->code));
    mysql_real_escape_string(conn, esc_name, m->name, (unsigned long)strlen(m->name));
    mysql_real_escape_string(conn, esc_qual, m->qualification, (unsigned long)strlen(m->qualification));
    mysql_real_escape_string(conn, esc_status, m->status, (unsigned long)strlen(m->status));

    char sql[1200];
    snprintf(sql, sizeof(sql),
             "INSERT INTO faculty_members (id, code, name, department_id, qualification, hour_limit, status) "
             "VALUES (%d, '%s', '%s', %d, '%s', %d, '%s')",
             m->id, esc_code, esc_name, m->department_id, esc_qual, m->hour_limit, esc_status);
    if (mysql_query(conn, sql) != 0) {
        fprintf(stderr, "MySQL insert faculty error: %s\n", mysql_error(conn));
        return -1;
    }
    return 0;
}

static int fac_exec_escaped_insert_assignment(MYSQL *conn, const TeachingAssignment *a) {
    char esc_term[65];
    mysql_real_escape_string(conn, esc_term, a->term, (unsigned long)strlen(a->term));

    char sql[600];
    snprintf(sql, sizeof(sql),
             "INSERT INTO teaching_assignments (id, faculty_id, course_id, term, hours_week) "
             "VALUES (%d, %d, %d, '%s', %d)",
             a->id, a->faculty_id, a->course_id, esc_term, a->hours_week);
    if (mysql_query(conn, sql) != 0) {
        fprintf(stderr, "MySQL insert assignment error: %s\n", mysql_error(conn));
        return -1;
    }
    return 0;
}

static int fac_exec_escaped_insert_unavailable(MYSQL *conn, const UnavailableDate *u) {
    char esc_day[33], esc_reason[257];
    mysql_real_escape_string(conn, esc_day, u->day_on, (unsigned long)strlen(u->day_on));
    mysql_real_escape_string(conn, esc_reason, u->reason, (unsigned long)strlen(u->reason));

    char sql[700];
    snprintf(sql, sizeof(sql),
             "INSERT INTO unavailable_dates (id, faculty_id, day_on, reason) "
             "VALUES (%d, %d, '%s', '%s')",
             u->id, u->faculty_id, esc_day, esc_reason);
    if (mysql_query(conn, sql) != 0) {
        fprintf(stderr, "MySQL insert unavailable error: %s\n", mysql_error(conn));
        return -1;
    }
    return 0;
}

FacStatus fac_db_sync_faculty_only(const char *host, const char *user, const char *password,
                                   const char *db, unsigned int port) {
    MYSQL *conn = fac_db_connect(host, user, password, db, port);
    if (!conn) return FAC_ERR_DB;

    if (mysql_query(conn, "DELETE FROM faculty_members") != 0) {
        mysql_close(conn);
        return FAC_ERR_DB;
    }
    for (int i = 0; i < g_faculty_count; i++) {
        if (fac_exec_escaped_insert_faculty(conn, &g_faculty[i]) != 0) {
            mysql_close(conn);
            return FAC_ERR_DB;
        }
    }
    mysql_close(conn);
    return FAC_OK;
}

FacStatus fac_db_sync_assignments_only(const char *host, const char *user, const char *password,
                                       const char *db, unsigned int port) {
    MYSQL *conn = fac_db_connect(host, user, password, db, port);
    if (!conn) return FAC_ERR_DB;

    if (mysql_query(conn, "DELETE FROM teaching_assignments") != 0) {
        mysql_close(conn);
        return FAC_ERR_DB;
    }
    for (int i = 0; i < g_assignment_count; i++) {
        if (fac_exec_escaped_insert_assignment(conn, &g_assignments[i]) != 0) {
            mysql_close(conn);
            return FAC_ERR_DB;
        }
    }
    mysql_close(conn);
    return FAC_OK;
}

FacStatus fac_db_sync_unavailable_only(const char *host, const char *user, const char *password,
                                       const char *db, unsigned int port) {
    MYSQL *conn = fac_db_connect(host, user, password, db, port);
    if (!conn) return FAC_ERR_DB;

    if (mysql_query(conn, "DELETE FROM unavailable_dates") != 0) {
        mysql_close(conn);
        return FAC_ERR_DB;
    }
    for (int i = 0; i < g_unavailable_count; i++) {
        if (fac_exec_escaped_insert_unavailable(conn, &g_unavailable[i]) != 0) {
            mysql_close(conn);
            return FAC_ERR_DB;
        }
    }
    mysql_close(conn);
    return FAC_OK;
}

FacStatus faculty_save_mysql(const char *host, const char *user, const char *password,
                              const char *db, unsigned int port) {
    MYSQL *conn = fac_db_connect(host, user, password, db, port);
    if (!conn) {
        return (fac_is_blank_or_null(host) || fac_is_blank_or_null(user) || fac_is_blank_or_null(db))
               ? FAC_ERR_INVALID_INPUT : FAC_ERR_DB;
    }

    if (mysql_query(conn, "DELETE FROM unavailable_dates") != 0 ||
        mysql_query(conn, "DELETE FROM teaching_assignments") != 0 ||
        mysql_query(conn, "DELETE FROM faculty_members") != 0) {
        fprintf(stderr, "MySQL delete error: %s\n", mysql_error(conn));
        mysql_close(conn);
        return FAC_ERR_DB;
    }

    for (int i = 0; i < g_faculty_count; i++) {
        if (fac_exec_escaped_insert_faculty(conn, &g_faculty[i]) != 0) {
            mysql_close(conn);
            return FAC_ERR_DB;
        }
    }
    for (int i = 0; i < g_assignment_count; i++) {
        if (fac_exec_escaped_insert_assignment(conn, &g_assignments[i]) != 0) {
            mysql_close(conn);
            return FAC_ERR_DB;
        }
    }
    for (int i = 0; i < g_unavailable_count; i++) {
        if (fac_exec_escaped_insert_unavailable(conn, &g_unavailable[i]) != 0) {
            mysql_close(conn);
            return FAC_ERR_DB;
        }
    }

    mysql_close(conn);
    return FAC_OK;
}

static void fac_load_faculty_rows(MYSQL *conn) {
    if (mysql_query(conn, "SELECT id, code, name, department_id, qualification, hour_limit, status FROM faculty_members") != 0) {
        return;
    }
    MYSQL_RES *res = mysql_store_result(conn);
    if (!res) return;

    MYSQL_ROW row;
    while ((row = mysql_fetch_row(res)) != NULL && g_faculty_count < MAX_FACULTY) {
        FacultyMember m;
        memset(&m, 0, sizeof(m));
        m.id = row[0] ? atoi(row[0]) : 0;
        snprintf(m.code, sizeof(m.code), "%s", row[1] ? row[1] : "");
        snprintf(m.name, sizeof(m.name), "%s", row[2] ? row[2] : "");
        m.department_id = row[3] ? atoi(row[3]) : 0;
        snprintf(m.qualification, sizeof(m.qualification), "%s", row[4] ? row[4] : "");
        m.hour_limit = row[5] ? atoi(row[5]) : 18;
        snprintf(m.status, sizeof(m.status), "%s", row[6] ? row[6] : "active");
        g_faculty[g_faculty_count++] = m;
    }
    mysql_free_result(res);
}

static void fac_load_assignment_rows(MYSQL *conn) {
    if (mysql_query(conn, "SELECT id, faculty_id, course_id, term, hours_week FROM teaching_assignments") != 0) {
        return;
    }
    MYSQL_RES *res = mysql_store_result(conn);
    if (!res) return;

    MYSQL_ROW row;
    while ((row = mysql_fetch_row(res)) != NULL && g_assignment_count < MAX_ASSIGNMENTS) {
        TeachingAssignment a;
        memset(&a, 0, sizeof(a));
        a.id = row[0] ? atoi(row[0]) : 0;
        a.faculty_id = row[1] ? atoi(row[1]) : 0;
        a.course_id = row[2] ? atoi(row[2]) : 0;
        snprintf(a.term, sizeof(a.term), "%s", row[3] ? row[3] : "");
        a.hours_week = row[4] ? atoi(row[4]) : 0;
        g_assignments[g_assignment_count++] = a;
    }
    mysql_free_result(res);
}

static void fac_load_unavailable_rows(MYSQL *conn) {
    if (mysql_query(conn, "SELECT id, faculty_id, day_on, reason FROM unavailable_dates") != 0) {
        return;
    }
    MYSQL_RES *res = mysql_store_result(conn);
    if (!res) return;

    MYSQL_ROW row;
    while ((row = mysql_fetch_row(res)) != NULL && g_unavailable_count < MAX_UNAVAILABLE) {
        UnavailableDate u;
        memset(&u, 0, sizeof(u));
        u.id = row[0] ? atoi(row[0]) : 0;
        u.faculty_id = row[1] ? atoi(row[1]) : 0;
        snprintf(u.day_on, sizeof(u.day_on), "%s", row[2] ? row[2] : "");
        snprintf(u.reason, sizeof(u.reason), "%s", row[3] ? row[3] : "");
        g_unavailable[g_unavailable_count++] = u;
    }
    mysql_free_result(res);
}

FacStatus faculty_load_mysql(const char *host, const char *user, const char *password,
                              const char *db, unsigned int port) {
    MYSQL *conn = fac_db_connect(host, user, password, db, port);
    if (!conn) {
        return (fac_is_blank_or_null(host) || fac_is_blank_or_null(user) || fac_is_blank_or_null(db))
               ? FAC_ERR_INVALID_INPUT : FAC_ERR_DB;
    }

    faculty_data_reset();
    fac_load_faculty_rows(conn);
    fac_load_assignment_rows(conn);
    fac_load_unavailable_rows(conn);
    mysql_close(conn);
    return FAC_OK;
}

void fac_db_print_connection_info(const char *host, const char *user,
                                  const char *db, unsigned int port) {
    printf("MySQL Target -> Host: %s | User: %s | DB: %s | Port: %u\n",
           host ? host : "", user ? user : "", db ? db : "",
           (port > 0) ? port : 3306);
}
