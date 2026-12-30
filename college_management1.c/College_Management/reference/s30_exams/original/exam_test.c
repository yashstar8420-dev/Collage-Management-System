#include "exam.h"
#include <math.h>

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

static void test_eligibility(void)
{
    check("Inclusive 75 percent",
          exam_qualify(3, 4, 75), 1);

    check("Below threshold",
          exam_qualify(2, 4, 75), 0);

    check("Missing attendance",
          exam_qualify(0, 0, 75), -1);

    check("Negative attendance",
          exam_qualify(-1, 4, 75), -1);

    check("Invalid attendance count",
          exam_qualify(5, 4, 75), -1);

    check("Full attendance",
          exam_qualify(10, 10, 100), 1);
}

static void test_conflicts(void)
{
    check("Overlapping exams",
          exam_overlap(600, 660, 630, 690), 1);

    check("Adjacent exams",
          exam_overlap(600, 660, 660, 720), 0);

    check("Separate exams",
          exam_overlap(600, 660, 700, 760), 0);

    check("Identical exam timings",
          exam_overlap(600, 660, 600, 660), 1);

    check("Invalid exam interval",
          exam_overlap(660, 600, 630, 690), -1);
}

static void test_dates(void)
{
    check("Valid date",
          exam_validate_date("2026-12-17"), 1);

    check("Valid leap year",
          exam_validate_date("2028-02-29"), 1);

    check("Invalid leap year",
          exam_validate_date("2026-02-29"), 0);

    check("Invalid month",
          exam_validate_date("2026-13-10"), 0);

    check("Invalid day",
          exam_validate_date("2026-04-31"), 0);

    check("Valid datetime",
          exam_validate_datetime("2026-12-17 10:30:00"), 1);

    check("Invalid hour",
          exam_validate_datetime("2026-12-17 25:30:00"), 0);

    check("Invalid minute",
          exam_validate_datetime("2026-12-17 10:75:00"), 0);
}

static void test_fields(void)
{
    check("Valid duration",
          exam_validate_duration(120), 1);

    check("Zero duration",
          exam_validate_duration(0), 0);

    check("Negative duration",
          exam_validate_duration(-30), 0);

    check("Valid maximum marks",
          exam_validate_marks(100), 1);

    check("Invalid maximum marks",
          exam_validate_marks(0), 0);

    check("Valid threshold",
          exam_validate_threshold(75), 1);

    check("Invalid threshold",
          exam_validate_threshold(101), 0);

    check("Negative threshold",
          exam_validate_threshold(-10), 0);

    check("NaN threshold",
          exam_validate_threshold(NAN), 0);

    check("Valid room capacity",
          exam_validate_capacity(30), 1);

    check("Zero room capacity",
          exam_validate_capacity(0), 0);
}

static void test_structures(void)
{
    Exam exam = {0};
    ExamRoom room = {0};
    Candidate candidate = {0};

    exam.offering_id = 1;
    strcpy(exam.starts_at, "2026-12-17 10:00:00");
    exam.duration_min = 60;
    exam.max_marks = 100;
    exam.threshold = 75;
    strcpy(exam.status, "DRAFT");

    check("Valid exam structure",
          exam_validate_exam(&exam), 1);

    exam.offering_id = 0;

    check("Invalid offering ID",
          exam_validate_exam(&exam), 0);

    room.exam_id = 1;
    room.faculty_id = 1;
    room.capacity = 30;
    strcpy(room.room, "Room 101");

    check("Valid room structure",
          exam_validate_room(&room), 1);

    room.capacity = 0;

    check("Invalid room structure",
          exam_validate_room(&room), 0);

    candidate.exam_id = 1;
    candidate.student_id = 1;
    strcpy(candidate.roll_no, "101");
    strcpy(candidate.status, "ELIGIBLE");

    check("Valid candidate structure",
          exam_validate_candidate(&candidate), 1);

    strcpy(candidate.status, "ASSIGNED");

    check("Assigned without seat",
          exam_validate_candidate(&candidate), 0);

    candidate.seat = 1;
    candidate.room_id = 1;

    check("Assigned with valid seat",
          exam_validate_candidate(&candidate), 1);
}

