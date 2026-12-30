#include "exam.h"
#include <ctype.h>
#include <math.h>

static int exam_is_leap_year(int year)
{
    if (year % 400 == 0)
        return 1;

    if (year % 100 == 0)
        return 0;

    return year % 4 == 0;
}

static int exam_days_in_month(int year, int month)
{
    static const int days[] =
    {
        31, 28, 31, 30, 31, 30,
        31, 31, 30, 31, 30, 31
    };

    if (month < 1 || month > 12)
        return 0;

    if (month == 2 && exam_is_leap_year(year))
        return 29;

    return days[month - 1];
}

static int exam_digits_only(const char *text, int start, int count)
{
    int i;

    if (text == NULL)
        return 0;

    for (i = start; i < start + count; i++)
    {
        if (!isdigit((unsigned char)text[i]))
            return 0;
    }

    return 1;
}

static int exam_text_valid(const char *text, size_t capacity)
{
    size_t i;
    int non_space = 0;

    if (text == NULL || capacity == 0)
        return 0;

    for (i = 0; i < capacity; i++)
    {
        if (text[i] == '\0')
            return non_space;

        if (iscntrl((unsigned char)text[i]))
            return 0;

        if (!isspace((unsigned char)text[i]))
            non_space = 1;
    }

    return 0;
}

int exam_validate_date(const char *date)
{
    int year;
    int month;
    int day;

    if (date == NULL)
        return 0;

    if (strlen(date) != 10)
        return 0;

    if (date[4] != '-' || date[7] != '-')
        return 0;

    if (!exam_digits_only(date, 0, 4))
        return 0;

    if (!exam_digits_only(date, 5, 2))
        return 0;

    if (!exam_digits_only(date, 8, 2))
        return 0;

    year = atoi(date);
    month = atoi(date + 5);
    day = atoi(date + 8);

    if (year < 1000 || year > 9999)
        return 0;

    if (month < 1 || month > 12)
        return 0;

    if (day < 1)
        return 0;

    if (day > exam_days_in_month(year, month))
        return 0;

    return 1;
}

int exam_validate_datetime(const char *datetime)
{
    char date[EXAM_DATE_SIZE];
    int hour;
    int minute;
    int second;

    if (datetime == NULL)
        return 0;

    if (strlen(datetime) != 19)
        return 0;

    if (datetime[10] != ' ')
        return 0;

    if (datetime[13] != ':' || datetime[16] != ':')
        return 0;

    memcpy(date, datetime, 10);
    date[10] = '\0';

    if (!exam_validate_date(date))
        return 0;

    if (!exam_digits_only(datetime, 11, 2))
        return 0;

    if (!exam_digits_only(datetime, 14, 2))
        return 0;

    if (!exam_digits_only(datetime, 17, 2))
        return 0;

    hour = atoi(datetime + 11);
    minute = atoi(datetime + 14);
    second = atoi(datetime + 17);

    if (hour < 0 || hour > 23)
        return 0;

    if (minute < 0 || minute > 59)
        return 0;

    if (second < 0 || second > 59)
        return 0;

    return 1;
}

int exam_validate_duration(int duration)
{
    if (duration <= 0)
        return 0;

    if (duration > EXAM_MINUTES_PER_DAY)
        return 0;

    return 1;
}

int exam_validate_marks(int marks)
{
    return marks > 0;
}

int exam_validate_threshold(double threshold)
{
    if (!isfinite(threshold))
        return 0;

    if (threshold < 0.0 || threshold > 100.0)
        return 0;

    return 1;
}

int exam_validate_capacity(int capacity)
{
    return capacity > 0;
}

int exam_qualify(int present, int total, double threshold)
{
    double percentage;

    if (!exam_validate_threshold(threshold))
        return ELIGIBILITY_REVIEW;

    if (total <= 0)
        return ELIGIBILITY_REVIEW;

    if (present < 0)
        return ELIGIBILITY_REVIEW;

    if (present > total)
        return ELIGIBILITY_REVIEW;

    percentage = (present * 100.0) / total;

    if (percentage >= threshold)
        return ELIGIBILITY_APPROVED;

    return ELIGIBILITY_DENIED;
}

int exam_overlap(int start1, int end1, int start2, int end2)
{
    if (start1 < 0 || start2 < 0)
        return EXAM_ERROR;

    if (end1 <= start1 || end2 <= start2)
        return EXAM_ERROR;

    if (start1 < end2 && start2 < end1)
        return 1;

    return 0;
}

static int exam_status_valid(const char *status)
{
    if (!exam_text_valid(status, EXAM_STATUS_SIZE))
        return 0;

    if (strcmp(status, "DRAFT") == 0)
        return 1;

    if (strcmp(status, "SCHEDULED") == 0)
        return 1;

    if (strcmp(status, "PUBLISHED") == 0)
        return 1;

    if (strcmp(status, "RESCHEDULED") == 0)
        return 1;

    if (strcmp(status, "CANCELLED") == 0)
        return 1;

    return 0;
}

static int exam_candidate_status_valid(const char *status)
{
    if (!exam_text_valid(status, EXAM_STATUS_SIZE))
        return 0;

    if (strcmp(status, "PENDING") == 0)
        return 1;

    if (strcmp(status, "ELIGIBLE") == 0)
        return 1;

    if (strcmp(status, "NOT_ELIGIBLE") == 0)
        return 1;

    if (strcmp(status, "REVIEW") == 0)
        return 1;

    if (strcmp(status, "ASSIGNED") == 0)
        return 1;

    if (strcmp(status, "UNASSIGNED") == 0)
        return 1;

    return 0;
}

int exam_validate_exam(const Exam *exam)
{
    if (exam == NULL)
        return 0;

    if (exam->id < 0)
        return 0;

    if (exam->offering_id <= 0)
        return 0;

    if (!exam_text_valid(exam->starts_at,
                         sizeof(exam->starts_at)))
        return 0;

    if (!exam_validate_datetime(exam->starts_at))
        return 0;

    if (!exam_validate_duration(exam->duration_min))
        return 0;

    if (!exam_validate_marks(exam->max_marks))
        return 0;

    if (!exam_validate_threshold(exam->threshold))
        return 0;

    if (!exam_status_valid(exam->status))
        return 0;

    return 1;
}

int exam_validate_room(const ExamRoom *room)
{
    if (room == NULL)
        return 0;

    if (room->id < 0)
        return 0;

    if (room->exam_id <= 0)
        return 0;

    if (!exam_text_valid(room->room,
                         sizeof(room->room)))
        return 0;

    if (!exam_validate_capacity(room->capacity))
        return 0;

    if (room->faculty_id <= 0)
        return 0;

    return 1;
}

int exam_validate_candidate(const Candidate *candidate)
{
    if (candidate == NULL)
        return 0;

    if (candidate->id < 0)
        return 0;

    if (candidate->exam_id <= 0)
        return 0;

    if (candidate->student_id <= 0)
        return 0;

    if (candidate->seat < 0)
        return 0;

    if (candidate->room_id < 0)
        return 0;

    if (!exam_text_valid(candidate->roll_no,
                         sizeof(candidate->roll_no)))
        return 0;

    if (!exam_candidate_status_valid(candidate->status))
        return 0;

    if (strcmp(candidate->status, "ASSIGNED") == 0)
    {
        if (candidate->seat <= 0)
            return 0;

        if (candidate->room_id <= 0)
            return 0;
    }
    else
    {
        if (candidate->seat != 0)
            return 0;

        if (candidate->room_id != 0)
            return 0;
    }

    return 1;
}