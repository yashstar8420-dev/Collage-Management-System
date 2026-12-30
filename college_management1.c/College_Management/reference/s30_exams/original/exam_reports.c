#include "exam.h"
#include <limits.h>

static int report_exam_exists(
    const ExamContext *context,
    int exam_id)
{
    int i;

    if (context == NULL || exam_id <= 0)
        return 0;

    for (i = 0; i < context->exam_count; i++)
    {
        if (context->exams[i].id == exam_id)
            return 1;
    }

    return 0;
}

int exam_report_eligibility(
    const ExamContext *context,
    int exam_id,
    EligibilityReport *report)
{
    int i;

    if (context == NULL || report == NULL)
        return EXAM_INVALID;

    if (!report_exam_exists(context, exam_id))
        return EXAM_NOT_FOUND;

    memset(report, 0, sizeof(*report));

    report->exam_id = exam_id;

    for (i = 0; i < context->candidate_count; i++)
    {
        const Candidate *candidate =
            &context->candidates[i];

        if (candidate->exam_id != exam_id)
            continue;

        report->total++;

        if (strcmp(candidate->status, "ELIGIBLE") == 0 ||
            strcmp(candidate->status, "ASSIGNED") == 0 ||
            strcmp(candidate->status, "UNASSIGNED") == 0)
        {
            report->eligible++;
        }
        else if (strcmp(candidate->status,
                        "NOT_ELIGIBLE") == 0)
        {
            report->not_eligible++;
        }
        else
        {
            report->review++;
        }
    }

    return EXAM_OK;
}

int exam_report_seats(
    const ExamContext *context,
    int exam_id,
    SeatReport *report)
{
    int i;

    if (context == NULL || report == NULL)
        return EXAM_INVALID;

    if (!report_exam_exists(context, exam_id))
        return EXAM_NOT_FOUND;

    memset(report, 0, sizeof(*report));

    report->exam_id = exam_id;

    for (i = 0; i < context->room_count; i++)
    {
        const ExamRoom *room = &context->rooms[i];

        if (room->exam_id != exam_id)
            continue;

        if (room->capacity <= 0)
            return EXAM_INVALID;

        if (room->capacity >
            INT_MAX - report->total_capacity)
            return EXAM_INVALID;

        report->total_capacity += room->capacity;
    }

    for (i = 0; i < context->candidate_count; i++)
    {
        const Candidate *candidate =
            &context->candidates[i];

        if (candidate->exam_id != exam_id)
            continue;

        if (strcmp(candidate->status,
                   "ASSIGNED") == 0)
        {
            report->eligible_candidates++;
            report->assigned++;
        }
        else if (strcmp(candidate->status,
                        "ELIGIBLE") == 0 ||
                 strcmp(candidate->status,
                        "UNASSIGNED") == 0)
        {
            report->eligible_candidates++;
            report->unassigned++;
        }
    }

    if (report->eligible_candidates >
        report->total_capacity)
    {
        report->shortfall =
            report->eligible_candidates -
            report->total_capacity;
    }

    return EXAM_OK;
}

int exam_report_invigilators(
    const ExamContext *context,
    int exam_id,
    InvigilatorReport *report)
{
    int i;
    int result;

    if (context == NULL || report == NULL)
        return EXAM_INVALID;

    if (!report_exam_exists(context, exam_id))
        return EXAM_NOT_FOUND;

    memset(report, 0, sizeof(*report));

    report->exam_id = exam_id;

    for (i = 0; i < context->room_count; i++)
    {
        const ExamRoom *room = &context->rooms[i];

        if (room->exam_id != exam_id)
            continue;

        result = exam_check_faculty_conflict(
            context, room);

        if (result == EXAM_CONFLICT)
        {
            report->overlap_count++;
        }
        else if (result != EXAM_OK)
        {
            return result;
        }
    }

    report->total_conflicts =
        report->overlap_count;

    return EXAM_OK;
}

void exam_print_eligibility_report(
    const EligibilityReport *report)
{
    if (report == NULL)
        return;

    printf("\n================================\n");
    printf("       ELIGIBILITY REPORT\n");
    printf("================================\n");

    printf("Exam ID          : %d\n",
           report->exam_id);

    printf("Total Candidates : %d\n",
           report->total);

    printf("Eligible         : %d\n",
           report->eligible);

    printf("Not Eligible     : %d\n",
           report->not_eligible);

    printf("Review Required  : %d\n",
           report->review);

    printf("================================\n");
}

void exam_print_seat_report(
    const SeatReport *report)
{
    if (report == NULL)
        return;

    printf("\n================================\n");
    printf("       SEAT SHORTFALL REPORT\n");
    printf("================================\n");

    printf("Exam ID          : %d\n",
           report->exam_id);

    printf("Total Capacity   : %d\n",
           report->total_capacity);

    printf("Eligible Students: %d\n",
           report->eligible_candidates);

    printf("Assigned Seats   : %d\n",
           report->assigned);

    printf("Unassigned       : %d\n",
           report->unassigned);

    printf("Seat Shortfall   : %d\n",
           report->shortfall);

    printf("================================\n");
}

void exam_print_invigilator_report(
    const InvigilatorReport *report)
{
    if (report == NULL)
        return;

    printf("\n================================\n");
    printf("    INVIGILATOR CONFLICT REPORT\n");
    printf("================================\n");

    printf("Exam ID          : %d\n",
           report->exam_id);

    printf("Timing Conflicts : %d\n",
           report->overlap_count);

    printf("Unavailable Staff: %d\n",
       report->unavailable_count);

    printf("Detected Conflicts: %d\n",
           report->total_conflicts);

    printf("================================\n");
}
int exam_report_faculty_availability(
    ExamDatabase *db,
    const ExamContext *context,
    int exam_id,
    InvigilatorReport *report)
{
    char date[EXAM_DATE_SIZE];

    int i;
    int result;
    int exam_index = -1;

    if (db == NULL ||
        context == NULL ||
        report == NULL)
        return EXAM_INVALID;

    result = exam_report_invigilators(
        context, exam_id, report);

    if (result != EXAM_OK)
        return result;

    for (i = 0; i < context->exam_count; i++)
    {
        if (context->exams[i].id == exam_id)
        {
            exam_index = i;
            break;
        }
    }

    if (exam_index < 0)
        return EXAM_NOT_FOUND;

    memcpy(date,
           context->exams[exam_index].starts_at,
           10);

    date[10] = '\0';

    for (i = 0; i < context->room_count; i++)
    {
        const ExamRoom *room =
            &context->rooms[i];

        if (room->exam_id != exam_id)
            continue;

        result = exam_db_faculty_available(
            db,
            room->faculty_id,
            date);

        if (result == 0)
        {
            report->unavailable_count++;
        }
        else if (result != 1)
        {
            return EXAM_DB_ERROR;
        }
    }

    report->total_conflicts =
        report->overlap_count +
        report->unavailable_count;

    return EXAM_OK;
}