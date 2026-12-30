
#include <stdio.h>
#include <assert.h>
#include <string.h>
#include <math.h>
#include "career.h"

/* White-box testing of private report calculations. */
#include "career_reports.c"

static int tests_passed = 0;

static void check(int condition, const char *description)
{
    if (!condition)
        fprintf(stderr, "[FAIL] %s\n", description);

    assert(condition);

    tests_passed++;
    printf("[PASS] %s\n", description);
}

static void prepare_data(CareerStore *store)
{
    career_store_init(store);

    store->drives[0] = (CareerDrive){
        .drive_id = 1,
        .employer = "Alpha Technologies",
        .title = "Software Developer",
        .deadline = "2027-01-31",
        .min_pct = 70.0
    };

    store->drives[1] = (CareerDrive){
        .drive_id = 2,
        .employer = "Beta Solutions",
        .title = "System Engineer",
        .deadline = "2027-02-15",
        .min_pct = 65.0
    };

    store->drive_count = 2;

    store->applications[0] = (CareerApplication){
        1, 1, 101, APPLICATION_SELECTED
    };

    store->applications[1] = (CareerApplication){
        2, 2, 101, APPLICATION_SELECTED
    };

    store->applications[2] = (CareerApplication){
        3, 1, 102, APPLICATION_SELECTED
    };

    store->applications[3] = (CareerApplication){
        4, 1, 103, APPLICATION_SHORTLISTED
    };

    store->applications[4] = (CareerApplication){
        5, 2, 104, APPLICATION_REJECTED
    };

    store->applications[5] = (CareerApplication){
        6, 2, 105, APPLICATION_WITHDRAWN
    };

    store->application_count = 6;

    store->offers[0] = (CareerOffer){
        1, 1, OFFER_ACCEPTED
    };

    store->offers[1] = (CareerOffer){
        2, 2, OFFER_ACCEPTED
    };

    store->offers[2] = (CareerOffer){
        3, 3, OFFER_PENDING
    };

    store->offer_count = 3;
    store->next_drive_id = 3;
    store->next_application_id = 7;
    store->next_offer_id = 4;
}

static void test_empty_store(void)
{
    CareerStore store;
    CareerApplicationSummary applications;
    CareerOfferSummary offers;
    CareerPlacementSummary placements;

    career_store_init(&store);

    check(report_validate_records(&store) == CAREER_SUCCESS,
          "Empty store validation");

    check(report_calculate_applications(
          &store, 0, &applications) == CAREER_SUCCESS,
          "Empty application report");

    check(applications.total == 0,
          "Empty application count");

    check(report_calculate_offers(
          &store, 0, &offers) == CAREER_SUCCESS,
          "Empty offer report");

    check(offers.acceptance_rate == 0.0,
          "Zero denominator handling");

    check(report_calculate_placements(
          &store, 0, &placements) == CAREER_SUCCESS,
          "Empty placement report");

    check(placements.unique_placed == 0,
          "Empty unique placement count");
}

static void test_application_report(void)
{
    CareerStore store;
    CareerApplicationSummary summary;

    prepare_data(&store);

    check(report_calculate_applications(
          &store, 0, &summary) == CAREER_SUCCESS,
          "Overall application calculation");

    check(summary.total == 6,
          "Total applications");

    check(summary.selected == 3,
          "Selected applications");

    check(summary.shortlisted == 1,
          "Shortlisted applications");

    check(summary.rejected == 1,
          "Rejected applications");

    check(summary.withdrawn == 1,
          "Withdrawn applications");

    check(fabs(summary.selection_rate - 50.0) < 0.001,
          "Selection percentage");

    check(report_calculate_applications(
          &store, 1, &summary) == CAREER_SUCCESS,
          "Drive-specific application calculation");

    check(summary.total == 3 && summary.selected == 2,
          "Drive-specific application totals");
}

