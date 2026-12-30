#include "admit.h"

void admit_assign_reviewer(void)
{
    int application_id;
    int reviewer_id;
    char query[300];

    if (conn == NULL)
    {
        printf("Database is not connected.\n");
        return;
    }

    printf("\n===== ASSIGN REVIEWER =====\n");

    printf("Enter application ID: ");

    if (scanf("%d", &application_id) != 1)
    {
        printf("Invalid application ID.\n");

        int ch;
        while ((ch = getchar()) != '\n' && ch != EOF)
        {
        }

        return;
    }

    printf("Enter reviewer ID: ");

    if (scanf("%d", &reviewer_id) != 1)
    {
        printf("Invalid reviewer ID.\n");

        int ch;
        while ((ch = getchar()) != '\n' && ch != EOF)
        {
        }

        return;
    }

    int ch;
    while ((ch = getchar()) != '\n' && ch != EOF)
    {
    }

    if (application_id <= 0 || reviewer_id <= 0)
    {
        printf("Application ID and reviewer ID must be positive.\n");
        return;
    }

    if (!admit_is_eligible(application_id))
    {
        printf("This application is not ready for review.\n");
        return;
    }

    snprintf(query, sizeof(query),
        "INSERT INTO application_reviewers "
        "(application_id, reviewer_id) "
        "VALUES (%d, %d)",
        application_id, reviewer_id);

    if (mysql_query(conn, query) != 0)
    {
        printf("Reviewer assignment failed: %s\n",
               mysql_error(conn));
        return;
    }

    printf("Reviewer assigned successfully.\n");
    printf("Application ID: %d\n", application_id);
    printf("Reviewer ID: %d\n", reviewer_id);
}

