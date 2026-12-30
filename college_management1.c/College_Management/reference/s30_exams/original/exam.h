#ifndef EXAM_H
#define EXAM_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <stddef.h>

#define MAX_ROOMS 20
#define MAX_SLOTS 48
#define MAX_CANDIDATES 500
#define MAX_EXAMS 200
#define MAX_CONFLICTS 500
#define MAX_VERSIONS 100
#define EXAM_DATE_SIZE 11
#define EXAM_DATETIME_SIZE 20
#define EXAM_ROOM_SIZE 30
#define EXAM_STATUS_SIZE 20
#define EXAM_NAME_SIZE 100
#define EXAM_MESSAGE_SIZE 256
#define EXAM_DEFAULT_THRESHOLD 75.0
#define EXAM_SLOT_MINUTES 30
#define EXAM_MINUTES_PER_DAY 1440

typedef enum
{
    EXAM_ERROR = -1,
    EXAM_OK = 0,
    EXAM_INVALID,
    EXAM_NOT_FOUND,
    EXAM_DUPLICATE,
    EXAM_CONFLICT,
    EXAM_FULL,
    EXAM_EMPTY,
    EXAM_DB_ERROR,
    EXAM_REVIEW_REQUIRED,
    EXAM_INVALID_STATE
} ExamResult;

typedef enum
{
    EXAM_DRAFT,
    EXAM_SCHEDULED,
    EXAM_PUBLISHED,
    EXAM_RESCHEDULED,
    EXAM_CANCELLED
} ExamState;

typedef enum
{
    ELIGIBILITY_REVIEW = -1,
    ELIGIBILITY_DENIED = 0,
    ELIGIBILITY_APPROVED = 1
} EligibilityState;

typedef enum
{
    CONFLICT_ROOM,
    CONFLICT_FACULTY,
    CONFLICT_STUDENT,
    CONFLICT_UNAVAILABLE
} ConflictType;

typedef struct
{
    int id;
    int offering_id;
    char starts_at[EXAM_DATETIME_SIZE];
    int duration_min;
    int max_marks;
    double threshold;
    char status[EXAM_STATUS_SIZE];
} Exam;

typedef struct
{
    int id;
    int exam_id;
    char room[EXAM_ROOM_SIZE];
    int capacity;
    int faculty_id;
} ExamRoom;

typedef struct
{
    int id;
    int exam_id;
    int student_id;
    int seat;
    char status[EXAM_STATUS_SIZE];
    int room_id;
    char roll_no[30];
    char student_name[EXAM_NAME_SIZE];
} Candidate;

typedef struct
{
    int student_id;
    int offering_id;
    int present;
    int total;
    double percentage;
    EligibilityState decision;
} AttendanceRecord;

typedef struct
{
    int faculty_id;
    char name[EXAM_NAME_SIZE];
    char date[EXAM_DATE_SIZE];
    int available;
} FacultyAvailability;

typedef struct
{
    int slots[MAX_ROOMS][MAX_SLOTS];
    int room_ids[MAX_ROOMS];
    char date[EXAM_DATE_SIZE];
    int room_count;
} RoomSchedule;

typedef struct
{
    int students[MAX_CANDIDATES];
    int front;
    int rear;
    int count;
} CandidateQueue;

typedef struct
{
    ConflictType type;
    int exam_id;
    int conflicting_exam_id;
    int room_id;
    int faculty_id;
    int student_id;
    char message[EXAM_MESSAGE_SIZE];
} ExamConflict;

typedef struct
{
    ExamConflict items[MAX_CONFLICTS];
    int count;
} ConflictList;

typedef struct
{
    int id;
    int exam_id;
    int version_no;
    char published_at[EXAM_DATETIME_SIZE];
    char starts_at[EXAM_DATETIME_SIZE];
    int duration_min;
    int max_marks;
    int candidate_count;
} RosterVersion;

typedef struct
{
    int exam_id;
    int eligible;
    int not_eligible;
    int review;
    int total;
} EligibilityReport;

typedef struct
{
    int exam_id;
    int total_capacity;
    int eligible_candidates;
    int assigned;
    int unassigned;
    int shortfall;
} SeatReport;

typedef struct
{
    int exam_id;
    int faculty_id;
    int overlap_count;
    int unavailable_count;
    int total_conflicts;
} InvigilatorReport;

typedef struct
{
    int candidate_id;
    int exam_id;
    int student_id;
    int max_marks;
    int version_no;
} PublishedCandidate;

typedef struct
{
    Exam exams[MAX_EXAMS];
    ExamRoom rooms[MAX_ROOMS];
    Candidate candidates[MAX_CANDIDATES];
    int exam_count;
    int room_count;
    int candidate_count;
    RoomSchedule schedule;
    CandidateQueue queue;
    ConflictList conflicts;
} ExamContext;

