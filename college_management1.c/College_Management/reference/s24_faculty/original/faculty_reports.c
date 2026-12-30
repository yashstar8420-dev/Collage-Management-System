#include "faculty.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void rep_line(char ch, int width) {
    for (int i = 0; i < width; i++) putchar(ch);
    putchar('\n');
}

static const char *rep_safe(const char *s, const char *fallback) {
    if (!s || s[0] == '\0') return fallback ? fallback : "N/A";
    return s;
}

static int rep_count_courses_in_term(int faculty_id, const char *term) {
    int cnt = 0;
    int filter_term = !fac_is_blank_or_null(term);
    for (int i = 0; i < g_assignment_count; i++) {
        if (g_assignments[i].faculty_id == faculty_id) {
            if (!filter_term || strcmp(g_assignments[i].term, term) == 0) {
                cnt++;
            }
        }
    }
    return cnt;
}

static int rep_count_leaves_for_faculty(int faculty_id) {
    int cnt = 0;
    for (int i = 0; i < g_unavailable_count; i++) {
        if (g_unavailable[i].faculty_id == faculty_id) cnt++;
    }
    return cnt;
}

static void rep_print_workload_row(const FacultyMember *m, const char *term) {
    const char *t_filter = fac_is_blank_or_null(term) ? NULL : term;
    int hrs = fac_term_hours_sum(m->id, t_filter);
    int courses = rep_count_courses_in_term(m->id, t_filter);
    int leaves = rep_count_leaves_for_faculty(m->id);
    int pct = (m->hour_limit > 0) ? ((hrs * 100) / m->hour_limit) : 0;
    const char *flag = (hrs > m->hour_limit) ? "OVER" : ((hrs == m->hour_limit) ? "FULL" : "OK");

    printf("  | %-4d | %-8s | %-18s | D:%-2d | C:%-2d | %2d/%2d (%3d%%) | L:%-2d | %-4s |\n",
           m->id, rep_safe(m->code, "-"), rep_safe(m->name, "-"),
           m->department_id, courses, hrs, m->hour_limit, pct, leaves, flag);
}

void faculty_reports_workload_summary(const char *term) {
    faculty_ui_render_header("REPORT 1: FACULTY WORKLOAD SUMMARY");
    const char *label = fac_is_blank_or_null(term) ? "ALL TERMS" : term;
    printf("  Scope Term : %s | Faculty Count: %d | Assignments: %d\n",
           label, g_faculty_count, g_assignment_count);
    rep_line('-', 88);
    printf("  | %-4s | %-8s | %-18s | %-4s | %-4s | %-13s | %-4s | %-4s |\n",
           "ID", "CODE", "NAME", "DEPT", "CRS", "HOURS/LIMIT", "LV", "FLAG");
    rep_line('-', 88);

    if (g_faculty_count == 0) {
        printf("  | %-82s |\n", "No faculty records in store.");
    } else {
        for (int i = 0; i < g_faculty_count; i++) {
            rep_print_workload_row(&g_faculty[i], term);
        }
    }
    rep_line('-', 88);
}

void faculty_reports_leave_summary(void) {
    faculty_ui_render_header("REPORT 2: UNAVAILABILITY & LEAVE SUMMARY");
    printf("  Total Blocked Date Entries: %d\n", g_unavailable_count);
    rep_line('-', 80);

    if (g_unavailable_count == 0) {
        printf("  No unavailable dates recorded.\n");
        rep_line('-', 80);
        return;
    }

    printf("  | %-4s | %-6s | %-8s | %-18s | %-10s | %-22s |\n",
           "LID", "FAC_ID", "CODE", "FACULTY NAME", "DATE", "REASON");
    rep_line('-', 80);

    for (int i = 0; i < g_unavailable_count; i++) {
        const UnavailableDate *u = &g_unavailable[i];
        const FacultyMember *m = faculty_find_cptr_by_id(u->faculty_id);
        printf("  | %-4d | %-6d | %-8s | %-18s | %-10s | %-22s |\n",
               u->id,
               u->faculty_id,
               m ? rep_safe(m->code, "-") : "?",
               m ? rep_safe(m->name, "Unknown") : "Missing Faculty",
               rep_safe(u->day_on, "-"),
               rep_safe(u->reason, "Leave"));
    }
    rep_line('-', 80);
}

