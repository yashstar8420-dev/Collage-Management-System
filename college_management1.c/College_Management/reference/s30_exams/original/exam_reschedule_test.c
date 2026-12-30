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

static int find_exam(const ExamContext *context,
                     int exam_id)
{
    int i;

    for (i = 0; i < context->exam_count; i++)
    {
        if (context->exams[i].id == exam_id)
            return i;
    }

    return -1;
}

int main(void)
{
    ExamDatabase *db;
    ExamContext *context;

    Exam original;

    int exam_id = 6;
    int index;
    int result;
    int old_version;

    printf("\nEXAM RESCHEDULING TESTS\n");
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

    result = exam_db_load(db, context);

    check("Load examination data",
          result == EXAM_OK);

    if (result != EXAM_OK)
        goto finish;

    index = find_exam(context, exam_id);

    check("Published examination found",
          index >= 0);

    if (index < 0)
        goto finish;

    original = context->exams[index];

    check("Original exam is published",
          strcmp(original.status, "PUBLISHED") == 0);

    old_version =
        exam_db_next_version(db, exam_id);

    check("Existing roster version found",
          old_version >= 2);

    if (old_version < 2)
        goto finish;

    check("Invalid date rejected",
          exam_reschedule(
              db,
              context,
              exam_id,
              "2027-13-15 10:00:00",
              60) == EXAM_INVALID);

    check("Invalid duration rejected",
          exam_reschedule(
              db,
              context,
              exam_id,
              "2027-01-16 10:00:00",
              0) == EXAM_INVALID);

    check("Identical schedule rejected",
          exam_reschedule(
              db,
              context,
              exam_id,
              original.starts_at,
              original.duration_min)
          == EXAM_DUPLICATE);

    check("Original schedule unchanged",
          strcmp(context->exams[index].starts_at,
                 original.starts_at) == 0);

    result = exam_reschedule(
        db,
        context,
        exam_id,
        "2027-01-16 11:00:00",
        90);

    check("Reschedule published examination",
          result == EXAM_OK);

    if (result != EXAM_OK)
        goto finish;

    check("New examination timing",
          strcmp(context->exams[index].starts_at,
                 "2027-01-16 11:00:00") == 0);

    check("New examination duration",
          context->exams[index].duration_min == 90);

    check("Examination remains published",
          strcmp(context->exams[index].status,
                 "PUBLISHED") == 0);

    check("New roster version generated",
          exam_db_next_version(db, exam_id)
          == old_version + 1);

    exam_db_close(db);

    db = exam_db_open(NULL);

    check("Reconnect to database",
          db != NULL);

    if (db == NULL)
        goto finish;

    result = exam_db_load(db, context);

    check("Reload rescheduled examination",
          result == EXAM_OK);

    if (result != EXAM_OK)
        goto finish;

    index = find_exam(context, exam_id);

    check("Rescheduled examination preserved",
          index >= 0);

    if (index < 0)
        goto finish;

    check("Updated timing preserved",
          strcmp(context->exams[index].starts_at,
                 "2027-01-16 11:00:00") == 0);

    check("Updated duration preserved",
          context->exams[index].duration_min == 90);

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