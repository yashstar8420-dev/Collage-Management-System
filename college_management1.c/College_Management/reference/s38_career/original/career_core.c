
#include <stdio.h>
#include <string.h>
#include <math.h>
#include "career.h"

/* Check whether a string contains a terminating null
   character within the given maximum length. */
static int career_string_is_valid(
    const char *value,
    size_t maximum_length)
{
    if (value == NULL)
    {
        return 0;
    }

    if (memchr(value, '\0', maximum_length) == NULL)
    {
        return 0;
    }

    return value[0] != '\0';
}


/* Check whether a year is a leap year. */
static int career_is_leap_year(int year)
{
    if (year % 400 == 0)
    {
        return 1;
    }

    if (year % 100 == 0)
    {
        return 0;
    }

    return year % 4 == 0;
}


/* Validate a date written in YYYY-MM-DD format. */
static int career_is_valid_date(const char *date)
{
    int year;
    int month;
    int day;

    int days_in_month[] = {
        31, 28, 31, 30, 31, 30,
        31, 31, 30, 31, 30, 31
    };

    int i;

    if (date == NULL)
    {
        return 0;
    }

    if (strlen(date) != 10)
    {
        return 0;
    }

    if (date[4] != '-' || date[7] != '-')
    {
        return 0;
    }

    for (i = 0; i < 10; i++)
    {
        if (i == 4 || i == 7)
        {
            continue;
        }

        if (date[i] < '0' || date[i] > '9')
        {
            return 0;
        }
    }

    year = (date[0] - '0') * 1000
         + (date[1] - '0') * 100
         + (date[2] - '0') * 10
         + (date[3] - '0');

    month = (date[5] - '0') * 10
          + (date[6] - '0');

    day = (date[8] - '0') * 10
        + (date[9] - '0');

    if (year < 1 || month < 1 || month > 12)
    {
        return 0;
    }

    if (career_is_leap_year(year))
    {
        days_in_month[1] = 29;
    }

    if (day < 1 || day > days_in_month[month - 1])
    {
        return 0;
    }

    return 1;
}


/* Find the position of a drive in the store.
   Returns -1 if the drive does not exist. */
static int career_get_drive_index(
    const CareerStore *store,
    int drive_id)
{
    int i;

    if (store == NULL || drive_id <= 0)
    {
        return -1;
    }

    for (i = 0; i < store->drive_count; i++)
    {
        if (store->drives[i].drive_id == drive_id)
        {
            return i;
        }
    }

    return -1;
}


/* Check whether a department is allowed for a drive. */
static int career_is_department_allowed(
    const CareerStore *store,
    int drive_id,
    int department_id)
{
    int i;

    for (i = 0; i < store->department_count; i++)
    {
        if (store->departments[i].drive_id == drive_id &&
            store->departments[i].department_id == department_id)
        {
            return 1;
        }
    }

    return 0;
}


/* ---------------------------------------------------------
   1. REGISTER A NEW PLACEMENT DRIVE
   --------------------------------------------------------- */

CareerResult career_register_drive(
    CareerStore *store,
    const CareerDrive *drive,
    const int department_ids[],
    size_t department_count,
    int *new_drive_id)
{
    CareerDrive new_drive;
    size_t i;
    size_t j;

    if (store == NULL || drive == NULL ||
        department_ids == NULL || new_drive_id == NULL)
    {
        return CAREER_INVALID_INPUT;
    }

    if (store->drive_count < 0 ||
        store->drive_count >= CAREER_MAX_DRIVES ||
        store->department_count < 0 ||
        store->department_count > CAREER_MAX_DEPARTMENTS)
    {
        return CAREER_CAPACITY_FULL;
    }

    if (store->next_drive_id <= 0)
    {
        return CAREER_ERROR;
    }

    if (!career_string_is_valid(
            drive->employer, CAREER_NAME_LENGTH) ||
        !career_string_is_valid(
            drive->title, CAREER_TITLE_LENGTH))
    {
        return CAREER_INVALID_INPUT;
    }

    if (!career_is_valid_date(drive->deadline))
    {
        return CAREER_INVALID_INPUT;
    }

    if (!isfinite(drive->min_pct) ||
        drive->min_pct < 0.0 ||
        drive->min_pct > 100.0)
    {
        return CAREER_INVALID_INPUT;
    }

    if (department_count == 0 ||
        department_count > CAREER_MAX_DEPARTMENTS)
    {
        return CAREER_INVALID_INPUT;
    }

    if (department_count >
        (size_t)(CAREER_MAX_DEPARTMENTS -
                 store->department_count))
    {
        return CAREER_CAPACITY_FULL;
    }

    /* Every department ID must be positive.
       Duplicate department IDs are not allowed. */
    for (i = 0; i < department_count; i++)
    {
        if (department_ids[i] <= 0)
        {
            return CAREER_INVALID_INPUT;
        }

        for (j = i + 1; j < department_count; j++)
        {
            if (department_ids[i] == department_ids[j])
            {
                return CAREER_DUPLICATE;
            }
        }
    }

    /* Prepare the drive before changing the store. */
    new_drive = *drive;

    new_drive.drive_id = store->next_drive_id;

    store->drives[store->drive_count] = new_drive;

    store->drive_count++;

    /* Save the departments allowed for this drive. */
    for (i = 0; i < department_count; i++)
    {
        store->departments[store->department_count].drive_id =
            new_drive.drive_id;

        store->departments[store->department_count].department_id =
            department_ids[i];

        store->department_count++;
    }

    *new_drive_id = new_drive.drive_id;

    store->next_drive_id++;

    return CAREER_SUCCESS;
}


