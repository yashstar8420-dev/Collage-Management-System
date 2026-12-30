
#ifndef CAREER_H
#define CAREER_H

#include <stddef.h>

/* Maximum records supported by the initial in-memory version */
#define CAREER_MAX_DRIVES       100
#define CAREER_MAX_DEPARTMENTS  200
#define CAREER_MAX_APPLICATIONS 1000
#define CAREER_MAX_SLOTS        200
#define CAREER_MAX_OFFERS       1000

#define CAREER_NAME_LENGTH      100
#define CAREER_TITLE_LENGTH     100
#define CAREER_DATE_LENGTH      11
#define CAREER_DATETIME_LENGTH  20

/* Function return codes */
typedef enum {
    CAREER_SUCCESS = 0,
    CAREER_ERROR,
    CAREER_NOT_FOUND,
    CAREER_INVALID_INPUT,
    CAREER_DUPLICATE,
    CAREER_CAPACITY_FULL,
    CAREER_NOT_ELIGIBLE,
    CAREER_PENDING_REVIEW,
    CAREER_DEADLINE_PASSED,
    CAREER_INVALID_STATUS
} CareerResult;

/* Application stages */
typedef enum {
    APPLICATION_APPLIED,
    APPLICATION_SHORTLISTED,
    APPLICATION_INTERVIEWED,
    APPLICATION_SELECTED,
    APPLICATION_REJECTED,
    APPLICATION_WITHDRAWN
} CareerApplicationStatus;

/* Eligibility outcomes */
typedef enum {
    ELIGIBILITY_APPROVED,
    ELIGIBILITY_REJECTED,
    ELIGIBILITY_PENDING
} CareerEligibilityStatus;

/* Offer outcomes */
typedef enum {
    OFFER_PENDING,
    OFFER_ACCEPTED,
    OFFER_DECLINED
} CareerOfferStatus;

/* Placement drive details */
typedef struct {
    int drive_id;
    char employer[CAREER_NAME_LENGTH];
    char title[CAREER_TITLE_LENGTH];
    char deadline[CAREER_DATE_LENGTH];
    double min_pct;
} CareerDrive;

/* Department allowed for a particular drive */
typedef struct {
    int drive_id;
    int department_id;
} CareerDriveDepartment;

/*
   Student information supplied by partner modules.
   Student 23: department and current status.
   Student 32: verified published results.
*/
typedef struct {
    int student_id;
    int department_id;
    int is_active;
    int results_published;
    double percentage;
    double score;
} CareerStudentInfo;

/* Student's application to a drive */
typedef struct {
    int application_id;
    int drive_id;
    int student_id;
    CareerApplicationStatus status;
} CareerApplication;

/* Interview slot details */
typedef struct {
    int slot_id;
    int drive_id;
    char date_time[CAREER_DATETIME_LENGTH];
    int capacity;
    int booked_count;
    int is_active;
} CareerInterviewSlot;

/* Queue containing interview slot IDs */
typedef struct {
    int slot_ids[CAREER_MAX_SLOTS];
    int front;
    int rear;
    int count;
} CareerInterviewQueue;

/* Connects an application to its booked interview slot */
typedef struct {
    int application_id;
    int slot_id;
} CareerInterviewBooking;

/* Job offer details */
typedef struct {
    int offer_id;
    int application_id;
    CareerOfferStatus status;
} CareerOffer;

/* Main storage for the Placement Drives module */
typedef struct {
    CareerDrive drives[CAREER_MAX_DRIVES];
    int drive_count;

    CareerDriveDepartment departments[CAREER_MAX_DEPARTMENTS];
    int department_count;

    CareerApplication applications[CAREER_MAX_APPLICATIONS];
    int application_count;

    CareerInterviewSlot slots[CAREER_MAX_SLOTS];
    int slot_count;

    CareerInterviewQueue interview_queue;

    CareerInterviewBooking bookings[CAREER_MAX_APPLICATIONS];
    int booking_count;

    CareerOffer offers[CAREER_MAX_OFFERS];
    int offer_count;

    int next_drive_id;
    int next_application_id;
    int next_offer_id;
} CareerStore;