void admit_record_decision(void)
{
    int application_id;
    int reviewer_id;
    int choice;

    char decision_type[20];
    char reason[500];
    char escaped_reason[1001];
    char query[1500];

    MYSQL_RES *result;
    MYSQL_ROW row;

    if (conn == NULL)
    {
        printf("Database is not connected.\n");
        return;
    }

    printf("\n===== RECORD ADMISSION DECISION =====\n");

    printf("Enter application ID: ");

    if (scanf("%d", &application_id) != 1)
    {
        printf("Invalid application ID.\n");

        int ch;
        while ((ch = getchar()) != '\n' && ch != EOF)
        {
        }

        return;
    }

    printf("Enter reviewer ID: ");

    if (scanf("%d", &reviewer_id) != 1)
    {
        printf("Invalid reviewer ID.\n");

        int ch;
        while ((ch = getchar()) != '\n' && ch != EOF)
        {
        }

        return;
    }

    printf("\n1. Accept\n");
    printf("2. Decline\n");
    printf("3. Waitlist\n");
    printf("Enter decision: ");

    if (scanf("%d", &choice) != 1)
    {
        printf("Invalid decision choice.\n");

        int ch;
        while ((ch = getchar()) != '\n' && ch != EOF)
        {
        }

        return;
    }

    int ch;
    while ((ch = getchar()) != '\n' && ch != EOF)
    {
    }

    if (application_id <= 0 || reviewer_id <= 0)
    {
        printf("IDs must be positive.\n");
        return;
    }

    if (choice == 1)
    {
        strcpy(decision_type, "ACCEPTED");
    }
    else if (choice == 2)
    {
        strcpy(decision_type, "DECLINED");
    }
    else if (choice == 3)
    {
        strcpy(decision_type, "WAITLISTED");
    }
    else
    {
        printf("Choose 1, 2 or 3.\n");
        return;
    }

    printf("Enter decision reason: ");

    if (fgets(reason, sizeof(reason), stdin) == NULL)
    {
        printf("Could not read the decision reason.\n");
        return;
    }

    reason[strcspn(reason, "\n")] = '\0';

    if (strlen(reason) == 0)
    {
        printf("Decision reason cannot be empty.\n");
        return;
    }

    if (!admit_is_eligible(application_id))
    {
        printf("Application is not eligible for a decision.\n");
        return;
    }

    snprintf(query, sizeof(query),
        "SELECT COUNT(*) FROM application_reviewers "
        "WHERE application_id = %d AND reviewer_id = %d",
        application_id, reviewer_id);

    if (mysql_query(conn, query) != 0)
    {
        printf("Could not verify reviewer assignment: %s\n",
               mysql_error(conn));
        return;
    }

    result = mysql_store_result(conn);

    if (result == NULL)
    {
        printf("Could not read reviewer assignment.\n");
        return;
    }

    row = mysql_fetch_row(result);

    int assigned = row != NULL && atoi(row[0]) > 0;

    mysql_free_result(result);

    if (!assigned)
    {
        printf("This reviewer is not assigned to this application.\n");
        return;
    }

    snprintf(query, sizeof(query),
        "SELECT COUNT(*) FROM decisions WHERE application_id = %d",
        application_id);

    if (mysql_query(conn, query) != 0)
    {
        printf("Could not check previous decisions: %s\n",
               mysql_error(conn));
        return;
    }

    result = mysql_store_result(conn);

    if (result == NULL)
    {
        printf("Could not read previous decisions.\n");
        return;
    }

    row = mysql_fetch_row(result);

    int previous_decisions = row == NULL ? 0 : atoi(row[0]);

    mysql_free_result(result);

    if (previous_decisions > 0)
    {
        printf("A decision has already been recorded for this application.\n");
        return;
    }

    mysql_real_escape_string(
        conn, escaped_reason, reason, strlen(reason));

    if (mysql_query(conn, "START TRANSACTION") != 0)
    {
        printf("Could not start database transaction: %s\n",
               mysql_error(conn));
        return;
    }

    snprintf(query, sizeof(query),
        "INSERT INTO decisions "
        "(application_id, reviewer_id, decision_type, reason) "
        "VALUES (%d, %d, '%s', '%s')",
        application_id, reviewer_id, decision_type, escaped_reason);

    if (mysql_query(conn, query) != 0)
    {
        printf("Could not save decision: %s\n", mysql_error(conn));
        mysql_query(conn, "ROLLBACK");
        return;
    }

    if (strcmp(decision_type, "WAITLISTED") == 0)
    {
        snprintf(query, sizeof(query),
            "INSERT INTO intake_waitlist (application_id, intake) "
            "SELECT id, intake FROM applications WHERE id = %d",
            application_id);

        if (mysql_query(conn, query) != 0)
        {
            printf("Could not add application to waitlist: %s\n",
                   mysql_error(conn));
            mysql_query(conn, "ROLLBACK");
            return;
        }
    }

    if (mysql_query(conn, "COMMIT") != 0)
    {
        printf("Could not commit decision: %s\n", mysql_error(conn));
        mysql_query(conn, "ROLLBACK");
        return;
    }

    printf("\nDecision recorded successfully!\n");
    printf("Application ID: %d\n", application_id);
    printf("Reviewer ID: %d\n", reviewer_id);
    printf("Decision: %s\n", decision_type);
    printf("Reason: %s\n", reason);
}

void admit_display_decisions(void)
{
    MYSQL_RES *result;
    MYSQL_ROW row;

    if (conn == NULL)
    {
        printf("Database is not connected.\n");
        return;
    }

    printf("\n========== ADMISSION DECISION LOG ==========\n");

    if (mysql_query(conn,
        "SELECT d.id, d.application_id, d.reviewer_id, "
        "d.decision_type, d.reason, d.decided_at "
        "FROM decisions d ORDER BY d.decided_at ASC") != 0)
    {
        printf("Could not retrieve decisions: %s\n",
               mysql_error(conn));
        return;
    }

    result = mysql_store_result(conn);

    if (result == NULL)
    {
        printf("Could not read decision records.\n");
        return;
    }

    if (mysql_num_rows(result) == 0)
    {
        printf("No decisions have been recorded.\n");
        mysql_free_result(result);
        return;
    }

    while ((row = mysql_fetch_row(result)) != NULL)
    {
        printf("\nDecision ID: %s\n", row[0]);
        printf("Application ID: %s\n", row[1]);
        printf("Reviewer ID: %s\n", row[2]);
        printf("Decision: %s\n", row[3]);
        printf("Reason: %s\n", row[4]);
        printf("Decision Date: %s\n", row[5]);
        printf("----------------------------------------\n");
    }

    mysql_free_result(result);

    printf("Decision records displayed successfully.\n");
}

