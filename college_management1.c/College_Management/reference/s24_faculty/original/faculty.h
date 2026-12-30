#ifndef FACULTY_H
#define FACULTY_H

#include <stddef.h>

#define MAX_FACULTY 256
#define MAX_ASSIGNMENTS 1024
#define MAX_UNAVAILABLE 1024

typedef enum {
    FAC_OK = 0,
    FAC_ERR_INVALID_INPUT = 1,
    FAC_ERR_NOT_FOUND = 2,
    FAC_ERR_CONFLICT = 3,
    FAC_ERR_DB = 4,
    FAC_ERR_FULL = 5
} FacStatus;

typedef struct {
    int id;
    char code[32];
    char name[128];
    int department_id;
    char qualification[128];
    int hour_limit;
    char status[32];
} FacultyMember;

typedef struct {
    int id;
    int faculty_id;
    int course_id;
    char term[32];
    int hours_week;
} TeachingAssignment;

typedef struct {
    int id;
    int faculty_id;
    char day_on[16];
    char reason[128];
} UnavailableDate;

/* Global stores defined in faculty_data.c */
extern FacultyMember g_faculty[MAX_FACULTY];
extern int g_faculty_count;
extern TeachingAssignment g_assignments[MAX_ASSIGNMENTS];
extern int g_assignment_count;
extern UnavailableDate g_unavailable[MAX_UNAVAILABLE];
extern int g_unavailable_count;

/* faculty_data.c */
void faculty_data_reset(void);
int faculty_next_id(void);
int faculty_next_assignment_id(void);
int faculty_next_unavailable_id(void);
FacultyMember *faculty_find_ptr_by_id(int faculty_id);
const FacultyMember *faculty_find_cptr_by_id(int faculty_id);
int faculty_get_count(void);
int faculty_get_assignment_count(void);
int faculty_get_unavailable_count(void);
int faculty_find_index_by_id(int faculty_id);
int faculty_find_assignment_index(int assignment_id);
int faculty_count_assignments_for_faculty(int faculty_id);
int faculty_count_unavailable_for_faculty(int faculty_id);
int faculty_total_hours_all_terms(int faculty_id);
void faculty_seed_sample_data(void);
FacStatus faculty_save_to_file(const char *filepath);
FacStatus faculty_load_from_file(const char *filepath);
FacStatus faculty_export_csv(const char *filepath);
FacStatus faculty_import_csv_faculty(const char *filepath);
int faculty_verify_store_integrity(void);

/* faculty_rules.c */
int fac_is_blank_or_null(const char *s);
int fac_valid_status(const char *status);
int fac_valid_date_format(const char *day_on);
int fac_valid_hour_limit(int hour_limit);
int fac_valid_hours_week(int hours_week);
int fac_valid_department_id(int department_id);
int fac_valid_course_id(int course_id);
int fac_valid_member(const FacultyMember *m);
int fac_valid_assignment(const TeachingAssignment *a);
int fac_valid_unavailable(const UnavailableDate *u);
int fac_is_code_duplicate(const char *code, int ignore_id);
int fac_has_date_conflict(int faculty_id, const char *day_on);
int fac_has_duplicate_assignment(int faculty_id, int course_id, const char *term);
int fac_term_hours_sum(int faculty_id, const char *term);
int fac_can_allocate(int faculty_id, const char *term, int hours_week, int *out_projected);
int fac_can_transfer_dept(int faculty_id, int new_department_id);
int fac_can_change_status(int faculty_id, const char *new_status);
int fac_utilization_percent(int faculty_id, const char *term);
int fac_is_overloaded(int faculty_id, const char *term);
const char *fac_rule_summary_text(int rule_code);

/* faculty_core.c */
int faculty_show(void);
FacStatus faculty_appoint(const FacultyMember *member, int *out_faculty_id);
FacStatus faculty_allocate(int faculty_id, int course_id, const char *term, int hours_week, int *out_new_total_hours);
FacStatus faculty_available(int faculty_id, const char *day_on, const char *reason, int *out_is_available);
FacStatus faculty_find_by_code(const char *code, FacultyMember *out_member);
FacStatus faculty_set_status(int faculty_id, const char *status);
FacStatus faculty_set_hour_limit(int faculty_id, int new_hour_limit);
FacStatus faculty_update_qualification(int faculty_id, const char *new_qualification);
FacStatus faculty_rename_member(int faculty_id, const char *new_name);
FacStatus faculty_remove_member_soft(int faculty_id);
FacStatus faculty_batch_set_status_by_dept(int department_id, const char *status, int *out_updated_count);
int faculty_count_by_status(const char *status);
int faculty_total_system_hours(const char *term);

