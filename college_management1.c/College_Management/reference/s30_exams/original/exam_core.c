#include "exam.h"

static int exam_find_index(const ExamContext *context,
                           int exam_id)
{
    int i;

    if (context == NULL || exam_id <= 0)
        return -1;

    for (i = 0; i < context->exam_count; i++)
    {
        if (context->exams[i].id == exam_id)
            return i;
    }

    return -1;
}

static int exam_is_active(const Exam *exam)
{
    if (exam == NULL)
        return 0;

    return strcmp(exam->status, "CANCELLED") != 0;
}

static int exam_is_leap(int year)
{
    return year % 400 == 0 ||
           (year % 4 == 0 && year % 100 != 0);
}

static long long exam_datetime_seconds(const char *value)
{
    int year;
    int month;
    int day;
    int hour;
    int minute;
    int second;
    int i;

    long long days;

    const int month_days[] =
    {
        31, 28, 31, 30, 31, 30,
        31, 31, 30, 31, 30, 31
    };

    if (!exam_validate_datetime(value))
        return -1;

    if (sscanf(value, "%d-%d-%d %d:%d:%d",
               &year, &month, &day,
               &hour, &minute, &second) != 6)
        return -1;

    days = 365LL * (year - 1);
    days += (year - 1) / 4;
    days -= (year - 1) / 100;
    days += (year - 1) / 400;

    for (i = 1; i < month; i++)
    {
        days += month_days[i - 1];

        if (i == 2 && exam_is_leap(year))
            days++;
    }

    days += day - 1;

    return days * 86400LL +
           hour * 3600LL +
           minute * 60LL +
           second;
}

static int exam_times_overlap(const Exam *first,
                              const Exam *second)
{
    long long start1;
    long long start2;
    long long end1;
    long long end2;

    if (first == NULL || second == NULL)
        return EXAM_ERROR;

    start1 = exam_datetime_seconds(first->starts_at);
    start2 = exam_datetime_seconds(second->starts_at);

    if (start1 < 0 || start2 < 0)
        return EXAM_ERROR;

    if (!exam_validate_duration(first->duration_min) ||
        !exam_validate_duration(second->duration_min))
        return EXAM_ERROR;

    end1 = start1 + first->duration_min * 60LL;
    end2 = start2 + second->duration_min * 60LL;

    return start1 < end2 && start2 < end1;
}

static int exam_next_id(const ExamContext *context)
{
    int i;
    int maximum = 0;

    for (i = 0; i < context->exam_count; i++)
    {
        if (context->exams[i].id > maximum)
            maximum = context->exams[i].id;
    }

    return maximum + 1;
}

static int exam_next_room_id(const ExamContext *context)
{
    int i;
    int maximum = 0;

    for (i = 0; i < context->room_count; i++)
    {
        if (context->rooms[i].id > maximum)
            maximum = context->rooms[i].id;
    }

    return maximum + 1;
}

int exam_create(ExamContext *context, const Exam *exam)
{
    Exam item;

    if (context == NULL || exam == NULL)
        return EXAM_INVALID;

    if (!exam_validate_exam(exam))
        return EXAM_INVALID;

    if (context->exam_count >= MAX_EXAMS)
        return EXAM_FULL;

    if (strcmp(exam->status, "DRAFT") != 0)
        return EXAM_INVALID_STATE;

    item = *exam;

    if (item.id == 0)
        item.id = exam_next_id(context);

    if (exam_find_index(context, item.id) >= 0)
        return EXAM_DUPLICATE;

    context->exams[context->exam_count] = item;

    context->exam_count++;

    return EXAM_OK;
}

int exam_check_room_conflict(const ExamContext *context,
                             const ExamRoom *room)
{
    int i;
    int target;
    int other;
    int overlap;

    if (context == NULL || room == NULL)
        return EXAM_INVALID;

    target = exam_find_index(context, room->exam_id);

    if (target < 0)
        return EXAM_NOT_FOUND;

    for (i = 0; i < context->room_count; i++)
    {
        const ExamRoom *existing = &context->rooms[i];

        if (existing->id == room->id && room->id > 0)
            continue;

        if (strcmp(existing->room, room->room) != 0)
            continue;

        other = exam_find_index(context,
                                existing->exam_id);

        if (other < 0)
            return EXAM_INVALID;

        if (!exam_is_active(&context->exams[other]))
            continue;

        overlap = exam_times_overlap(
            &context->exams[target],
            &context->exams[other]);

        if (overlap == EXAM_ERROR)
            return EXAM_INVALID;

        if (overlap == 1)
            return EXAM_CONFLICT;
    }

    return EXAM_OK;
}

