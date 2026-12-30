#include "faculty.h"
#include <mysql.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_FACULTY 512
#define MAX_ASSIGNMENTS 2048
#define MAX_UNAVAILABLE 2048

static FacultyMember g_faculty[MAX_FACULTY];
static int g_faculty_count = 0;

static TeachingAssignment g_assignments[MAX_ASSIGNMENTS];
static int g_assignment_count = 0;

static UnavailableDate g_unavailable[MAX_UNAVAILABLE];
static int g_unavailable_count = 0;

static int is_blank_or_null(const char *s) {
    if (s == NULL || s[0] == '\0') {
        return 1;
    }
    for (size_t i = 0; s[i] != '\0'; i++) {
        if (s[i] != ' ' && s[i] != '\t' && s[i] != '\n' && s[i] != '\r') {
            return 0;
        }
    }
    return 1;
}

static FacultyMember *faculty_find_by_id(int id) {
    if (id <= 0) {
        return NULL;
    }
    for (int i = 0; i < g_faculty_count; i++) {
        if (g_faculty[i].id == id) {
            return &g_faculty[i];
        }
    }
    return NULL;
}

static int next_faculty_id(void) {
    int max_id = 0;
    for (int i = 0; i < g_faculty_count; i++) {
        if (g_faculty[i].id > max_id) {
            max_id = g_faculty[i].id;
        }
    }
    return max_id + 1;
}

static int next_assignment_id(void) {
    int max_id = 0;
    for (int i = 0; i < g_assignment_count; i++) {
        if (g_assignments[i].id > max_id) {
            max_id = g_assignments[i].id;
        }
    }
    return max_id + 1;
}

static int next_unavailable_id(void) {
    int max_id = 0;
    for (int i = 0; i < g_unavailable_count; i++) {
        if (g_unavailable[i].id > max_id) {
            max_id = g_unavailable[i].id;
        }
    }
    return max_id + 1;
}

static int sum_faculty_hours(int faculty_id, const char *term) {
    int total = 0;
    for (int i = 0; i < g_assignment_count; i++) {
        if (g_assignments[i].faculty_id == faculty_id &&
            strcmp(g_assignments[i].term, term) == 0) {
            total += g_assignments[i].hours_week;
        }
    }
    return total;
}

static int is_date_blocked(int faculty_id, const char *day_on) {
    for (int i = 0; i < g_unavailable_count; i++) {
        if (g_unavailable[i].faculty_id == faculty_id &&
            strcmp(g_unavailable[i].day_on, day_on) == 0) {
            return 1;
        }
    }
    return 0;
}

static void strip_newline(char *s) {
    if (s == NULL) {
        return;
    }
    size_t len = strlen(s);
    while (len > 0 && (s[len - 1] == '\n' || s[len - 1] == '\r')) {
        s[len - 1] = '\0';
        len--;
    }
}

int faculty_show(void) {
    printf("=== Faculty Module (s24_faculty) | Faculty: %d | Assignments: %d | Leaves: %d ===\n",
           g_faculty_count, g_assignment_count, g_unavailable_count);
    for (int i = 0; i < g_faculty_count; i++) {
        printf("  [%d] %s - %s (Dept %d, Limit %d hrs/wk, %s)\n",
               g_faculty[i].id,
               g_faculty[i].code,
               g_faculty[i].name,
               g_faculty[i].department_id,
               g_faculty[i].hour_limit,
               g_faculty[i].status);
    }
    for (int i = 0; i < g_assignment_count; i++) {
        printf("    Assign #%d: Fac %d -> Course %d (%s, %d hrs/wk)\n",
               g_assignments[i].id,
               g_assignments[i].faculty_id,
               g_assignments[i].course_id,
               g_assignments[i].term,
               g_assignments[i].hours_week);
    }
    for (int i = 0; i < g_unavailable_count; i++) {
        printf("    Leave #%d: Fac %d on %s (%s)\n",
               g_unavailable[i].id,
               g_unavailable[i].faculty_id,
               g_unavailable[i].day_on,
               g_unavailable[i].reason);
    }
    return 0;
}

