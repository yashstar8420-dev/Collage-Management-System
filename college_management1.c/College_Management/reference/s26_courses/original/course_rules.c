#include "course.h"
#include <ctype.h>

int course_rules_valid_date(const char *date)
{
    int y, m, d, i, days;
    static const int month_days[] =
        {31,28,31,30,31,30,31,31,30,31,30,31};

    if (!date || strlen(date) != 10 ||
        date[4] != '-' || date[7] != '-') return 0;

    for (i = 0; i < 10; ++i)
        if (i != 4 && i != 7 && !isdigit((unsigned char)date[i]))
            return 0;

    y = (date[0]-'0')*1000 + (date[1]-'0')*100 +
        (date[2]-'0')*10 + date[3]-'0';
    m = (date[5]-'0')*10 + date[6]-'0';
    d = (date[8]-'0')*10 + date[9]-'0';

    if (y < 1900 || m < 1 || m > 12) return 0;
    days = month_days[m-1];
    if (m == 2 && ((y % 400 == 0) || (y % 4 == 0 && y % 100 != 0)))
        days = 29;
    return d >= 1 && d <= days;
}

int course_rules_check_capacity(int new_capacity, int confirmed_count)
{
    if (new_capacity <= 0 || confirmed_count < 0 ||
        new_capacity < confirmed_count)
        return COURSE_ERROR;
    return COURSE_SUCCESS;
}

int course_rules_check_registration(const struct Offering *o,
                                    const char *today)
{
    if (!o || !today || o->status != 1 ||
        !course_rules_valid_date(today) ||
        !course_rules_valid_date(o->opens_on) ||
        !course_rules_valid_date(o->closes_on))
        return COURSE_ERROR;

    if (strcmp(today, o->opens_on) < 0 ||
        strcmp(today, o->closes_on) > 0)
        return COURSE_ERROR;
    return COURSE_SUCCESS;
}