void faculty_reports_dept_summary(void) {
    faculty_ui_render_header("REPORT 3: DEPARTMENT DISTRIBUTION & CAPACITY");
    int seen_depts[MAX_FACULTY];
    int seen_count = 0;

    for (int i = 0; i < g_faculty_count; i++) {
        int d = g_faculty[i].department_id;
        int found = 0;
        for (int k = 0; k < seen_count; k++) {
            if (seen_depts[k] == d) { found = 1; break; }
        }
        if (!found && seen_count < MAX_FACULTY) {
            seen_depts[seen_count++] = d;
        }
    }

    rep_line('-', 76);
    printf("  | %-8s | %-10s | %-12s | %-14s | %-14s |\n",
           "DEPT ID", "HEADCOUNT", "TOTAL CAP", "ASSIGNED HRS", "LEAVE ENTRIES");
    rep_line('-', 76);

    if (seen_count == 0) {
        printf("  | %-70s |\n", "No departments found.");
    } else {
        for (int idx = 0; idx < seen_count; idx++) {
            int dept = seen_depts[idx];
            int headcount = 0;
            int total_cap = 0;
            int assigned_hrs = 0;
            int leave_entries = 0;

            for (int i = 0; i < g_faculty_count; i++) {
                if (g_faculty[i].department_id == dept) {
                    headcount++;
                    total_cap += g_faculty[i].hour_limit;
                    assigned_hrs += fac_term_hours_sum(g_faculty[i].id, NULL);
                    leave_entries += rep_count_leaves_for_faculty(g_faculty[i].id);
                }
            }

            printf("  | %-8d | %-10d | %-12d | %-14d | %-14d |\n",
                   dept, headcount, total_cap, assigned_hrs, leave_entries);
        }
    }
    rep_line('-', 76);
}

void faculty_reports_filtered_workload(const char *term, int min_hours, int max_hours) {
    char title[128];
    snprintf(title, sizeof(title), "FILTERED WORKLOAD (%d..%d HRS)", min_hours, max_hours);
    faculty_ui_render_header(title);

    const char *t_filter = fac_is_blank_or_null(term) ? NULL : term;
    int matches = 0;

    for (int i = 0; i < g_faculty_count; i++) {
        const FacultyMember *m = &g_faculty[i];
        int hrs = fac_term_hours_sum(m->id, t_filter);
        if (hrs >= min_hours && hrs <= max_hours) {
            rep_print_workload_row(m, term);
            matches++;
        }
    }
    printf("  Matching Faculty Count: %d\n", matches);
    rep_line('-', 88);
}

void faculty_reports_over_capacity_list(const char *term) {
    faculty_ui_render_header("OVER-CAPACITY FACULTY ALERT REPORT");
    const char *t_filter = fac_is_blank_or_null(term) ? NULL : term;
    int over_cnt = 0;

    for (int i = 0; i < g_faculty_count; i++) {
        const FacultyMember *m = &g_faculty[i];
        int hrs = fac_term_hours_sum(m->id, t_filter);
        if (hrs > m->hour_limit) {
            printf("  [ALERT] ID:%-3d %-8s %-20s -> %d hrs (Limit: %d, Excess: +%d)\n",
                   m->id, m->code, m->name, hrs, m->hour_limit, hrs - m->hour_limit);
            over_cnt++;
        }
    }
    if (over_cnt == 0) {
        printf("  All faculty members are within their weekly hour limits.\n");
    } else {
        printf("  Total Over-Capacity Faculty: %d\n", over_cnt);
    }
    rep_line('-', 76);
}

void faculty_reports_under_capacity_list(const char *term, int threshold_hrs) {
    faculty_ui_render_header("UNDER-UTILIZED CAPACITY REPORT");
    const char *t_filter = fac_is_blank_or_null(term) ? NULL : term;
    int under_cnt = 0;
    int thresh = (threshold_hrs >= 0) ? threshold_hrs : 0;

    for (int i = 0; i < g_faculty_count; i++) {
        const FacultyMember *m = &g_faculty[i];
        int hrs = fac_term_hours_sum(m->id, t_filter);
        if (hrs <= thresh) {
            int avail_room = m->hour_limit - hrs;
            if (avail_room < 0) avail_room = 0;
            printf("  [OPEN] ID:%-3d %-8s %-20s -> Assigned: %2d hrs | Free Room: %2d hrs\n",
                   m->id, m->code, m->name, hrs, avail_room);
            under_cnt++;
        }
    }
    if (under_cnt == 0) {
        printf("  No faculty members at or below %d hours.\n", thresh);
    } else {
        printf("  Total Matching Faculty: %d\n", under_cnt);
    }
    rep_line('-', 76);
}

void faculty_reports_leaves_by_department(int department_id) {
    char title[128];
    snprintf(title, sizeof(title), "LEAVE REPORT FOR DEPARTMENT #%d", department_id);
    faculty_ui_render_header(title);

    int found = 0;
    for (int i = 0; i < g_unavailable_count; i++) {
        const UnavailableDate *u = &g_unavailable[i];
        const FacultyMember *m = faculty_find_cptr_by_id(u->faculty_id);
        if (m && m->department_id == department_id) {
            printf("  Leave #%03d | [%s] %-20s | Date: %s | Reason: %s\n",
                   u->id, m->code, m->name, u->day_on, rep_safe(u->reason, "Leave"));
            found++;
        }
    }
    if (found == 0) {
        printf("  No leave records found for Department #%d.\n", department_id);
    } else {
        printf("  Total Leaves in Dept #%d: %d\n", department_id, found);
    }
    rep_line('-', 76);
}

