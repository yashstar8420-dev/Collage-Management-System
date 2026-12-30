#include "course.h"

int course_core_create_course(struct Course *new_course)
{
    if (new_course == NULL ||
        new_course->department_id <= 0 ||
        new_course->duration_weeks <= 0 ||
        new_course->code[0] == '\0' ||
        new_course->title[0] == '\0')
    {
        return COURSE_ERROR;
    }

    /* Insert directly so MySQL can update the actual course ID */
    if (course_db_insert_course(new_course) != COURSE_SUCCESS)
    {
        return COURSE_ERROR;
    }

    /* Store the course in memory with its generated ID */
    if (course_data_add_course(new_course) != COURSE_SUCCESS)
    {
        return COURSE_ERROR;
    }

    return COURSE_SUCCESS;
}

int course_core_publish_offering(struct Offering *new_offering)
{
    struct Offering saved;
    struct FeeHistory initial_fee;

    if (!new_offering || new_offering->course_id <= 0 ||
        new_offering->capacity <= 0 || new_offering->fee < 0 ||
        new_offering->term[0] == '\0' ||
        !course_rules_valid_date(new_offering->opens_on) ||
        !course_rules_valid_date(new_offering->closes_on) ||
        strcmp(new_offering->opens_on, new_offering->closes_on) > 0)
    {
        return COURSE_ERROR;
    }

    saved = *new_offering;

    if (course_db_insert_offering(&saved) != COURSE_SUCCESS)
    {
        return COURSE_ERROR;
    }

    /* Return the generated database ID to the caller */
    new_offering->id = saved.id;

    if (course_data_add_offering(&saved) != COURSE_SUCCESS)
    {
        return COURSE_ERROR;
    }

    initial_fee.id = 0;
    initial_fee.offering_id = saved.id;
    initial_fee.amount = saved.fee;

    snprintf(initial_fee.since_date, DATE_LENGTH,
             "%s", saved.opens_on);

    initial_fee.next = NULL;

    if (course_db_insert_fee_revision(&initial_fee) != COURSE_SUCCESS)
    {
        return COURSE_ERROR;
    }

    if (course_data_add_fee_revision(
            initial_fee.id,
            saved.id,
            saved.fee,
            saved.opens_on) != COURSE_SUCCESS)
    {
        return COURSE_ERROR;
    }

    return COURSE_SUCCESS;
}

int course_core_search_offerings(const char *keyword,
                                 double min_fee, double max_fee,
                                 const int confirmed_counts[],
                                 int confirmed_count, int sort_order,
                                 int result_ids[], int max_results)
{
    struct SearchItem {
        int id;
        double fee;
        int seats;
    } items[MAX_OFFERINGS], temp;
    int n = 0, i, j, confirmed, seats;
    const struct Offering *o;
    const struct Course *c;

    if (!result_ids || max_results <= 0 ||
        min_fee < 0 || max_fee < min_fee ||
        confirmed_count != course_data_get_offering_count() ||
        (confirmed_count > 0 && !confirmed_counts) ||
        (sort_order != COURSE_SORT_NONE &&
         sort_order != COURSE_SORT_FEE_ASC &&
         sort_order != COURSE_SORT_SEATS_ASC))
        return COURSE_ERROR;

    for (i = 0; i < confirmed_count; ++i) {
        o = course_data_get_offering_at(i);
        if (!o || o->status != 1) continue;
        c = course_data_get_course(o->course_id);
        if (!c || c->status != 1) continue;
        if (keyword && keyword[0] &&
            strstr(c->title, keyword) == NULL) continue;
        if (o->fee < min_fee || o->fee > max_fee) continue;

        confirmed = confirmed_counts[i];
        if (confirmed < 0) return COURSE_ERROR;
        seats = o->capacity - confirmed;
        if (seats <= 0) continue;
        if (n < MAX_OFFERINGS) {
            items[n].id = o->id;
            items[n].fee = o->fee;
            items[n].seats = seats;
            ++n;
        }
    }

    if (sort_order != COURSE_SORT_NONE) {
        for (i = 0; i < n - 1; ++i) {
            for (j = 0; j < n - i - 1; ++j) {
                int swap = 0;
                if (sort_order == COURSE_SORT_FEE_ASC &&
                    items[j].fee > items[j+1].fee) swap = 1;
                if (sort_order == COURSE_SORT_SEATS_ASC &&
                    items[j].seats > items[j+1].seats) swap = 1;
                if (swap) {
                    temp = items[j];
                    items[j] = items[j+1];
                    items[j+1] = temp;
                }
            }
        }
    }

    if (n > max_results) n = max_results;
    for (i = 0; i < n; ++i) result_ids[i] = items[i].id;
    return n;
}