FacStatus faculty_appoint(const FacultyMember *member, int *out_faculty_id) {
    if (member == NULL) {
        return FAC_ERR_INVALID_INPUT;
    }
    if (is_blank_or_null(member->code) || is_blank_or_null(member->name)) {
        return FAC_ERR_INVALID_INPUT;
    }
    if (member->department_id <= 0 || member->hour_limit <= 0) {
        return FAC_ERR_INVALID_INPUT;
    }
    if (is_blank_or_null(member->qualification) || is_blank_or_null(member->status)) {
        return FAC_ERR_INVALID_INPUT;
    }

    int target_id = (member->id > 0) ? member->id : next_faculty_id();
    FacultyMember *existing = faculty_find_by_id(target_id);

    if (existing != NULL) {
        *existing = *member;
        existing->id = target_id;
        existing->code[sizeof(existing->code) - 1] = '\0';
        existing->name[sizeof(existing->name) - 1] = '\0';
        existing->qualification[sizeof(existing->qualification) - 1] = '\0';
        existing->status[sizeof(existing->status) - 1] = '\0';
    } else {
        if (g_faculty_count >= MAX_FACULTY) {
            return FAC_ERR_DB;
        }
        g_faculty[g_faculty_count] = *member;
        g_faculty[g_faculty_count].id = target_id;
        g_faculty[g_faculty_count].code[sizeof(g_faculty[g_faculty_count].code) - 1] = '\0';
        g_faculty[g_faculty_count].name[sizeof(g_faculty[g_faculty_count].name) - 1] = '\0';
        g_faculty[g_faculty_count].qualification[sizeof(g_faculty[g_faculty_count].qualification) - 1] = '\0';
        g_faculty[g_faculty_count].status[sizeof(g_faculty[g_faculty_count].status) - 1] = '\0';
        g_faculty_count++;
    }

    if (out_faculty_id != NULL) {
        *out_faculty_id = target_id;
    }
    return FAC_OK;
}

FacStatus faculty_allocate(int faculty_id, int course_id, const char *term, int hours_week, int *out_new_total_hours) {
    if (faculty_id <= 0 || course_id <= 0 || is_blank_or_null(term) || hours_week <= 0) {
        return FAC_ERR_INVALID_INPUT;
    }
    FacultyMember *m = faculty_find_by_id(faculty_id);
    if (m == NULL) {
        return FAC_ERR_NOT_FOUND;
    }

    int current_hours = sum_faculty_hours(faculty_id, term);
    if (current_hours + hours_week > m->hour_limit) {
        return FAC_ERR_CONFLICT;
    }

    if (g_assignment_count >= MAX_ASSIGNMENTS) {
        return FAC_ERR_DB;
    }

    TeachingAssignment *a = &g_assignments[g_assignment_count];
    a->id = next_assignment_id();
    a->faculty_id = faculty_id;
    a->course_id = course_id;
    snprintf(a->term, sizeof(a->term), "%s", term);
    a->hours_week = hours_week;
    g_assignment_count++;

    if (out_new_total_hours != NULL) {
        *out_new_total_hours = current_hours + hours_week;
    }
    return FAC_OK;
}

FacStatus faculty_available(int faculty_id, const char *day_on, const char *reason, int *out_is_available) {
    if (faculty_id <= 0 || is_blank_or_null(day_on) || is_blank_or_null(reason) || out_is_available == NULL) {
        return FAC_ERR_INVALID_INPUT;
    }
    if (faculty_find_by_id(faculty_id) == NULL) {
        return FAC_ERR_NOT_FOUND;
    }

    if (!is_date_blocked(faculty_id, day_on)) {
        if (g_unavailable_count >= MAX_UNAVAILABLE) {
            return FAC_ERR_DB;
        }
        UnavailableDate *u = &g_unavailable[g_unavailable_count];
        u->id = next_unavailable_id();
        u->faculty_id = faculty_id;
        snprintf(u->day_on, sizeof(u->day_on), "%s", day_on);
        snprintf(u->reason, sizeof(u->reason), "%s", reason);
        g_unavailable_count++;
    }

    *out_is_available = 0;
    return FAC_OK;
}

