#include "exam.h"

static int flow_find_exam(const ExamContext *context,
                         int exam_id)
{
    int i;

    if (context == NULL)
        return -1;

    for (i = 0; i < context->exam_count; i++)
    {
        if (context->exams[i].id == exam_id)
            return i;
    }

    return -1;
}

static int flow_find_candidate(const ExamContext *context,
                              int exam_id,
                              int student_id)
{
    int i;

    if (context == NULL)
        return -1;

    for (i = 0; i < context->candidate_count; i++)
    {
        if (context->candidates[i].exam_id == exam_id &&
            context->candidates[i].student_id == student_id)
        {
            return i;
        }
    }

    return -1;
}

static int flow_exam_editable(const Exam *exam)
{
    if (exam == NULL)
        return 0;

    if (strcmp(exam->status, "PUBLISHED") == 0)
        return 0;

    if (strcmp(exam->status, "CANCELLED") == 0)
        return 0;

    return 1;
}

static int flow_candidate_eligible(const Candidate *candidate)
{
    if (candidate == NULL)
        return 0;

    if (strcmp(candidate->status, "ELIGIBLE") == 0)
        return 1;

    if (strcmp(candidate->status, "ASSIGNED") == 0)
        return 1;

    if (strcmp(candidate->status, "UNASSIGNED") == 0)
        return 1;

    return 0;
}

static void flow_clear_seat(Candidate *candidate)
{
    if (candidate == NULL)
        return;

    candidate->seat = 0;
    candidate->room_id = 0;
}

int exam_update_eligibility(Candidate *candidate,
                            const AttendanceRecord *attendance,
                            double threshold)
{
    int decision;

    if (candidate == NULL)
        return EXAM_INVALID;

    if (candidate->student_id <= 0 ||
        candidate->exam_id <= 0)
        return EXAM_INVALID;

    if (!exam_validate_threshold(threshold))
        return EXAM_INVALID;

    if (attendance == NULL)
    {
        flow_clear_seat(candidate);

        strcpy(candidate->status, "REVIEW");

        return EXAM_REVIEW_REQUIRED;
    }

    if (candidate->student_id != attendance->student_id)
        return EXAM_INVALID;

    decision = exam_qualify(
        attendance->present,
        attendance->total,
        threshold);

    flow_clear_seat(candidate);

    if (decision == ELIGIBILITY_APPROVED)
    {
        strcpy(candidate->status, "ELIGIBLE");

        return EXAM_OK;
    }

    if (decision == ELIGIBILITY_DENIED)
    {
        strcpy(candidate->status, "NOT_ELIGIBLE");

        return EXAM_OK;
    }

    strcpy(candidate->status, "REVIEW");

    return EXAM_REVIEW_REQUIRED;
}

static int flow_seat_occupied(const ExamContext *context,
                              int exam_id,
                              int room_id,
                              int seat)
{
    int i;

    for (i = 0; i < context->candidate_count; i++)
    {
        const Candidate *candidate =
            &context->candidates[i];

        if (candidate->exam_id != exam_id)
            continue;

        if (candidate->room_id != room_id)
            continue;

        if (candidate->seat != seat)
            continue;

        if (strcmp(candidate->status, "ASSIGNED") == 0)
            return 1;
    }

    return 0;
}

static int flow_find_free_seat(const ExamContext *context,
                               const ExamRoom *room)
{
    int seat;
    int limit;

    if (room == NULL || room->capacity <= 0)
        return 0;

    limit = room->capacity;

    if (limit > MAX_CANDIDATES)
        limit = MAX_CANDIDATES;

    for (seat = 1; seat <= limit; seat++)
    {
        if (!flow_seat_occupied(context,
                                room->exam_id,
                                room->id,
                                seat))
        {
            return seat;
        }
    }

    return 0;
}

static void flow_assign_seat(Candidate *candidate,
                             const ExamRoom *room,
                             int seat)
{
    candidate->room_id = room->id;
    candidate->seat = seat;

    strcpy(candidate->status, "ASSIGNED");
}

static int flow_mark_unassigned(ExamContext *context,
                                Candidate *candidate)
{
    int result;

    result = exam_enqueue(
        &context->queue,
        candidate->student_id);

    if (result != EXAM_OK &&
        result != EXAM_DUPLICATE)
    {
        return result;
    }

    flow_clear_seat(candidate);

    strcpy(candidate->status, "UNASSIGNED");

    return EXAM_FULL;
}

static int flow_assign_one(ExamContext *context,
                            Candidate *candidate)
{
    int i;
    int seat;
    int result;

    if (!flow_candidate_eligible(candidate))
        return EXAM_INVALID_STATE;

    if (strcmp(candidate->status, "ASSIGNED") == 0)
        return EXAM_DUPLICATE;

    result = exam_check_student_conflict(
        context,
        candidate->exam_id,
        candidate->student_id);

    if (result != EXAM_OK)
        return result;

    for (i = 0; i < context->room_count; i++)
    {
        ExamRoom *room = &context->rooms[i];

        if (room->exam_id != candidate->exam_id)
            continue;

        seat = flow_find_free_seat(context, room);

        if (seat > 0)
        {
            flow_assign_seat(candidate, room, seat);

            return EXAM_OK;
        }
    }

    return flow_mark_unassigned(context, candidate);
}

