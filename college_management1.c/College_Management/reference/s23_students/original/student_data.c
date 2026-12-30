#include "student.h"
#include <stdlib.h>
#include <string.h>

static int compare_students(const Student *a, const Student *b) {
    int name_cmp = strcmp(a->name, b->name);
    if (name_cmp != 0) {
        return name_cmp;
    }
    return strcmp(a->roll_no, b->roll_no);
}

int student_list_insert_sorted(StudentNode **head, const Student *stu) {
    StudentNode *node;
    StudentNode *curr;

    if (head == NULL || stu == NULL) {
        return STU_ERR_INVALID;
    }

    node = (StudentNode *)malloc(sizeof(StudentNode));
    if (node == NULL) {
        return STU_ERR_DB;
    }
    node->data = *stu;
    node->next = NULL;

    if (*head == NULL || compare_students(stu, &(*head)->data) < 0) {
        node->next = *head;
        *head = node;
        return STU_OK;
    }

    curr = *head;
    while (curr->next != NULL && compare_students(stu, &curr->next->data) >= 0) {
        curr = curr->next;
    }
    node->next = curr->next;
    curr->next = node;
    return STU_OK;
}

void student_list_free(StudentNode **head) {
    StudentNode *curr;
    StudentNode *next;

    if (head == NULL) {
        return;
    }
    curr = *head;
    while (curr != NULL) {
        next = curr->next;
        free(curr);
        curr = next;
    }
    *head = NULL;
}

void edit_stack_init(EditStack *stack) {
    if (stack == NULL) {
        return;
    }
    stack->top = NULL;
    stack->count = 0;
}

int edit_stack_push(EditStack *stack, int student_id, const char *field_name,
                    const char *old_val, const char *new_val, const char *ts) {
    EditStackNode *node;

    if (stack == NULL || field_name == NULL || old_val == NULL || new_val == NULL) {
        return STU_ERR_INVALID;
    }

    node = (EditStackNode *)malloc(sizeof(EditStackNode));
    if (node == NULL) {
        return STU_ERR_DB;
    }

    node->student_id = student_id;
    strncpy(node->field_name, field_name, STU_FIELD_LEN - 1);
    node->field_name[STU_FIELD_LEN - 1] = '\0';
    strncpy(node->old_value, old_val, STU_VAL_LEN - 1);
    node->old_value[STU_VAL_LEN - 1] = '\0';
    strncpy(node->new_value, new_val, STU_VAL_LEN - 1);
    node->new_value[STU_VAL_LEN - 1] = '\0';
    if (ts != NULL) {
        strncpy(node->changed_at, ts, STU_TIME_LEN - 1);
        node->changed_at[STU_TIME_LEN - 1] = '\0';
    } else {
        node->changed_at[0] = '\0';
    }

    node->next = stack->top;
    stack->top = node;
    stack->count++;
    return STU_OK;
}

int edit_stack_pop(EditStack *stack, EditStackNode *out) {
    EditStackNode *temp;

    if (stack == NULL || stack->top == NULL) {
        return STU_ERR_NOT_FOUND;
    }
    temp = stack->top;
    if (out != NULL) {
        *out = *temp;
        out->next = NULL;
    }
    stack->top = temp->next;
    free(temp);
    stack->count--;
    return STU_OK;
}

void edit_stack_clear(EditStack *stack) {
    while (stack != NULL && stack->top != NULL) {
        edit_stack_pop(stack, NULL);
    }
}
