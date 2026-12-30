
#include "career.h"
#include <stdio.h>
#include <string.h>

typedef struct {
    int total;
    int applied;
    int shortlisted;
    int interviewed;
    int selected;
    int rejected;
    int withdrawn;
    double selection_rate;
} CareerApplicationSummary;

typedef struct {
    int total;
    int pending;
    int accepted;
    int declined;
    double acceptance_rate;
} CareerOfferSummary;

typedef struct {
    int total_selections;
    int unique_selected;
    int total_offers;
    int accepted_offers;
    int unique_placed;
    int additional_acceptances;
    int students_with_multiple_acceptances;
} CareerPlacementSummary;

static int report_store_valid(const CareerStore *store)
{
    if (store == NULL)
        return 0;

    if (store->drive_count < 0 ||
        store->drive_count > CAREER_MAX_DRIVES)
        return 0;

    if (store->application_count < 0 ||
        store->application_count > CAREER_MAX_APPLICATIONS)
        return 0;

    if (store->offer_count < 0 ||
        store->offer_count > CAREER_MAX_OFFERS)
        return 0;

    return 1;
}

static int report_drive_exists(
    const CareerStore *store,
    int drive_id)
{
    for (int i = 0; i < store->drive_count; i++)
    {
        if (store->drives[i].drive_id == drive_id)
            return 1;
    }

    return 0;
}

static CareerResult report_validate_filter(
    const CareerStore *store,
    int drive_id)
{
    if (!report_store_valid(store) || drive_id < 0)
        return CAREER_INVALID_INPUT;

    if (drive_id != 0 &&
        !report_drive_exists(store, drive_id))
        return CAREER_NOT_FOUND;

    return CAREER_SUCCESS;
}

static int report_matches_drive(
    int record_drive,
    int filter_drive)
{
    return filter_drive == 0 ||
           record_drive == filter_drive;
}

static double report_percentage(
    int numerator,
    int denominator)
{
    if (denominator <= 0)
        return 0.0;

    return (100.0 * numerator) / denominator;
}

static int report_student_index(
    const int ids[],
    int count,
    int student_id)
{
    for (int i = 0; i < count; i++)
    {
        if (ids[i] == student_id)
            return i;
    }

    return -1;
}

static CareerResult report_add_student(
    int ids[],
    int *count,
    int student_id)
{
    if (student_id <= 0)
        return CAREER_INVALID_INPUT;

    if (report_student_index(ids, *count, student_id) >= 0)
        return CAREER_SUCCESS;

    if (*count >= CAREER_MAX_APPLICATIONS)
        return CAREER_CAPACITY_FULL;

    ids[*count] = student_id;
    (*count)++;

    return CAREER_SUCCESS;
}

static void report_heading(const char *title)
{
    printf("\n==================================================\n");
    printf("PLACEMENT DRIVES - %s\n", title);
    printf("==================================================\n");
}

static void report_separator(void)
{
    printf("--------------------------------------------------\n");
}

static void report_error(CareerResult result)
{
    switch (result)
    {
        case CAREER_INVALID_INPUT:
            printf("Error: Invalid report data.\n");
            break;

        case CAREER_NOT_FOUND:
            printf("Error: Referenced record not found.\n");
            break;

        case CAREER_CAPACITY_FULL:
            printf("Error: Report capacity exceeded.\n");
            break;

        case CAREER_INVALID_STATUS:
            printf("Error: Invalid record status.\n");
            break;

        case CAREER_DUPLICATE:
            printf("Error: Duplicate record detected.\n");
            break;

        default:
            printf("Error: Report generation failed.\n");
            break;
    }
}

static void report_drive_details(const CareerDrive *drive)
{
    printf("\nDrive ID           : %d\n", drive->drive_id);
    printf("Employer           : %s\n", drive->employer);
    printf("Job title          : %s\n", drive->title);
    printf("Deadline           : %s\n", drive->deadline);
    printf("Minimum percentage : %.2f%%\n", drive->min_pct);
    report_separator();
}

