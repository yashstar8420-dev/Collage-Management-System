#ifndef STUDENT_H
#define STUDENT_H

#include <stddef.h>

#define STU_ROLL_LEN   32
#define STU_NAME_LEN   120
#define STU_PHONE_LEN  24
#define STU_EMAIL_LEN  120
#define STU_FIELD_LEN  40
#define STU_VAL_LEN    128
#define STU_TIME_LEN   32

typedef enum {
    STU_OK = 0,
    STU_ERR_INVALID,
    STU_ERR_NOT_FOUND,
    STU_ERR_CONFLICT,
    STU_ERR_DENIED,
    STU_ERR_DB
} StudentStatusCode;

typedef enum {
    STU_STATE_ACTIVE = 1,
    STU_STATE_PAUSED,
    STU_STATE_GRADUATED,
    STU_STATE_ARCHIVED
} StudentLifecycle;

typedef struct {
    int id;
    int application_id;
    char roll_no[STU_ROLL_LEN];
    char name[STU_NAME_LEN];
    char phone[STU_PHONE_LEN];
    char email[STU_EMAIL_LEN];
    int department_id;
    int entry_year;
    StudentLifecycle status;
} Student;

/* Linked list node for search matches */
typedef struct StudentNode {
    Student data;
    struct StudentNode *next;
} StudentNode;

/* Stack node for unsaved profile edits */
typedef struct EditStackNode {
    int student_id;
    char field_name[STU_FIELD_LEN];
    char old_value[STU_VAL_LEN];
    char new_value[STU_VAL_LEN];
    char changed_at[STU_TIME_LEN];
    struct EditStackNode *next;
} EditStackNode;

typedef struct {
    EditStackNode *top;
    int count;
} EditStack;

/* Linked list operations (sorted by name, then roll_no) */
int student_list_insert_sorted(StudentNode **head, const Student *stu);
void student_list_free(StudentNode **head);

/* Unsaved edit stack operations */
void edit_stack_init(EditStack *stack);
int edit_stack_push(EditStack *stack, int student_id, const char *field_name,
                    const char *old_val, const char *new_val, const char *ts);
int edit_stack_pop(EditStack *stack, EditStackNode *out);
void edit_stack_clear(EditStack *stack);

/* Public module contract (from PDF page 21) */
StudentStatusCode student_show(void);
StudentStatusCode student_enroll(int application_id, char *out_roll_no, size_t out_size, int *out_student_id);
StudentStatusCode student_search(const char *query, int entry_year, StudentNode **out_list);
StudentStatusCode student_archive(int student_id, char *blocker_summary, size_t summary_size);

#endif