FacStatus faculty_transfer_dept(int faculty_id, int new_department_id) {
    if (faculty_id <= 0 || new_department_id <= 0) {
        return FAC_ERR_INVALID_INPUT;
    }
    FacultyMember *m = faculty_find_by_id(faculty_id);
    if (m == NULL) {
        return FAC_ERR_NOT_FOUND;
    }
    m->department_id = new_department_id;
    return FAC_OK;
}

int faculty_count_by_dept(int department_id) {
    if (department_id <= 0) {
        return 0;
    }
    int count = 0;
    for (int i = 0; i < g_faculty_count; i++) {
        if (g_faculty[i].department_id == department_id) {
            count++;
        }
    }
    return count;
}

FacStatus faculty_term_hours(int faculty_id, const char *term, int *out_total_hours) {
    if (faculty_id <= 0 || is_blank_or_null(term) || out_total_hours == NULL) {
        return FAC_ERR_INVALID_INPUT;
    }
    if (faculty_find_by_id(faculty_id) == NULL) {
        return FAC_ERR_NOT_FOUND;
    }
    *out_total_hours = sum_faculty_hours(faculty_id, term);
    return FAC_OK;
}

FacStatus faculty_unallocate(int assignment_id) {
    if (assignment_id <= 0) {
        return FAC_ERR_INVALID_INPUT;
    }
    for (int i = 0; i < g_assignment_count; i++) {
        if (g_assignments[i].id == assignment_id) {
            for (int j = i; j < g_assignment_count - 1; j++) {
                g_assignments[j] = g_assignments[j + 1];
            }
            g_assignment_count--;
            return FAC_OK;
        }
    }
    return FAC_ERR_NOT_FOUND;
}

FacStatus faculty_check_date(int faculty_id, const char *day_on, int *out_is_available) {
    if (faculty_id <= 0 || is_blank_or_null(day_on) || out_is_available == NULL) {
        return FAC_ERR_INVALID_INPUT;
    }
    if (faculty_find_by_id(faculty_id) == NULL) {
        return FAC_ERR_NOT_FOUND;
    }
    *out_is_available = is_date_blocked(faculty_id, day_on) ? 0 : 1;
    return FAC_OK;
}

FacStatus faculty_clear_unavailable(int faculty_id, const char *day_on) {
    if (faculty_id <= 0 || is_blank_or_null(day_on)) {
        return FAC_ERR_INVALID_INPUT;
    }
    if (faculty_find_by_id(faculty_id) == NULL) {
        return FAC_ERR_NOT_FOUND;
    }
    for (int i = 0; i < g_unavailable_count; i++) {
        if (g_unavailable[i].faculty_id == faculty_id &&
            strcmp(g_unavailable[i].day_on, day_on) == 0) {
            for (int j = i; j < g_unavailable_count - 1; j++) {
                g_unavailable[j] = g_unavailable[j + 1];
            }
            g_unavailable_count--;
            return FAC_OK;
        }
    }
    return FAC_ERR_NOT_FOUND;
}

FacStatus faculty_find_by_code(const char *code, FacultyMember *out_member) {
    if (is_blank_or_null(code) || out_member == NULL) {
        return FAC_ERR_INVALID_INPUT;
    }
    for (int i = 0; i < g_faculty_count; i++) {
        if (strcmp(g_faculty[i].code, code) == 0) {
            *out_member = g_faculty[i];
            return FAC_OK;
        }
    }
    return FAC_ERR_NOT_FOUND;
}

FacStatus faculty_set_status(int faculty_id, const char *status) {
    if (faculty_id <= 0 || is_blank_or_null(status)) {
        return FAC_ERR_INVALID_INPUT;
    }
    FacultyMember *m = faculty_find_by_id(faculty_id);
    if (m == NULL) {
        return FAC_ERR_NOT_FOUND;
    }
    snprintf(m->status, sizeof(m->status), "%s", status);
    return FAC_OK;
}