static CareerResult report_validate_records(
    const CareerStore *store)
{
    if (!report_store_valid(store))
        return CAREER_INVALID_INPUT;

    for (int i = 0; i < store->drive_count; i++)
    {
        const CareerDrive *drive = &store->drives[i];

        if (drive->drive_id <= 0)
            return CAREER_INVALID_INPUT;

        for (int j = i + 1; j < store->drive_count; j++)
        {
            if (drive->drive_id == store->drives[j].drive_id)
                return CAREER_DUPLICATE;
        }
    }

    for (int i = 0; i < store->application_count; i++)
    {
        const CareerApplication *app =
            &store->applications[i];

        if (app->application_id <= 0 ||
            app->student_id <= 0)
            return CAREER_INVALID_INPUT;

        if (!report_drive_exists(store, app->drive_id))
            return CAREER_NOT_FOUND;

        if (app->status < APPLICATION_APPLIED ||
            app->status > APPLICATION_WITHDRAWN)
            return CAREER_INVALID_STATUS;

        for (int j = i + 1; j < store->application_count; j++)
        {
            const CareerApplication *other =
                &store->applications[j];

            if (app->application_id == other->application_id)
                return CAREER_DUPLICATE;

            if (app->drive_id == other->drive_id &&
                app->student_id == other->student_id)
                return CAREER_DUPLICATE;
        }
    }

    for (int i = 0; i < store->offer_count; i++)
    {
        const CareerOffer *offer = &store->offers[i];

        if (offer->offer_id <= 0)
            return CAREER_INVALID_INPUT;

        int index = career_get_application_index(
            store, offer->application_id);

        if (index < 0)
            return CAREER_NOT_FOUND;

        if (store->applications[index].status !=
            APPLICATION_SELECTED)
            return CAREER_INVALID_STATUS;

        if (offer->status < OFFER_PENDING ||
            offer->status > OFFER_DECLINED)
            return CAREER_INVALID_STATUS;

        for (int j = i + 1; j < store->offer_count; j++)
        {
            if (offer->offer_id == store->offers[j].offer_id ||
                offer->application_id ==
                store->offers[j].application_id)
                return CAREER_DUPLICATE;
        }
    }

    return CAREER_SUCCESS;
}

static CareerResult report_calculate_applications(
    const CareerStore *store,
    int drive_id,
    CareerApplicationSummary *summary)
{
    CareerResult result =
        report_validate_filter(store, drive_id);

    if (result != CAREER_SUCCESS)
        return result;

    if (summary == NULL)
        return CAREER_INVALID_INPUT;

    memset(summary, 0, sizeof(*summary));

    for (int i = 0; i < store->application_count; i++)
    {
        const CareerApplication *app =
            &store->applications[i];

        if (!report_matches_drive(app->drive_id, drive_id))
            continue;

        summary->total++;

        switch (app->status)
        {
            case APPLICATION_APPLIED:
                summary->applied++;
                break;

            case APPLICATION_SHORTLISTED:
                summary->shortlisted++;
                break;

            case APPLICATION_INTERVIEWED:
                summary->interviewed++;
                break;

            case APPLICATION_SELECTED:
                summary->selected++;
                break;

            case APPLICATION_REJECTED:
                summary->rejected++;
                break;

            case APPLICATION_WITHDRAWN:
                summary->withdrawn++;
                break;

            default:
                return CAREER_INVALID_STATUS;
        }
    }

    summary->selection_rate = report_percentage(
        summary->selected, summary->total);

    return CAREER_SUCCESS;
}

