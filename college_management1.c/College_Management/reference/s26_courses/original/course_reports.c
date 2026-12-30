#include "course.h"

void course_report_open_seats(const int confirmed_counts[], int count)
{
    int i, confirmed, seats;
    const struct Offering *o;

    printf("\n========== OPEN SEATS REPORT ==========\n");
    if (count != course_data_get_offering_count() ||
        (count > 0 && !confirmed_counts)) {
        printf("Invalid confirmed-registration data.\n");
        return;
    }

    for (i = 0; i < count; ++i) {
        o = course_data_get_offering_at(i);
        if (!o || o->status != 1) continue;
        confirmed = confirmed_counts[i];
        if (confirmed < 0) {
            printf("Invalid registration count for offering %d.\n", o->id);
            continue;
        }
        seats = o->capacity - confirmed;
        if (seats < 0) seats = 0;
        printf("Offering ID: %d | Capacity: %d | Confirmed: %d | Open seats: %d\n",
               o->id, o->capacity, confirmed, seats);
    }
}

void course_report_fee_changes(void)
{
    int i;
    const struct Offering *o;
    const struct FeeHistory *f;

    printf("\n========== FEE HISTORY REPORT ==========\n");
    for (i = 0; i < course_data_get_offering_count(); ++i) {
        o = course_data_get_offering_at(i);
        if (!o) continue;
        for (f = course_data_get_fee_history(o->id); f; f = f->next)
            printf("Offering ID: %d | Fee: %.2f | Effective from: %s\n",
                   o->id, f->amount, f->since_date);
    }
}

void course_report_closed_offerings(void)
{
    int i, found = 0;
    const struct Offering *o;
    printf("\n========== CLOSED OFFERINGS REPORT ==========\n");
    for (i = 0; i < course_data_get_offering_count(); ++i) {
        o = course_data_get_offering_at(i);
        if (o && o->status != 1) {
            printf("Offering ID: %d | Course ID: %d | Term: %s | Fee: %.2f\n",
                   o->id, o->course_id, o->term, o->fee);
            found = 1;
        }
    }
    if (!found) printf("No closed offerings found.\n");
}