static int flow_count_rooms(const ExamContext *context,
                             int exam_id)
{
    int i;
    int count = 0;

    for (i = 0; i < context->room_count; i++)
    {
        if (context->rooms[i].exam_id == exam_id)
            count++;
    }

    return count;
}

static int flow_collect_candidates(
    const ExamContext *context,
    int exam_id,
    Candidate *items)
{
    int i;
    int count = 0;

    for (i = 0; i < context->candidate_count; i++)
    {
        const Candidate *candidate =
            &context->candidates[i];

        if (candidate->exam_id != exam_id)
            continue;

        if (!flow_candidate_eligible(candidate))
            continue;

        items[count] = *candidate;

        count++;
    }

    return count;
}

static void flow_reset_allocations(ExamContext *context,
                                   int exam_id)
{
    int i;

    for (i = 0; i < context->candidate_count; i++)
    {
        Candidate *candidate =
            &context->candidates[i];

        if (candidate->exam_id != exam_id)
            continue;

        if (!flow_candidate_eligible(candidate))
            continue;

        flow_clear_seat(candidate);

        strcpy(candidate->status, "ELIGIBLE");
    }
}

static int flow_rebuild_queue(ExamContext *context,
                              int exam_id)
{
    CandidateQueue queue;
    Candidate *items;
    int count;
    int i;
    int result;

    items = malloc(sizeof(Candidate) * MAX_CANDIDATES);

    if (items == NULL)
        return EXAM_ERROR;

    count = flow_collect_candidates(
        context, exam_id, items);

    exam_sort_candidates(items, count);

    exam_queue_init(&queue);

    for (i = 0; i < count; i++)
    {
        if (strcmp(items[i].status, "UNASSIGNED") != 0)
            continue;

        result = exam_enqueue(
            &queue, items[i].student_id);

        if (result != EXAM_OK)
        {
            free(items);

            return result;
        }
    }

    context->queue = queue;

    free(items);

    return EXAM_OK;
}

int exam_allocate_seats(ExamContext *context,
                        int exam_id)
{
    ExamContext *working;
    Candidate *items;

    int exam_index;
    int candidate_index;
    int count;
    int i;
    int result;

    if (context == NULL)
        return EXAM_INVALID;

    exam_index = flow_find_exam(context, exam_id);

    if (exam_index < 0)
        return EXAM_NOT_FOUND;

    if (!flow_exam_editable(&context->exams[exam_index]))
        return EXAM_INVALID_STATE;

    if (flow_count_rooms(context, exam_id) == 0)
        return EXAM_EMPTY;

    if (context->candidate_count < 0 ||
        context->candidate_count > MAX_CANDIDATES)
        return EXAM_INVALID;

    working = malloc(sizeof(*working));

    if (working == NULL)
        return EXAM_ERROR;

    items = malloc(sizeof(Candidate) * MAX_CANDIDATES);

    if (items == NULL)
    {
        free(working);

        return EXAM_ERROR;
    }

    *working = *context;

    count = flow_collect_candidates(
        working, exam_id, items);

    if (count == 0)
    {
        free(items);
        free(working);

        return EXAM_EMPTY;
    }

    exam_sort_candidates(items, count);

    exam_queue_clear(&working->queue);

    flow_reset_allocations(working, exam_id);

    for (i = 0; i < count; i++)
    {
        candidate_index = flow_find_candidate(
            working,
            exam_id,
            items[i].student_id);

        if (candidate_index < 0)
        {
            free(items);
            free(working);

            return EXAM_NOT_FOUND;
        }

        result = flow_assign_one(
            working,
            &working->candidates[candidate_index]);

        if (result != EXAM_OK &&
            result != EXAM_FULL)
        {
            free(items);
            free(working);

            return result;
        }
    }

    result = flow_rebuild_queue(working, exam_id);

    if (result == EXAM_OK)
    {
        *context = *working;
    }

    free(items);
    free(working);

    return result;
}

int exam_assign(ExamContext *context,
                int exam_id,
                int student_id)
{
    int exam_index;
    int candidate_index;
    int result;

    if (context == NULL || student_id <= 0)
        return EXAM_INVALID;

    exam_index = flow_find_exam(context, exam_id);

    if (exam_index < 0)
        return EXAM_NOT_FOUND;

    if (!flow_exam_editable(&context->exams[exam_index]))
        return EXAM_INVALID_STATE;

    candidate_index = flow_find_candidate(
        context, exam_id, student_id);

    if (candidate_index < 0)
        return EXAM_NOT_FOUND;

    if (!flow_candidate_eligible(
            &context->candidates[candidate_index]))
        return EXAM_INVALID_STATE;

    if (flow_count_rooms(context, exam_id) == 0)
        return EXAM_EMPTY;

    result = exam_allocate_seats(context, exam_id);

    if (result != EXAM_OK)
        return result;

    if (strcmp(context->candidates[candidate_index].status,
               "ASSIGNED") == 0)
        return EXAM_OK;

    return EXAM_FULL;
}