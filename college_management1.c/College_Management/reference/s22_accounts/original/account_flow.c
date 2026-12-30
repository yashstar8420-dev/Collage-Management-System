#include "account.h"
#include <string.h>
#include <stdlib.h>

/* =================================
   ACCOUNT FLOW MANAGEMENT
   ================================= */
   /* =================================
   PREVIEW ROLE CHANGE
   ================================= */

int account_preview_role_change(
    int account_id,
    AccountRole new_role)
{
    Account account;

    if (account_id <= 0)
        return ACCOUNT_INVALID_INPUT;

    if (new_role != ROLE_STUDENT &&
        new_role != ROLE_FACULTY &&
        new_role != ROLE_ADMIN)
    {
        return ACCOUNT_INVALID_INPUT;
    }

    int result = account_db_find_by_id(account_id, &account);

    if (result != ACCOUNT_SUCCESS)
        return result;

    printf("\n===== ROLE CHANGE PREVIEW =====\n");

    printf("Account ID: %d\n", account.id);
    printf("Alias: %s\n", account.alias);

    printf("Current Role: %d\n", account.role);
    printf("Proposed Role: %d\n", new_role);

    printf("\nThis is only a preview.\n");
    printf("No database changes have been made.\n");

    return ACCOUNT_SUCCESS;
}
/* =================================
   APPLY ROLE CHANGE
   ================================= */

int account_apply_role_change(
    int account_id,
    AccountRole new_role)
{
    Account account;

    if (account_id <= 0)
        return ACCOUNT_INVALID_INPUT;

    if (new_role != ROLE_STUDENT &&
        new_role != ROLE_FACULTY &&
        new_role != ROLE_ADMIN)
    {
        return ACCOUNT_INVALID_INPUT;
    }

    /* Find existing account */
    int result = account_db_find_by_id(account_id, &account);

    if (result != ACCOUNT_SUCCESS)
        return result;

    /* Prevent removal of the last active administrator */
if (account.role == ROLE_ADMIN &&
    account.status == STATUS_ACTIVE &&
    new_role != ROLE_ADMIN)
{
    int admin_count = 0;

    result = account_db_count_active_admins(&admin_count);

    if (result != ACCOUNT_SUCCESS)
        return result;

    if (admin_count <= 1)
    {
        printf("Cannot change role: At least one active administrator is required.\n");
        return ACCOUNT_INVALID_INPUT;
    }
}

    /* Update role in database */
    result = account_db_update_role(account_id, new_role);

    if (result != ACCOUNT_SUCCESS)
        return result;

    /* Reload permissions for the new role */
    result = account_reload_permissions(new_role);

    if (result != ACCOUNT_SUCCESS)
        return result;

    printf("Account role updated successfully.\n");

    return ACCOUNT_SUCCESS;
}
/* =================================
   SUSPEND ACCOUNT
   ================================= */

int account_suspend(int account_id)
{
    Account account;

    if (account_id <= 0)
        return ACCOUNT_INVALID_INPUT;

    int result = account_db_find_by_id(account_id, &account);

    if (result != ACCOUNT_SUCCESS)
        return result;

    if (account.status == STATUS_SUSPENDED)
    {
        printf("Account is already suspended.\n");
        return ACCOUNT_INVALID_INPUT;
    }

    /* Protect the last active administrator */
if (account.role == ROLE_ADMIN &&
    account.status == STATUS_ACTIVE)
{
    int admin_count = 0;

    result = account_db_count_active_admins(&admin_count);

    if (result != ACCOUNT_SUCCESS)
        return result;

    if (admin_count <= 1)
    {
        printf("Cannot suspend account: At least one active administrator is required.\n");
        return ACCOUNT_INVALID_INPUT;
    }
}

    result = account_db_update_status(account_id, STATUS_SUSPENDED);

    if (result != ACCOUNT_SUCCESS)
        return result;

    printf("Account suspended successfully.\n");

    return ACCOUNT_SUCCESS;
}
/* =================================
   REACTIVATE ACCOUNT
   ================================= */

