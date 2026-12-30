#include "faculty.h"
#include <ctype.h>
#include <stdio.h>
#include <string.h>

int fac_is_blank_or_null(const char *s) {
    if (!s) return 1;
    while (*s) {
        if (!isspace((unsigned char)*s)) return 0;
        s++;
    }
    return 1;
}

int fac_valid_status(const char *status) {
    if (!status) return 0;
    return (strcmp(status, "active") == 0 ||
            strcmp(status, "on_leave") == 0 ||
            strcmp(status, "inactive") == 0);
}

static int fac_is_leap_year(int year) {
    if (year % 400 == 0) return 1;
    if (year % 100 == 0) return 0;
    return (year % 4 == 0);
}

static int fac_days_in_month(int year, int month) {
    static const int days[13] = { 0, 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31 };
    if (month < 1 || month > 12) return 0;
    if (month == 2 && fac_is_leap_year(year)) return 29;
    return days[month];
}

int fac_valid_date_format(const char *day_on) {
    if (!day_on || strlen(day_on) != 10) return 0;
    for (int i = 0; i < 10; i++) {
        if (i == 4 || i == 7) {
            if (day_on[i] != '-') return 0;
        } else {
            if (!isdigit((unsigned char)day_on[i])) return 0;
        }
    }

    int year = (day_on[0] - '0') * 1000 + (day_on[1] - '0') * 100 +
               (day_on[2] - '0') * 10 + (day_on[3] - '0');
    int month = (day_on[5] - '0') * 10 + (day_on[6] - '0');
    int day = (day_on[8] - '0') * 10 + (day_on[9] - '0');

    if (year < 1900 || year > 2100) return 0;
    int max_d = fac_days_in_month(year, month);
    if (max_d <= 0 || day < 1 || day > max_d) return 0;
    return 1;
}

int fac_valid_hour_limit(int hour_limit) {
    return (hour_limit > 0 && hour_limit <= 60);
}

int fac_valid_hours_week(int hours_week) {
    return (hours_week > 0 && hours_week <= 40);
}

int fac_valid_department_id(int department_id) {
    return (department_id > 0 && department_id <= 9999);
}

int fac_valid_course_id(int course_id) {
    return (course_id > 0 && course_id <= 999999);
}

int fac_is_code_duplicate(const char *code, int ignore_id) {
    if (fac_is_blank_or_null(code)) return 0;
    for (int i = 0; i < g_faculty_count; i++) {
        if (g_faculty[i].id == ignore_id) continue;
        if (strcmp(g_faculty[i].code, code) == 0) {
            return 1;
        }
    }
    return 0;
}

int fac_valid_member(const FacultyMember *m) {
    if (!m) return 0;
    if (fac_is_blank_or_null(m->code)) return 0;
    if (strlen(m->code) >= sizeof(m->code)) return 0;
    if (fac_is_blank_or_null(m->name)) return 0;
    if (strlen(m->name) >= sizeof(m->name)) return 0;
    if (!fac_valid_department_id(m->department_id)) return 0;
    if (!fac_valid_hour_limit(m->hour_limit)) return 0;

    const char *st = m->status[0] ? m->status : "active";
    if (!fac_valid_status(st)) return 0;
    return 1;
}

int fac_valid_assignment(const TeachingAssignment *a) {
    if (!a) return 0;
    if (a->id < 0) return 0;
    if (a->faculty_id <= 0) return 0;
    if (!fac_valid_course_id(a->course_id)) return 0;
    if (fac_is_blank_or_null(a->term)) return 0;
    if (!fac_valid_hours_week(a->hours_week)) return 0;
    return 1;
}

int fac_valid_unavailable(const UnavailableDate *u) {
    if (!u) return 0;
    if (u->id < 0) return 0;
    if (u->faculty_id <= 0) return 0;
    if (!fac_valid_date_format(u->day_on)) return 0;
    return 1;
}