typedef struct {
    CareerStudentInfo student;
    CareerEligibilityStatus eligibility;
    CareerResult result;
} CareerEligibilityEntry;

/* Data structure helpers */
void career_queue_init(CareerInterviewQueue *queue);
int career_queue_valid(const CareerInterviewQueue *queue);
int career_queue_contains(const CareerInterviewQueue *queue, int slot_id);
int career_queue_empty(const CareerInterviewQueue *queue);
int career_queue_full(const CareerInterviewQueue *queue);
int career_queue_peek(const CareerInterviewQueue *queue);
int career_enqueue_slot(CareerInterviewQueue *queue, int slot_id);
int career_dequeue_slot(CareerInterviewQueue *queue);

int career_get_application_index(
    const CareerStore *store,
    int application_id
);

int career_get_slot_index(
    const CareerStore *store,
    int slot_id
);

int career_get_booking_index(
    const CareerStore *store,
    int application_id
);

CareerResult career_rebuild_queue(CareerStore *store);

CareerResult career_compare_eligibility(
    const CareerStore *store,
    int drive_id,
    const CareerStudentInfo students[],
    size_t count,
    CareerEligibilityEntry entries[]
);

size_t career_collect_eligible(
    const CareerEligibilityEntry entries[],
    size_t count,
    CareerStudentInfo approved[]
);

/* Store initialization */
void career_store_init(CareerStore *store);

/* Drive operations */
CareerResult career_register_drive(
    CareerStore *store,
    const CareerDrive *drive,
    const int department_ids[],
    size_t department_count,
    int *new_drive_id
);

CareerResult career_find_drive(
    const CareerStore *store,
    int drive_id,
    CareerDrive *result
);

/* Eligibility and application operations */
CareerResult career_qualify(
    const CareerStore *store,
    int drive_id,
    const CareerStudentInfo *student,
    CareerEligibilityStatus *eligibility
);

CareerResult career_apply(
    CareerStore *store,
    int drive_id,
    const CareerStudentInfo *student,
    const char *today,
    int *new_application_id
);

/* Application progression */
CareerResult career_progress(
    CareerStore *store,
    int application_id,
    CareerApplicationStatus new_status
);

/* Interview operations */
CareerResult career_add_interview_slot(
    CareerStore *store,
    const CareerInterviewSlot *slot
);

CareerResult career_schedule_interview(
    CareerStore *store,
    int application_id
);

CareerResult career_release_slot(
    CareerStore *store,
    int application_id
);

/* Offer operations */
CareerResult career_record_offer(
    CareerStore *store,
    int application_id,
    int *new_offer_id
);

CareerResult career_update_offer_status(
    CareerStore *store,
    int offer_id,
    CareerOfferStatus new_status
);

/* Candidate sorting */
void career_sort_students(
    CareerStudentInfo students[],
    size_t count
);

/* Placement drive validation rules */
CareerResult career_validate_drive_fields(
    const CareerDrive *drive,
    const int department_ids[],
    size_t department_count
);

/* Application status transition rules */
CareerResult career_validate_application_transition(
    CareerApplicationStatus current_status,
    CareerApplicationStatus new_status
);

/* Interview slot validation */
CareerResult career_validate_interview_slot(
    const CareerInterviewSlot *slot
);

/* Offer status transition rules */
CareerResult career_validate_offer_transition(
    CareerOfferStatus current_status,
    CareerOfferStatus new_status
);

/* Reports */
void career_application_report(const CareerStore *store);
void career_offer_report(const CareerStore *store);
void career_placement_report(const CareerStore *store);

/* Main terminal entry point */
void career_show(CareerStore *store);

#endif