FacStatus faculty_set_hour_limit(int faculty_id, int new_hour_limit) {
    if (faculty_id <= 0 || new_hour_limit <= 0) {
        return FAC_ERR_INVALID_INPUT;
    }
    FacultyMember *m = faculty_find_by_id(faculty_id);
    if (m == NULL) {
        return FAC_ERR_NOT_FOUND;
    }
    m->hour_limit = new_hour_limit;
    return FAC_OK;
}

int faculty_print_schedule(int faculty_id) {
    FacultyMember *m = faculty_find_by_id(faculty_id);
    if (m == NULL) {
        printf("Faculty ID %d not found.\n", faculty_id);
        return -1;
    }
    printf("--- Schedule for [%d] %s (%s) | Limit: %d hrs/wk ---\n",
           m->id, m->code, m->name, m->hour_limit);
    for (int i = 0; i < g_assignment_count; i++) {
        if (g_assignments[i].faculty_id == faculty_id) {
            printf("  Course %d (%s): %d hrs/wk\n",
                   g_assignments[i].course_id,
                   g_assignments[i].term,
                   g_assignments[i].hours_week);
        }
    }
    for (int i = 0; i < g_unavailable_count; i++) {
        if (g_unavailable[i].faculty_id == faculty_id) {
            printf("  Blocked %s: %s\n",
                   g_unavailable[i].day_on,
                   g_unavailable[i].reason);
        }
    }
    return 0;
}

FacStatus faculty_save_to_file(const char *filepath) {
    if (is_blank_or_null(filepath)) {
        return FAC_ERR_INVALID_INPUT;
    }
    FILE *fp = fopen(filepath, "w");
    if (fp == NULL) {
        return FAC_ERR_DB;
    }

    fprintf(fp, "FACULTY_COUNT %d\n", g_faculty_count);
    for (int i = 0; i < g_faculty_count; i++) {
        fprintf(fp, "FACULTY|%d|%s|%s|%d|%s|%d|%s\n",
                g_faculty[i].id,
                g_faculty[i].code,
                g_faculty[i].name,
                g_faculty[i].department_id,
                g_faculty[i].qualification,
                g_faculty[i].hour_limit,
                g_faculty[i].status);
    }

    fprintf(fp, "ASSIGNMENT_COUNT %d\n", g_assignment_count);
    for (int i = 0; i < g_assignment_count; i++) {
        fprintf(fp, "ASSIGNMENT|%d|%d|%d|%s|%d\n",
                g_assignments[i].id,
                g_assignments[i].faculty_id,
                g_assignments[i].course_id,
                g_assignments[i].term,
                g_assignments[i].hours_week);
    }

    fprintf(fp, "UNAVAILABLE_COUNT %d\n", g_unavailable_count);
    for (int i = 0; i < g_unavailable_count; i++) {
        fprintf(fp, "UNAVAILABLE|%d|%d|%s|%s\n",
                g_unavailable[i].id,
                g_unavailable[i].faculty_id,
                g_unavailable[i].day_on,
                g_unavailable[i].reason);
    }

    fclose(fp);
    return FAC_OK;
}

