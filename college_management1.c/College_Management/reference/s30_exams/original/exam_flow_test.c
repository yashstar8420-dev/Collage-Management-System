#include "exam.h"

static int passed = 0;
static int failed = 0;

static void check(const char *name, int actual, int expected)
{
    if (actual == expected)
    {
        printf("[PASS] %s\n", name);
        passed++;
    }
    else
    {
        printf("[FAIL] %s | Expected: %d | Actual: %d\n",
               name, expected, actual);
        failed++;
    }
}

static Exam make_exam(void)
{
    Exam exam = {0};

    exam.id = 1;
    exam.offering_id = 101;
    exam.duration_min = 60;
    exam.max_marks = 100;
    exam.threshold = 75;

    strcpy(exam.starts_at, "2026-12-20 10:00:00");
    strcpy(exam.status, "DRAFT");

    return exam;
}

static ExamRoom make_room(int capacity)
{
    ExamRoom room = {0};

    room.exam_id = 1;
    room.faculty_id = 1;
    room.capacity = capacity;

    strcpy(room.room, "Room 101");

    return room;
}

static Candidate make_candidate(int student_id)
{
    Candidate candidate = {0};

    candidate.id = student_id;
    candidate.exam_id = 1;
    candidate.student_id = student_id;

    snprintf(candidate.roll_no,
             sizeof(candidate.roll_no),
             "%d", student_id);

    snprintf(candidate.student_name,
             sizeof(candidate.student_name),
             "Student %d", student_id);

    strcpy(candidate.status, "PENDING");

    return candidate;
}

static AttendanceRecord make_attendance(int student_id,
                                        int present,
                                        int total)
{
    AttendanceRecord record = {0};

    record.student_id = student_id;
    record.offering_id = 101;
    record.present = present;
    record.total = total;

    return record;
}

static void test_eligibility_update(void)
{
    Candidate candidate;
    AttendanceRecord record;

    candidate = make_candidate(101);
    record = make_attendance(101, 3, 4);

    check("Attendance eligibility update",
          exam_update_eligibility(
              &candidate, &record, 75),
          EXAM_OK);

    check("75 percent student eligible",
          strcmp(candidate.status, "ELIGIBLE"), 0);

    record.present = 2;

    check("Low attendance processed",
          exam_update_eligibility(
              &candidate, &record, 75),
          EXAM_OK);

    check("Low attendance student rejected",
          strcmp(candidate.status, "NOT_ELIGIBLE"), 0);

    record.present = 0;
    record.total = 0;

    check("Missing attendance review",
          exam_update_eligibility(
              &candidate, &record, 75),
          EXAM_REVIEW_REQUIRED);

    check("Review status assigned",
          strcmp(candidate.status, "REVIEW"), 0);

    check("Null attendance review",
          exam_update_eligibility(
              &candidate, NULL, 75),
          EXAM_REVIEW_REQUIRED);

    record.student_id = 999;

    check("Wrong student attendance rejected",
          exam_update_eligibility(
              &candidate, &record, 75),
          EXAM_INVALID);

    check("Invalid threshold rejected",
          exam_update_eligibility(
              &candidate, &record, 101),
          EXAM_INVALID);
}

static void test_seat_allocation(void)
{
    static ExamContext context;

    Exam exam;
    ExamRoom room;
    Candidate candidate;
    AttendanceRecord record;

    int i;
    int assigned = 0;
    int unassigned = 0;
    int correct_order = 1;
    int unique_seats = 1;
    int valid_rooms = 1;
    int seen[31] = {0};

    exam_context_init(&context);

    exam = make_exam();

    check("Create seat allocation exam",
          exam_create(&context, &exam),
          EXAM_OK);

    check("Allocation without rooms rejected",
          exam_allocate_seats(&context, 1),
          EXAM_EMPTY);

    room = make_room(30);

    check("Create room with 30 seats",
          exam_allocate_room(&context, &room),
          EXAM_OK);

    check("Allocation without candidates rejected",
          exam_allocate_seats(&context, 1),
          EXAM_EMPTY);

    for (i = 31; i >= 1; i--)
    {
        candidate = make_candidate(i);

        record = make_attendance(i, 3, 4);

        if (exam_update_eligibility(
                &candidate, &record, 75) != EXAM_OK)
        {
            printf("Candidate preparation failed\n");
            failed++;
            return;
        }

        context.candidates[context.candidate_count] =
            candidate;

        context.candidate_count++;
    }

    check("Total 31 eligible candidates",
          context.candidate_count, 31);

    check("Allocate seats successfully",
          exam_allocate_seats(&context, 1),
          EXAM_OK);

    for (i = 0; i < context.candidate_count; i++)
    {
        Candidate *item = &context.candidates[i];

        if (strcmp(item->status, "ASSIGNED") == 0)
        {
            assigned++;

            if (item->seat != item->student_id)
                correct_order = 0;

            if (item->room_id != context.rooms[0].id)
                valid_rooms = 0;

            if (item->seat < 1 || item->seat > 30)
            {
                unique_seats = 0;
            }
            else
            {
                if (seen[item->seat] != 0)
                    unique_seats = 0;

                seen[item->seat] = 1;
            }
        }

        if (strcmp(item->status, "UNASSIGNED") == 0)
        {
            unassigned++;
        }
    }

    check("Exactly 30 assigned students",
          assigned, 30);

    check("Exactly one unassigned student",
          unassigned, 1);

    check("Seats allocated in roll order",
          correct_order, 1);

    check("No duplicate or invalid seats",
          unique_seats, 1);

    check("Correct room assigned",
          valid_rooms, 1);

    check("Unassigned queue contains one student",
          context.queue.count, 1);

    check("Student 31 remains unassigned",
          exam_queue_peek(&context.queue), 31);

    check("Unassigned student has no seat",
          context.candidates[0].seat, 0);

    check("Unassigned student has no room",
          context.candidates[0].room_id, 0);

    check("Repeat allocation succeeds",
          exam_allocate_seats(&context, 1),
          EXAM_OK);

    check("Repeat allocation preserves queue count",
          context.queue.count, 1);

    check("Individual assigned student",
          exam_assign(&context, 1, 1),
          EXAM_OK);

    check("Individual unassigned student",
          exam_assign(&context, 1, 31),
          EXAM_FULL);

    check("Unknown student rejected",
          exam_assign(&context, 1, 999),
          EXAM_NOT_FOUND);

    check("Unknown exam rejected",
          exam_allocate_seats(&context, 999),
          EXAM_NOT_FOUND);

    strcpy(context.exams[0].status, "PUBLISHED");

    check("Published exam allocation locked",
          exam_allocate_seats(&context, 1),
          EXAM_INVALID_STATE);

    check("Published exam individual assignment locked",
          exam_assign(&context, 1, 1),
          EXAM_INVALID_STATE);
}

int main(void)
{
    printf("\nEXAMINATION MODULE - FLOW TESTS\n");
    printf("================================\n");

    test_eligibility_update();
    test_seat_allocation();

    printf("\n================================\n");
    printf("Total Tests : %d\n", passed + failed);
    printf("Passed      : %d\n", passed);
    printf("Failed      : %d\n", failed);
    printf("================================\n");

    return failed == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}