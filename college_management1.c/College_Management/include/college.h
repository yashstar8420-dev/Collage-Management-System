
#ifndef COLLEGE_BACKEND_H
#define COLLEGE_BACKEND_H

#include "college_types.h"

#include "../reference/s21_campus/campus.h"
#include "../reference/s22_accounts/account.h"
#include "../reference/s23_students/student.h"
#include "../reference/s24_faculty/faculty.h"
#include "../reference/s25_departments/unit.h"
#include "../reference/s26_courses/course.h"
#include "../reference/s27_admissions/admit.h"
#include "../reference/s28_reg/reg.h"
#include "../reference/s29_attendance/attendance.h"
#include "../reference/s30_exams/exam.h"
#include "../reference/s31_marks/marks.h"
#include "../reference/s32_results/result.h"
#include "../reference/s33_fees/fees.h"
#include "../reference/s34_award/award.h"
#include "../reference/s35_library/library.h"
#include "../reference/s36_hostel/hostel.h"
#include "../reference/s37_transport/bus.h"
#include "../reference/s38_career/career.h"
#include "../reference/s39_event/event.h"
#include "../reference/s40_ticket/ticket.h"
#include "../reference/s41_summary/summary.h"

#define TOTAL_MODULES 21
#define REPORTS_PER_MODULE 3
#define FIRST_MODULE 1
#define LAST_MODULE 21

int valid_text(const char *, size_t max);
int valid_date(const char *);
int valid_datetime(const char *);

int active_student(Db *, int);
int active_faculty(Db *, int);
int active_unit(Db *, int);
int confirmed_count(Db *, int);
int id_last(Db *);

Status report_module(Db *, int, int, Rows *);

Status seed_demo(Db *);
Status demo_run(Db *);
Status module_tests(Db *, int);

void terminal_modules(void);
Status terminal_menu(Db *);

#endif