FacStatus faculty_load_from_file(const char *filepath) {
    if (is_blank_or_null(filepath)) {
        return FAC_ERR_INVALID_INPUT;
    }
    FILE *fp = fopen(filepath, "r");
    if (fp == NULL) {
        return FAC_ERR_NOT_FOUND;
    }

    g_faculty_count = 0;
    g_assignment_count = 0;
    g_unavailable_count = 0;

    char line[512];
    while (fgets(line, sizeof(line), fp) != NULL) {
        strip_newline(line);
        if (strncmp(line, "FACULTY|", 8) == 0 && g_faculty_count < MAX_FACULTY) {
            FacultyMember m;
            memset(&m, 0, sizeof(m));
            char *tok = strtok(line + 8, "|");
            if (!tok) continue;
            m.id = atoi(tok);
            tok = strtok(NULL, "|");
            if (!tok) continue;
            snprintf(m.code, sizeof(m.code), "%s", tok);
            tok = strtok(NULL, "|");
            if (!tok) continue;
            snprintf(m.name, sizeof(m.name), "%s", tok);
            tok = strtok(NULL, "|");
            if (!tok) continue;
            m.department_id = atoi(tok);
            tok = strtok(NULL, "|");
            if (!tok) continue;
            snprintf(m.qualification, sizeof(m.qualification), "%s", tok);
            tok = strtok(NULL, "|");
            if (!tok) continue;
            m.hour_limit = atoi(tok);
            tok = strtok(NULL, "|");
            if (!tok) continue;
            snprintf(m.status, sizeof(m.status), "%s", tok);

            g_faculty[g_faculty_count++] = m;
        } else if (strncmp(line, "ASSIGNMENT|", 11) == 0 && g_assignment_count < MAX_ASSIGNMENTS) {
            TeachingAssignment a;
            memset(&a, 0, sizeof(a));
            char *tok = strtok(line + 11, "|");
            if (!tok) continue;
            a.id = atoi(tok);
            tok = strtok(NULL, "|");
            if (!tok) continue;
            a.faculty_id = atoi(tok);
            tok = strtok(NULL, "|");
            if (!tok) continue;
            a.course_id = atoi(tok);
            tok = strtok(NULL, "|");
            if (!tok) continue;
            snprintf(a.term, sizeof(a.term), "%s", tok);
            tok = strtok(NULL, "|");
            if (!tok) continue;
            a.hours_week = atoi(tok);

            g_assignments[g_assignment_count++] = a;
        } else if (strncmp(line, "UNAVAILABLE|", 12) == 0 && g_unavailable_count < MAX_UNAVAILABLE) {
            UnavailableDate u;
            memset(&u, 0, sizeof(u));
            char *tok = strtok(line + 12, "|");
            if (!tok) continue;
            u.id = atoi(tok);
            tok = strtok(NULL, "|");
            if (!tok) continue;
            u.faculty_id = atoi(tok);
            tok = strtok(NULL, "|");
            if (!tok) continue;
            snprintf(u.day_on, sizeof(u.day_on), "%s", tok);
            tok = strtok(NULL, "|");
            if (!tok) continue;
            snprintf(u.reason, sizeof(u.reason), "%s", tok);

            g_unavailable[g_unavailable_count++] = u;
        }
    }

    fclose(fp);
    return FAC_OK;
}

int faculty_get_count(void) {
    return g_faculty_count;
}

int faculty_get_assignment_count(void) {
    return g_assignment_count;
}

int faculty_get_unavailable_count(void) {
    return g_unavailable_count;
}

