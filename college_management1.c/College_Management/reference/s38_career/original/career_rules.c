
#include "career.h"
#include <ctype.h>
#include <math.h>
#include <string.h>

static int career_has_text(const char *text, size_t capacity)
{
    if (text == NULL || capacity == 0) {
        return 0;
    }

    for (size_t i = 0; i < capacity && text[i] != '\0'; i++) {
        if (!isspace((unsigned char)text[i])) {
            return 1;
        }
    }

    return 0;
}

static int career_is_leap_year(int year)
{
    return (year % 400 == 0) ||
           (year % 4 == 0 && year % 100 != 0);
}

static int career_is_digit(char character)
{
    return character >= '0' && character <= '9';
}

static int career_parse_two_digits(const char *text)
{
    return (text[0] - '0') * 10 +
           (text[1] - '0');
}

static int career_days_in_month(int year, int month)
{
    static const int days[] = {
        31, 28, 31, 30, 31, 30,
        31, 31, 30, 31, 30, 31
    };

    if (year < 1 || month < 1 || month > 12) {
        return 0;
    }

    if (month == 2 && career_is_leap_year(year)) {
        return 29;
    }

    return days[month - 1];
}

static int career_is_valid_date(const char *date)
{
    if (date == NULL || strlen(date) != 10) {
        return 0;
    }

    if (date[4] != '-' || date[7] != '-') {
        return 0;
    }

    for (int i = 0; i < 10; i++) {
        if (i != 4 && i != 7 &&
            !career_is_digit(date[i])) {
            return 0;
        }
    }

    int year = (date[0] - '0') * 1000 +
               (date[1] - '0') * 100 +
               (date[2] - '0') * 10 +
               (date[3] - '0');

    int month = career_parse_two_digits(date + 5);
    int day = career_parse_two_digits(date + 8);
    int maximum_day = career_days_in_month(year, month);

    return maximum_day > 0 &&
           day >= 1 &&
           day <= maximum_day;
}

static int career_is_valid_datetime(const char *date_time)
{
    char date[11];

    if (date_time == NULL || strlen(date_time) != 16) {
        return 0;
    }

    if (date_time[10] != ' ' || date_time[13] != ':') {
        return 0;
    }

    memcpy(date, date_time, 10);
    date[10] = '\0';

    if (!career_is_valid_date(date)) {
        return 0;
    }

    for (int i = 11; i < 16; i++) {
        if (i != 13 && !career_is_digit(date_time[i])) {
            return 0;
        }
    }

    int hour = career_parse_two_digits(date_time + 11);
    int minute = career_parse_two_digits(date_time + 14);

    return hour >= 0 && hour <= 23 &&
           minute >= 0 && minute <= 59;
}

static int career_valid_percentage(double percentage)
{
    return isfinite(percentage) &&
           percentage >= 0.0 &&
           percentage <= 100.0;
}

static int career_valid_text_field(
    const char *text,
    size_t capacity)
{
    if (text == NULL || capacity == 0) {
        return 0;
    }

    if (memchr(text, '\0', capacity) == NULL) {
        return 0;
    }

    return career_has_text(text, capacity);
}

static CareerResult career_validate_department_ids(
    const int department_ids[],
    size_t department_count)
{
    if (department_ids == NULL ||
        department_count == 0 ||
        department_count > CAREER_MAX_DEPARTMENTS) {
        return CAREER_INVALID_INPUT;
    }

    for (size_t i = 0; i < department_count; i++) {
        if (department_ids[i] <= 0) {
            return CAREER_INVALID_INPUT;
        }

        for (size_t j = i + 1; j < department_count; j++) {
            if (department_ids[i] == department_ids[j]) {
                return CAREER_DUPLICATE;
            }
        }
    }

    return CAREER_SUCCESS;
}

CareerResult career_validate_drive_fields(
    const CareerDrive *drive,
    const int department_ids[],
    size_t department_count)
{
    if (drive == NULL) {
        return CAREER_INVALID_INPUT;
    }

    if (!career_valid_text_field(
            drive->employer,
            sizeof(drive->employer))) {
        return CAREER_INVALID_INPUT;
    }

    if (!career_valid_text_field(
            drive->title,
            sizeof(drive->title))) {
        return CAREER_INVALID_INPUT;
    }

    if (memchr(drive->deadline, '\0',
               sizeof(drive->deadline)) == NULL) {
        return CAREER_INVALID_INPUT;
    }

    if (!career_is_valid_date(drive->deadline)) {
        return CAREER_INVALID_INPUT;
    }

    if (!career_valid_percentage(drive->min_pct)) {
        return CAREER_INVALID_INPUT;
    }

    return career_validate_department_ids(
        department_ids,
        department_count);
}

CareerResult career_validate_application_transition(
    CareerApplicationStatus current_status,
    CareerApplicationStatus new_status)
{
    switch (current_status) {
        case APPLICATION_APPLIED:
            if (new_status == APPLICATION_SHORTLISTED ||
                new_status == APPLICATION_REJECTED ||
                new_status == APPLICATION_WITHDRAWN) {
                return CAREER_SUCCESS;
            }
            break;

        case APPLICATION_SHORTLISTED:
            if (new_status == APPLICATION_INTERVIEWED ||
                new_status == APPLICATION_REJECTED ||
                new_status == APPLICATION_WITHDRAWN) {
                return CAREER_SUCCESS;
            }
            break;

        case APPLICATION_INTERVIEWED:
            if (new_status == APPLICATION_SELECTED ||
                new_status == APPLICATION_REJECTED ||
                new_status == APPLICATION_WITHDRAWN) {
                return CAREER_SUCCESS;
            }
            break;

        case APPLICATION_SELECTED:
        case APPLICATION_REJECTED:
        case APPLICATION_WITHDRAWN:
        default:
            break;
    }

    return CAREER_INVALID_STATUS;
}

CareerResult career_validate_interview_slot(
    const CareerInterviewSlot *slot)
{
    if (slot == NULL) {
        return CAREER_INVALID_INPUT;
    }

    if (slot->slot_id <= 0 || slot->drive_id <= 0) {
        return CAREER_INVALID_INPUT;
    }

    if (memchr(slot->date_time, '\0',
               sizeof(slot->date_time)) == NULL) {
        return CAREER_INVALID_INPUT;
    }

    if (!career_is_valid_datetime(slot->date_time)) {
        return CAREER_INVALID_INPUT;
    }

    if (slot->capacity <= 0) {
        return CAREER_INVALID_INPUT;
    }

    if (slot->booked_count < 0 ||
        slot->booked_count > slot->capacity) {
        return CAREER_INVALID_INPUT;
    }

    if (slot->is_active != 0 &&
        slot->is_active != 1) {
        return CAREER_INVALID_INPUT;
    }

    return CAREER_SUCCESS;
}

CareerResult career_validate_offer_transition(
    CareerOfferStatus current_status,
    CareerOfferStatus new_status)
{
    if (current_status != OFFER_PENDING) {
        return CAREER_INVALID_STATUS;
    }

    switch (new_status) {
        case OFFER_ACCEPTED:
        case OFFER_DECLINED:
            return CAREER_SUCCESS;

        default:
            return CAREER_INVALID_STATUS;
    }
}
