#include "faculty.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int faculty_show(void) {
    printf("=== Faculty Module (s24_faculty) | Faculty: %d | Assignments: %d | Leaves: %d ===\n",
           g_faculty_count, g_assignment_count, g_unavailable_count);
    for (int i = 0; i < g_faculty_count; i++) {
        const FacultyMember *m = &g_faculty[i];
        printf("  [%d] %s - %s (Dept %d, Limit %d hrs/wk, %s)\n",
               m->id, m->code, m->name, m->department_id, m->hour_limit, m->status);
        for (int j = 0; j < g_assignment_count; j++) {
            if (g_assignments[j].faculty_id == m->id) {
                printf("    Assign #%d: Fac %d -> Course %d (%s, %d hrs/wk)\n",
                       g_assignments[j].id, g_assignments[j].faculty_id,
                       g_assignments[j].course_id, g_assignments[j].term,
                       g_assignments[j].hours_week);
            }
        }
        for (int k = 0; k < g_unavailable_count; k++) {
            if (g_unavailable[k].faculty_id == m->id) {
                printf("    Leave #%d: Fac %d on %s (%s)\n",
                       g_unavailable[k].id, g_unavailable[k].faculty_id,
                       g_unavailable[k].day_on, g_unavailable[k].reason);
            }
        }
    }
    return g_faculty_count;
}

FacStatus faculty_appoint(const FacultyMember *member, int *out_faculty_id) {
    if (!fac_valid_member(member)) {
        return FAC_ERR_INVALID_INPUT;
    }
    if (g_faculty_count >= MAX_FACULTY) {
        return FAC_ERR_FULL;
    }
    if (fac_is_code_duplicate(member->code, -1)) {
        return FAC_ERR_CONFLICT;
    }

    FacultyMember copy = *member;
    copy.id = (member->id > 0) ? member->id : faculty_next_id();
    if (faculty_find_index_by_id(copy.id) >= 0) {
        copy.id = faculty_next_id();
    }
    if (fac_is_blank_or_null(copy.status)) {
        snprintf(copy.status, sizeof(copy.status), "active");
    }
    if (fac_is_blank_or_null(copy.qualification)) {
        snprintf(copy.qualification, sizeof(copy.qualification), "General");
    }

    g_faculty[g_faculty_count++] = copy;
    if (out_faculty_id) {
        *out_faculty_id = copy.id;
    }
    return FAC_OK;
}

FacStatus faculty_allocate(int faculty_id, int course_id, const char *term, int hours_week, int *out_new_total_hours) {
    FacultyMember *m = faculty_find_ptr_by_id(faculty_id);
    if (!m) {
        return FAC_ERR_NOT_FOUND;
    }
    if (!fac_valid_course_id(course_id) || fac_is_blank_or_null(term) || !fac_valid_hours_week(hours_week)) {
        return FAC_ERR_INVALID_INPUT;
    }
    if (strcmp(m->status, "inactive") == 0) {
        return FAC_ERR_CONFLICT;
    }
    if (g_assignment_count >= MAX_ASSIGNMENTS) {
        return FAC_ERR_FULL;
    }

    int projected = 0;
    if (!fac_can_allocate(faculty_id, term, hours_week, &projected)) {
        return FAC_ERR_CONFLICT;
    }

    TeachingAssignment a;
    memset(&a, 0, sizeof(a));
    a.id = faculty_next_assignment_id();
    a.faculty_id = faculty_id;
    a.course_id = course_id;
    snprintf(a.term, sizeof(a.term), "%s", term);
    a.hours_week = hours_week;

    g_assignments[g_assignment_count++] = a;
    if (out_new_total_hours) {
        *out_new_total_hours = projected;
    }
    return FAC_OK;
}