void faculty_reports_leaves_by_date(const char *day_on) {
    faculty_ui_render_header("LEAVE REPORT BY DATE");
    if (!fac_valid_date_format(day_on)) {
        printf("  Invalid date format supplied.\n");
        rep_line('-', 76);
        return;
    }

    printf("  Target Date: %s\n", day_on);
    int blocked_cnt = 0;
    for (int i = 0; i < g_unavailable_count; i++) {
        if (strcmp(g_unavailable[i].day_on, day_on) == 0) {
            const FacultyMember *m = faculty_find_cptr_by_id(g_unavailable[i].faculty_id);
            printf("  Blocked -> FacID:%-3d %-8s %-20s | Reason: %s\n",
                   g_unavailable[i].faculty_id,
                   m ? m->code : "?",
                   m ? m->name : "Unknown",
                   rep_safe(g_unavailable[i].reason, "Unavailable"));
            blocked_cnt++;
        }
    }
    printf("  Total Faculty Unavailable on %s: %d\n", day_on, blocked_cnt);
    rep_line('-', 76);
}

void faculty_reports_term_comparison(const char *term_a, const char *term_b) {
    faculty_ui_render_header("TERM-TO-TERM WORKLOAD COMPARISON");
    const char *ta = rep_safe(term_a, "TermA");
    const char *tb = rep_safe(term_b, "TermB");
    printf("  Comparing %-12s vs %-12s\n", ta, tb);
    rep_line('-', 78);
    printf("  | %-4s | %-18s | %-12s | %-12s | %-10s |\n",
           "ID", "FACULTY NAME", ta, tb, "DELTA");
    rep_line('-', 78);

    int sum_a = 0, sum_b = 0;
    for (int i = 0; i < g_faculty_count; i++) {
        const FacultyMember *m = &g_faculty[i];
        int ha = fac_term_hours_sum(m->id, ta);
        int hb = fac_term_hours_sum(m->id, tb);
        int diff = hb - ha;
        sum_a += ha;
        sum_b += hb;
        printf("  | %-4d | %-18s | %9d hrs | %9d hrs | %+7d hrs |\n",
               m->id, rep_safe(m->name, "-"), ha, hb, diff);
    }
    rep_line('-', 78);
    printf("  Totals -> %s: %d hrs | %s: %d hrs | Net Delta: %+d hrs\n",
           ta, sum_a, tb, sum_b, sum_b - sum_a);
    rep_line('-', 78);
}

void faculty_reports_status_breakdown(void) {
    faculty_ui_render_header("FACULTY STATUS BREAKDOWN");
    int active_cnt = 0, leave_cnt = 0, inactive_cnt = 0, other_cnt = 0;

    for (int i = 0; i < g_faculty_count; i++) {
        if (strcmp(g_faculty[i].status, "active") == 0) active_cnt++;
        else if (strcmp(g_faculty[i].status, "on_leave") == 0) leave_cnt++;
        else if (strcmp(g_faculty[i].status, "inactive") == 0) inactive_cnt++;
        else other_cnt++;
    }

    printf("  Active   : %d\n", active_cnt);
    printf("  On Leave : %d\n", leave_cnt);
    printf("  Inactive : %d\n", inactive_cnt);
    if (other_cnt > 0) {
        printf("  Other    : %d\n", other_cnt);
    }
    printf("  Total    : %d\n", g_faculty_count);
    rep_line('-', 60);
}

void faculty_reports_executive_digest(const char *term) {
    faculty_ui_render_header("S24 FACULTY EXECUTIVE DIGEST");
    int total_hrs = 0, total_cap = 0;
    for (int i = 0; i < g_faculty_count; i++) {
        total_cap += g_faculty[i].hour_limit;
        total_hrs += fac_term_hours_sum(g_faculty[i].id,
                                        fac_is_blank_or_null(term) ? NULL : term);
    }
    printf("  Total Faculty Members     : %d\n", g_faculty_count);
    printf("  Total Teaching Assignments  : %d\n", g_assignment_count);
    printf("  Total Unavailable Date Logs : %d\n", g_unavailable_count);
    printf("  Aggregate Weekly Capacity   : %d hrs\n", total_cap);
    printf("  Aggregate Assigned Hours    : %d hrs\n", total_hrs);
    rep_line('=', 64);
}