/* faculty_flow.c */
FacStatus faculty_transfer_dept(int faculty_id, int new_department_id);
int faculty_count_by_dept(int department_id);
FacStatus faculty_term_hours(int faculty_id, const char *term, int *out_total_hours);
FacStatus faculty_unallocate(int assignment_id);
FacStatus faculty_check_date(int faculty_id, const char *day_on, int *out_is_available);
FacStatus faculty_clear_unavailable(int faculty_id, const char *day_on);
int faculty_print_schedule(int faculty_id);
FacStatus faculty_recover_state(void);
FacStatus faculty_reallocate_assignment(int assignment_id, int new_faculty_id, int *out_new_hours);
FacStatus faculty_adjust_assignment_hours(int assignment_id, int new_hours_week, int *out_new_total_hours);
FacStatus faculty_clear_all_unavailable_for_faculty(int faculty_id, int *out_removed_count);
int faculty_count_available_on_date(const char *day_on);
int faculty_find_next_available_id_for_date(int department_id, const char *day_on);

/* faculty_db.c */
FacStatus faculty_save_mysql(const char *host, const char *user, const char *password, const char *db, unsigned int port);
FacStatus faculty_load_mysql(const char *host, const char *user, const char *password, const char *db, unsigned int port);
const char *fac_status_label(FacStatus st);
int fac_db_ping(const char *host, const char *user, const char *password, const char *db, unsigned int port);
int fac_db_table_row_count(const char *host, const char *user, const char *password,
                          const char *db, unsigned int port, const char *table_name);
FacStatus fac_db_sync_faculty_only(const char *host, const char *user, const char *password,
                                   const char *db, unsigned int port);
FacStatus fac_db_sync_assignments_only(const char *host, const char *user, const char *password,
                                       const char *db, unsigned int port);
FacStatus fac_db_sync_unavailable_only(const char *host, const char *user, const char *password,
                                       const char *db, unsigned int port);
void fac_db_print_connection_info(const char *host, const char *user, const char *db, unsigned int port);

/* faculty_ui.c */
void faculty_ui_render_header(const char *title);
void faculty_ui_render_directory(int dept_filter);
void faculty_ui_set_page(int page_index);
void faculty_ui_next_page(void);
void faculty_ui_prev_page(void);
void faculty_ui_set_status_filter(const char *status_filter);
void faculty_ui_render_quick_index(void);
void faculty_ui_render_search_results(const char *query);
void faculty_ui_render_breadcrumb(const char *module_name, const char *screen_name, int entity_id);
void faculty_ui_render_status_banner(FacStatus st, const char *context_msg);
void faculty_ui_render_capacity_board(void);
void faculty_ui_render_menu_scaffold(void);
void faculty_ui_render_aligned_kv(const char *key, const char *val, int key_width);
void faculty_ui_render_separator_block(const char *label);
void faculty_ui_reset_view_state(void);
int faculty_ui_get_current_page(void);

/* faculty_forms.c */
void faculty_forms_preview_member(const FacultyMember *m);
void faculty_forms_detail_view(int faculty_id);
void faculty_forms_allocation_preview(int faculty_id, int course_id, const char *term, int hours_week);
void faculty_forms_leave_preview(int faculty_id, const char *day_on, const char *reason);
void faculty_forms_transfer_preview(int faculty_id, int new_department_id);
void faculty_forms_print_all_cards(void);
void faculty_forms_check_date_sheet(int faculty_id, const char *day_on);
void faculty_forms_term_load_sheet(int faculty_id, const char *term);
void faculty_forms_sample_member_template(FacultyMember *out_m, int id, const char *code,
                                           const char *name, int dept_id, const char *qual,
                                           int hour_limit, const char *status);
void faculty_forms_print_roster_compact(void);
void faculty_forms_print_assignment_ledger(void);
void faculty_forms_print_leave_ledger(void);

/* faculty_reports.c */
void faculty_reports_workload_summary(const char *term);
void faculty_reports_leave_summary(void);
void faculty_reports_dept_summary(void);
void faculty_reports_filtered_workload(const char *term, int min_hours, int max_hours);
void faculty_reports_over_capacity_list(const char *term);
void faculty_reports_under_capacity_list(const char *term, int threshold_hrs);
void faculty_reports_leaves_by_department(int department_id);
void faculty_reports_leaves_by_date(const char *day_on);
void faculty_reports_term_comparison(const char *term_a, const char *term_b);
void faculty_reports_status_breakdown(void);
void faculty_reports_executive_digest(const char *term);

#endif