/* Check whether an application has a particular admission decision. */
static int admit_offer_has_decision(
    int application_id,
    const char *decision)
{
    char query[300];

    snprintf(
        query,
        sizeof(query),
        "SELECT COUNT(*) FROM decisions "
        "WHERE application_id = %d "
        "AND decision_type = '%s'",
        application_id,
        decision
    );

    if (mysql_query(conn, query) != 0)
    {
        printf("Database error: %s\n", mysql_error(conn));
        return 0;
    }

    MYSQL_RES *result = mysql_store_result(conn);

    if (result == NULL)
    {
        printf("Could not read decision result.\n");
        return 0;
    }

    MYSQL_ROW row = mysql_fetch_row(result);

    int found = 0;

    if (row != NULL && row[0] != NULL)
    {
        found = atoi(row[0]) > 0;
    }

    mysql_free_result(result);

    return found;
}

/* Issue an admission offer to an accepted applicant. */
void admit_issue_offer(void)
{
    int application_id;
    char expiry_date[20];
    char escaped_date[50];
    char query[500];

    printf("\n========== ISSUE ADMISSION OFFER ==========\n");

    printf("Enter application ID: ");

    if (scanf("%d", &application_id) != 1 || application_id <= 0)
    {
        printf("Invalid application ID.\n");

        int ch;
        while ((ch = getchar()) != '\n' && ch != EOF)
        {
        }

        return;
    }

    int ch;
    while ((ch = getchar()) != '\n' && ch != EOF)
    {
    }

    if (!admit_offer_has_decision(application_id, "ACCEPTED"))
    {
        printf("This application does not have an ACCEPTED decision.\n");
        return;
    }

    printf("Enter offer expiry date (YYYY-MM-DD): ");

    if (fgets(expiry_date, sizeof(expiry_date), stdin) == NULL)
    {
        printf("Could not read expiry date.\n");
        return;
    }

    expiry_date[strcspn(expiry_date, "\n")] = '\0';

    if (strlen(expiry_date) != 10)
    {
        printf("Invalid date format. Use YYYY-MM-DD.\n");
        return;
    }

    mysql_real_escape_string(
        conn,
        escaped_date,
        expiry_date,
        (unsigned long)strlen(expiry_date)
    );

    snprintf(
        query,
        sizeof(query),
        "INSERT INTO offers (application_id, expires_at) "
        "SELECT %d, STR_TO_DATE('%s', '%%Y-%%m-%%d') "
        "WHERE STR_TO_DATE('%s', '%%Y-%%m-%%d') > NOW() "
        "AND NOT EXISTS "
        "(SELECT 1 FROM offers WHERE application_id = %d)",
        application_id,
        escaped_date,
        escaped_date,
        application_id
    );

    if (mysql_query(conn, query) != 0)
    {
        printf("Could not issue offer: %s\n", mysql_error(conn));
        return;
    }

    if (mysql_affected_rows(conn) == 1)
    {
        printf("Admission offer issued successfully!\n");
        printf("Expiry date: %s\n", expiry_date);
    }
    else
    {
        printf("Offer was not issued.\n");
        printf("Check that the date is valid and in the future,\n");
        printf("and that this application has no existing offer.\n");
    }
}

