#include "account.h"

/* SESSION STORAGE */
AccountSession sessions[MAX_SESSIONS] = {0};

/* TWO-DIMENSIONAL PERMISSION GRID */
Permission permission_grid[MAX_ROLES][MAX_MODULES] = {0};

/* ADD RECENT ACCOUNT ACTION */
int account_add_recent_action(Action **head, const Action *new_action)
{
    Action *new_node;
    Action *current;

    if (head == NULL || new_action == NULL)
        return ACCOUNT_INVALID_INPUT;

    new_node = malloc(sizeof(Action));

    if (new_node == NULL)
        return ACCOUNT_DATABASE_ERROR;

    *new_node = *new_action;
    new_node->next = NULL;

    if (*head == NULL)
    {
        *head = new_node;
        return ACCOUNT_SUCCESS;
    }

    current = *head;

    while (current->next != NULL)
        current = current->next;

    current->next = new_node;

    return ACCOUNT_SUCCESS;
}

/* DISPLAY ACCOUNT HISTORY */
void account_display_history(Action *head)
{
    Action *current = head;

    if (current == NULL)
    {
        printf("\nNo account history available.\n");
        return;
    }

    printf("\n========== ACCOUNT HISTORY ==========\n");

    printf("%-12s %-12s %-20s %-15s %-20s\n",
           "Account ID", "Module", "Action", "Outcome", "Time");

    while (current != NULL)
    {
        printf("%-12d %-12d %-20s %-15s %-20s\n",
               current->account_id,
               current->module_no,
               current->action,
               current->outcome,
               current->at_time);

        current = current->next;
    }

    printf("=====================================\n");
}

/* FREE ACCOUNT HISTORY */
void account_free_history(Action **head)
{
    Action *current;
    Action *next;

    if (head == NULL)
        return;

    current = *head;

    while (current != NULL)
    {
        next = current->next;
        free(current);
        current = next;
    }

    *head = NULL;
}