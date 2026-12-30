#include "exam.h"

static int publish_find_exam(
    const ExamContext *context,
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

static int publish_check_faculty(
    ExamDatabase *db,
    const ExamContext *context,
    const Exam *exam)
{
    char date[EXAM_DATE_SIZE];

    int i;
    int result;

    memcpy(date, exam->starts_at, 10);

    date[10] = '\0';

    for (i = 0; i < context->room_count; i++)
    {
        const ExamRoom *room = &context->rooms[i];

        if (room->exam_id != exam->id)
            continue;

        result = exam_db_faculty_available(
            db,
            room->faculty_id,
            date);

        if (result == 0)
            return EXAM_CONFLICT;

        if (result != 1)
            return EXAM_DB_ERROR;
    }

    return EXAM_OK;
}

static int publish_check_candidates(
    const ExamContext *context,
    int exam_id)
{
    int i;
    int j;
    int count = 0;
    int room_found;

    for (i = 0; i < context->candidate_count; i++)
    {
        const Candidate *candidate =
            &context->candidates[i];

        if (candidate->exam_id != exam_id)
            continue;

        if (!exam_validate_candidate(candidate))
            return EXAM_INVALID;

        if (candidate->id <= 0)
            return EXAM_INVALID;

        if (strcmp(candidate->status, "PENDING") == 0 ||
            strcmp(candidate->status, "REVIEW") == 0)
            return EXAM_REVIEW_REQUIRED;

        if (strcmp(candidate->status, "ELIGIBLE") == 0 ||
            strcmp(candidate->status, "UNASSIGNED") == 0)
            return EXAM_FULL;

        if (strcmp(candidate->status, "ASSIGNED") != 0)
            continue;

        room_found = 0;

        for (j = 0; j < context->room_count; j++)
        {
            const ExamRoom *room = &context->rooms[j];

            if (room->id == candidate->room_id &&
                room->exam_id == exam_id &&
                candidate->seat <= room->capacity)
            {
                room_found = 1;
                break;
            }
        }

        if (!room_found)
            return EXAM_INVALID;

        for (j = i + 1; j < context->candidate_count; j++)
        {
            const Candidate *other =
                &context->candidates[j];

            if (other->exam_id == exam_id &&
                other->room_id == candidate->room_id &&
                other->seat == candidate->seat)
                return EXAM_DUPLICATE;
        }

        count++;
    }

    if (count == 0)
        return EXAM_EMPTY;

    return EXAM_OK;
}

static int publish_count_candidates(
    const ExamContext *context,
    int exam_id)
{
    int i;
    int count = 0;

    for (i = 0; i < context->candidate_count; i++)
    {
        if (context->candidates[i].exam_id == exam_id)
            count++;
    }

    return count;
}

int exam_publish(ExamDatabase *db,
                 ExamContext *context,
                 int exam_id)
{
    ExamContext *working;
    Exam *exam;

    RosterVersion version = {0};

    int index;
    int result;
    int i;

    if (db == NULL || context == NULL || exam_id <= 0)
        return EXAM_INVALID;

    index = publish_find_exam(context, exam_id);

    if (index < 0)
        return EXAM_NOT_FOUND;

    if (strcmp(context->exams[index].status,
               "SCHEDULED") != 0)
        return EXAM_INVALID_STATE;

    working = malloc(sizeof(*working));

    if (working == NULL)
        return EXAM_ERROR;

    *working = *context;

    exam = &working->exams[index];

    result = publish_check_candidates(
        working, exam_id);

    if (result != EXAM_OK)
        goto finish;

    strcpy(exam->status, "DRAFT");

    result = exam_schedule(
        working,
        exam_id,
        &working->conflicts);

    if (result != EXAM_OK)
        goto finish;

    result = exam_db_begin(db);

    if (result != EXAM_OK)
        goto finish;

    result = publish_check_faculty(
        db, working, exam);

    if (result != EXAM_OK)
        goto rollback;

    version.version_no =
        exam_db_next_version(db, exam_id);

    if (version.version_no <= 0)
    {
        result = EXAM_DB_ERROR;
        goto rollback;
    }

    version.exam_id = exam_id;

    strcpy(version.starts_at, exam->starts_at);

    version.duration_min = exam->duration_min;

    version.max_marks = exam->max_marks;

    version.candidate_count =
        publish_count_candidates(working, exam_id);

    for (i = 0; i < working->room_count; i++)
    {
        if (working->rooms[i].exam_id != exam_id)
            continue;

        if (working->rooms[i].id <= 0)
        {
            result = EXAM_INVALID;
            goto rollback;
        }

        result = exam_db_save_room(
            db, &working->rooms[i]);

        if (result != EXAM_OK)
            goto rollback;
    }

    for (i = 0; i < working->candidate_count; i++)
    {
        if (working->candidates[i].exam_id != exam_id)
            continue;

        result = exam_db_save_candidate(
            db, &working->candidates[i]);

        if (result != EXAM_OK)
            goto rollback;
    }

    strcpy(exam->status, "PUBLISHED");

    result = exam_db_save_exam(db, exam);

    if (result != EXAM_OK)
        goto rollback;

    result = exam_db_save_roster(db, &version);

    if (result != EXAM_OK)
        goto rollback;

    result = exam_db_commit(db);

    if (result != EXAM_OK)
        goto rollback;

    *context = *working;

    goto finish;

rollback:

    exam_db_rollback(db);

finish:

    free(working);

    return result;
}
int exam_reschedule(ExamDatabase *db,
                    ExamContext *context,
                    int exam_id,
                    const char *starts_at,
                    int duration)
{
    ExamContext *working;
    Exam *exam;

    int index;
    int result;

    if (db == NULL || context == NULL)
        return EXAM_INVALID;

    if (exam_id <= 0)
        return EXAM_INVALID;

    if (!exam_validate_datetime(starts_at))
        return EXAM_INVALID;

    if (!exam_validate_duration(duration))
        return EXAM_INVALID;

    index = publish_find_exam(context, exam_id);

    if (index < 0)
        return EXAM_NOT_FOUND;

    if (strcmp(context->exams[index].status,
               "PUBLISHED") != 0)
        return EXAM_INVALID_STATE;

    if (strcmp(context->exams[index].starts_at,
               starts_at) == 0 &&
        context->exams[index].duration_min == duration)
        return EXAM_DUPLICATE;

    working = malloc(sizeof(*working));

    if (working == NULL)
        return EXAM_ERROR;

    *working = *context;

    exam = &working->exams[index];

    strcpy(exam->starts_at, starts_at);

    exam->duration_min = duration;

    strcpy(exam->status, "RESCHEDULED");

    result = exam_validate_exam(exam);

    if (!result)
    {
        free(working);

        return EXAM_INVALID;
    }

    result = exam_schedule(
        working,
        exam_id,
        &working->conflicts);

    if (result != EXAM_OK)
    {
        free(working);

        return result;
    }

    result = exam_publish(
        db,
        working,
        exam_id);

    if (result != EXAM_OK)
    {
        free(working);

        return result;
    }

    *context = *working;

    free(working);

    return EXAM_OK;
}