/* Update the status of an existing admission offer. */
void admit_update_offer(void)
{
    int application_id;
    int choice;
    char query[400];

    printf("\n========== UPDATE ADMISSION OFFER ==========\n");

    printf("Enter application ID: ");

    if (scanf("%d", &application_id) != 1 || application_id <= 0)
    {
        printf("Invalid application ID.\n");

        int ch;
        while ((ch = getchar()) != '\n' && ch != EOF)
        {
        }

        return;
    }

    printf("\n1. Accept Offer\n");
    printf("2. Withdraw Offer\n");
    printf("3. Mark Offer as Expired\n");
    printf("Enter your choice: ");

    if (scanf("%d", &choice) != 1)
    {
        printf("Invalid choice.\n");

        int ch;
        while ((ch = getchar()) != '\n' && ch != EOF)
        {
        }

        return;
    }

    switch (choice)
    {
        case 1:
            snprintf(
                query,
                sizeof(query),
                "UPDATE offers "
                "SET offer_status = 'ACCEPTED' "
                "WHERE application_id = %d "
                "AND offer_status = 'ISSUED' "
                "AND expires_at > NOW()",
                application_id
            );
            break;

        case 2:
            snprintf(
                query,
                sizeof(query),
                "UPDATE offers "
                "SET offer_status = 'WITHDRAWN' "
                "WHERE application_id = %d "
                "AND offer_status = 'ISSUED' "
                "AND expires_at > NOW()",
                application_id
            );
            break;

        case 3:
            snprintf(
                query,
                sizeof(query),
                "UPDATE offers "
                "SET offer_status = 'EXPIRED' "
                "WHERE application_id = %d "
                "AND offer_status = 'ISSUED' "
                "AND expires_at <= NOW()",
                application_id
            );
            break;

        default:
            printf("Invalid choice. Select 1, 2 or 3.\n");
            return;
    }

    if (mysql_query(conn, query) != 0)
    {
        printf("Offer update failed: %s\n", mysql_error(conn));
        return;
    }

    if (mysql_affected_rows(conn) == 1)
    {
        printf("Admission offer status updated successfully.\n");
    }
    else
    {
        printf("Offer was not updated.\n");
        printf("Check the application ID, current status and expiry date.\n");
    }
}