FacStatus faculty_save_mysql(const char *host, const char *user, const char *password, const char *db, unsigned int port) {
    if (is_blank_or_null(host) || is_blank_or_null(user) || is_blank_or_null(db)) {
        return FAC_ERR_INVALID_INPUT;
    }

    MYSQL *conn = mysql_init(NULL);
    if (conn == NULL) {
        return FAC_ERR_DB;
    }

    if (mysql_real_connect(conn, host, user, password ? password : "", db, port, NULL, 0) == NULL) {
        fprintf(stderr, "MySQL connect error: %s\n", mysql_error(conn));
        mysql_close(conn);
        return FAC_ERR_DB;
    }

    if (mysql_query(conn, "DELETE FROM unavailable_dates") != 0 ||
        mysql_query(conn, "DELETE FROM teaching_assignments") != 0 ||
        mysql_query(conn, "DELETE FROM faculty_members") != 0) {
        fprintf(stderr, "MySQL clear error: %s\n", mysql_error(conn));
        mysql_close(conn);
        return FAC_ERR_DB;
    }

    char query[1024];
    for (int i = 0; i < g_faculty_count; i++) {
        snprintf(query, sizeof(query),
                 "INSERT INTO faculty_members (id, code, name, department_id, qualification, hour_limit, status) "
                 "VALUES (%d, '%s', '%s', %d, '%s', %d, '%s')",
                 g_faculty[i].id, g_faculty[i].code, g_faculty[i].name,
                 g_faculty[i].department_id, g_faculty[i].qualification,
                 g_faculty[i].hour_limit, g_faculty[i].status);
        if (mysql_query(conn, query) != 0) {
            fprintf(stderr, "MySQL insert faculty error: %s\n", mysql_error(conn));
            mysql_close(conn);
            return FAC_ERR_DB;
        }
    }

    for (int i = 0; i < g_assignment_count; i++) {
        snprintf(query, sizeof(query),
                 "INSERT INTO teaching_assignments (id, faculty_id, course_id, term, hours_week) "
                 "VALUES (%d, %d, %d, '%s', %d)",
                 g_assignments[i].id, g_assignments[i].faculty_id,
                 g_assignments[i].course_id, g_assignments[i].term,
                 g_assignments[i].hours_week);
        if (mysql_query(conn, query) != 0) {
            fprintf(stderr, "MySQL insert assignment error: %s\n", mysql_error(conn));
            mysql_close(conn);
            return FAC_ERR_DB;
        }
    }

    for (int i = 0; i < g_unavailable_count; i++) {
        snprintf(query, sizeof(query),
                 "INSERT INTO unavailable_dates (id, faculty_id, day_on, reason) "
                 "VALUES (%d, %d, '%s', '%s')",
                 g_unavailable[i].id, g_unavailable[i].faculty_id,
                 g_unavailable[i].day_on, g_unavailable[i].reason);
        if (mysql_query(conn, query) != 0) {
            fprintf(stderr, "MySQL insert unavailable error: %s\n", mysql_error(conn));
            mysql_close(conn);
            return FAC_ERR_DB;
        }
    }

    mysql_close(conn);
    return FAC_OK;
}

FacStatus faculty_load_mysql(const char *host, const char *user, const char *password, const char *db, unsigned int port) {
    if (is_blank_or_null(host) || is_blank_or_null(user) || is_blank_or_null(db)) {
        return FAC_ERR_INVALID_INPUT;
    }

    MYSQL *conn = mysql_init(NULL);
    if (conn == NULL) {
        return FAC_ERR_DB;
    }

    if (mysql_real_connect(conn, host, user, password ? password : "", db, port, NULL, 0) == NULL) {
        fprintf(stderr, "MySQL connect error: %s\n", mysql_error(conn));
        mysql_close(conn);
        return FAC_ERR_DB;
    }

    g_faculty_count = 0;
    g_assignment_count = 0;
    g_unavailable_count = 0;

    if (mysql_query(conn, "SELECT id, code, name, department_id, qualification, hour_limit, status FROM faculty_members") == 0) {
        MYSQL_RES *res = mysql_store_result(conn);
        if (res != NULL) {
            MYSQL_ROW row;
            while ((row = mysql_fetch_row(res)) != NULL && g_faculty_count < MAX_FACULTY) {
                FacultyMember m;
                memset(&m, 0, sizeof(m));
                m.id = row[0] ? atoi(row[0]) : 0;
                snprintf(m.code, sizeof(m.code), "%s", row[1] ? row[1] : "");
                snprintf(m.name, sizeof(m.name), "%s", row[2] ? row[2] : "");
                m.department_id = row[3] ? atoi(row[3]) : 0;
                snprintf(m.qualification, sizeof(m.qualification), "%s", row[4] ? row[4] : "");
                m.hour_limit = row[5] ? atoi(row[5]) : 0;
                snprintf(m.status, sizeof(m.status), "%s", row[6] ? row[6] : "");
                g_faculty[g_faculty_count++] = m;
            }
            mysql_free_result(res);
        }
    }

    if (mysql_query(conn, "SELECT id, faculty_id, course_id, term, hours_week FROM teaching_assignments") == 0) {
        MYSQL_RES *res = mysql_store_result(conn);
        if (res != NULL) {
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
    }

    if (mysql_query(conn, "SELECT id, faculty_id, day_on, reason FROM unavailable_dates") == 0) {
        MYSQL_RES *res = mysql_store_result(conn);
        if (res != NULL) {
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
    }

    mysql_close(conn);
    return FAC_OK;
}
