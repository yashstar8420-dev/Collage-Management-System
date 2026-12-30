
#include <stdio.h>
#include <string.h>
#include "career.h"

/* ---------------------------------------------------------
   1. UPDATE APPLICATION PROGRESSION
   --------------------------------------------------------- */

CareerResult career_progress(
    CareerStore *store,
    int application_id,
    CareerApplicationStatus new_status)
{
    int index;

    CareerApplicationStatus old_status;

    if (store == NULL)
    {
        return CAREER_INVALID_INPUT;
    }

    index = career_get_application_index(
        store,
        application_id
    );

    if (index == -1)
    {
        return CAREER_NOT_FOUND;
    }

    if (new_status < APPLICATION_APPLIED ||
        new_status > APPLICATION_WITHDRAWN)
    {
        return CAREER_INVALID_STATUS;
    }

    old_status = store->applications[index].status;

    /* Only allow valid forward progression
       or rejection/withdrawal. */
    switch (old_status)
    {
        case APPLICATION_APPLIED:

            if (new_status != APPLICATION_SHORTLISTED &&
                new_status != APPLICATION_REJECTED &&
                new_status != APPLICATION_WITHDRAWN)
            {
                return CAREER_INVALID_STATUS;
            }

            break;

        case APPLICATION_SHORTLISTED:

            if (new_status != APPLICATION_INTERVIEWED &&
                new_status != APPLICATION_REJECTED &&
                new_status != APPLICATION_WITHDRAWN)
            {
                return CAREER_INVALID_STATUS;
            }

            break;

        case APPLICATION_INTERVIEWED:

            if (new_status != APPLICATION_SELECTED &&
                new_status != APPLICATION_REJECTED &&
                new_status != APPLICATION_WITHDRAWN)
            {
                return CAREER_INVALID_STATUS;
            }

            break;

        default:

            return CAREER_INVALID_STATUS;
    }

    /* Release an interview slot if the application
       is withdrawn. */
    if (new_status == APPLICATION_WITHDRAWN)
    {
        if (career_get_booking_index(
            store, application_id) != -1)
        {
            CareerResult result =
                career_release_slot(store, application_id);

            if (result != CAREER_SUCCESS)
            {
                return result;
            }
        }
    }

    store->applications[index].status = new_status;

    return CAREER_SUCCESS;
}


/* ---------------------------------------------------------
   2. ADD AN INTERVIEW SLOT
   --------------------------------------------------------- */

CareerResult career_add_interview_slot(
    CareerStore *store,
    const CareerInterviewSlot *slot)
{
    int i;

    CareerDrive drive;

    CareerInterviewSlot new_slot;

    if (store == NULL || slot == NULL)
    {
        return CAREER_INVALID_INPUT;
    }

    if (store->slot_count < 0 ||
        store->slot_count >= CAREER_MAX_SLOTS)
    {
        return CAREER_CAPACITY_FULL;
    }

    /* The interview slot must belong to an existing drive. */
    if (career_find_drive(
        store, slot->drive_id, &drive) != CAREER_SUCCESS)
    {
        return CAREER_NOT_FOUND;
    }

    if (slot->slot_id <= 0 ||
        slot->date_time[0] == '\0' ||
        memchr(slot->date_time, '\0',
               CAREER_DATETIME_LENGTH) == NULL ||
        slot->capacity <= 0 ||
        slot->booked_count != 0 ||
        slot->is_active != 1)
    {
        return CAREER_INVALID_INPUT;
    }

    /* Prevent duplicate slot IDs. */
    for (i = 0; i < store->slot_count; i++)
    {
        if (store->slots[i].slot_id == slot->slot_id)
        {
            return CAREER_DUPLICATE;
        }
    }

    if (store->interview_queue.count >= CAREER_MAX_SLOTS)
    {
        return CAREER_CAPACITY_FULL;
    }

    new_slot = *slot;

    store->slots[store->slot_count] = new_slot;

    store->slot_count++;

    if (!career_enqueue_slot(
        &store->interview_queue, slot->slot_id))
    {
        store->slot_count--;

        return CAREER_ERROR;
    }

    return CAREER_SUCCESS;
}


/* ---------------------------------------------------------
   3. SCHEDULE AN INTERVIEW
   --------------------------------------------------------- */