/* Convert an accepted admission offer into a student reference. */
void admit_convert(void)
{
    int application_id;
    char roll_number[31];
    char escaped_roll[70];
    char query[700];

    printf("\n========== ADMISSION CONVERSION ==========\n");

    printf("Enter application ID: ");

    if (scanf("%d", &application_id) != 1 || application_id <= 0)
    {
        printf("Invalid application ID.\n");

        int ch;
        while ((ch = getchar()) != '\n' && ch != EOF)
        {
        }

        return;
    }

    int ch;
    while ((ch = getchar()) != '\n' && ch != EOF)
    {
    }

    /* Check whether the application has an accepted offer. */
    snprintf(
        query,
        sizeof(query),
        "SELECT COUNT(*) FROM offers "
        "WHERE application_id = %d "
        "AND offer_status = 'ACCEPTED'",
        application_id
    );

    if (mysql_query(conn, query) != 0)
    {
        printf("Database error: %s\n", mysql_error(conn));
        return;
    }

    MYSQL_RES *result = mysql_store_result(conn);

    if (result == NULL)
    {
        printf("Could not read offer information.\n");
        return;
    }

    MYSQL_ROW row = mysql_fetch_row(result);

    int accepted_offer = 0;

    if (row != NULL && row[0] != NULL)
    {
        accepted_offer = atoi(row[0]);
    }

    mysql_free_result(result);

    if (accepted_offer == 0)
    {
        printf("Conversion denied.\n");
        printf("This application does not have an accepted offer.\n");
        return;
    }

    /* Check whether the application was converted previously. */
    snprintf(
        query,
        sizeof(query),
        "SELECT COUNT(*) FROM admission_conversions "
        "WHERE application_id = %d",
        application_id
    );

    if (mysql_query(conn, query) != 0)
    {
        printf("Database error: %s\n", mysql_error(conn));
        return;
    }

    result = mysql_store_result(conn);

    if (result == NULL)
    {
        printf("Could not check previous conversion.\n");
        return;
    }

    row = mysql_fetch_row(result);

    int already_converted = 0;

    if (row != NULL && row[0] != NULL)
    {
        already_converted = atoi(row[0]);
    }

    mysql_free_result(result);

    if (already_converted > 0)
    {
        printf("This application has already been converted.\n");
        return;
    }

    /* Read the new student roll number. */
    printf("Enter student roll number: ");

    if (fgets(roll_number, sizeof(roll_number), stdin) == NULL)
    {
        printf("Could not read roll number.\n");
        return;
    }

    roll_number[strcspn(roll_number, "\n")] = '\0';

    if (strlen(roll_number) == 0)
    {
        printf("Roll number cannot be empty.\n");
        return;
    }

    mysql_real_escape_string(
        conn,
        escaped_roll,
        roll_number,
        (unsigned long)strlen(roll_number)
    );

    /* Insert the conversion only if the roll number is unused. */
    snprintf(
        query,
        sizeof(query),
        "INSERT INTO admission_conversions "
        "(application_id, roll_number) "
        "SELECT %d, '%s' "
        "WHERE NOT EXISTS "
        "(SELECT 1 FROM admission_conversions "
        "WHERE roll_number = '%s')",
        application_id,
        escaped_roll,
        escaped_roll
    );

    if (mysql_query(conn, query) != 0)
    {
        printf("Conversion failed: %s\n", mysql_error(conn));
        return;
    }

    if (mysql_affected_rows(conn) == 1)
    {
        printf("\nAdmission conversion successful!\n");
        printf("Application ID: %d\n", application_id);
        printf("Student Roll Number: %s\n", roll_number);
    }
    else
    {
        printf("Conversion was not completed.\n");
        printf("The roll number may already be assigned.\n");
    }
}
void admit_add_waitlist(void)
{
    int application_id;
    char query[300];

    if (conn == NULL)
    {
        printf("Database is not connected.\n");
        return;
    }

    printf("\n========== ADD TO WAITLIST ==========\n");
    printf("Enter application ID: ");

    if (scanf("%d", &application_id) != 1 || application_id <= 0)
    {
        printf("Invalid application ID.\n");
        int ch;
        while ((ch = getchar()) != '\n' && ch != EOF) {}
        return;
    }

    int ch;
    while ((ch = getchar()) != '\n' && ch != EOF) {}

    snprintf(
        query,
        sizeof(query),
        "INSERT INTO intake_waitlist (application_id, intake) "
        "SELECT id, intake FROM applications WHERE id = %d",
        application_id
    );

    if (mysql_query(conn, query) != 0)
    {
        printf("Could not add application to waitlist: %s\n", mysql_error(conn));
        return;
    }

    if (mysql_affected_rows(conn) > 0)
    {
        printf("Application %d added to waitlist.\n", application_id);
    }
    else
    {
        printf("No matching application found for ID %d.\n", application_id);
    }
}

void admit_display_waitlist(void)
{
    MYSQL_RES *result;
    MYSQL_ROW row;

    if (conn == NULL)
    {
        printf("Database is not connected.\n");
        return;
    }

    printf("\n========== WAITLIST ==========\n");

    if (mysql_query(conn, "SELECT * FROM intake_waitlist") != 0)
    {
        printf("Could not fetch waitlist: %s\n", mysql_error(conn));
        return;
    }

    result = mysql_store_result(conn);
    if (result == NULL)
    {
        printf("Could not read waitlist data.\n");
        return;
    }

    if (mysql_num_rows(result) == 0)
    {
        printf("No applications on the waitlist.\n");
        mysql_free_result(result);
        return;
    }

    while ((row = mysql_fetch_row(result)) != NULL)
    {
        printf("Application ID: %s | Intake: %s\n",
               row[0] ? row[0] : "",
               row[1] ? row[1] : "");
    }

    mysql_free_result(result);
}
