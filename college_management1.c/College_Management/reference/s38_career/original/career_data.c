
#include "career.h"
#include <stdlib.h>
#include <string.h>
#include <math.h>

static int career_compare_students(const void *first, const void *second)
{
    const CareerStudentInfo *a = first;
    const CareerStudentInfo *b = second;

    if (isfinite(a->score) != isfinite(b->score))
        return isfinite(a->score) ? -1 : 1;

    if (isfinite(a->score) && isfinite(b->score))
    {
        if (a->score < b->score) return 1;
        if (a->score > b->score) return -1;
    }

    if (a->student_id < b->student_id) return -1;
    if (a->student_id > b->student_id) return 1;

    return 0;
}

void career_sort_students(CareerStudentInfo students[], size_t count)
{
    if (students == NULL || count < 2)
        return;

    qsort(students, count, sizeof(CareerStudentInfo),
          career_compare_students);
}


/* The rear index points to the last occupied entry,
   not the next free entry. */
void career_queue_init(CareerInterviewQueue *queue)
{
    if (queue == NULL) return;

    memset(queue, 0, sizeof(*queue));

    queue->front = -1;
    queue->rear = -1;
}

int career_queue_valid(const CareerInterviewQueue *queue)
{
    if (queue == NULL || queue->count < 0 ||
        queue->count > CAREER_MAX_SLOTS)
        return 0;

    if (queue->count == 0)
        return queue->front == -1 && queue->rear == -1;

    return queue->front >= 0 &&
           queue->front < CAREER_MAX_SLOTS &&
           queue->rear ==
           (queue->front + queue->count - 1) % CAREER_MAX_SLOTS;
}

int career_queue_contains(
    const CareerInterviewQueue *queue,
    int slot_id)
{
    if (!career_queue_valid(queue) || slot_id <= 0)
        return 0;

    for (int i = 0; i < queue->count; i++)
    {
        if (queue->slot_ids[
            (queue->front + i) % CAREER_MAX_SLOTS] == slot_id)
        {
            return 1;
        }
    }

    return 0;
}

int career_queue_empty(const CareerInterviewQueue *queue)
{
    return career_queue_valid(queue) && queue->count == 0;
}

int career_queue_full(const CareerInterviewQueue *queue)
{
    return career_queue_valid(queue) &&
           queue->count == CAREER_MAX_SLOTS;
}

int career_queue_peek(const CareerInterviewQueue *queue)
{
    if (!career_queue_valid(queue) || queue->count == 0)
        return -1;

    return queue->slot_ids[queue->front];
}


/* Use only when removing a slot from service,
   not after every booking. */
int career_dequeue_slot(CareerInterviewQueue *queue)
{
    int id = career_queue_peek(queue);

    if (id <= 0)
        return -1;

    queue->slot_ids[queue->front] = 0;

    if (--queue->count == 0)
        career_queue_init(queue);
    else
        queue->front =
            (queue->front + 1) % CAREER_MAX_SLOTS;

    return id;
}


/* Rebuild in supplied slot-array order.
   Load slots in stable order from SQL. */
CareerResult career_rebuild_queue(CareerStore *store)
{
    CareerInterviewQueue queue;

    if (!store || store->slot_count < 0 ||
        store->slot_count > CAREER_MAX_SLOTS)
    {
        return CAREER_INVALID_INPUT;
    }

    career_queue_init(&queue);

    for (int i = 0; i < store->slot_count; i++)
    {
        if (!career_enqueue_slot(
            &queue, store->slots[i].slot_id))
        {
            return CAREER_INVALID_INPUT;
        }
    }

    store->interview_queue = queue;

    return CAREER_SUCCESS;
}


/* Caller supplies separate input and output arrays
   of at least count entries.
   Each decision stays attached to its student. */
CareerResult career_compare_eligibility(
    const CareerStore *store,
    int drive_id,
    const CareerStudentInfo students[],
    size_t count,
    CareerEligibilityEntry entries[])
{
    CareerDrive drive;
    CareerResult result;

    if (!store || (count && (!students || !entries)))
        return CAREER_INVALID_INPUT;

    result = career_find_drive(store, drive_id, &drive);

    if (result != CAREER_SUCCESS)
        return result;

    for (size_t i = 0; i < count; i++)
    {
        entries[i].student = students[i];

        entries[i].eligibility = ELIGIBILITY_PENDING;

        entries[i].result = career_qualify(
            store,
            drive_id,
            &students[i],
            &entries[i].eligibility
        );
    }

    return CAREER_SUCCESS;
}


/* Output must have room for count students.
   Invalid records are not approved. */
size_t career_collect_eligible(
    const CareerEligibilityEntry entries[],
    size_t count,
    CareerStudentInfo approved[])
{
    size_t n = 0;

    if (!entries || !approved)
        return 0;

    for (size_t i = 0; i < count; i++)
    {
        if (entries[i].result == CAREER_SUCCESS &&
            entries[i].eligibility == ELIGIBILITY_APPROVED)
        {
            approved[n++] = entries[i].student;
        }
    }

    career_sort_students(approved, n);

    return n;
}


/* Find an application using its ID. */
int career_get_application_index(
    const CareerStore *store,
    int application_id)
{
    int i;

    if (store == NULL || application_id <= 0)
    {
        return -1;
    }

    if (store->application_count < 0 ||
        store->application_count > CAREER_MAX_APPLICATIONS)
    {
        return -1;
    }

    for (i = 0; i < store->application_count; i++)
    {
        if (store->applications[i].application_id ==
            application_id)
        {
            return i;
        }
    }

    return -1;
}


/* Find an interview slot using its ID. */
int career_get_slot_index(
    const CareerStore *store,
    int slot_id)
{
    int i;

    if (store == NULL || slot_id <= 0)
    {
        return -1;
    }

    if (store->slot_count < 0 ||
        store->slot_count > CAREER_MAX_SLOTS)
    {
        return -1;
    }

    for (i = 0; i < store->slot_count; i++)
    {
        if (store->slots[i].slot_id == slot_id)
        {
            return i;
        }
    }

    return -1;
}


/* Find the booking associated with an application. */
int career_get_booking_index(
    const CareerStore *store,
    int application_id)
{
    int i;

    if (store == NULL)
    {
        return -1;
    }

    if (store->booking_count < 0 ||
        store->booking_count > CAREER_MAX_APPLICATIONS)
    {
        return -1;
    }

    for (i = 0; i < store->booking_count; i++)
    {
        if (store->bookings[i].application_id ==
            application_id)
        {
            return i;
        }
    }

    return -1;
}


/* Add a slot ID to the circular interview queue. */
int career_enqueue_slot(
    CareerInterviewQueue *queue,
    int slot_id)
{
    if (!career_queue_valid(queue) ||
        slot_id <= 0 ||
        career_queue_contains(queue, slot_id) ||
        queue->count >= CAREER_MAX_SLOTS)
    {
        return 0;
    }

    if (queue->count == 0)
    {
        queue->front = 0;
        queue->rear = 0;
    }
    else
    {
        queue->rear =
            (queue->rear + 1) % CAREER_MAX_SLOTS;
    }

    queue->slot_ids[queue->rear] = slot_id;

    queue->count++;

    return 1;
}


/* Initialize the complete placement store. */
void career_store_init(CareerStore *store)
{
    if (store == NULL)
    {
        return;
    }

    memset(store, 0, sizeof(CareerStore));

    store->next_drive_id = 1;
    store->next_application_id = 1;
    store->next_offer_id = 1;

    career_queue_init(&store->interview_queue);
}