static CareerResult report_calculate_offers(
    const CareerStore *store,
    int drive_id,
    CareerOfferSummary *summary)
{
    CareerResult result =
        report_validate_filter(store, drive_id);

    if (result != CAREER_SUCCESS)
        return result;

    if (summary == NULL)
        return CAREER_INVALID_INPUT;

    memset(summary, 0, sizeof(*summary));

    for (int i = 0; i < store->offer_count; i++)
    {
        const CareerOffer *offer = &store->offers[i];

        int index = career_get_application_index(
            store, offer->application_id);

        if (index < 0)
            return CAREER_NOT_FOUND;

        const CareerApplication *app =
            &store->applications[index];

        if (!report_matches_drive(app->drive_id, drive_id))
            continue;

        summary->total++;

        switch (offer->status)
        {
            case OFFER_PENDING:
                summary->pending++;
                break;

            case OFFER_ACCEPTED:
                summary->accepted++;
                break;

            case OFFER_DECLINED:
                summary->declined++;
                break;

            default:
                return CAREER_INVALID_STATUS;
        }
    }

    summary->acceptance_rate = report_percentage(
        summary->accepted, summary->total);

    return CAREER_SUCCESS;
}

static CareerResult report_calculate_placements(
    const CareerStore *store,
    int drive_id,
    CareerPlacementSummary *summary)
{
    int selected_ids[CAREER_MAX_APPLICATIONS];
    int placed_ids[CAREER_MAX_APPLICATIONS];
    int acceptance_counts[CAREER_MAX_APPLICATIONS] = {0};

    int selected_count = 0;
    int placed_count = 0;

    CareerApplicationSummary applications;
    CareerOfferSummary offers;

    if (summary == NULL)
        return CAREER_INVALID_INPUT;

    CareerResult result = report_calculate_applications(
        store, drive_id, &applications);

    if (result != CAREER_SUCCESS)
        return result;

    result = report_calculate_offers(
        store, drive_id, &offers);

    if (result != CAREER_SUCCESS)
        return result;

    memset(summary, 0, sizeof(*summary));

    for (int i = 0; i < store->application_count; i++)
    {
        const CareerApplication *app =
            &store->applications[i];

        if (!report_matches_drive(app->drive_id, drive_id))
            continue;

        if (app->status != APPLICATION_SELECTED)
            continue;

        result = report_add_student(
            selected_ids, &selected_count, app->student_id);

        if (result != CAREER_SUCCESS)
            return result;
    }

    for (int i = 0; i < store->offer_count; i++)
    {
        const CareerOffer *offer = &store->offers[i];

        if (offer->status != OFFER_ACCEPTED)
            continue;

        int index = career_get_application_index(
            store, offer->application_id);

        if (index < 0)
            return CAREER_NOT_FOUND;

        const CareerApplication *app =
            &store->applications[index];

        if (!report_matches_drive(app->drive_id, drive_id))
            continue;

        result = report_add_student(
            placed_ids, &placed_count, app->student_id);

        if (result != CAREER_SUCCESS)
            return result;

        int student_index = report_student_index(
            placed_ids, placed_count, app->student_id);

        if (student_index < 0)
            return CAREER_ERROR;

        acceptance_counts[student_index]++;
    }

    for (int i = 0; i < placed_count; i++)
    {
        if (acceptance_counts[i] > 1)
            summary->students_with_multiple_acceptances++;
    }

    summary->total_selections = applications.selected;
    summary->unique_selected = selected_count;
    summary->total_offers = offers.total;
    summary->accepted_offers = offers.accepted;
    summary->unique_placed = placed_count;
    summary->additional_acceptances =
        offers.accepted - placed_count;

    return CAREER_SUCCESS;
}

static void report_print_applications(
    const CareerApplicationSummary *summary)
{
    printf("Total applications : %d\n", summary->total);
    printf("Applied            : %d\n", summary->applied);
    printf("Shortlisted        : %d\n", summary->shortlisted);
    printf("Interviewed        : %d\n", summary->interviewed);
    printf("Selected           : %d\n", summary->selected);
    printf("Rejected           : %d\n", summary->rejected);
    printf("Withdrawn          : %d\n", summary->withdrawn);
    printf("Selection rate     : %.2f%%\n",
           summary->selection_rate);
}

