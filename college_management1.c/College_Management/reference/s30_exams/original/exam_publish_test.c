#include "exam.h"

static int passed = 0;
static int failed = 0;

static void check(const char *name, int condition)
{
    printf("[%s] %s\n",
           condition ? "PASS" : "FAIL",
           name);

    if (condition)
        passed++;
    else
        failed++;
}

int main(void)
{
    ExamDatabase *db;
    ExamContext *context;

    Exam exam = {0};
    ExamRoom room = {0};
    Candidate candidate = {0};

    int result;
    int i;
    int found = 0;

    printf("\nROSTER PUBLISHING TESTS\n");
    printf("=======================\n");

    db = exam_db_open(NULL);

    check("Database connection", db != NULL);

    if (db == NULL)
        return EXIT_FAILURE;

    context = malloc(sizeof(*context));

    if (context == NULL)
    {
        exam_db_close(db);
        return EXIT_FAILURE;
    }

    exam_context_init(context);

    result = exam_db_begin(db);

    check("Start setup transaction",
          result == EXAM_OK);

    if (result != EXAM_OK)
        goto finish;

    exam.offering_id = 801;
    exam.duration_min = 60;
    exam.max_marks = 100;
    exam.threshold = 75;

    strcpy(exam.starts_at, "2027-01-15 10:00:00");
    strcpy(exam.status, "DRAFT");

    result = exam_db_save_exam(db, &exam);

    check("Create examination",
          result == EXAM_OK);

    if (result != EXAM_OK)
        goto rollback;

    room.exam_id = exam.id;
    room.capacity = 30;
    room.faculty_id = 901;

    snprintf(room.room, sizeof(room.room),
             "Publish Room %d", exam.id);

    result = exam_db_save_room(db, &room);

    check("Save examination room",
          result == EXAM_OK);

    if (result != EXAM_OK)
        goto rollback;

    candidate.exam_id = exam.id;
    candidate.student_id = 1000 + exam.id;

    candidate.room_id = room.id;
    candidate.seat = 1;

    snprintf(candidate.roll_no,
             sizeof(candidate.roll_no),
             "%d", candidate.student_id);

    strcpy(candidate.student_name,
           "Publish Test Student");

    strcpy(candidate.status, "ASSIGNED");

    result = exam_db_save_candidate(db, &candidate);

    check("Save assigned candidate",
          result == EXAM_OK);

    if (result != EXAM_OK)
        goto rollback;

    result = exam_db_commit(db);

    check("Commit setup records",
          result == EXAM_OK);

    if (result != EXAM_OK)
        goto rollback;

    result = exam_db_load(db, context);

    check("Load examination records",
          result == EXAM_OK);

    if (result != EXAM_OK)
        goto finish;

    check("Draft examination cannot publish",
          exam_publish(db, context, exam.id)
          == EXAM_INVALID_STATE);

    result = exam_schedule(
        context, exam.id, &context->conflicts);

    check("Schedule examination",
          result == EXAM_OK);

    if (result != EXAM_OK)
        goto finish;

    check("First roster version is 1",
          exam_db_next_version(db, exam.id) == 1);

    result = exam_publish(db, context, exam.id);

    check("Publish examination roster",
          result == EXAM_OK);

    if (result != EXAM_OK)
        goto finish;

    check("Next roster version is 2",
          exam_db_next_version(db, exam.id) == 2);

    check("Duplicate publishing rejected",
          exam_publish(db, context, exam.id)
          == EXAM_INVALID_STATE);

    exam_db_close(db);

    db = exam_db_open(NULL);

    check("Reconnect to database", db != NULL);

    if (db == NULL)
        goto finish;

    exam_context_init(context);

    result = exam_db_load(db, context);

    check("Load committed records after reconnect",
          result == EXAM_OK);

    if (result != EXAM_OK)
        goto finish;

    for (i = 0; i < context->exam_count; i++)
    {
        if (context->exams[i].id == exam.id)
        {
            found = 1;

            check("Published status preserved",
                  strcmp(context->exams[i].status,
                         "PUBLISHED") == 0);

            break;
        }
    }

    check("Committed examination preserved",
          found == 1);

    check("Roster version preserved",
          exam_db_next_version(db, exam.id) == 2);

    check("Published seat allocation locked",
          exam_allocate_seats(context, exam.id)
          == EXAM_INVALID_STATE);

    printf("\nPublished Exam ID: %d\n", exam.id);

    goto finish;

rollback:

    exam_db_rollback(db);

finish:

    free(context);

    exam_db_close(db);

    printf("=======================\n");
    printf("Total Tests : %d\n", passed + failed);
    printf("Passed      : %d\n", passed);
    printf("Failed      : %d\n", failed);
    printf("=======================\n");

    return failed == 0
        ? EXIT_SUCCESS
        : EXIT_FAILURE;
}