typedef struct ExamDatabase ExamDatabase;

int exam_qualify(int present, int total, double threshold);
int exam_overlap(int start1, int end1, int start2, int end2);
int exam_validate_date(const char *date);
int exam_validate_datetime(const char *datetime);
int exam_validate_duration(int duration);
int exam_validate_marks(int marks);
int exam_validate_threshold(double threshold);
int exam_validate_capacity(int capacity);
int exam_validate_exam(const Exam *exam);
int exam_validate_room(const ExamRoom *room);
int exam_validate_candidate(const Candidate *candidate);

void exam_context_init(ExamContext *context);
void exam_rooms_init(RoomSchedule *schedule);
void exam_queue_init(CandidateQueue *q);
int exam_enqueue(CandidateQueue *q, int student_id);
int exam_dequeue(CandidateQueue *q);
int exam_queue_peek(const CandidateQueue *q);
int exam_queue_empty(const CandidateQueue *q);
int exam_queue_full(const CandidateQueue *q);
void exam_queue_clear(CandidateQueue *q);
void exam_sort_candidates(Candidate *items, int count);
void exam_conflicts_clear(ConflictList *list);

int exam_create(ExamContext *context, const Exam *exam);
int exam_schedule(ExamContext *context, int exam_id, ConflictList *list);
int exam_allocate_room(ExamContext *context, const ExamRoom *room);
int exam_check_room_conflict(const ExamContext *context, const ExamRoom *room);
int exam_check_faculty_conflict(const ExamContext *context, const ExamRoom *room);
int exam_check_student_conflict(const ExamContext *context, int exam_id, int student_id);

int exam_update_eligibility(Candidate *candidate, const AttendanceRecord *attendance, double threshold);
int exam_assign(ExamContext *context, int exam_id, int student_id);
int exam_allocate_seats(ExamContext *context, int exam_id);
int exam_publish(ExamDatabase *db, ExamContext *context, int exam_id);
int exam_reschedule(ExamDatabase *db, ExamContext *context, int exam_id, const char *starts_at, int duration);

ExamDatabase *exam_db_open(void *connection);
void exam_db_close(ExamDatabase *db);
int exam_db_load(ExamDatabase *db, ExamContext *context);
int exam_db_save_exam(ExamDatabase *db, Exam *exam);
int exam_db_save_room(ExamDatabase *db, ExamRoom *room);
int exam_db_save_candidate(ExamDatabase *db, Candidate *candidate);
int exam_db_get_attendance(ExamDatabase *db, int student_id, int offering_id, AttendanceRecord *record);
int exam_db_faculty_available(ExamDatabase *db, int faculty_id, const char *date);
int exam_db_save_roster(ExamDatabase *db, const RosterVersion *version);
int exam_db_begin(ExamDatabase *db);
int exam_db_commit(ExamDatabase *db);
int exam_db_rollback(ExamDatabase *db);

int exam_report_eligibility(const ExamContext *context, int exam_id, EligibilityReport *report);
int exam_report_seats(const ExamContext *context, int exam_id, SeatReport *report);
int exam_report_invigilators(const ExamContext *context, int exam_id, InvigilatorReport *report);

void exam_show(void);
void exam_show_calendar(void);
void exam_show_rooms(void);
void exam_show_eligibility(void);
void exam_show_reports(void);
int exam_read_form(Exam *exam);
int exam_preview_form(const Exam *exam);

int exam_run_tests(void);
int exam_db_next_version(ExamDatabase *db,
                         int exam_id);

 void exam_print_eligibility_report(
    const EligibilityReport *report);

void exam_print_seat_report(
    const SeatReport *report);

void exam_print_invigilator_report(
    const InvigilatorReport *report);        
    
    int exam_report_faculty_availability(
    ExamDatabase *db,
    const ExamContext *context,
    int exam_id,
    InvigilatorReport *report);

    int exam_input_text(const char *prompt,
                    char *buffer,
                    int size);

int exam_input_int(const char *prompt,
                   int minimum,
                   int maximum,
                   int *value);

int exam_input_double(const char *prompt,
                      double minimum,
                      double maximum,
                      double *value);

int exam_input_confirm(const char *prompt);

int exam_read_room_form(ExamRoom *room);

int exam_read_candidate_form(Candidate *candidate);

int exam_read_reschedule_form(
    int *exam_id,
    char *starts_at,
    int *duration);
    int exam_build_room_schedule(
    ExamContext *context,
    const char *date);

void exam_print_room_schedule(
    const RoomSchedule *schedule);
#endif