static void report_print_offers(
    const CareerOfferSummary *summary)
{
    printf("Total offers       : %d\n", summary->total);
    printf("Pending offers     : %d\n", summary->pending);
    printf("Accepted offers    : %d\n", summary->accepted);
    printf("Declined offers    : %d\n", summary->declined);
    printf("Acceptance rate    : %.2f%%\n",
           summary->acceptance_rate);
}

static void report_print_placements(
    const CareerPlacementSummary *summary)
{
    printf("Total selections         : %d\n",
           summary->total_selections);
    printf("Unique selected students : %d\n",
           summary->unique_selected);
    printf("Total offers             : %d\n",
           summary->total_offers);
    printf("Accepted offers          : %d\n",
           summary->accepted_offers);
    printf("Unique placed students   : %d\n",
           summary->unique_placed);
    printf("Additional acceptances   : %d\n",
           summary->additional_acceptances);
    printf("Students with multiple acceptances : %d\n",
           summary->students_with_multiple_acceptances);
}

void career_application_report(const CareerStore *store)
{
    CareerApplicationSummary summary;
    report_heading("APPLICATION REPORT");

    CareerResult result = report_validate_records(store);

    if (result != CAREER_SUCCESS)
    {
        report_error(result);
        return;
    }

    if (store->drive_count == 0)
        printf("No placement drives available.\n");

    for (int i = 0; i < store->drive_count; i++)
    {
        const CareerDrive *drive = &store->drives[i];

        result = report_calculate_applications(
            store, drive->drive_id, &summary);

        if (result != CAREER_SUCCESS)
        {
            report_error(result);
            return;
        }

        report_drive_details(drive);
        report_print_applications(&summary);
        report_separator();
    }

    result = report_calculate_applications(store, 0, &summary);

    if (result != CAREER_SUCCESS)
    {
        report_error(result);
        return;
    }

    printf("\nOVERALL APPLICATION SUMMARY\n");
    report_separator();
    printf("Total drives       : %d\n", store->drive_count);
    report_print_applications(&summary);
    report_separator();
}

void career_offer_report(const CareerStore *store)
{
    CareerOfferSummary summary;
    report_heading("OFFER AND ACCEPTANCE REPORT");

    CareerResult result = report_validate_records(store);

    if (result != CAREER_SUCCESS)
    {
        report_error(result);
        return;
    }

    if (store->offer_count == 0)
        printf("No job offers recorded.\n");

    for (int i = 0; i < store->drive_count; i++)
    {
        const CareerDrive *drive = &store->drives[i];

        result = report_calculate_offers(
            store, drive->drive_id, &summary);

        if (result != CAREER_SUCCESS)
        {
            report_error(result);
            return;
        }

        report_drive_details(drive);
        report_print_offers(&summary);
        report_separator();
    }

    result = report_calculate_offers(store, 0, &summary);

    if (result != CAREER_SUCCESS)
    {
        report_error(result);
        return;
    }

    printf("\nOVERALL OFFER SUMMARY\n");
    report_separator();
    report_print_offers(&summary);
    report_separator();
}

void career_placement_report(const CareerStore *store)
{
    CareerPlacementSummary summary;
    report_heading("UNIQUE STUDENT PLACEMENT REPORT");

    CareerResult result = report_validate_records(store);

    if (result != CAREER_SUCCESS)
    {
        report_error(result);
        return;
    }

    for (int i = 0; i < store->drive_count; i++)
    {
        const CareerDrive *drive = &store->drives[i];

        result = report_calculate_placements(
            store, drive->drive_id, &summary);

        if (result != CAREER_SUCCESS)
        {
            report_error(result);
            return;
        }

        report_drive_details(drive);
        report_print_placements(&summary);
        report_separator();
    }

    result = report_calculate_placements(store, 0, &summary);

    if (result != CAREER_SUCCESS)
    {
        report_error(result);
        return;
    }

    printf("\nOVERALL PLACEMENT SUMMARY\n");
    report_separator();
    report_print_placements(&summary);
    printf("\nEach placed student is counted only once.\n");
    report_separator();
}
