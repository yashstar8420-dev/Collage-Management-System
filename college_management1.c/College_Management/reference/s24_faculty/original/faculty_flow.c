#include "faculty.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

FacStatus faculty_transfer_dept(int faculty_id, int new_department_id) {
    FacultyMember *m = faculty_find_ptr_by_id(faculty_id);
    if (!m) return FAC_ERR_NOT_FOUND;
    if (!fac_valid_department_id(new_department_id)) return FAC_ERR_INVALID_INPUT;
    m->department_id = new_department_id;
    return FAC_OK;
}

int faculty_count_by_dept(int department_id) {
    if (!fac_valid_department_id(department_id)) return 0;
    int count = 0;
    for (int i = 0; i < g_faculty_count; i++) {
        if (g_faculty[i].department_id == department_id) count++;
    }
    return count;
}

FacStatus faculty_term_hours(int faculty_id, const char *term, int *out_total_hours) {
    const FacultyMember *m = faculty_find_cptr_by_id(faculty_id);
    if (!m) return FAC_ERR_NOT_FOUND;
    if (fac_is_blank_or_null(term)) return FAC_ERR_INVALID_INPUT;
    int sum = fac_term_hours_sum(faculty_id, term);
    if (out_total_hours) *out_total_hours = sum;
    return FAC_OK;
}

FacStatus faculty_unallocate(int assignment_id) {
    if (assignment_id <= 0) return FAC_ERR_INVALID_INPUT;
    int found_idx = faculty_find_assignment_index(assignment_id);
    if (found_idx < 0) return FAC_ERR_NOT_FOUND;

    for (int i = found_idx; i < g_assignment_count - 1; i++) {
        g_assignments[i] = g_assignments[i + 1];
    }
    g_assignment_count--;
    return FAC_OK;
}

FacStatus faculty_check_date(int faculty_id, const char *day_on, int *out_is_available) {
    const FacultyMember *m = faculty_find_cptr_by_id(faculty_id);
    if (!m) return FAC_ERR_NOT_FOUND;
    if (!fac_valid_date_format(day_on)) return FAC_ERR_INVALID_INPUT;

    int blocked = fac_has_date_conflict(faculty_id, day_on);
    if (out_is_available) {
        *out_is_available = blocked ? 0 : 1;
    }
    return FAC_OK;
}

FacStatus faculty_clear_unavailable(int faculty_id, const char *day_on) {
    const FacultyMember *m = faculty_find_cptr_by_id(faculty_id);
    if (!m) return FAC_ERR_NOT_FOUND;
    if (!fac_valid_date_format(day_on)) return FAC_ERR_INVALID_INPUT;

    int removed = 0;
    int write_idx = 0;
    for (int i = 0; i < g_unavailable_count; i++) {
        if (g_unavailable[i].faculty_id == faculty_id &&
            strcmp(g_unavailable[i].day_on, day_on) == 0) {
            removed++;
        } else {
            g_unavailable[write_idx++] = g_unavailable[i];
        }
    }
    g_unavailable_count = write_idx;
    return (removed > 0) ? FAC_OK : FAC_ERR_NOT_FOUND;
}

int faculty_print_schedule(int faculty_id) {
    const FacultyMember *m = faculty_find_cptr_by_id(faculty_id);
    if (!m) {
        printf("Faculty ID %d not found.\n", faculty_id);
        return -1;
    }
    printf("--- Schedule for [%d] %s (%s) | Limit: %d hrs/wk ---\n",
           m->id, m->code, m->name, m->hour_limit);
    int items = 0;
    for (int i = 0; i < g_assignment_count; i++) {
        if (g_assignments[i].faculty_id == faculty_id) {
            printf("  Course %d (%s): %d hrs/wk\n",
                   g_assignments[i].course_id, g_assignments[i].term,
                   g_assignments[i].hours_week);
            items++;
        }
    }
    for (int i = 0; i < g_unavailable_count; i++) {
        if (g_unavailable[i].faculty_id == faculty_id) {
            printf("  Blocked %s: %s\n",
                   g_unavailable[i].day_on, g_unavailable[i].reason);
            items++;
        }
    }
    return items;
}

