#ifndef ACCOUNT_H
#define ACCOUNT_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

/* =================================
   1. ROLE DEFINITIONS
   ================================= */

typedef enum
{
    ROLE_STUDENT = 1,
    ROLE_FACULTY,
    ROLE_ADMIN

} AccountRole;


/* =================================
   2. ACCOUNT STATUS
   ================================= */

typedef enum
{
    STATUS_ACTIVE = 1,
    STATUS_SUSPENDED,
    STATUS_INACTIVE

} AccountStatus;


/* =================================
   3. ACTION DEFINITIONS
   ================================= */

typedef enum
{
    ACTION_READ = 1,
    ACTION_EDIT,
    ACTION_DELETE,
    ACTION_CREATE

} AccountAction;


/* =================================
   4. RETURN CODES
   ================================= */

typedef enum
{
    ACCOUNT_SUCCESS = 0,
    ACCOUNT_NOT_FOUND,
    ACCOUNT_ACCESS_DENIED,
    ACCOUNT_INVALID_INPUT,
    ACCOUNT_DUPLICATE,
    ACCOUNT_DATABASE_ERROR,
    ACCOUNT_SESSION_INVALID,
    ACCOUNT_LAST_ADMIN_PROTECTED

} AccountResult;


/* =================================
   5. CONSTANT DEFINITIONS
   ================================= */

#define MAX_MODULES 20
#define MAX_SESSIONS 100
#define MAX_ROLES 3

#define MAX_ALIAS 50
#define MAX_ACTION 100
#define MAX_OUTCOME 30
#define MAX_TIME 30


/* =================================
   6. ACCOUNT STRUCTURE
   ================================= */

typedef struct
{
    int id;

    char alias[MAX_ALIAS];

    int student_id;
    int faculty_id;

    AccountRole role;
    AccountStatus status;

} Account;


/* =================================
   7. PERMISSION STRUCTURE
   ================================= */

typedef struct
{
    int can_read;
    int can_edit;

} Permission;


/* =================================
   8. TWO-DIMENSIONAL PERMISSION ARRAY
   ================================= */

extern Permission permission_grid[MAX_ROLES][MAX_MODULES];


/* =================================
   9. LINKED LIST FOR ACCOUNT HISTORY
   ================================= */

typedef struct Action
{
    int account_id;

    int module_no;

    char action[MAX_ACTION];

    char outcome[MAX_OUTCOME];

    char at_time[MAX_TIME];

    struct Action *next;

} Action;


/* =================================
   10. SESSION STRUCTURE
   ================================= */

typedef struct
{
    int account_id;

    int is_active;

} AccountSession;

extern AccountSession sessions[MAX_SESSIONS];


/* =================================
   11. PUBLIC FUNCTIONS
   ================================= */

/* Opens User Management screen */

int account_show(void);


/* Identifies account using alias */

int account_identify(
    const char *alias,
    Account *result
);


/* Checks permission including target record */

int account_permit(
    int account_id,
    int module_no,
    AccountAction action,
    int target_record_id
);


/* Changes account status */

int account_deactivate(int account_id);


/* =================================
   12. ACCOUNT MANAGEMENT
   ================================= */

/* Creates an account */

int account_create(const Account *account);


/* Finds account using ID */

int account_find_by_id(
    int account_id,
    Account *result
);


/* Links accounts to student/faculty IDs */

int account_link_student(
    int account_id,
    int student_id
);

int account_link_faculty(
    int account_id,
    int faculty_id
);


/* =================================
   13. PERMISSION MANAGEMENT
   ================================= */

int account_load_permissions(AccountRole role);

int account_reload_permissions(AccountRole role);

int account_set_permission(
    AccountRole role,
    int module_no,
    int can_read,
    int can_edit
);


/* =================================
   14. SESSION MANAGEMENT
   ================================= */

int account_session_start(int account_id);

int account_session_end(int account_id);

int account_session_check(int account_id);


/* =================================
   15. ACCOUNT STATUS MANAGEMENT
   ================================= */

int account_suspend(int account_id);

int account_reactivate(int account_id);


/* =================================
   16. ROLE CHANGE MANAGEMENT
   ================================= */

int account_preview_role_change(
    int account_id,
    AccountRole new_role
);

int account_apply_role_change(
    int account_id,
    AccountRole new_role
);


/* =================================
   17. ACCOUNT HISTORY MANAGEMENT
   ================================= */

/* Records an action in the database */

int account_log_action(
    int account_id,
    int module_no,
    const char *action,
    const char *outcome
);


/* Adds an action to the linked list */

int account_add_recent_action(
    Action **head,
    const Action *new_action
);


/* Displays linked-list history */

void account_display_history(Action *head);


/* Releases linked-list memory */

void account_free_history(Action **head);


/* Retrieves history from database */

int account_db_get_history(
    int account_id,
    int module_no,
    Action **history
);


/* Filters account history */

int account_filter_history(
    int account_id,
    int module_no
);


/* =================================
   18. REPORT FUNCTIONS
   ================================= */

int account_report_users_per_role(void);

int account_report_denials_by_screen(void);

int account_report_inactive_accounts(void);


/* =================================
   19. DATABASE FUNCTIONS
   ================================= */

/* Database connection */

int account_db_connect(void);

void account_db_disconnect(void);


/* Insert account */

int account_db_insert_account(
    const Account *account
);


/* Find account by alias */

int account_db_find_by_alias(
    const char *alias,
    Account *result
);


/* Find account by ID */

int account_db_find_by_id(
    int account_id,
    Account *result
);


/* Update account status */

int account_db_update_status(
    int account_id,
    AccountStatus new_status
);


/* Update account role */

int account_db_update_role(
    int account_id,
    AccountRole new_role
);


/* Count active administrators */

int account_db_count_active_admins(int *count);


/* =================================
   20. END OF HEADER FILE
   ================================= */

#endif