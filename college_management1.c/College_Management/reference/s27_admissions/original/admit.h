
#ifndef ADMIT_H
#define ADMIT_H
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <mysql.h>
extern MYSQL *conn;
int connectDB(void);
void closeDB(void);
void admit_apply(void);
void admit_display(void);
void admit_add_document(void);
void admit_update_documents(void);
void admit_check_documents(void);
int admit_is_documents_complete(int application_id);
int admit_is_eligible(int application_id);
void admit_assign_reviewer(void);
void admit_record_decision(void);
void admit_display_decisions(void);
void admit_issue_offer(void);
void admit_update_offer(void);
void admit_add_waitlist(void);
void admit_display_waitlist(void);
void admit_convert(void);
void admit_reports(void);
void admit_test(void);
void admit_show(void);
void admit_add_waitlist(void);
void admit_display_waitlist(void);
#endif

