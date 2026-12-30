
#include "career.h"
#include <assert.h>
#include <stdio.h>

int main(void)
{
    CareerStore s;

    CareerInterviewQueue q;

    CareerStudentInfo students[3] = {
        {.student_id = 3, .score = 90},
        {.student_id = 2, .score = 90},
        {.student_id = 1, .score = 95}
    };

    /* Test store initialization. */
    career_store_init(&s);

    assert(s.next_drive_id == 1);

    /* Test empty queue. */
    career_queue_init(&q);

    assert(career_queue_empty(&q));

    assert(career_dequeue_slot(&q) == -1);

    /* Test queue capacity. */
    for (int i = 1; i <= CAREER_MAX_SLOTS; i++)
    {
        assert(career_enqueue_slot(&q, i));
    }

    assert(career_queue_full(&q));

    assert(!career_enqueue_slot(&q, 999));

    /* Test circular queue and duplicate prevention. */
    assert(career_dequeue_slot(&q) == 1);

    assert(career_enqueue_slot(&q, 999));

    assert(!career_enqueue_slot(&q, 999));

    for (int i = 2; i <= CAREER_MAX_SLOTS; i++)
    {
        assert(career_dequeue_slot(&q) == i);
    }

    assert(career_dequeue_slot(&q) == 999);

    assert(career_queue_empty(&q));

    /* Test candidate sorting. */
    career_sort_students(students, 3);

    assert(students[0].student_id == 1 &&
           students[1].student_id == 2 &&
           students[2].student_id == 3);

    /* Prepare two placement drives. */
    s.drive_count = 2;

    s.drives[0].drive_id = 1;

    s.drives[1].drive_id = 2;

    s.application_count = 1;

    s.applications[0] = (CareerApplication){
        1,
        2,
        1,
        APPLICATION_SHORTLISTED
    };

    /* Prepare interview slots for different drives. */
    CareerInterviewSlot a = {
        .slot_id = 1,
        .drive_id = 1,
        .date_time = "2026-12-20 10:00:00",
        .capacity = 1,
        .is_active = 1
    };

    CareerInterviewSlot b = a;

    b.slot_id = 2;

    b.drive_id = 2;

    assert(career_add_interview_slot(&s, &a) ==
           CAREER_SUCCESS);

    assert(career_add_interview_slot(&s, &b) ==
           CAREER_SUCCESS);

    /* Verify that the correct drive slot is assigned. */
    assert(career_schedule_interview(&s, 1) ==
           CAREER_SUCCESS);

    assert(s.bookings[0].slot_id == 2);

    /* Test interview slot release. */
    assert(career_release_slot(&s, 1) ==
           CAREER_SUCCESS);

    assert(s.slots[1].booked_count == 0);

    /* Test queue reconstruction. */
    assert(career_rebuild_queue(&s) ==
           CAREER_SUCCESS);

    /* Prepare eligibility comparison. */
    s.department_count = 1;

    s.departments[0] = (CareerDriveDepartment){2, 1};

    s.drives[1].min_pct = 70;

    CareerStudentInfo input[3] = {
        {
            .student_id = 1,
            .department_id = 1,
            .is_active = 1,
            .results_published = 1,
            .percentage = 70,
            .score = 70
        },
        {
            .student_id = 2,
            .department_id = 1,
            .is_active = 1,
            .results_published = 0
        },
        {
            .student_id = 3,
            .department_id = 1,
            .is_active = 1,
            .results_published = 1,
            .percentage = 69,
            .score = 69
        }
    };

    CareerEligibilityEntry entries[3];

    CareerStudentInfo approved[3];

    assert(career_compare_eligibility(
        &s, 2, input, 3, entries) == CAREER_SUCCESS);

    /* Test pending and rejected students. */
    assert(entries[1].result == CAREER_PENDING_REVIEW &&
           entries[2].result == CAREER_NOT_ELIGIBLE);

    /* Test exact minimum percentage eligibility. */
    assert(career_collect_eligible(
        entries, 3, approved) == 1 &&
        approved[0].student_id == 1);

    puts("All data structure smoke tests passed.");

    return 0;
}
