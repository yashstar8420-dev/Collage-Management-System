CC ?= gcc
CFLAGS ?= -O2 -g -std=c11 -Wall -Wextra
CPPFLAGS += -Iinclude -Isrc -Itests
MYSQL_CONFIG ?= mysql_config
MYSQL_CFLAGS ?= $(shell $(MYSQL_CONFIG) --cflags 2>/dev/null)
MYSQL_LIBS ?= $(shell $(MYSQL_CONFIG) --libs 2>/dev/null)
SQLITE_LIBS ?= -lsqlite3
# Explicit production manifest: no standalone mains, GUI or duplicate staged source.
SOURCES = src/main.c \
 src/common.c \
 src/db.c \
 src/sqlite_dynamic.c \
 src/terminal.c \
 src/reports.c \
 reference/s21_campus/campus_core.c \
 reference/s21_campus/campus_flow.c \
 reference/s21_campus/campus_reports.c \
 reference/s21_campus/campus_test.c \
 reference/s22_accounts/account_core.c \
 reference/s22_accounts/account_flow.c \
 reference/s22_accounts/account_reports.c \
 reference/s22_accounts/account_seed.c \
 reference/s22_accounts/account_test.c \
 reference/s23_students/student_core.c \
 reference/s23_students/student_flow.c \
 reference/s23_students/student_reports.c \
 reference/s23_students/student_test.c \
 reference/s24_faculty/faculty_core.c \
 reference/s24_faculty/faculty_flow.c \
 reference/s24_faculty/faculty_reports.c \
 reference/s24_faculty/faculty_test.c \
 reference/s25_departments/unit_core.c \
 reference/s25_departments/unit_reports.c \
 reference/s25_departments/unit_test.c \
 reference/s26_courses/course_core.c \
 reference/s26_courses/course_flow.c \
 reference/s26_courses/course_reports.c \
 reference/s26_courses/course_test.c \
 reference/s27_admissions/admit_core.c \
 reference/s27_admissions/admit_reports.c \
 reference/s27_admissions/admit_test.c \
 reference/s28_reg/reg_core.c \
 reference/s28_reg/reg_flow.c \
 reference/s28_reg/reg_reports.c \
 reference/s28_reg/reg_test.c \
 reference/s29_attendance/attendance_core.c \
 reference/s29_attendance/attendance_reports.c \
 reference/s29_attendance/attendance_test.c \
 reference/s30_exams/exam_core.c \
 reference/s30_exams/exam_reports.c \
 reference/s30_exams/exam_test.c \
 reference/s31_marks/marks_core.c \
 reference/s31_marks/marks_reports.c \
 reference/s31_marks/marks_test.c \
 reference/s32_results/result_core.c \
 reference/s32_results/result_reports.c \
 reference/s32_results/result_test.c \
 reference/s33_fees/fees_core.c \
 reference/s33_fees/fees_flow.c \
 reference/s33_fees/fees_reports.c \
 reference/s33_fees/fees_test.c \
 reference/s34_award/award_core.c \
 reference/s34_award/award_reports.c \
 reference/s34_award/award_test.c \
 reference/s35_library/library_core.c \
 reference/s35_library/library_reports.c \
 reference/s35_library/library_test.c \
 reference/s36_hostel/hostel_core.c \
 reference/s36_hostel/hostel_reports.c \
 reference/s36_hostel/hostel_test.c \
 reference/s37_transport/bus_core.c \
 reference/s37_transport/bus_reports.c \
 reference/s37_transport/bus_test.c \
 reference/s38_career/career_core.c \
 reference/s38_career/career_legacy_adapter.c \
 reference/s38_career/career_reports.c \
 reference/s38_career/career_test.c \
 reference/s39_event/event_core.c \
 reference/s39_event/event_flow.c \
 reference/s39_event/event_reports.c \
 reference/s39_event/event_test.c \
 reference/s40_ticket/ticket_core.c \
 reference/s40_ticket/ticket_flow.c \
 reference/s40_ticket/ticket_reports.c \
 reference/s40_ticket/ticket_test.c \
 reference/s41_summary/summary_core.c \
 reference/s41_summary/summary_reports.c \
 reference/s41_summary/summary_test.c \
 reference/s23_students/original/student_data.c \
 reference/s24_faculty/original/faculty_data.c \
 reference/s24_faculty/original/faculty_rules.c \
 reference/s26_courses/original/course_rules.c \
 reference/s30_exams/original/exam_rules.c \
 reference/s38_career/original/career_rules.c \
 tests/journey.c \
 tests/module_runner.c
HEADERS = $(wildcard include/*.h src/*.h tests/*.h reference/s*/*.h reference/s*/original/*.h)
.PHONY: all mysql sqlite local test test-local clean
all: mysql
mysql: build/college_mysql
sqlite: build/college_sqlite
local: build/college_local
build:
	mkdir -p build
build/college_mysql: $(SOURCES) $(HEADERS) | build
	$(CC) $(CPPFLAGS) $(CFLAGS) -DCMS_MYSQL $(MYSQL_CFLAGS) $(SOURCES) -o $@ $(MYSQL_LIBS) -lm
build/college_sqlite: $(SOURCES) $(HEADERS) | build
	$(CC) $(CPPFLAGS) $(CFLAGS) $(SOURCES) -o $@ $(SQLITE_LIBS) -lm
build/college_local: $(SOURCES) $(HEADERS) | build
	$(CC) $(CPPFLAGS) $(CFLAGS) -DCMS_DYNAMIC_SQLITE $(SOURCES) -o $@ -ldl -lm
test-local: local
	CMS_TEST_EXE=build/college_local sh tests/run.sh
test: sqlite
	sh tests/run.sh
clean:
	rm -rf build
