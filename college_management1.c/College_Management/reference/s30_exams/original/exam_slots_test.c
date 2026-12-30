#include "exam.h"
#include <assert.h>

int main(void)
{
    static ExamContext context;
    Exam exam = {0};
    ExamRoom room = {0};
    ConflictList conflicts;

    exam_context_init(&context);

    exam.id = 1;
    exam.offering_id = 101;
    exam.duration_min = 60;
    exam.max_marks = 100;
    exam.threshold = 75.0;

    strcpy(exam.starts_at, "2027-02-10 10:00:00");
    strcpy(exam.status, "DRAFT");

    assert(exam_create(&context, &exam) == EXAM_OK);
    printf("PASS: Exam creation\n");

    room.id = 1;
    room.exam_id = 1;
    room.capacity = 30;
    room.faculty_id = 101;

    strcpy(room.room, "Room 201");

    assert(exam_allocate_room(&context, &room) == EXAM_OK);
    printf("PASS: Room allocation\n");

    assert(exam_schedule(&context, 1, &conflicts) == EXAM_OK);
    printf("PASS: Exam scheduling\n");

    assert(context.schedule.room_count == 1);
    printf("PASS: Room count\n");

    assert(context.schedule.slots[0][20] == 1);
    printf("PASS: 10:00 slot occupied\n");

    assert(context.schedule.slots[0][21] == 1);
    printf("PASS: 10:30 slot occupied\n");

    assert(context.schedule.slots[0][19] == 0);
    printf("PASS: 09:30 slot free\n");

    assert(context.schedule.slots[0][22] == 0);
    printf("PASS: 11:00 slot free\n");

    exam_print_room_schedule(&context.schedule);

    assert(exam_build_room_schedule(
        &context, "2027-02-11") == EXAM_OK);

    assert(context.schedule.room_count == 0);
    printf("PASS: Different date\n");

    assert(exam_build_room_schedule(
        &context, "2027-02-30") == EXAM_INVALID);

    printf("PASS: Invalid date rejected\n");

    printf("\nAll 10 room-slot tests passed.\n");

    return 0;
}