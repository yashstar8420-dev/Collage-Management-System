#include "exam.h"

static int passed = 0;
static int failed = 0;

static void check(const char *name, int condition)
{
    printf("[%s] %s\n",
           condition ? "PASS" : "FAIL", name);

    if (condition)
        passed++;
    else
        failed++;
}

int main(void)
{
    ExamContext *context;
    ExamDatabase *db;

    EligibilityReport eligibility;
    SeatReport seats;
    InvigilatorReport faculty;

    int result;
    int exam_id = 6;

    printf("\nEXAMINATION REPORT TESTS\n");
    printf("========================\n");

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

    result = exam_report_eligibility(
        context, exam_id, &eligibility);

    check("Generate eligibility report",
          result == EXAM_OK);

    if (result == EXAM_OK)
    {
        check("Correct examination ID",
              eligibility.exam_id == exam_id);

        check("Total candidate count",
              eligibility.total == 1);

        check("Eligible candidate count",
              eligibility.eligible == 1);

        check("Not eligible count",
              eligibility.not_eligible == 0);

        check("Review required count",
              eligibility.review == 0);

        check("Eligibility totals match",
              eligibility.total ==
              eligibility.eligible +
              eligibility.not_eligible +
              eligibility.review);

        exam_print_eligibility_report(
            &eligibility);
    }

    result = exam_report_seats(
        context, exam_id, &seats);

    check("Generate seat report",
          result == EXAM_OK);

    if (result == EXAM_OK)
    {
        check("Correct room capacity",
              seats.total_capacity == 30);

        check("Eligible students",
              seats.eligible_candidates == 1);

        check("Assigned students",
              seats.assigned == 1);

        check("Unassigned students",
              seats.unassigned == 0);

        check("No seat shortfall",
              seats.shortfall == 0);

        check("Seat totals match",
              seats.eligible_candidates ==
              seats.assigned + seats.unassigned);

        exam_print_seat_report(&seats);
    }

    result = exam_report_faculty_availability(
        db, context, exam_id, &faculty);

    check("Generate invigilator report",
          result == EXAM_OK);

    if (result == EXAM_OK)
    {
        check("No timing conflicts",
              faculty.overlap_count == 0);

        check("Faculty available",
              faculty.unavailable_count == 0);

        check("No invigilator conflicts",
              faculty.total_conflicts == 0);

        exam_print_invigilator_report(&faculty);
    }

    check("Invalid eligibility exam rejected",
          exam_report_eligibility(
              context, -1, &eligibility)
          == EXAM_NOT_FOUND);

    check("Invalid seat report exam rejected",
          exam_report_seats(
              context, -1, &seats)
          == EXAM_NOT_FOUND);

    check("Invalid faculty report exam rejected",
          exam_report_invigilators(
              context, -1, &faculty)
          == EXAM_NOT_FOUND);

    check("NULL eligibility report rejected",
          exam_report_eligibility(
              context, exam_id, NULL)
          == EXAM_INVALID);

    check("NULL seat report rejected",
          exam_report_seats(
              context, exam_id, NULL)
          == EXAM_INVALID);

    check("NULL faculty report rejected",
          exam_report_invigilators(
              context, exam_id, NULL)
          == EXAM_INVALID);

    check("NULL database rejected",
          exam_report_faculty_availability(
              NULL, context, exam_id, &faculty)
          == EXAM_INVALID);

finish:

    free(context);

    exam_db_close(db);

    printf("\n========================\n");
    printf("Total Tests : %d\n", passed + failed);
    printf("Passed      : %d\n", passed);
    printf("Failed      : %d\n", failed);
    printf("========================\n");

    return failed == 0
        ? EXIT_SUCCESS
        : EXIT_FAILURE;
}