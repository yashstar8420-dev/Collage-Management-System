#include "exam.h"

static int passed = 0;
static int failed = 0;

static void check(const char *name, int condition)
{
    if (condition)
    {
        printf("[PASS] %s\n", name);
        passed++;
    }
    else
    {
        printf("[FAIL] %s\n", name);
        failed++;
    }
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
    int found;

    printf("\nDATABASE LOADING TESTS\n");
    printf("======================\n");

    db = exam_db_open(NULL);

    check("Database connection", db != NULL);

    if (db == NULL)
        return EXIT_FAILURE;

    context = malloc(sizeof(ExamContext));

    if (context == NULL)
    {
        exam_db_close(db);
        return EXIT_FAILURE;
    }

    exam_context_init(context);

    result = exam_db_load(db, context);

    check("Load existing database", result == EXAM_OK);

    if (result != EXAM_OK)
        goto finish;

    result = exam_db_begin(db);

    check("Start transaction", result == EXAM_OK);

    if (result != EXAM_OK)
        goto finish;

    exam.offering_id = 501;
    exam.duration_min = 90;
    exam.max_marks = 100;
    exam.threshold = 75;

    strcpy(exam.starts_at, "2026-12-25 10:00:00");
    strcpy(exam.status, "DRAFT");

    result = exam_db_save_exam(db, &exam);

    check("Save test exam", result == EXAM_OK);

    if (result != EXAM_OK)
        goto rollback;

    room.exam_id = exam.id;
    room.capacity = 30;
    room.faculty_id = 601;

    strcpy(room.room, "Test Room");

    result = exam_db_save_room(db, &room);

    check("Save test room", result == EXAM_OK);

    if (result != EXAM_OK)
        goto rollback;

    candidate.exam_id = exam.id;
    candidate.student_id = 701;
    candidate.room_id = room.id;
    candidate.seat = 1;

    strcpy(candidate.roll_no, "701");
    strcpy(candidate.student_name, "Load Test Student");
    strcpy(candidate.status, "ASSIGNED");

    result = exam_db_save_candidate(db, &candidate);

    check("Save test candidate", result == EXAM_OK);

    if (result != EXAM_OK)
        goto rollback;

    result = exam_db_load(db, context);

    check("Reload database", result == EXAM_OK);

    if (result != EXAM_OK)
        goto rollback;

    found = 0;

    for (i = 0; i < context->exam_count; i++)
    {
        if (context->exams[i].id == exam.id)
        {
            found = 1;

            check("Loaded exam duration",
                  context->exams[i].duration_min == 90);

            check("Loaded maximum marks",
                  context->exams[i].max_marks == 100);

            check("Loaded attendance threshold",
                  context->exams[i].threshold == 75);

            check("Loaded exam status",
                  strcmp(context->exams[i].status,
                         "DRAFT") == 0);

            break;
        }
    }

    check("Saved exam found", found);

    found = 0;

    for (i = 0; i < context->room_count; i++)
    {
        if (context->rooms[i].id == room.id)
        {
            found = 1;

            check("Loaded room capacity",
                  context->rooms[i].capacity == 30);

            check("Loaded faculty ID",
                  context->rooms[i].faculty_id == 601);

            check("Loaded room name",
                  strcmp(context->rooms[i].room,
                         "Test Room") == 0);

            break;
        }
    }

    check("Saved room found", found);

    found = 0;

    for (i = 0; i < context->candidate_count; i++)
    {
        if (context->candidates[i].id == candidate.id)
        {
            found = 1;

            check("Loaded student ID",
                  context->candidates[i].student_id == 701);

            check("Loaded seat number",
                  context->candidates[i].seat == 1);

            check("Loaded room ID",
                  context->candidates[i].room_id == room.id);

            check("Loaded candidate status",
                  strcmp(context->candidates[i].status,
                         "ASSIGNED") == 0);

            check("Loaded student name",
                  strcmp(context->candidates[i].student_name,
                         "Load Test Student") == 0);

            break;
        }
    }

    check("Saved candidate found", found);

rollback:

    result = exam_db_rollback(db);

    check("Rollback test records", result == EXAM_OK);

    result = exam_db_load(db, context);

    check("Reload after rollback", result == EXAM_OK);

    if (result == EXAM_OK && exam.id > 0)
    {
        found = 0;

        for (i = 0; i < context->exam_count; i++)
        {
            if (context->exams[i].id == exam.id)
                found = 1;
        }

        check("Rolled back exam absent", found == 0);
    }

finish:

    free(context);

    exam_db_close(db);

    printf("======================\n");
    printf("Total Tests : %d\n", passed + failed);
    printf("Passed      : %d\n", passed);
    printf("Failed      : %d\n", failed);
    printf("======================\n");

    return failed == 0
        ? EXIT_SUCCESS
        : EXIT_FAILURE;
}