static void test_data_structures(void)
{
    CandidateQueue q;
    RoomSchedule schedule;
    Candidate students[3] = {0};
    ConflictList conflicts;
    int i;
    int filled = 1;

    exam_queue_init(&q);

    check("Queue initially empty",
          exam_queue_empty(&q), 1);

    check("Empty queue dequeue",
          exam_dequeue(&q), EXAM_ERROR);

    check("Insert student 101",
          exam_enqueue(&q, 101), EXAM_OK);

    check("Insert student 102",
          exam_enqueue(&q, 102), EXAM_OK);

    check("Duplicate student rejected",
          exam_enqueue(&q, 101), EXAM_DUPLICATE);

    check("Invalid student ID rejected",
          exam_enqueue(&q, 0), EXAM_INVALID);

    check("Queue peek",
          exam_queue_peek(&q), 101);

    check("FIFO first student",
          exam_dequeue(&q), 101);

    check("FIFO second student",
          exam_dequeue(&q), 102);

    check("Queue empty after removal",
          exam_queue_empty(&q), 1);

    exam_queue_clear(&q);

    for (i = 1; i <= MAX_CANDIDATES; i++)
    {
        if (exam_enqueue(&q, i) != EXAM_OK)
            filled = 0;
    }

    check("Fill queue successfully",
          filled, 1);

    check("Queue full",
          exam_queue_full(&q), 1);

    check("Queue overflow rejected",
          exam_enqueue(&q, MAX_CANDIDATES + 1),
          EXAM_FULL);

    check("Remove from full queue",
          exam_dequeue(&q), 1);

    check("Circular queue wraparound",
          exam_enqueue(&q, MAX_CANDIDATES + 1),
          EXAM_OK);

    check("Queue order after wraparound",
          exam_queue_peek(&q), 2);

    exam_queue_clear(&q);

    check("Queue cleanup",
          q.count, 0);

    exam_rooms_init(&schedule);

    check("Room count initialized",
          schedule.room_count, 0);

    check("First room slot empty",
          schedule.slots[0][0], 0);

    check("Last room slot empty",
          schedule.slots[MAX_ROOMS - 1][MAX_SLOTS - 1], 0);

    strcpy(students[0].roll_no, "103");
    strcpy(students[1].roll_no, "101");
    strcpy(students[2].roll_no, "102");

    students[0].student_id = 103;
    students[1].student_id = 101;
    students[2].student_id = 102;

    exam_sort_candidates(students, 3);

    check("Roll sorting first student",
          students[0].student_id, 101);

    check("Roll sorting second student",
          students[1].student_id, 102);

    check("Roll sorting third student",
          students[2].student_id, 103);

    conflicts.count = 5;

    exam_conflicts_clear(&conflicts);

    check("Conflict list cleanup",
          conflicts.count, 0);
}

static Exam make_exam(int id,
                      int offering_id,
                      const char *datetime,
                      int duration)
{
    Exam exam = {0};

    exam.id = id;
    exam.offering_id = offering_id;
    exam.duration_min = duration;
    exam.max_marks = 100;
    exam.threshold = 75;

    snprintf(exam.starts_at,
             sizeof(exam.starts_at),
             "%s", datetime);

    strcpy(exam.status, "DRAFT");

    return exam;
}

static ExamRoom make_room(int exam_id,
                          const char *name,
                          int capacity,
                          int faculty_id)
{
    ExamRoom room = {0};

    room.exam_id = exam_id;
    room.capacity = capacity;
    room.faculty_id = faculty_id;

    snprintf(room.room,
             sizeof(room.room),
             "%s", name);

    return room;
}

