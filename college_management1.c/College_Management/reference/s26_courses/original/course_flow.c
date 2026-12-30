#include "course.h"

int course_flow_create_course(
    struct Course *new_course,
    int department_active)
{
    if (new_course == NULL || department_active != 1)
    {
        return COURSE_ERROR;
    }

    return course_core_create_course(new_course);
}
int course_flow_publish_offering(
    struct Offering *o,
    int department_active)
{
    struct Course *c;

    if (!o || department_active != 1)
    {
        return COURSE_ERROR;
    }

    c = course_data_get_course(o->course_id);

    if (!c || c->status != 1)
    {
        return COURSE_ERROR;
    }

    return course_core_publish_offering(o);
}
int course_flow_resize_offering(int offering_id, int new_capacity,
                                int confirmed_count)
{
    struct Offering *o = course_data_get_offering(offering_id);
    if (!o || course_rules_check_capacity(new_capacity, confirmed_count)
                 != COURSE_SUCCESS)
        return COURSE_ERROR;

    if (course_db_update_capacity(offering_id, new_capacity) != COURSE_SUCCESS)
        return COURSE_ERROR;
    o->capacity = new_capacity;
    return COURSE_SUCCESS;
}

int course_flow_revise_fee(int offering_id, int fee_history_id,
                           double new_fee, const char *since_date)
{
    struct Offering *o = course_data_get_offering(offering_id);
    struct FeeHistory fee;

    (void)fee_history_id; /* MySQL generates the actual history ID. */

    if (!o || new_fee < 0 || !course_rules_valid_date(since_date))
        return COURSE_ERROR;

    memset(&fee, 0, sizeof(fee));
    fee.offering_id = offering_id;
    fee.amount = new_fee;
    snprintf(fee.since_date, DATE_LENGTH, "%s", since_date);

    /* Insert history first; DB function fills fee.id with AUTO_INCREMENT ID. */
    if (course_db_insert_fee_revision(&fee) != COURSE_SUCCESS)
        return COURSE_ERROR;

    if (course_db_update_fee(offering_id, new_fee) != COURSE_SUCCESS)
        return COURSE_ERROR;

    if (course_data_add_fee_revision(fee.id, offering_id, new_fee,
                                     since_date) != COURSE_SUCCESS)
        return COURSE_ERROR;

    o->fee = new_fee;
    return COURSE_SUCCESS;
}

int course_flow_close_offering(int offering_id)
{
    struct Offering *o = course_data_get_offering(offering_id);
    if (!o || o->status != 1) return COURSE_ERROR;
    if (course_db_close_offering(offering_id) != COURSE_SUCCESS)
        return COURSE_ERROR;
    o->status = 0;
    return COURSE_SUCCESS;
}