int exam_check_faculty_conflict(const ExamContext *context,
                                const ExamRoom *room)
{
    int i;
    int target;
    int other;
    int overlap;

    if (context == NULL || room == NULL)
        return EXAM_INVALID;

    target = exam_find_index(context, room->exam_id);

    if (target < 0)
        return EXAM_NOT_FOUND;

    for (i = 0; i < context->room_count; i++)
    {
        const ExamRoom *existing = &context->rooms[i];

        if (existing->id == room->id && room->id > 0)
            continue;

        if (existing->faculty_id != room->faculty_id)
            continue;

        other = exam_find_index(context,
                                existing->exam_id);

        if (other < 0)
            return EXAM_INVALID;

        if (!exam_is_active(&context->exams[other]))
            continue;

        overlap = exam_times_overlap(
            &context->exams[target],
            &context->exams[other]);

        if (overlap == EXAM_ERROR)
            return EXAM_INVALID;

        if (overlap == 1)
            return EXAM_CONFLICT;
    }

    return EXAM_OK;
}

int exam_check_student_conflict(const ExamContext *context,
                                 int exam_id,
                                 int student_id)
{
    int i;
    int target;
    int other;
    int overlap;

    if (context == NULL || student_id <= 0)
        return EXAM_INVALID;

    target = exam_find_index(context, exam_id);

    if (target < 0)
        return EXAM_NOT_FOUND;

    for (i = 0; i < context->candidate_count; i++)
    {
        const Candidate *candidate =
            &context->candidates[i];

        if (candidate->student_id != student_id)
            continue;

        if (candidate->exam_id == exam_id)
            continue;

        if (strcmp(candidate->status,
                   "NOT_ELIGIBLE") == 0)
            continue;

        other = exam_find_index(context,
                                candidate->exam_id);

        if (other < 0)
            return EXAM_INVALID;

        if (!exam_is_active(&context->exams[other]))
            continue;

        overlap = exam_times_overlap(
            &context->exams[target],
            &context->exams[other]);

        if (overlap == EXAM_ERROR)
            return EXAM_INVALID;

        if (overlap == 1)
            return EXAM_CONFLICT;
    }

    return EXAM_OK;
}

int exam_allocate_room(ExamContext *context,
                       const ExamRoom *room)
{
    ExamRoom item;

    int index;
    int result;
    int i;

    if (context == NULL || room == NULL)
        return EXAM_INVALID;

    if (!exam_validate_room(room))
        return EXAM_INVALID;

    index = exam_find_index(context, room->exam_id);

    if (index < 0)
        return EXAM_NOT_FOUND;

    if (!exam_is_active(&context->exams[index]))
        return EXAM_INVALID_STATE;

    if (strcmp(context->exams[index].status,
               "PUBLISHED") == 0)
        return EXAM_INVALID_STATE;

    if (context->room_count >= MAX_ROOMS)
        return EXAM_FULL;

    item = *room;

    if (item.id == 0)
        item.id = exam_next_room_id(context);

    for (i = 0; i < context->room_count; i++)
    {
        if (context->rooms[i].id == item.id)
            return EXAM_DUPLICATE;
    }

    result = exam_check_room_conflict(context, &item);

    if (result != EXAM_OK)
        return result;

    result = exam_check_faculty_conflict(context, &item);

    if (result != EXAM_OK)
        return result;

    context->rooms[context->room_count] = item;

    context->room_count++;

    return EXAM_OK;
}

static int exam_add_conflict(ConflictList *list,
                             ConflictType type,
                             int exam_id,
                             int room_id,
                             int faculty_id,
                             int student_id,
                             const char *message)
{
    ExamConflict *item;

    if (list == NULL || message == NULL)
        return EXAM_INVALID;

    if (list->count >= MAX_CONFLICTS)
        return EXAM_FULL;

    item = &list->items[list->count];

    memset(item, 0, sizeof(*item));

    item->type = type;
    item->exam_id = exam_id;
    item->room_id = room_id;
    item->faculty_id = faculty_id;
    item->student_id = student_id;

    snprintf(item->message,
             sizeof(item->message),
             "%s", message);

    list->count++;

    return EXAM_OK;
}

