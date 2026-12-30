#ifndef FEES_H
#define FEES_H

#include <mysql.h>

typedef enum {
    FEES_OK = 0,
    FEES_ERR_INVALID = 1,
    FEES_ERR_DUPLICATE = 2,
    FEES_ERR_NOT_FOUND = 3,
    FEES_ERR_EXCESS = 4,
    FEES_ERR_DB = 5
} FeesStatus;

typedef struct LedgerNode {
    int entry_id;
    int assessment_id;
    char ref[64];
    char kind[24];
    long long paise;
    char at_time[32];
    struct LedgerNode *next;
} LedgerNode;

typedef struct {
    int instalment_id;
    int assessment_id;
    char due_on[16];
    long long paise;
} DueItem;

/* Setup & view */
int fees_setup(MYSQL *conn, const char *db_name);
void fees_show(MYSQL *conn, int assessment_id);

/* 6 Required Actions (amounts in integer paise) */
int fees_assess(MYSQL *conn, int registration_id, long long amount_paise);
int fees_split_instalments(MYSQL *conn, int assessment_id, const char dates[][16],
                           const long long amounts[], int count);
int fees_apply_credit(MYSQL *conn, int assessment_id, const char *ref, long long paise);
int fees_post(MYSQL *conn, int assessment_id, const char *receipt_ref, long long paise);
int fees_reverse(MYSQL *conn, const char *orig_ref, const char *rev_ref, const char *reason);
int fees_reconcile(MYSQL *conn, int assessment_id, const char *as_of_date,
                   long long *due_out, long long *paid_out,
                   long long *overdue_out, long long *balance_out);

/* Data structures & 3 reports */
LedgerNode* fees_load_ledger(MYSQL *conn, int assessment_id);
void fees_free_ledger(LedgerNode *head);
void fees_print_sorted_instalments(MYSQL *conn, int assessment_id);
void fees_print_reports(MYSQL *conn);

#endif