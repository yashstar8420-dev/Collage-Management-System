#include "exam.h"

static int passed = 0;
static int failed = 0;

static void check(const char *name,
                  int actual,
                  int expected)
{
    if (actual == expected)
    {
        printf("[PASS] %s\n", name);
        passed++;
    }
    else
    {
        printf("[FAIL] %s | Expected: %d | Actual: %d\n",
               name, expected, actual);
        failed++;
    }
}

static void test_transactions(ExamDatabase *db)
{
    check("Transaction start",
          exam_db_begin(db), EXAM_OK);

    check("Duplicate transaction rejected",
          exam_db_begin(db), EXAM_INVALID_STATE);

    check("Transaction rollback",
          exam_db_rollback(db), EXAM_OK);

    check("Transaction restart",
          exam_db_begin(db), EXAM_OK);

    check("Transaction commit",
          exam_db_commit(db), EXAM_OK);

    check("Commit without transaction rejected",
          exam_db_commit(db), EXAM_INVALID_STATE);
}

static void test_database_records(ExamDatabase *db)
{
    Exam exam = {0};
    ExamRoom room = {0};
    Candidate candidate = {0};
    Candidate duplicate;
    int result;

    result = exam_db_begin(db);

    check("Start record testing transaction",
          result, EXAM_OK);

    if (result != EXAM_OK)
        return;

    exam.offering_id = 101;
    exam.duration_min = 60;
    exam.max_marks = 100;
    exam.threshold = 75;

    strcpy(exam.starts_at, "2026-12-20 10:00:00");
    strcpy(exam.status, "DRAFT");

    result = exam_db_save_exam(db, &exam);

    check("Insert exam into MySQL",
          result, EXAM_OK);

    if (result != EXAM_OK)
        goto cleanup;

    check("MySQL generated exam ID",
          exam.id > 0, 1);

    printf("Generated exam ID: %d\n", exam.id);

    exam.duration_min = 90;

    check("Update existing exam",
          exam_db_save_exam(db, &exam),
          EXAM_OK);

    room.exam_id = exam.id;
    room.capacity = 30;
    room.faculty_id = 201;

    strcpy(room.room, "Room 101");

    result = exam_db_save_room(db, &room);

    check("Insert examination room",
          result, EXAM_OK);

    if (result != EXAM_OK)
        goto cleanup;

    check("MySQL generated room ID",
          room.id > 0, 1);

    room.capacity = 35;

    check("Update room capacity",
          exam_db_save_room(db, &room),
          EXAM_OK);

    candidate.exam_id = exam.id;
    candidate.student_id = 301;

    strcpy(candidate.roll_no, "301");
    strcpy(candidate.student_name, "Test Student");
    strcpy(candidate.status, "ELIGIBLE");

    result = exam_db_save_candidate(db, &candidate);

    check("Insert eligible candidate",
          result, EXAM_OK);

    if (result != EXAM_OK)
        goto cleanup;

    check("MySQL generated candidate ID",
          candidate.id > 0, 1);

    candidate.room_id = room.id;
    candidate.seat = 1;

    strcpy(candidate.status, "ASSIGNED");

    check("Update candidate seat",
          exam_db_save_candidate(db, &candidate),
          EXAM_OK);

    duplicate = candidate;
    duplicate.id = 0;

    check("Duplicate candidate rejected",
          exam_db_save_candidate(db, &duplicate),
          EXAM_DUPLICATE);

    duplicate.student_id = 302;

    strcpy(duplicate.roll_no, "302");

    check("Duplicate seat rejected",
          exam_db_save_candidate(db, &duplicate),
          EXAM_DUPLICATE);

    candidate.seat = 0;
    candidate.room_id = 0;

    strcpy(candidate.status, "UNASSIGNED");

    check("Remove candidate seat",
          exam_db_save_candidate(db, &candidate),
          EXAM_OK);

    exam.max_marks = 0;

    check("Invalid exam rejected",
          exam_db_save_exam(db, &exam),
          EXAM_INVALID);

    room.capacity = 0;

    check("Invalid room rejected",
          exam_db_save_room(db, &room),
          EXAM_INVALID);

cleanup:

    check("Rollback all test records",
          exam_db_rollback(db), EXAM_OK);
}

static void test_attendance(ExamDatabase *db)
{
    AttendanceRecord record;

    check("Invalid student ID rejected",
          exam_db_get_attendance(
              db, 0, 101, &record),
          EXAM_INVALID);

    check("Invalid offering ID rejected",
          exam_db_get_attendance(
              db, 301, 0, &record),
          EXAM_INVALID);

    check("Missing attendance requires review",
          exam_db_get_attendance(
              db, 999999, 999999, &record),
          EXAM_REVIEW_REQUIRED);
}

static void test_faculty(ExamDatabase *db)
{
    check("Invalid faculty ID rejected",
          exam_db_faculty_available(
              db, 0, "2026-12-20"),
          EXAM_ERROR);

    check("Invalid availability date rejected",
          exam_db_faculty_available(
              db, 201, "2026-13-20"),
          EXAM_ERROR);

    check("Faculty without leave record available",
          exam_db_faculty_available(
              db, 999999, "2026-12-20"),
          1);
}

int main(void)
{
    ExamDatabase *db;

    printf("\nEXAMINATION DATABASE TESTS\n");
    printf("==========================\n");

    db = exam_db_open(NULL);

    check("Database connection",
          db != NULL, 1);

    if (db == NULL)
        return EXIT_FAILURE;

    test_transactions(db);

    test_database_records(db);

    test_attendance(db);

    test_faculty(db);

    exam_db_close(db);

    printf("\nDatabase connection closed.\n");

    printf("==========================\n");
    printf("Total Tests : %d\n", passed + failed);
    printf("Passed      : %d\n", passed);
    printf("Failed      : %d\n", failed);
    printf("==========================\n");

    return failed == 0
        ? EXIT_SUCCESS
        : EXIT_FAILURE;
}