static void test_offer_report(void)
{
    CareerStore store;
    CareerOfferSummary summary;

    prepare_data(&store);

    check(report_calculate_offers(
          &store, 0, &summary) == CAREER_SUCCESS,
          "Overall offer calculation");

    check(summary.total == 3,
          "Total job offers");

    check(summary.accepted == 2,
          "Accepted offers");

    check(summary.pending == 1,
          "Pending offers");

    check(summary.declined == 0,
          "Declined offers");

    check(fabs(summary.acceptance_rate -
          (200.0 / 3.0)) < 0.001,
          "Offer acceptance percentage");

    check(report_calculate_offers(
          &store, 2, &summary) == CAREER_SUCCESS,
          "Drive-specific offer calculation");

    check(summary.total == 1 && summary.accepted == 1,
          "Drive-specific offer totals");
}

static void test_placement_report(void)
{
    CareerStore store;
    CareerPlacementSummary summary;

    prepare_data(&store);

    check(report_calculate_placements(
          &store, 0, &summary) == CAREER_SUCCESS,
          "Overall placement calculation");

    check(summary.total_selections == 3,
          "Total selections");

    check(summary.unique_selected == 2,
          "Unique selected students");

    check(summary.accepted_offers == 2,
          "Multiple accepted offers");

    check(summary.unique_placed == 1,
          "One student accepting two offers counts once");

    check(summary.additional_acceptances == 1,
          "Additional acceptance count");

    check(summary.students_with_multiple_acceptances == 1,
          "Students with multiple acceptances");

    store.offers[2].status = OFFER_ACCEPTED;

    check(report_calculate_placements(
          &store, 0, &summary) == CAREER_SUCCESS,
          "Updated placement calculation");

    check(summary.accepted_offers == 3 &&
          summary.unique_placed == 2,
          "Two distinct placed students");
}

static void test_invalid_records(void)
{
    CareerStore store;
    CareerApplicationSummary applications;

    prepare_data(&store);

    check(report_validate_records(NULL) == CAREER_INVALID_INPUT,
          "Null store validation");

    check(report_calculate_applications(
          &store, 999, &applications) == CAREER_NOT_FOUND,
          "Unknown drive filter");

    store.applications[0].drive_id = 999;

    check(report_validate_records(&store) == CAREER_NOT_FOUND,
          "Invalid application drive reference");

    prepare_data(&store);
    store.offers[0].application_id = 999;

    check(report_validate_records(&store) == CAREER_NOT_FOUND,
          "Invalid offer application reference");

    prepare_data(&store);
    store.applications[1] = store.applications[0];

    check(report_validate_records(&store) == CAREER_DUPLICATE,
          "Duplicate application detection");

    prepare_data(&store);
    store.offers[1] = store.offers[0];

    check(report_validate_records(&store) == CAREER_DUPLICATE,
          "Duplicate offer detection");

    prepare_data(&store);
    store.offers[0].status = (CareerOfferStatus)99;

    check(report_validate_records(&store) == CAREER_INVALID_STATUS,
          "Invalid offer status detection");

    prepare_data(&store);
    store.application_count = CAREER_MAX_APPLICATIONS + 1;

    check(report_validate_records(&store) == CAREER_INVALID_INPUT,
          "Application capacity validation");
}

static void test_report_output(void)
{
    CareerStore store;
    CareerStore original;

    prepare_data(&store);
    memcpy(&original, &store, sizeof(store));

    career_application_report(&store);
    career_offer_report(&store);
    career_placement_report(&store);

    check(memcmp(&original, &store, sizeof(store)) == 0,
          "Reports preserve stored records");
}

int main(void)
{
    printf("\nCAREER REPORTS AUTOMATED TESTS\n");
    printf("========================================\n");

    test_empty_store();
    test_application_report();
    test_offer_report();
    test_placement_report();
    test_invalid_records();
    test_report_output();

    printf("\n========================================\n");
    printf("Total passed checks: %d\n", tests_passed);
    printf("All report tests passed successfully.\n");

    return 0;
}
