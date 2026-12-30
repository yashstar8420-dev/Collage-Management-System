#include "faculty.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

FacultyMember g_faculty[MAX_FACULTY];
int g_faculty_count = 0;
TeachingAssignment g_assignments[MAX_ASSIGNMENTS];
int g_assignment_count = 0;
UnavailableDate g_unavailable[MAX_UNAVAILABLE];
int g_unavailable_count = 0;

void faculty_data_reset(void) {
    memset(g_faculty, 0, sizeof(g_faculty));
    g_faculty_count = 0;
    memset(g_assignments, 0, sizeof(g_assignments));
    g_assignment_count = 0;
    memset(g_unavailable, 0, sizeof(g_unavailable));
    g_unavailable_count = 0;
}

int faculty_next_id(void) {
    int max_id = 0;
    for (int i = 0; i < g_faculty_count; i++) {
        if (g_faculty[i].id > max_id) {
            max_id = g_faculty[i].id;
        }
    }
    return max_id + 1;
}

int faculty_next_assignment_id(void) {
    int max_id = 0;
    for (int i = 0; i < g_assignment_count; i++) {
        if (g_assignments[i].id > max_id) {
            max_id = g_assignments[i].id;
        }
    }
    return max_id + 1;
}

int faculty_next_unavailable_id(void) {
    int max_id = 0;
    for (int i = 0; i < g_unavailable_count; i++) {
        if (g_unavailable[i].id > max_id) {
            max_id = g_unavailable[i].id;
        }
    }
    return max_id + 1;
}

int faculty_find_index_by_id(int faculty_id) {
    if (faculty_id <= 0) return -1;
    for (int i = 0; i < g_faculty_count; i++) {
        if (g_faculty[i].id == faculty_id) {
            return i;
        }
    }
    return -1;
}

FacultyMember *faculty_find_ptr_by_id(int faculty_id) {
    int idx = faculty_find_index_by_id(faculty_id);
    if (idx < 0) return NULL;
    return &g_faculty[idx];
}

const FacultyMember *faculty_find_cptr_by_id(int faculty_id) {
    int idx = faculty_find_index_by_id(faculty_id);
    if (idx < 0) return NULL;
    return &g_faculty[idx];
}

int faculty_find_assignment_index(int assignment_id) {
    if (assignment_id <= 0) return -1;
    for (int i = 0; i < g_assignment_count; i++) {
        if (g_assignments[i].id == assignment_id) {
            return i;
        }
    }
    return -1;
}

int faculty_count_assignments_for_faculty(int faculty_id) {
    if (faculty_id <= 0) return 0;
    int cnt = 0;
    for (int i = 0; i < g_assignment_count; i++) {
        if (g_assignments[i].faculty_id == faculty_id) {
            cnt++;
        }
    }
    return cnt;
}

int faculty_count_unavailable_for_faculty(int faculty_id) {
    if (faculty_id <= 0) return 0;
    int cnt = 0;
    for (int i = 0; i < g_unavailable_count; i++) {
        if (g_unavailable[i].faculty_id == faculty_id) {
            cnt++;
        }
    }
    return cnt;
}

