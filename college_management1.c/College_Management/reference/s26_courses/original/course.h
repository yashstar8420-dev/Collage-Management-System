#ifndef COURSE_H
#define COURSE_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define COURSE_SUCCESS 0
#define COURSE_ERROR  (-1)

#define CODE_LENGTH 20
#define TITLE_LENGTH 100
#define DATE_LENGTH 11
#define TERM_LENGTH 30
#define MAX_OFFERINGS 100
#define MAX_COURSES 100

#define COURSE_SORT_NONE 0
#define COURSE_SORT_FEE_ASC 1
#define COURSE_SORT_SEATS_ASC 2

struct Course {
    int id;
    char code[CODE_LENGTH];
    char title[TITLE_LENGTH];
    int department_id;
    int duration_weeks;
    int status;
};

struct Offering {
    int id;
    int course_id;
    char term[TERM_LENGTH];
    double fee;
    int capacity;
    char opens_on[DATE_LENGTH];
    char closes_on[DATE_LENGTH];
    int status;
};

struct FeeHistory {
    int id;
    int offering_id;
    double amount;
    char since_date[DATE_LENGTH];
    struct FeeHistory *next;
};

/* In-memory data */
void course_data_init(void);
int course_data_add_course(const struct Course *new_course);
struct Course *course_data_get_course(int course_id);
int course_data_get_course_count(void);
const struct Course *course_data_get_course_at(int index);

int course_data_add_offering(const struct Offering *new_offering);
struct Offering *course_data_get_offering(int offering_id);
int course_data_get_offering_count(void);
const struct Offering *course_data_get_offering_at(int index);

int course_data_add_fee_revision(int fee_history_id, int offering_id,
                                 double amount, const char *since_date);
const struct FeeHistory *course_data_get_fee_history(int offering_id);
void course_data_cleanup(void);

/* Rules */
int course_rules_check_capacity(int new_capacity, int confirmed_count);
int course_rules_check_registration(const struct Offering *offering,
                                    const char *today);
int course_rules_valid_date(const char *date);

/* Reports */
void course_report_open_seats(const int confirmed_counts[], int count);
void course_report_fee_changes(void);
void course_report_closed_offerings(void);

/* Core */
int course_core_create_course(struct Course *new_course);
int course_core_publish_offering(struct Offering *new_offering);
int course_core_search_offerings(const char *title_keyword,
                                 double min_fee, double max_fee,
                                 const int confirmed_counts[],
                                 int confirmed_count, int sort_order,
                                 int result_ids[], int max_results);

/* Flow */
int course_flow_create_course(struct Course *new_course,
                              int department_active);
int course_flow_publish_offering(struct Offering *new_offering,
                                 int department_active);
int course_flow_resize_offering(int offering_id, int new_capacity,
                                int confirmed_count);
int course_flow_revise_fee(int offering_id, int fee_history_id,
                           double new_fee, const char *since_date);
int course_flow_close_offering(int offering_id);

/* MySQL database */
int course_db_connect(const char *host, const char *user,
                      const char *password, const char *database,
                      unsigned int port);
int course_db_is_connected(void);
int course_db_load_all_data(void);
void course_db_disconnect(void);

int course_db_insert_course(struct Course *course);
int course_db_get_course(int course_id, struct Course *course);
int course_db_insert_offering(struct Offering *offering);
int course_db_get_offering(int offering_id, struct Offering *offering);
int course_db_update_capacity(int offering_id, int new_capacity);
int course_db_update_fee(int offering_id, double new_fee);
int course_db_insert_fee_revision(struct FeeHistory *fee);
int course_db_close_offering(int offering_id);

#endif