CareerResult career_schedule_interview(
    CareerStore *store,
    int application_id)
{
    int app_index;
    int slot_index;
    int queue_position;
    int slot_id;

    if (store == NULL)
    {
        return CAREER_INVALID_INPUT;
    }

    app_index = career_get_application_index(
        store,
        application_id
    );

    if (app_index == -1)
    {
        return CAREER_NOT_FOUND;
    }

    if (store->applications[app_index].status !=
        APPLICATION_SHORTLISTED)
    {
        return CAREER_INVALID_STATUS;
    }

    if (career_get_booking_index(
        store, application_id) != -1)
    {
        return CAREER_DUPLICATE;
    }

    if (store->booking_count >= CAREER_MAX_APPLICATIONS)
    {
        return CAREER_CAPACITY_FULL;
    }

    if (!career_queue_valid(&store->interview_queue))
    {
        return CAREER_ERROR;
    }

    if (store->interview_queue.count <= 0)
    {
        return CAREER_CAPACITY_FULL;
    }

    /*
       Search the queue for an active slot with free capacity.

       Do not remove the slot from the queue because it may
       still have room for more students.

       The slot must belong to the same placement drive
       as the student's application.
    */

    for (queue_position = 0;
         queue_position < store->interview_queue.count;
         queue_position++)
    {
        int position =
            (store->interview_queue.front + queue_position)
            % CAREER_MAX_SLOTS;

        slot_id = store->interview_queue.slot_ids[position];

        slot_index = career_get_slot_index(store, slot_id);

        if (slot_index == -1)
        {
            continue;
        }

        if (store->slots[slot_index].drive_id ==
            store->applications[app_index].drive_id &&
            store->slots[slot_index].is_active == 1 &&
            store->slots[slot_index].booked_count <
            store->slots[slot_index].capacity)
        {
            /* Save the application-to-slot connection. */
            store->bookings[store->booking_count].application_id =
                application_id;

            store->bookings[store->booking_count].slot_id =
                slot_id;

            store->booking_count++;

            store->slots[slot_index].booked_count++;

            return CAREER_SUCCESS;
        }
    }

    return CAREER_CAPACITY_FULL;
}


/* ---------------------------------------------------------
   4. RELEASE AN INTERVIEW SLOT
   --------------------------------------------------------- */

CareerResult career_release_slot(
    CareerStore *store,
    int application_id)
{
    int booking_index;
    int slot_index;
    int i;

    if (store == NULL || application_id <= 0)
    {
        return CAREER_INVALID_INPUT;
    }

    booking_index = career_get_booking_index(
        store,
        application_id
    );

    if (booking_index == -1)
    {
        return CAREER_NOT_FOUND;
    }

    slot_index = career_get_slot_index(
        store,
        store->bookings[booking_index].slot_id
    );

    if (slot_index == -1)
    {
        return CAREER_NOT_FOUND;
    }

    if (store->slots[slot_index].booked_count <= 0)
    {
        return CAREER_ERROR;
    }

    /* One place becomes available in the interview slot. */
    store->slots[slot_index].booked_count--;

    /* Remove the booking from the booking array. */
    for (i = booking_index;
         i < store->booking_count - 1;
         i++)
    {
        store->bookings[i] = store->bookings[i + 1];
    }

    store->booking_count--;

    return CAREER_SUCCESS;
}


/* ---------------------------------------------------------
   5. RECORD A JOB OFFER
   --------------------------------------------------------- */

CareerResult career_record_offer(
    CareerStore *store,
    int application_id,
    int *new_offer_id)
{
    int app_index;
    int i;

    if (store == NULL || new_offer_id == NULL)
    {
        return CAREER_INVALID_INPUT;
    }

    if (store->offer_count < 0 ||
        store->offer_count >= CAREER_MAX_OFFERS)
    {
        return CAREER_CAPACITY_FULL;
    }

    app_index = career_get_application_index(
        store,
        application_id
    );

    if (app_index == -1)
    {
        return CAREER_NOT_FOUND;
    }

    if (store->applications[app_index].status !=
        APPLICATION_SELECTED)
    {
        return CAREER_INVALID_STATUS;
    }

    /* Prevent duplicate offers for the same application. */
    for (i = 0; i < store->offer_count; i++)
    {
        if (store->offers[i].application_id == application_id)
        {
            return CAREER_DUPLICATE;
        }
    }

    if (store->next_offer_id <= 0)
    {
        return CAREER_ERROR;
    }

    store->offers[store->offer_count].offer_id =
        store->next_offer_id;

    store->offers[store->offer_count].application_id =
        application_id;

    store->offers[store->offer_count].status =
        OFFER_PENDING;

    *new_offer_id = store->next_offer_id;

    store->offer_count++;

    store->next_offer_id++;

    return CAREER_SUCCESS;
}


/* ---------------------------------------------------------
   6. UPDATE JOB OFFER STATUS
   --------------------------------------------------------- */

CareerResult career_update_offer_status(
    CareerStore *store,
    int offer_id,
    CareerOfferStatus new_status)
{
    int i;

    if (store == NULL || offer_id <= 0)
    {
        return CAREER_INVALID_INPUT;
    }

    if (new_status != OFFER_ACCEPTED &&
        new_status != OFFER_DECLINED)
    {
        return CAREER_INVALID_STATUS;
    }

    for (i = 0; i < store->offer_count; i++)
    {
        if (store->offers[i].offer_id == offer_id)
        {
            if (store->offers[i].status != OFFER_PENDING)
            {
                return CAREER_INVALID_STATUS;
            }

            store->offers[i].status = new_status;

            return CAREER_SUCCESS;
        }
    }

    return CAREER_NOT_FOUND;
}