int fac_has_date_conflict(int faculty_id, const char *day_on) {
    if (faculty_id <= 0 || !day_on) return 0;
    for (int i = 0; i < g_unavailable_count; i++) {
        if (g_unavailable[i].faculty_id == faculty_id &&
            strcmp(g_unavailable[i].day_on, day_on) == 0) {
            return 1;
        }
    }
    return 0;
}

int fac_has_duplicate_assignment(int faculty_id, int course_id, const char *term) {
    if (faculty_id <= 0 || course_id <= 0 || fac_is_blank_or_null(term)) return 0;
    for (int i = 0; i < g_assignment_count; i++) {
        if (g_assignments[i].faculty_id == faculty_id &&
            g_assignments[i].course_id == course_id &&
            strcmp(g_assignments[i].term, term) == 0) {
            return 1;
        }
    }
    return 0;
}

int fac_term_hours_sum(int faculty_id, const char *term) {
    if (faculty_id <= 0) return 0;
    int total = 0;
    int filter_by_term = !fac_is_blank_or_null(term);
    for (int i = 0; i < g_assignment_count; i++) {
        if (g_assignments[i].faculty_id == faculty_id) {
            if (!filter_by_term || strcmp(g_assignments[i].term, term) == 0) {
                total += g_assignments[i].hours_week;
            }
        }
    }
    return total;
}

int fac_can_allocate(int faculty_id, const char *term, int hours_week, int *out_projected) {
    const FacultyMember *m = faculty_find_cptr_by_id(faculty_id);
    if (!m || !fac_valid_hours_week(hours_week) || fac_is_blank_or_null(term)) {
        if (out_projected) *out_projected = -1;
        return 0;
    }
    if (strcmp(m->status, "inactive") == 0) {
        if (out_projected) *out_projected = -1;
        return 0;
    }
    int current = fac_term_hours_sum(faculty_id, term);
    int projected = current + hours_week;
    if (out_projected) *out_projected = projected;
    return (projected <= m->hour_limit);
}

int fac_can_transfer_dept(int faculty_id, int new_department_id) {
    const FacultyMember *m = faculty_find_cptr_by_id(faculty_id);
    if (!m) return 0;
    if (!fac_valid_department_id(new_department_id)) return 0;
    if (m->department_id == new_department_id) return 0;
    return 1;
}

int fac_can_change_status(int faculty_id, const char *new_status) {
    const FacultyMember *m = faculty_find_cptr_by_id(faculty_id);
    if (!m) return 0;
    if (!fac_valid_status(new_status)) return 0;
    return 1;
}

int fac_utilization_percent(int faculty_id, const char *term) {
    const FacultyMember *m = faculty_find_cptr_by_id(faculty_id);
    if (!m || m->hour_limit <= 0) return 0;
    int hrs = fac_term_hours_sum(faculty_id, term);
    return (hrs * 100) / m->hour_limit;
}

int fac_is_overloaded(int faculty_id, const char *term) {
    const FacultyMember *m = faculty_find_cptr_by_id(faculty_id);
    if (!m) return 0;
    int hrs = fac_term_hours_sum(faculty_id, term);
    return (hrs > m->hour_limit);
}

const char *fac_rule_summary_text(int rule_code) {
    switch (rule_code) {
        case 1: return "Rule 1: Faculty code and name must be non-blank; dept ID > 0.";
        case 2: return "Rule 2: Weekly hour limit must be in 1..60; allocation hours in 1..40.";
        case 3: return "Rule 3: Status must be one of 'active', 'on_leave', or 'inactive'.";
        case 4: return "Rule 4: Projected term hours must not exceed faculty weekly hour limit.";
        case 5: return "Rule 5: Dates must follow YYYY-MM-DD and represent a valid calendar day.";
        case 6: return "Rule 6: Duplicate faculty codes and duplicate date blocks are rejected.";
        default: return "Rule 0: General integrity and boundary validation.";
    }
}