static void test_core(void)
{
    static ExamContext context;
    static ConflictList conflicts;

    Exam first;
    Exam second;
    Exam third;
    Exam fourth;
    ExamRoom room;
    Candidate candidate = {0};

    exam_context_init(&context);

    first = make_exam(
        1, 101, "2026-12-17 10:00:00", 60);

    second = make_exam(
        2, 102, "2026-12-17 10:30:00", 60);

    third = make_exam(
        3, 103, "2026-12-17 11:00:00", 60);

    fourth = make_exam(
        4, 104, "2026-12-18 10:00:00", 60);

    check("Context initially empty",
          context.exam_count, 0);

    check("Create first exam",
          exam_create(&context, &first),
          EXAM_OK);

    check("Duplicate exam rejected",
          exam_create(&context, &first),
          EXAM_DUPLICATE);

    check("Create second exam",
          exam_create(&context, &second),
          EXAM_OK);

    check("Create third exam",
          exam_create(&context, &third),
          EXAM_OK);

    check("Create fourth exam",
          exam_create(&context, &fourth),
          EXAM_OK);

    check("Total created exams",
          context.exam_count, 4);

    check("Schedule without room",
          exam_schedule(&context, 1, &conflicts),
          EXAM_EMPTY);

    room = make_room(1, "Room 101", 30, 1);

    check("Allocate first room",
          exam_allocate_room(&context, &room),
          EXAM_OK);

    room = make_room(2, "Room 101", 30, 2);

    check("Overlapping room rejected",
          exam_allocate_room(&context, &room),
          EXAM_CONFLICT);

    room = make_room(2, "Room 102", 30, 1);

    check("Overlapping faculty rejected",
          exam_allocate_room(&context, &room),
          EXAM_CONFLICT);

    room = make_room(2, "Room 102", 30, 2);

    check("Different room and faculty accepted",
          exam_allocate_room(&context, &room),
          EXAM_OK);

    room = make_room(3, "Room 101", 30, 1);

    check("Adjacent exam room accepted",
          exam_allocate_room(&context, &room),
          EXAM_OK);

    room = make_room(4, "Room 101", 30, 1);

    check("Same room on different date accepted",
          exam_allocate_room(&context, &room),
          EXAM_OK);

    room = make_room(99, "Room 103", 30, 3);

    check("Unknown exam room rejected",
          exam_allocate_room(&context, &room),
          EXAM_NOT_FOUND);

    check("Total allocated rooms",
          context.room_count, 4);

    candidate.id = 1;
    candidate.exam_id = 1;
    candidate.student_id = 501;

    strcpy(candidate.roll_no, "501");
    strcpy(candidate.status, "ELIGIBLE");

    context.candidates[0] = candidate;
    context.candidate_count = 1;

    check("Student overlapping exam detected",
          exam_check_student_conflict(
              &context, 2, 501),
          EXAM_CONFLICT);

    check("Student adjacent exam accepted",
          exam_check_student_conflict(
              &context, 3, 501),
          EXAM_OK);

    check("Student different date accepted",
          exam_check_student_conflict(
              &context, 4, 501),
          EXAM_OK);

    check("Different student accepted",
          exam_check_student_conflict(
              &context, 2, 502),
          EXAM_OK);

    check("Schedule first exam",
          exam_schedule(&context, 1, &conflicts),
          EXAM_OK);

    check("Exam status scheduled",
          strcmp(context.exams[0].status,
                 "SCHEDULED"), 0);

    candidate.id = 2;
    candidate.exam_id = 2;

    context.candidates[1] = candidate;
    context.candidate_count = 2;

    check("Schedule with student conflict rejected",
          exam_schedule(&context, 2, &conflicts),
          EXAM_CONFLICT);

    check("Student conflict recorded",
          conflicts.count, 1);
}

int main(void)
{
    printf("\nEXAMINATION MODULE - AUTOMATED TESTS\n");
    printf("====================================\n");

    test_eligibility();
    test_conflicts();
    test_dates();
    test_fields();
    test_structures();
    test_data_structures();
    test_core();

    printf("\n====================================\n");
    printf("Total Tests : %d\n", passed + failed);
    printf("Passed      : %d\n", passed);
    printf("Failed      : %d\n", failed);
    printf("====================================\n");

    return failed == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}