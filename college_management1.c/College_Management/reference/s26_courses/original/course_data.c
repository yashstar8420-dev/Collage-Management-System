#include "course.h"

static struct Course courses[MAX_COURSES];
static struct Offering offerings[MAX_OFFERINGS];
static struct FeeHistory *fee_heads[MAX_OFFERINGS];
static int course_count = 0;
static int offering_count = 0;

void course_data_init(void)
{
    course_data_cleanup();
}

int course_data_add_course(const struct Course *c)
{
    int i;
    if (!c || c->id <= 0 || course_count >= MAX_COURSES ||
        c->code[0] == '\0' || c->title[0] == '\0')
        return COURSE_ERROR;

    for (i = 0; i < course_count; ++i) {
        if (courses[i].id == c->id ||
            strcmp(courses[i].code, c->code) == 0)
            return COURSE_ERROR;
    }
    courses[course_count++] = *c;
    return COURSE_SUCCESS;
}

struct Course *course_data_get_course(int id)
{
    int i;
    for (i = 0; i < course_count; ++i)
        if (courses[i].id == id) return &courses[i];
    return NULL;
}

int course_data_get_course_count(void) { return course_count; }

const struct Course *course_data_get_course_at(int index)
{
    if (index < 0 || index >= course_count) return NULL;
    return &courses[index];
}

int course_data_add_offering(const struct Offering *o)
{
    int i;
    if (!o || o->id <= 0 || o->course_id <= 0 ||
        o->capacity <= 0 || o->fee < 0 ||
        offering_count >= MAX_OFFERINGS)
        return COURSE_ERROR;

    for (i = 0; i < offering_count; ++i)
        if (offerings[i].id == o->id) return COURSE_ERROR;

    offerings[offering_count] = *o;
    fee_heads[offering_count] = NULL;
    ++offering_count;
    return COURSE_SUCCESS;
}

struct Offering *course_data_get_offering(int id)
{
    int i;
    for (i = 0; i < offering_count; ++i)
        if (offerings[i].id == id) return &offerings[i];
    return NULL;
}

int course_data_get_offering_count(void) { return offering_count; }

const struct Offering *course_data_get_offering_at(int index)
{
    if (index < 0 || index >= offering_count) return NULL;
    return &offerings[index];
}

int course_data_add_fee_revision(int history_id, int offering_id,
                                 double amount, const char *date)
{
    int i;
    struct FeeHistory *node, **tail;

    if (history_id <= 0 || offering_id <= 0 || amount < 0 ||
        !course_rules_valid_date(date))
        return COURSE_ERROR;

    for (i = 0; i < offering_count; ++i)
        if (offerings[i].id == offering_id) break;
    if (i == offering_count) return COURSE_ERROR;

    for (node = fee_heads[i]; node; node = node->next)
        if (node->id == history_id) return COURSE_ERROR;

    node = (struct FeeHistory *)malloc(sizeof(*node));
    if (!node) return COURSE_ERROR;

    node->id = history_id;
    node->offering_id = offering_id;
    node->amount = amount;
    snprintf(node->since_date, DATE_LENGTH, "%s", date);
    node->next = NULL;

    tail = &fee_heads[i];
    while (*tail) tail = &(*tail)->next;
    *tail = node;
    return COURSE_SUCCESS;
}

const struct FeeHistory *course_data_get_fee_history(int offering_id)
{
    int i;
    for (i = 0; i < offering_count; ++i)
        if (offerings[i].id == offering_id) return fee_heads[i];
    return NULL;
}

void course_data_cleanup(void)
{
    int i;
    struct FeeHistory *p, *next;
    for (i = 0; i < offering_count; ++i) {
        p = fee_heads[i];
        while (p) {
            next = p->next;
            free(p);
            p = next;
        }
        fee_heads[i] = NULL;
    }
    course_count = 0;
    offering_count = 0;
}