FacStatus faculty_recover_state(void) {
    int valid_fac = 0;
    for (int i = 0; i < g_faculty_count; i++) {
        if (g_faculty[i].id > 0 && !fac_is_blank_or_null(g_faculty[i].code)) {
            if (!fac_valid_status(g_faculty[i].status)) {
                snprintf(g_faculty[i].status, sizeof(g_faculty[i].status), "active");
            }
            if (!fac_valid_hour_limit(g_faculty[i].hour_limit)) {
                g_faculty[i].hour_limit = 18;
            }
            g_faculty[valid_fac++] = g_faculty[i];
        }
    }
    g_faculty_count = valid_fac;

    int valid_assign = 0;
    for (int i = 0; i < g_assignment_count; i++) {
        if (faculty_find_cptr_by_id(g_assignments[i].faculty_id) != NULL &&
            fac_valid_course_id(g_assignments[i].course_id) &&
            fac_valid_hours_week(g_assignments[i].hours_week)) {
            g_assignments[valid_assign++] = g_assignments[i];
        }
    }
    g_assignment_count = valid_assign;

    int valid_unavail = 0;
    for (int i = 0; i < g_unavailable_count; i++) {
        if (faculty_find_cptr_by_id(g_unavailable[i].faculty_id) != NULL &&
            fac_valid_date_format(g_unavailable[i].day_on)) {
            g_unavailable[valid_unavail++] = g_unavailable[i];
        }
    }
    g_unavailable_count = valid_unavail;
    return FAC_OK;
}

FacStatus faculty_reallocate_assignment(int assignment_id, int new_faculty_id, int *out_new_hours) {
    int idx = faculty_find_assignment_index(assignment_id);
    if (idx < 0) return FAC_ERR_NOT_FOUND;
    FacultyMember *target = faculty_find_ptr_by_id(new_faculty_id);
    if (!target) return FAC_ERR_NOT_FOUND;
    if (strcmp(target->status, "inactive") == 0) return FAC_ERR_CONFLICT;

    TeachingAssignment *a = &g_assignments[idx];
    int projected = 0;
    if (!fac_can_allocate(new_faculty_id, a->term, a->hours_week, &projected)) {
        return FAC_ERR_CONFLICT;
    }

    a->faculty_id = new_faculty_id;
    if (out_new_hours) *out_new_hours = projected;
    return FAC_OK;
}

FacStatus faculty_adjust_assignment_hours(int assignment_id, int new_hours_week, int *out_new_total_hours) {
    int idx = faculty_find_assignment_index(assignment_id);
    if (idx < 0) return FAC_ERR_NOT_FOUND;
    if (!fac_valid_hours_week(new_hours_week)) return FAC_ERR_INVALID_INPUT;

    TeachingAssignment *a = &g_assignments[idx];
    const FacultyMember *m = faculty_find_cptr_by_id(a->faculty_id);
    if (!m) return FAC_ERR_NOT_FOUND;

    int current_term = fac_term_hours_sum(a->faculty_id, a->term);
    int adjusted_total = current_term - a->hours_week + new_hours_week;
    if (adjusted_total > m->hour_limit) {
        return FAC_ERR_CONFLICT;
    }

    a->hours_week = new_hours_week;
    if (out_new_total_hours) *out_new_total_hours = adjusted_total;
    return FAC_OK;
}

FacStatus faculty_clear_all_unavailable_for_faculty(int faculty_id, int *out_removed_count) {
    const FacultyMember *m = faculty_find_cptr_by_id(faculty_id);
    if (!m) return FAC_ERR_NOT_FOUND;

    int removed = 0;
    int write_idx = 0;
    for (int i = 0; i < g_unavailable_count; i++) {
        if (g_unavailable[i].faculty_id == faculty_id) {
            removed++;
        } else {
            g_unavailable[write_idx++] = g_unavailable[i];
        }
    }
    g_unavailable_count = write_idx;
    if (out_removed_count) *out_removed_count = removed;
    return FAC_OK;
}

int faculty_count_available_on_date(const char *day_on) {
    if (!fac_valid_date_format(day_on)) return 0;
    int avail = 0;
    for (int i = 0; i < g_faculty_count; i++) {
        if (strcmp(g_faculty[i].status, "inactive") != 0 &&
            !fac_has_date_conflict(g_faculty[i].id, day_on)) {
            avail++;
        }
    }
    return avail;
}

int faculty_find_next_available_id_for_date(int department_id, const char *day_on) {
    if (!fac_valid_date_format(day_on)) return -1;
    for (int i = 0; i < g_faculty_count; i++) {
        const FacultyMember *m = &g_faculty[i];
        if (department_id > 0 && m->department_id != department_id) continue;
        if (strcmp(m->status, "inactive") == 0) continue;
        if (!fac_has_date_conflict(m->id, day_on)) {
            return m->id;
        }
    }
    return -1;
}