FacStatus faculty_available(int faculty_id, const char *day_on, const char *reason, int *out_is_available) {
    FacultyMember *m = faculty_find_ptr_by_id(faculty_id);
    if (!m) {
        return FAC_ERR_NOT_FOUND;
    }
    if (!fac_valid_date_format(day_on)) {
        return FAC_ERR_INVALID_INPUT;
    }
    if (g_unavailable_count >= MAX_UNAVAILABLE) {
        return FAC_ERR_FULL;
    }

    if (fac_has_date_conflict(faculty_id, day_on)) {
        if (out_is_available) *out_is_available = -1;
        return FAC_OK;
    }

    UnavailableDate u;
    memset(&u, 0, sizeof(u));
    u.id = faculty_next_unavailable_id();
    u.faculty_id = faculty_id;
    snprintf(u.day_on, sizeof(u.day_on), "%s", day_on);
    snprintf(u.reason, sizeof(u.reason), "%s",
             fac_is_blank_or_null(reason) ? "Unavailable" : reason);

    g_unavailable[g_unavailable_count++] = u;
    if (out_is_available) {
        *out_is_available = -1;
    }
    return FAC_OK;
}

FacStatus faculty_find_by_code(const char *code, FacultyMember *out_member) {
    if (fac_is_blank_or_null(code)) {
        return FAC_ERR_INVALID_INPUT;
    }
    for (int i = 0; i < g_faculty_count; i++) {
        if (strcmp(g_faculty[i].code, code) == 0) {
            if (out_member) *out_member = g_faculty[i];
            return FAC_OK;
        }
    }
    return FAC_ERR_NOT_FOUND;
}

FacStatus faculty_set_status(int faculty_id, const char *status) {
    FacultyMember *m = faculty_find_ptr_by_id(faculty_id);
    if (!m) return FAC_ERR_NOT_FOUND;
    if (!fac_valid_status(status)) return FAC_ERR_INVALID_INPUT;
    snprintf(m->status, sizeof(m->status), "%s", status);
    return FAC_OK;
}

FacStatus faculty_set_hour_limit(int faculty_id, int new_hour_limit) {
    FacultyMember *m = faculty_find_ptr_by_id(faculty_id);
    if (!m) return FAC_ERR_NOT_FOUND;
    if (!fac_valid_hour_limit(new_hour_limit)) return FAC_ERR_INVALID_INPUT;
    m->hour_limit = new_hour_limit;
    return FAC_OK;
}

FacStatus faculty_update_qualification(int faculty_id, const char *new_qualification) {
    FacultyMember *m = faculty_find_ptr_by_id(faculty_id);
    if (!m) return FAC_ERR_NOT_FOUND;
    if (fac_is_blank_or_null(new_qualification)) return FAC_ERR_INVALID_INPUT;
    snprintf(m->qualification, sizeof(m->qualification), "%s", new_qualification);
    return FAC_OK;
}

FacStatus faculty_rename_member(int faculty_id, const char *new_name) {
    FacultyMember *m = faculty_find_ptr_by_id(faculty_id);
    if (!m) return FAC_ERR_NOT_FOUND;
    if (fac_is_blank_or_null(new_name)) return FAC_ERR_INVALID_INPUT;
    snprintf(m->name, sizeof(m->name), "%s", new_name);
    return FAC_OK;
}

FacStatus faculty_remove_member_soft(int faculty_id) {
    FacultyMember *m = faculty_find_ptr_by_id(faculty_id);
    if (!m) return FAC_ERR_NOT_FOUND;
    snprintf(m->status, sizeof(m->status), "inactive");
    return FAC_OK;
}

FacStatus faculty_batch_set_status_by_dept(int department_id, const char *status, int *out_updated_count) {
    if (!fac_valid_department_id(department_id) || !fac_valid_status(status)) {
        return FAC_ERR_INVALID_INPUT;
    }
    int updated = 0;
    for (int i = 0; i < g_faculty_count; i++) {
        if (g_faculty[i].department_id == department_id) {
            snprintf(g_faculty[i].status, sizeof(g_faculty[i].status), "%s", status);
            updated++;
        }
    }
    if (out_updated_count) *out_updated_count = updated;
    return FAC_OK;
}

int faculty_count_by_status(const char *status) {
    if (!fac_valid_status(status)) return 0;
    int cnt = 0;
    for (int i = 0; i < g_faculty_count; i++) {
        if (strcmp(g_faculty[i].status, status) == 0) cnt++;
    }
    return cnt;
}

int faculty_total_system_hours(const char *term) {
    int total = 0;
    int filter_term = !fac_is_blank_or_null(term);
    for (int i = 0; i < g_assignment_count; i++) {
        if (!filter_term || strcmp(g_assignments[i].term, term) == 0) {
            total += g_assignments[i].hours_week;
        }
    }
    return total;
}
