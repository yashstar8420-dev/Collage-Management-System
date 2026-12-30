#include "account.h"
#include <string.h>

/* =================================
   ACCOUNT CREATION
   ================================= */

int account_create(const Account *account)
{
    Account existing;

    if (account == NULL)
        return ACCOUNT_INVALID_INPUT;

    if (strlen(account->alias) == 0 ||
        strlen(account->alias) >= MAX_ALIAS)
        return ACCOUNT_INVALID_INPUT;

    if (account->role < ROLE_STUDENT ||
        account->role > ROLE_ADMIN)
        return ACCOUNT_INVALID_INPUT;

    if (account->status != STATUS_ACTIVE)
        return ACCOUNT_INVALID_INPUT;

    if (account->role == ROLE_STUDENT)
    {
        if (account->student_id <= 0 ||
            account->faculty_id != 0)
            return ACCOUNT_INVALID_INPUT;
    }

    if (account->role == ROLE_FACULTY)
    {
        if (account->faculty_id <= 0 ||
            account->student_id != 0)
            return ACCOUNT_INVALID_INPUT;
    }

    if (account->role == ROLE_ADMIN)
    {
        if (account->student_id != 0 ||
            account->faculty_id != 0)
            return ACCOUNT_INVALID_INPUT;
    }

    if (account_db_find_by_alias(account->alias, &existing)
        == ACCOUNT_SUCCESS)
    {
        return ACCOUNT_DUPLICATE;
    }

    return account_db_insert_account(account);
}


/* =================================
   FIND ACCOUNT BY ID
   ================================= */

int account_find_by_id(int account_id, Account *result)
{
    if (account_id <= 0 || result == NULL)
        return ACCOUNT_INVALID_INPUT;

    return account_db_find_by_id(account_id, result);
}


/* =================================
   IDENTIFY ACCOUNT USING ALIAS
   ================================= */

int account_identify(const char *alias, Account *result)
{
    int status;

    if (alias == NULL || result == NULL ||
        strlen(alias) == 0)
        return ACCOUNT_INVALID_INPUT;

    status = account_db_find_by_alias(alias, result);

    if (status != ACCOUNT_SUCCESS)
        return status;

    if (result->status != STATUS_ACTIVE)
        return ACCOUNT_ACCESS_DENIED;

    return ACCOUNT_SUCCESS;
}


/* =================================
   SET PERMISSION
   ================================= */

int account_set_permission(
    AccountRole role,
    int module_no,
    int can_read,
    int can_edit)
{
    int index;

    if (role < ROLE_STUDENT || role > ROLE_ADMIN)
        return ACCOUNT_INVALID_INPUT;

    if (module_no < 1 || module_no > MAX_MODULES)
        return ACCOUNT_INVALID_INPUT;

    if ((can_read != 0 && can_read != 1) ||
        (can_edit != 0 && can_edit != 1))
        return ACCOUNT_INVALID_INPUT;

    if (can_edit && !can_read)
        return ACCOUNT_INVALID_INPUT;

    index = role - 1;

    permission_grid[index][module_no - 1].can_read = can_read;
    permission_grid[index][module_no - 1].can_edit = can_edit;

    return ACCOUNT_SUCCESS;
}


/* =================================
   LOAD PERMISSIONS
   ================================= */

int account_load_permissions(AccountRole role)
{
    int index;
    int module;

    if (role < ROLE_STUDENT || role > ROLE_ADMIN)
        return ACCOUNT_INVALID_INPUT;

    index = role - 1;

    for (module = 0; module < MAX_MODULES; module++)
    {
        permission_grid[index][module].can_read = 0;
        permission_grid[index][module].can_edit = 0;
    }

    return ACCOUNT_SUCCESS;
}


/* =================================
   RELOAD PERMISSIONS
   ================================= */

int account_reload_permissions(AccountRole role)
{
    return account_load_permissions(role);
}


/* =================================
   CHECK ACCOUNT PERMISSION
   ================================= */

int account_permit(
    int account_id,
    int module_no,
    AccountAction action,
    int target_record_id)
{
    Account account;
    Permission permission;
    int index;
    int result;

    if (account_id <= 0 ||
        module_no < 1 ||
        module_no > MAX_MODULES ||
        target_record_id <= 0)
        return ACCOUNT_INVALID_INPUT;

    if (action < ACTION_READ || action > ACTION_CREATE)
        return ACCOUNT_INVALID_INPUT;

    result = account_session_check(account_id);

    if (result != ACCOUNT_SUCCESS)
    {
        account_log_action(
            account_id, module_no,
            "PROTECTED_ACTION", "DENIED_SESSION");

        return ACCOUNT_SESSION_INVALID;
    }

    result = account_db_find_by_id(account_id, &account);

    if (result != ACCOUNT_SUCCESS)
        return result;

    index = account.role - 1;

    if (index < 0 || index >= MAX_ROLES)
        return ACCOUNT_ACCESS_DENIED;

    permission = permission_grid[index][module_no - 1];

    if (account.role == ROLE_STUDENT &&
        account.student_id != target_record_id)
    {
        account_log_action(
            account_id, module_no,
            "PROTECTED_ACTION", "DENIED_WRONG_RECORD");

        return ACCOUNT_ACCESS_DENIED;
    }

    if (action == ACTION_READ)
    {
        if (!permission.can_read)
        {
            account_log_action(
                account_id, module_no,
                "READ", "DENIED");

            return ACCOUNT_ACCESS_DENIED;
        }
    }
    else
    {
        if (!permission.can_edit)
        {
            account_log_action(
                account_id, module_no,
                "EDIT", "DENIED");

            return ACCOUNT_ACCESS_DENIED;
        }
    }

    account_log_action(
        account_id, module_no,
        "PROTECTED_ACTION", "ALLOWED");

    return ACCOUNT_SUCCESS;
}