/* ---------------------------------------------------------
   2. FIND AN EXISTING PLACEMENT DRIVE
   --------------------------------------------------------- */

CareerResult career_find_drive(
    const CareerStore *store,
    int drive_id,
    CareerDrive *result)
{
    int index;

    if (store == NULL || result == NULL || drive_id <= 0)
    {
        return CAREER_INVALID_INPUT;
    }

    index = career_get_drive_index(store, drive_id);

    if (index == -1)
    {
        return CAREER_NOT_FOUND;
    }

    *result = store->drives[index];

    return CAREER_SUCCESS;
}


/* ---------------------------------------------------------
   3. CHECK STUDENT ELIGIBILITY FOR A DRIVE
   --------------------------------------------------------- */

CareerResult career_qualify(
    const CareerStore *store,
    int drive_id,
    const CareerStudentInfo *student,
    CareerEligibilityStatus *eligibility)
{
    int drive_index;

    const CareerDrive *drive;

    if (store == NULL || student == NULL ||
        eligibility == NULL)
    {
        return CAREER_INVALID_INPUT;
    }

    drive_index = career_get_drive_index(store, drive_id);

    if (drive_index == -1)
    {
        return CAREER_NOT_FOUND;
    }

    drive = &store->drives[drive_index];

    if (student->student_id <= 0 ||
        student->department_id <= 0 ||
        (student->is_active != 0 &&
         student->is_active != 1) ||
        (student->results_published != 0 &&
         student->results_published != 1))
    {
        return CAREER_INVALID_INPUT;
    }

    /* Inactive students cannot apply. */
    if (student->is_active == 0)
    {
        *eligibility = ELIGIBILITY_REJECTED;

        return CAREER_NOT_ELIGIBLE;
    }

    /* The student's department must be allowed. */
    if (!career_is_department_allowed(
            store, drive_id, student->department_id))
    {
        *eligibility = ELIGIBILITY_REJECTED;

        return CAREER_NOT_ELIGIBLE;
    }

    /* Published results are required for a final decision. */
    if (student->results_published == 0)
    {
        *eligibility = ELIGIBILITY_PENDING;

        return CAREER_PENDING_REVIEW;
    }

    if (!isfinite(student->percentage) ||
        student->percentage < 0.0 ||
        student->percentage > 100.0)
    {
        return CAREER_INVALID_INPUT;
    }

    /* A student meeting the exact minimum qualifies. */
    if (student->percentage >= drive->min_pct)
    {
        *eligibility = ELIGIBILITY_APPROVED;

        return CAREER_SUCCESS;
    }

    *eligibility = ELIGIBILITY_REJECTED;

    return CAREER_NOT_ELIGIBLE;
}


/* ---------------------------------------------------------
   4. REGISTER A STUDENT'S APPLICATION
   --------------------------------------------------------- */

CareerResult career_apply(
    CareerStore *store,
    int drive_id,
    const CareerStudentInfo *student,
    const char *today,
    int *new_application_id)
{
    CareerEligibilityStatus eligibility;
    CareerResult result;

    int drive_index;
    int i;

    if (store == NULL || student == NULL ||
        today == NULL || new_application_id == NULL)
    {
        return CAREER_INVALID_INPUT;
    }

    if (store->application_count < 0 ||
        store->application_count >= CAREER_MAX_APPLICATIONS)
    {
        return CAREER_CAPACITY_FULL;
    }

    if (!career_is_valid_date(today))
    {
        return CAREER_INVALID_INPUT;
    }

    drive_index = career_get_drive_index(store, drive_id);

    if (drive_index == -1)
    {
        return CAREER_NOT_FOUND;
    }

    /* Applications cannot be submitted after the deadline. */
    if (strcmp(today, store->drives[drive_index].deadline) > 0)
    {
        return CAREER_DEADLINE_PASSED;
    }

    /* A student may apply only once to the same drive. */
    for (i = 0; i < store->application_count; i++)
    {
        if (store->applications[i].drive_id == drive_id &&
            store->applications[i].student_id ==
            student->student_id)
        {
            return CAREER_DUPLICATE;
        }
    }

    if (store->next_application_id <= 0)
    {
        return CAREER_ERROR;
    }

    /* Check eligibility before creating the application. */
    result = career_qualify(
        store,
        drive_id,
        student,
        &eligibility
    );

    if (result != CAREER_SUCCESS)
    {
        return result;
    }

    /* Create the application only after all checks pass. */
    store->applications[store->application_count].application_id =
        store->next_application_id;

    store->applications[store->application_count].drive_id =
        drive_id;

    store->applications[store->application_count].student_id =
        student->student_id;

    store->applications[store->application_count].status =
        APPLICATION_APPLIED;

    *new_application_id = store->next_application_id;

    store->application_count++;

    store->next_application_id++;

    return CAREER_SUCCESS;
}
