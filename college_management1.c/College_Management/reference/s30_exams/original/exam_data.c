#include "exam.h"
#include <ctype.h>

void exam_rooms_init(RoomSchedule *schedule)
{
    int i;
    int j;

    if (schedule == NULL)
        return;

    schedule->room_count = 0;
    schedule->date[0] = '\0';

    for (i = 0; i < MAX_ROOMS; i++)
    {
        schedule->room_ids[i] = 0;

        for (j = 0; j < MAX_SLOTS; j++)
        {
            schedule->slots[i][j] = 0;
        }
    }
}

void exam_queue_init(CandidateQueue *q)
{
    int i;

    if (q == NULL)
        return;

    q->front = 0;
    q->rear = 0;
    q->count = 0;

    for (i = 0; i < MAX_CANDIDATES; i++)
    {
        q->students[i] = 0;
    }
}

static int exam_queue_valid(const CandidateQueue *q)
{
    if (q == NULL)
        return 0;

    if (q->front < 0 || q->front >= MAX_CANDIDATES)
        return 0;

    if (q->rear < 0 || q->rear >= MAX_CANDIDATES)
        return 0;

    if (q->count < 0 || q->count > MAX_CANDIDATES)
        return 0;

    if (q->rear !=
        (q->front + q->count) % MAX_CANDIDATES)
        return 0;

    return 1;
}

int exam_queue_empty(const CandidateQueue *q)
{
    if (!exam_queue_valid(q))
        return EXAM_ERROR;

    return q->count == 0;
}

int exam_queue_full(const CandidateQueue *q)
{
    if (!exam_queue_valid(q))
        return EXAM_ERROR;

    return q->count == MAX_CANDIDATES;
}

static int exam_queue_contains(const CandidateQueue *q,
                               int student_id)
{
    int i;
    int index;

    if (!exam_queue_valid(q))
        return 0;

    for (i = 0; i < q->count; i++)
    {
        index = (q->front + i) % MAX_CANDIDATES;

        if (q->students[index] == student_id)
            return 1;
    }

    return 0;
}

int exam_enqueue(CandidateQueue *q, int student_id)
{
    if (!exam_queue_valid(q))
        return EXAM_INVALID;

    if (student_id <= 0)
        return EXAM_INVALID;

    if (exam_queue_contains(q, student_id))
        return EXAM_DUPLICATE;

    if (exam_queue_full(q))
        return EXAM_FULL;

    q->students[q->rear] = student_id;

    q->rear = (q->rear + 1) % MAX_CANDIDATES;

    q->count++;

    return EXAM_OK;
}

int exam_dequeue(CandidateQueue *q)
{
    int student_id;

    if (!exam_queue_valid(q))
        return EXAM_ERROR;

    if (exam_queue_empty(q))
        return EXAM_ERROR;

    student_id = q->students[q->front];

    q->students[q->front] = 0;

    q->front = (q->front + 1) % MAX_CANDIDATES;

    q->count--;

    return student_id;
}

int exam_queue_peek(const CandidateQueue *q)
{
    if (!exam_queue_valid(q))
        return EXAM_ERROR;

    if (exam_queue_empty(q))
        return EXAM_ERROR;

    return q->students[q->front];
}

void exam_queue_clear(CandidateQueue *q)
{
    exam_queue_init(q);
}

static int exam_compare_number_parts(const char **left,
                                     const char **right)
{
    const char *a = *left;
    const char *b = *right;
    const char *end_a = a;
    const char *end_b = b;
    size_t len_a;
    size_t len_b;
    int result;

    while (isdigit((unsigned char)*end_a))
        end_a++;

    while (isdigit((unsigned char)*end_b))
        end_b++;

    while (a < end_a && *a == '0')
        a++;

    while (b < end_b && *b == '0')
        b++;

    len_a = (size_t)(end_a - a);
    len_b = (size_t)(end_b - b);

    *left = end_a;
    *right = end_b;

    if (len_a < len_b)
        return -1;

    if (len_a > len_b)
        return 1;

    result = memcmp(a, b, len_a);

    if (result < 0)
        return -1;

    if (result > 0)
        return 1;

    return 0;
}

static int exam_compare_roll_numbers(const char *a,
                                     const char *b)
{
    int result;

    while (*a != '\0' && *b != '\0')
    {
        if (isdigit((unsigned char)*a) &&
            isdigit((unsigned char)*b))
        {
            result = exam_compare_number_parts(&a, &b);

            if (result != 0)
                return result;

            continue;
        }

        if ((unsigned char)*a < (unsigned char)*b)
            return -1;

        if ((unsigned char)*a > (unsigned char)*b)
            return 1;

        a++;
        b++;
    }

    if (*a == '\0' && *b == '\0')
        return 0;

    if (*a == '\0')
        return -1;

    return 1;
}

static int exam_compare_candidates(const Candidate *a,
                                   const Candidate *b)
{
    int result;

    result = exam_compare_roll_numbers(a->roll_no,
                                       b->roll_no);

    if (result != 0)
        return result;

    if (a->student_id < b->student_id)
        return -1;

    if (a->student_id > b->student_id)
        return 1;

    return 0;
}

static void exam_swap_candidates(Candidate *a,
                                 Candidate *b)
{
    Candidate temp;

    temp = *a;
    *a = *b;
    *b = temp;
}

void exam_sort_candidates(Candidate *items, int count)
{
    int i;
    int j;
    int swapped;

    if (items == NULL)
        return;

    if (count <= 1 || count > MAX_CANDIDATES)
        return;

    for (i = 0; i < count - 1; i++)
    {
        swapped = 0;

        for (j = 0; j < count - i - 1; j++)
        {
            if (exam_compare_candidates(&items[j],
                                        &items[j + 1]) > 0)
            {
                exam_swap_candidates(&items[j],
                                     &items[j + 1]);

                swapped = 1;
            }
        }

        if (!swapped)
            break;
    }
}

void exam_conflicts_clear(ConflictList *list)
{
    if (list == NULL)
        return;

    memset(list, 0, sizeof(*list));
}

void exam_context_init(ExamContext *context)
{
    if (context == NULL)
        return;

    memset(context, 0, sizeof(*context));

    context->exam_count = 0;
    context->room_count = 0;
    context->candidate_count = 0;

    exam_rooms_init(&context->schedule);

    exam_queue_init(&context->queue);

    exam_conflicts_clear(&context->conflicts);
}