int exam_schedule(ExamContext *context,
                  int exam_id,
                  ConflictList *list)
{
    int index;
    int i;
    int result;
    int room_found = 0;

    if (context == NULL || list == NULL)
        return EXAM_INVALID;

    exam_conflicts_clear(list);

    index = exam_find_index(context, exam_id);

    if (index < 0)
        return EXAM_NOT_FOUND;

    if (strcmp(context->exams[index].status,
               "DRAFT") != 0 &&
        strcmp(context->exams[index].status,
               "RESCHEDULED") != 0)
        return EXAM_INVALID_STATE;

    for (i = 0; i < context->room_count; i++)
    {
        ExamRoom *room = &context->rooms[i];

        if (room->exam_id != exam_id)
            continue;

        room_found = 1;

        result = exam_check_room_conflict(context, room);

        if (result == EXAM_CONFLICT)
        {
            result = exam_add_conflict(
                list, CONFLICT_ROOM,
                exam_id, room->id,
                room->faculty_id, 0,
                "Room already occupied");

            if (result != EXAM_OK)
                return result;
        }
        else if (result != EXAM_OK)
        {
            return result;
        }

        result = exam_check_faculty_conflict(context,
                                             room);

        if (result == EXAM_CONFLICT)
        {
            result = exam_add_conflict(
                list, CONFLICT_FACULTY,
                exam_id, room->id,
                room->faculty_id, 0,
                "Invigilator already assigned");

            if (result != EXAM_OK)
                return result;
        }
        else if (result != EXAM_OK)
        {
            return result;
        }
    }

    for (i = 0; i < context->candidate_count; i++)
    {
        Candidate *candidate =
            &context->candidates[i];

        if (candidate->exam_id != exam_id)
            continue;

        if (strcmp(candidate->status,
                   "NOT_ELIGIBLE") == 0)
            continue;

        result = exam_check_student_conflict(
            context, exam_id,
            candidate->student_id);

        if (result == EXAM_CONFLICT)
        {
            result = exam_add_conflict(
                list, CONFLICT_STUDENT,
                exam_id, 0, 0,
                candidate->student_id,
                "Student has another exam");

            if (result != EXAM_OK)
                return result;
        }
        else if (result != EXAM_OK)
        {
            return result;
        }
    }

    if (list->count > 0)
        return EXAM_CONFLICT;

    if (!room_found)
    return EXAM_EMPTY;

char date[EXAM_DATE_SIZE];

memcpy(date,
       context->exams[index].starts_at,
       10);

date[10] = '\0';

result = exam_build_room_schedule(
    context, date);

if (result != EXAM_OK)
    return result;

strcpy(context->exams[index].status,
       "SCHEDULED");

return EXAM_OK;
}
int exam_build_room_schedule(
    ExamContext *context,
    const char *date)
{
    RoomSchedule schedule;

    char midnight[EXAM_DATETIME_SIZE];

    long long day_start;
    long long day_end;
    long long exam_start;
    long long exam_end;
    long long slot_start;
    long long slot_end;

    int i;
    int j;
    int index;
    int row;

    if (context == NULL ||
        !exam_validate_date(date))
        return EXAM_INVALID;

    exam_rooms_init(&schedule);

    strcpy(schedule.date, date);

    snprintf(midnight,
             sizeof(midnight),
             "%s 00:00:00", date);

    day_start = exam_datetime_seconds(midnight);

    if (day_start < 0)
        return EXAM_INVALID;

    day_end = day_start + 86400LL;

    for (i = 0; i < context->room_count; i++)
    {
        const ExamRoom *room =
            &context->rooms[i];

        index = exam_find_index(
            context, room->exam_id);

        if (index < 0)
            return EXAM_INVALID;

        const Exam *exam =
            &context->exams[index];

        if (!exam_is_active(exam))
            continue;

        exam_start = exam_datetime_seconds(
            exam->starts_at);

        if (exam_start < 0 ||
            !exam_validate_duration(exam->duration_min))
            return EXAM_INVALID;

        exam_end = exam_start +
                   exam->duration_min * 60LL;

        if (exam_start >= day_end ||
            exam_end <= day_start)
            continue;

        if (schedule.room_count >= MAX_ROOMS)
            return EXAM_FULL;

        row = schedule.room_count;

        schedule.room_ids[row] = room->id;

        for (j = 0; j < MAX_SLOTS; j++)
        {
            slot_start = day_start +
                         j * EXAM_SLOT_MINUTES * 60LL;

            slot_end = slot_start +
                       EXAM_SLOT_MINUTES * 60LL;

            if (exam_start < slot_end &&
                slot_start < exam_end)
            {
                schedule.slots[row][j] =
                    exam->id;
            }
        }

        schedule.room_count++;
    }

    context->schedule = schedule;

    return EXAM_OK;
}

void exam_print_room_schedule(
    const RoomSchedule *schedule)
{
    int i;
    int j;
    int hour;
    int minute;

    if (schedule == NULL)
        return;

    printf("\n================================\n");
    printf("       ROOM SLOT SCHEDULE\n");
    printf("================================\n");

    printf("Date: %s\n", schedule->date);

    if (schedule->room_count == 0)
    {
        printf("No room bookings found.\n");
        return;
    }

    for (i = 0; i < schedule->room_count; i++)
    {
        printf("\nRoom Allocation ID: %d\n",
               schedule->room_ids[i]);

        for (j = 0; j < MAX_SLOTS; j++)
        {
            if (schedule->slots[i][j] == 0)
                continue;

            hour = (j * EXAM_SLOT_MINUTES) / 60;

            minute = (j * EXAM_SLOT_MINUTES) % 60;

            printf("%02d:%02d - Exam ID: %d\n",
                   hour,
                   minute,
                   schedule->slots[i][j]);
        }

        printf("--------------------------------\n");
    }
}