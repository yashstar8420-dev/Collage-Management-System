#include "internal.h"
/* Dispatch reports by public module IDs 1 through 21. */
Status report_module(Db *d, int module, int num, Rows *r)
{
    switch (module) {
    case 1: return campus_report(d, num, r);
    case 2: return account_report(d, num, r);
    case 3: return student_report(d, num, r);
    case 4: return faculty_report(d, num, r);
    case 5: return unit_report(d, num, r);
    case 6: return course_report(d, num, r);
    case 7: return admit_report(d, num, r);
    case 8: return reg_report(d, num, r);
    case 9: return attendance_report(d, num, r);
    case 10: return exam_report(d, num, r);
    case 11: return marks_report(d, num, r);
    case 12: return result_report(d, num, r);
    case 13: return fees_report(d, num, r);
    case 14: return award_report(d, num, r);
    case 15: return library_report(d, num, r);
    case 16: return hostel_report(d, num, r);
    case 17: return bus_report(d, num, r);
    case 18: return career_report(d, num, r);
    case 19: return event_report(d, num, r);
    case 20: return ticket_report(d, num, r);
    case 21: return summary_report(d, num, r);
    default: return INVALID;
    }
}