int faculty_total_hours_all_terms(int faculty_id) {
    if (faculty_id <= 0) return 0;
    int total = 0;
    for (int i = 0; i < g_assignment_count; i++) {
        if (g_assignments[i].faculty_id == faculty_id) {
            total += g_assignments[i].hours_week;
        }
    }
    return total;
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

static void seed_sample_faculty(void) {
    FacultyMember members[6] = {
        { 1, "FAC101", "Dr. A. Kulkarni", 1, "Ph.D. Computer Science", 18, "active" },
        { 2, "FAC102", "Prof. M. Deshmukh", 1, "M.Tech Information Tech", 16, "active" },
        { 3, "FAC103", "Dr. S. Iyer", 2, "Ph.D. Mathematics", 18, "on_leave" },
        { 4, "FAC104", "Prof. P. Nair", 2, "M.Sc. Applied Stats", 16, "active" },
        { 5, "FAC105", "Dr. V. Joshi", 3, "Ph.D. Electronics", 20, "active" },
        { 6, "FAC106", "Prof. R. Menon", 3, "M.Tech Embedded Sys", 14, "inactive" }
    };
    for (int i = 0; i < 6 && g_faculty_count < MAX_FACULTY; i++) {
        g_faculty[g_faculty_count++] = members[i];
    }
}

static void seed_sample_assignments(void) {
    TeachingAssignment assigns[8] = {
        { 1, 1, 201, "Sem1", 6 },
        { 2, 1, 202, "Sem1", 4 },
        { 3, 1, 301, "Sem2", 6 },
        { 4, 2, 205, "Sem1", 6 },
        { 5, 2, 206, "Sem2", 4 },
        { 6, 3, 210, "Sem1", 6 },
        { 7, 4, 211, "Sem1", 5 },
        { 8, 5, 305, "Sem1", 8 }
    };
    for (int i = 0; i < 8 && g_assignment_count < MAX_ASSIGNMENTS; i++) {
        g_assignments[g_assignment_count++] = assigns[i];
    }
}

static void seed_sample_unavailable(void) {
    UnavailableDate leaves[5] = {
        { 1, 3, "2026-12-22", "Academic Conference" },
        { 2, 3, "2026-12-23", "Academic Conference" },
        { 3, 1, "2026-12-24", "Symposium Panel" },
        { 4, 2, "2026-12-28", "Personal Leave" },
        { 5, 5, "2026-12-29", "Lab Audit" }
    };
    for (int i = 0; i < 5 && g_unavailable_count < MAX_UNAVAILABLE; i++) {
        g_unavailable[g_unavailable_count++] = leaves[i];
    }
}

void faculty_seed_sample_data(void) {
    faculty_data_reset();
    seed_sample_faculty();
    seed_sample_assignments();
    seed_sample_unavailable();
}

static void write_faculty_section(FILE *fp) {
    fprintf(fp, "FACULTY %d\n", g_faculty_count);
    for (int i = 0; i < g_faculty_count; i++) {
        const FacultyMember *m = &g_faculty[i];
        fprintf(fp, "%d|%s|%s|%d|%s|%d|%s\n",
                m->id, m->code, m->name, m->department_id,
                m->qualification, m->hour_limit, m->status);
    }
}

static void write_assignments_section(FILE *fp) {
    fprintf(fp, "ASSIGNMENTS %d\n", g_assignment_count);
    for (int i = 0; i < g_assignment_count; i++) {
        const TeachingAssignment *a = &g_assignments[i];
        fprintf(fp, "%d|%d|%d|%s|%d\n",
                a->id, a->faculty_id, a->course_id, a->term, a->hours_week);
    }
}

static void write_unavailable_section(FILE *fp) {
    fprintf(fp, "UNAVAILABLE %d\n", g_unavailable_count);
    for (int i = 0; i < g_unavailable_count; i++) {
        const UnavailableDate *u = &g_unavailable[i];
        fprintf(fp, "%d|%d|%s|%s\n",
                u->id, u->faculty_id, u->day_on, u->reason);
    }
}

FacStatus faculty_save_to_file(const char *filepath) {
    if (!filepath || filepath[0] == '\0') {
        return FAC_ERR_INVALID_INPUT;
    }
    FILE *fp = fopen(filepath, "w");
    if (!fp) {
        return FAC_ERR_DB;
    }

    write_faculty_section(fp);
    write_assignments_section(fp);
    write_unavailable_section(fp);

    fclose(fp);
    return FAC_OK;
}

static void read_faculty_section(FILE *fp) {
    char line[512];
    int n = 0;
    if (!fgets(line, sizeof(line), fp)) return;
    if (sscanf(line, "FACULTY %d", &n) != 1) return;

    for (int i = 0; i < n && g_faculty_count < MAX_FACULTY; i++) {
        if (!fgets(line, sizeof(line), fp)) break;
        FacultyMember m;
        memset(&m, 0, sizeof(m));
        if (sscanf(line, "%d|%31[^|]|%127[^|]|%d|%127[^|]|%d|%31[^\n]",
                   &m.id, m.code, m.name, &m.department_id,
                   m.qualification, &m.hour_limit, m.status) == 7) {
            g_faculty[g_faculty_count++] = m;
        }
    }
}

static void read_assignments_section(FILE *fp) {
    char line[512];
    int n = 0;
    if (!fgets(line, sizeof(line), fp)) return;
    if (sscanf(line, "ASSIGNMENTS %d", &n) != 1) return;

    for (int i = 0; i < n && g_assignment_count < MAX_ASSIGNMENTS; i++) {
        if (!fgets(line, sizeof(line), fp)) break;
        TeachingAssignment a;
        memset(&a, 0, sizeof(a));
        if (sscanf(line, "%d|%d|%d|%31[^|]|%d",
                   &a.id, &a.faculty_id, &a.course_id, a.term, &a.hours_week) == 5) {
            g_assignments[g_assignment_count++] = a;
        }
    }
}

static void read_unavailable_section(FILE *fp) {
    char line[512];
    int n = 0;
    if (!fgets(line, sizeof(line), fp)) return;
    if (sscanf(line, "UNAVAILABLE %d", &n) != 1) return;

    for (int i = 0; i < n && g_unavailable_count < MAX_UNAVAILABLE; i++) {
        if (!fgets(line, sizeof(line), fp)) break;
        UnavailableDate u;
        memset(&u, 0, sizeof(u));
        if (sscanf(line, "%d|%d|%15[^|]|%127[^\n]",
                   &u.id, &u.faculty_id, u.day_on, u.reason) == 4) {
            g_unavailable[g_unavailable_count++] = u;
        }
    }
}

FacStatus faculty_load_from_file(const char *filepath) {
    if (!filepath || filepath[0] == '\0') {
        return FAC_ERR_INVALID_INPUT;
    }
    FILE *fp = fopen(filepath, "r");
    if (!fp) {
        return FAC_ERR_NOT_FOUND;
    }

    faculty_data_reset();
    read_faculty_section(fp);
    read_assignments_section(fp);
    read_unavailable_section(fp);

    fclose(fp);
    return FAC_OK;
}

FacStatus faculty_export_csv(const char *filepath) {
    if (!filepath || filepath[0] == '\0') {
        return FAC_ERR_INVALID_INPUT;
    }
    FILE *fp = fopen(filepath, "w");
    if (!fp) {
        return FAC_ERR_DB;
    }

    fprintf(fp, "id,code,name,department_id,qualification,hour_limit,status\n");
    for (int i = 0; i < g_faculty_count; i++) {
        const FacultyMember *m = &g_faculty[i];
        fprintf(fp, "%d,\"%s\",\"%s\",%d,\"%s\",%d,\"%s\"\n",
                m->id, m->code, m->name, m->department_id,
                m->qualification, m->hour_limit, m->status);
    }

    fclose(fp);
    return FAC_OK;
}

FacStatus faculty_import_csv_faculty(const char *filepath) {
    if (!filepath || filepath[0] == '\0') {
        return FAC_ERR_INVALID_INPUT;
    }
    FILE *fp = fopen(filepath, "r");
    if (!fp) {
        return FAC_ERR_NOT_FOUND;
    }

    char line[512];
    if (!fgets(line, sizeof(line), fp)) {
        fclose(fp);
        return FAC_OK;
    }

    while (fgets(line, sizeof(line), fp) && g_faculty_count < MAX_FACULTY) {
        FacultyMember m;
        memset(&m, 0, sizeof(m));
        if (sscanf(line, "%d,\"%31[^\"]\",\"%127[^\"]\",%d,\"%127[^\"]\",%d,\"%31[^\"]\"",
                   &m.id, m.code, m.name, &m.department_id,
                   m.qualification, &m.hour_limit, m.status) == 7) {
            if (faculty_find_index_by_id(m.id) < 0 && !fac_is_code_duplicate(m.code, -1)) {
                g_faculty[g_faculty_count++] = m;
            }
        }
    }

    fclose(fp);
    return FAC_OK;
}

int faculty_verify_store_integrity(void) {
    if (g_faculty_count < 0 || g_faculty_count > MAX_FACULTY) return 0;
    if (g_assignment_count < 0 || g_assignment_count > MAX_ASSIGNMENTS) return 0;
    if (g_unavailable_count < 0 || g_unavailable_count > MAX_UNAVAILABLE) return 0;

    for (int i = 0; i < g_faculty_count; i++) {
        if (!fac_valid_member(&g_faculty[i])) {
            return 0;
        }
    }
    for (int i = 0; i < g_assignment_count; i++) {
        if (!fac_valid_assignment(&g_assignments[i])) {
            return 0;
        }
    }
    for (int i = 0; i < g_unavailable_count; i++) {
        if (!fac_valid_unavailable(&g_unavailable[i])) {
            return 0;
        }
    }
    return 1;
}