int account_reactivate(int account_id)
{
    Account account;

    if (account_id <= 0)
        return ACCOUNT_INVALID_INPUT;

    int result = account_db_find_by_id(account_id, &account);

    if (result != ACCOUNT_SUCCESS)
        return result;

    if (account.status == STATUS_ACTIVE)
    {
        printf("Account is already active.\n");
        return ACCOUNT_INVALID_INPUT;
    }

    result = account_db_update_status(account_id, STATUS_ACTIVE);

    if (result != ACCOUNT_SUCCESS)
        return result;

    printf("Account reactivated successfully.\n");

    return ACCOUNT_SUCCESS;
}
/* =================================
   SESSION VALIDATION
   ================================= */

int account_session_check(int account_id)
{
    Account account;
    int result;
    int session_found = 0;

    if (account_id <= 0)
        return ACCOUNT_INVALID_INPUT;

    /* Check account in database */
    result = account_db_find_by_id(account_id, &account);

    if (result != ACCOUNT_SUCCESS)
        return result;

    /* Check account status */
    if (account.status != STATUS_ACTIVE)
    {
        printf("Access denied: Account is inactive.\n");
        return ACCOUNT_INVALID_INPUT;
    }

    /* Check whether session is active */
    for (int i = 0; i < MAX_SESSIONS; i++)
    {
        if (sessions[i].account_id == account_id &&
            sessions[i].is_active == 1)
        {
            session_found = 1;
            break;
        }
    }

    if (!session_found)
    {
        printf("Access denied: No active session.\n");
        return ACCOUNT_INVALID_INPUT;
    }

    printf("Session validation successful.\n");

    return ACCOUNT_SUCCESS;
}
/* =================================
   START ACCOUNT SESSION
   ================================= */

int account_session_start(int account_id)
{
    Account account;
    int result;

    if (account_id <= 0)
        return ACCOUNT_INVALID_INPUT;

    /* Check whether account exists */
    result = account_db_find_by_id(account_id, &account);

    if (result != ACCOUNT_SUCCESS)
        return result;

    /* Only active accounts can start sessions */
    if (account.status != STATUS_ACTIVE)
    {
        printf("Cannot start session: Account is inactive.\n");
        return ACCOUNT_INVALID_INPUT;
    }

    /* Check whether session already exists */
    for (int i = 0; i < MAX_SESSIONS; i++)
    {
        if (sessions[i].account_id == account_id &&
            sessions[i].is_active == 1)
        {
            printf("Session is already active.\n");
            return ACCOUNT_SUCCESS;
        }
    }

    /* Find an available session slot */
    for (int i = 0; i < MAX_SESSIONS; i++)
    {
        if (sessions[i].is_active == 0)
        {
            sessions[i].account_id = account_id;
            sessions[i].is_active = 1;

            printf("Session started successfully.\n");
            return ACCOUNT_SUCCESS;
        }
    }

    printf("Session storage is full.\n");
    return ACCOUNT_INVALID_INPUT;
}
/* =================================
   END ACCOUNT SESSION
   ================================= */

int account_session_end(int account_id)
{
    if (account_id <= 0)
        return ACCOUNT_INVALID_INPUT;

    for (int i = 0; i < MAX_SESSIONS; i++)
    {
        if (sessions[i].account_id == account_id &&
            sessions[i].is_active == 1)
        {
            sessions[i].is_active = 0;

            printf("Session ended successfully.\n");

            return ACCOUNT_SUCCESS;
        }
    }

    printf("No active session found.\n");

    return ACCOUNT_NOT_FOUND;
}/* =================================
   FILTER ACCOUNT HISTORY
   ================================= */

int account_filter_history(int account_id, int module_no)
{
    Action *history = NULL;
    int result;

    if (account_id <= 0 || module_no < 0 ||
        module_no > MAX_MODULES)
        return ACCOUNT_INVALID_INPUT;

    result = account_db_get_history(
        account_id,
        module_no,
        &history
    );

    if (result != ACCOUNT_SUCCESS)
        return result;

    printf("\nACCOUNT HISTORY FILTER\n");

    if (module_no == 0)
        printf("Showing all modules.\n");
    else
        printf("Showing module: %d\n", module_no);

    account_display_history(history);

    account_free_history(&history);

    return ACCOUNT_SUCCESS;
}
/* DEACTIVATE ACCOUNT */
int account_deactivate(int account_id)
{
    return account_suspend(account_id);
}