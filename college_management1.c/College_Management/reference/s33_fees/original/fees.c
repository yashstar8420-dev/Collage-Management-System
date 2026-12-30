#include "fees.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int exec_sql(MYSQL *conn, const char *sql) {
    if (mysql_query(conn, sql) != 0) {
        printf("DB error: %s\n", mysql_error(conn));
        return FEES_ERR_DB;
    }
    return FEES_OK;
}

static long long get_open_balance(MYSQL *conn, int assessment_id) {
    char q[320];
    snprintf(q, sizeof(q),
             "SELECT COALESCE(SUM(CASE "
             "  WHEN kind = 'CHARGE' THEN amount_paise "
             "  WHEN kind IN ('CREDIT', 'PAYMENT', 'REVERSAL') THEN -amount_paise "
             "  ELSE 0 END), 0) "
             "FROM fee_entries WHERE assessment_id = %d", assessment_id);
    if (mysql_query(conn, q) != 0) return 0;

    MYSQL_RES *res = mysql_store_result(conn);
    if (!res) return 0;

    MYSQL_ROW row = mysql_fetch_row(res);
    long long bal = (row && row[0]) ? atoll(row[0]) : 0;
    mysql_free_result(res);
    return bal < 0 ? 0 : bal;
}

int fees_setup(MYSQL *conn, const char *db_name) {
    const char *db = (db_name && db_name[0]) ? db_name : "college_lab";
    char sql_db[256];
    snprintf(sql_db, sizeof(sql_db), "CREATE DATABASE IF NOT EXISTS `%s`", db);
    if (exec_sql(conn, sql_db) != FEES_OK) return FEES_ERR_DB;
    if (mysql_select_db(conn, db) != 0) return FEES_ERR_DB;

    const char *t1 =
        "CREATE TABLE IF NOT EXISTS assessments ("
        "  id INT AUTO_INCREMENT PRIMARY KEY,"
        "  registration_id INT NOT NULL UNIQUE,"
        "  amount_paise BIGINT NOT NULL,"
        "  status VARCHAR(20) NOT NULL DEFAULT 'OPEN',"
        "  created_at DATETIME NOT NULL DEFAULT CURRENT_TIMESTAMP"
        ")";

    const char *t2 =
        "CREATE TABLE IF NOT EXISTS instalments ("
        "  id INT AUTO_INCREMENT PRIMARY KEY,"
        "  assessment_id INT NOT NULL,"
        "  due_on DATE NOT NULL,"
        "  amount_paise BIGINT NOT NULL,"
        "  paid_paise BIGINT NOT NULL DEFAULT 0,"
        "  FOREIGN KEY (assessment_id) REFERENCES assessments(id)"
        ")";

    const char *t3 =
        "CREATE TABLE IF NOT EXISTS fee_entries ("
        "  id INT AUTO_INCREMENT PRIMARY KEY,"
        "  assessment_id INT NOT NULL,"
        "  ref VARCHAR(64) NOT NULL UNIQUE,"
        "  kind VARCHAR(20) NOT NULL,"
        "  amount_paise BIGINT NOT NULL,"
        "  note VARCHAR(200) DEFAULT '',"
        "  at_time DATETIME NOT NULL DEFAULT CURRENT_TIMESTAMP,"
        "  FOREIGN KEY (assessment_id) REFERENCES assessments(id)"
        ")";

    return (exec_sql(conn, t1) == FEES_OK &&
            exec_sql(conn, t2) == FEES_OK &&
            exec_sql(conn, t3) == FEES_OK) ? FEES_OK : FEES_ERR_DB;
}

/* 1. Create a charge once per confirmed registration using its agreed fee */
int fees_assess(MYSQL *conn, int registration_id, long long amount_paise) {
    if (registration_id <= 0 || amount_paise <= 0) return FEES_ERR_INVALID;

    char q[320];
    snprintf(q, sizeof(q),
             "INSERT INTO assessments (registration_id, amount_paise, status) "
             "VALUES (%d, %lld, 'OPEN')", registration_id, amount_paise);
    if (mysql_query(conn, q) != 0) {
        if (mysql_errno(conn) == 1062) {
            printf("Already charged registration %d.\n", registration_id);
            return FEES_ERR_DUPLICATE;
        }
        printf("DB error: %s\n", mysql_error(conn));
        return FEES_ERR_DB;
    }

    int aid = (int)mysql_insert_id(conn);
    snprintf(q, sizeof(q),
             "INSERT INTO fee_entries (assessment_id, ref, kind, amount_paise, note) "
             "VALUES (%d, 'CHG-REG-%d', 'CHARGE', %lld, 'Initial charge')",
             aid, registration_id, amount_paise);
    if (exec_sql(conn, q) != FEES_OK) return FEES_ERR_DB;

    printf("Assessment #%d created (%.2f INR).\n", aid, amount_paise / 100.0);
    return FEES_OK;
}

/* 2. Split a charge into dated instalments; total must equal the charge */
int fees_split_instalments(MYSQL *conn, int assessment_id, const char dates[][16],
                           const long long amounts[], int count) {
    if (assessment_id <= 0 || count <= 0) return FEES_ERR_INVALID;

    long long sum = 0;
    for (int i = 0; i < count; i++) {
        if (amounts[i] <= 0) return FEES_ERR_INVALID;
        sum += amounts[i];
    }

    char q[256];
    snprintf(q, sizeof(q), "SELECT amount_paise FROM assessments WHERE id = %d", assessment_id);
    if (mysql_query(conn, q) != 0) return FEES_ERR_DB;

    MYSQL_RES *res = mysql_store_result(conn);
    MYSQL_ROW row = res ? mysql_fetch_row(res) : NULL;
    if (!row) {
        if (res) mysql_free_result(res);
        printf("Assessment #%d not found.\n", assessment_id);
        return FEES_ERR_NOT_FOUND;
    }

    long long expected = atoll(row[0]);
    mysql_free_result(res);

    if (sum != expected) {
        printf("Split rejected: %.2f != charge %.2f.\n", sum / 100.0, expected / 100.0);
        return FEES_ERR_INVALID;
    }

    for (int i = 0; i < count; i++) {
        snprintf(q, sizeof(q),
                 "INSERT INTO instalments (assessment_id, due_on, amount_paise) "
                 "VALUES (%d, '%s', %lld)", assessment_id, dates[i], amounts[i]);
        if (exec_sql(conn, q) != FEES_OK) return FEES_ERR_DB;
    }

    printf("Saved %d instalments for assessment #%d.\n", count, assessment_id);
    return FEES_OK;
}

static int add_entry(MYSQL *conn, int aid, const char *ref, const char *kind,
                     long long paise, const char *note) {
    if (aid <= 0 || !ref || !ref[0] || paise <= 0) return FEES_ERR_INVALID;

    long long bal = get_open_balance(conn, aid);
    if (paise > bal) {
        printf("Rejected %s (%s): %.2f exceeds balance %.2f.\n",
               kind, ref, paise / 100.0, bal / 100.0);
        return FEES_ERR_EXCESS;
    }

    char q[512];
    snprintf(q, sizeof(q),
             "INSERT INTO fee_entries (assessment_id, ref, kind, amount_paise, note) "
             "VALUES (%d, '%s', '%s', %lld, '%s')",
             aid, ref, kind, paise, note ? note : "");
    if (mysql_query(conn, q) != 0) {
        if (mysql_errno(conn) == 1062) {
            printf("Duplicate reference '%s' rejected.\n", ref);
            return FEES_ERR_DUPLICATE;
        }
        printf("DB error: %s\n", mysql_error(conn));
        return FEES_ERR_DB;
    }

    printf("Saved %s [%s] for %.2f INR. Balance: %.2f INR.\n",
           kind, ref, paise / 100.0, get_open_balance(conn, aid) / 100.0);
    return FEES_OK;
}

/* 3. Apply approved scholarship credit once */
int fees_apply_credit(MYSQL *conn, int assessment_id, const char *ref, long long paise) {
    return add_entry(conn, assessment_id, ref, "CREDIT", paise, "Scholarship credit");
}

/* 4. Record payment with unique receipt; block excess */
int fees_post(MYSQL *conn, int assessment_id, const char *receipt_ref, long long paise) {
    return add_entry(conn, assessment_id, receipt_ref, "PAYMENT", paise, "Receipt payment");
}

/* 5. Record reversal by reference while keeping original entry */
int fees_reverse(MYSQL *conn, const char *orig_ref, const char *rev_ref, const char *reason) {
    if (!orig_ref || !orig_ref[0] || !rev_ref || !rev_ref[0]) return FEES_ERR_INVALID;

    char q[320];
    snprintf(q, sizeof(q),
             "SELECT assessment_id, amount_paise FROM fee_entries WHERE ref = '%s'", orig_ref);
    if (mysql_query(conn, q) != 0) return FEES_ERR_DB;

    MYSQL_RES *res = mysql_store_result(conn);
    MYSQL_ROW row = res ? mysql_fetch_row(res) : NULL;
    if (!row) {
        if (res) mysql_free_result(res);
        printf("Reference '%s' not found.\n", orig_ref);
        return FEES_ERR_NOT_FOUND;
    }

    int aid = atoi(row[0]);
    long long amt = atoll(row[1]);
    mysql_free_result(res);

    char note[220];
    snprintf(note, sizeof(note), "Reversal of %s: %s", orig_ref, reason ? reason : "Adjustment");
    return add_entry(conn, aid, rev_ref, "REVERSAL", amt, note);
}

/* 6. Reconcile due, paid/credited, overdue, and balance as of a date */
int fees_reconcile(MYSQL *conn, int assessment_id, const char *as_of_date,
                   long long *due_out, long long *paid_out,
                   long long *overdue_out, long long *balance_out) {
    if (assessment_id <= 0 || !as_of_date || !as_of_date[0]) return FEES_ERR_INVALID;

    char q[512];
    snprintf(q, sizeof(q),
             "SELECT "
             "COALESCE(SUM(CASE WHEN kind = 'CHARGE' THEN amount_paise ELSE 0 END), 0), "
             "COALESCE(SUM(CASE WHEN kind IN ('CREDIT', 'PAYMENT') THEN amount_paise ELSE 0 END), 0), "
             "COALESCE(SUM(CASE WHEN kind = 'REVERSAL' THEN amount_paise ELSE 0 END), 0) "
             "FROM fee_entries WHERE assessment_id = %d AND DATE(at_time) <= '%s'",
             assessment_id, as_of_date);
    if (mysql_query(conn, q) != 0) return FEES_ERR_DB;

    MYSQL_RES *res = mysql_store_result(conn);
    MYSQL_ROW row = res ? mysql_fetch_row(res) : NULL;
    long long due = row && row[0] ? atoll(row[0]) : 0;
    long long paid_cred = row && row[1] ? atoll(row[1]) : 0;
    long long rev = row && row[2] ? atoll(row[2]) : 0;
    if (res) mysql_free_result(res);

    snprintf(q, sizeof(q),
             "SELECT COALESCE(SUM(amount_paise - paid_paise), 0) FROM instalments "
             "WHERE assessment_id = %d AND due_on <= '%s' AND amount_paise > paid_paise",
             assessment_id, as_of_date);
    long long overdue = 0;
    if (mysql_query(conn, q) == 0) {
        res = mysql_store_result(conn);
        row = res ? mysql_fetch_row(res) : NULL;
        if (row && row[0]) overdue = atoll(row[0]);
        if (res) mysql_free_result(res);
    }

    long long bal = due - paid_cred - rev;
    if (bal < 0) bal = 0;

    if (due_out) *due_out = due;
    if (paid_out) *paid_out = paid_cred;
    if (overdue_out) *overdue_out = overdue;
    if (balance_out) *balance_out = bal;
    return FEES_OK;
}

/* Linked list for ledger entries */
LedgerNode* fees_load_ledger(MYSQL *conn, int assessment_id) {
    char q[256];
    snprintf(q, sizeof(q),
             "SELECT id, assessment_id, ref, kind, amount_paise, DATE_FORMAT(at_time, '%%Y-%%m-%%d %%H:%%i') "
             "FROM fee_entries WHERE assessment_id = %d ORDER BY id ASC", assessment_id);
    if (mysql_query(conn, q) != 0) return NULL;

    MYSQL_RES *res = mysql_store_result(conn);
    if (!res) return NULL;

    LedgerNode *head = NULL, *tail = NULL;
    MYSQL_ROW row;
    while ((row = mysql_fetch_row(res)) != NULL) {
        LedgerNode *n = (LedgerNode *)malloc(sizeof(LedgerNode));
        if (!n) break;
        n->entry_id = row[0] ? atoi(row[0]) : 0;
        n->assessment_id = row[1] ? atoi(row[1]) : 0;
        snprintf(n->ref, sizeof(n->ref), "%s", row[2] ? row[2] : "");
        snprintf(n->kind, sizeof(n->kind), "%s", row[3] ? row[3] : "");
        n->paise = row[4] ? atoll(row[4]) : 0;
        snprintf(n->at_time, sizeof(n->at_time), "%s", row[5] ? row[5] : "");
        n->next = NULL;
        if (!head) head = tail = n;
        else { tail->next = n; tail = n; }
    }
    mysql_free_result(res);
    return head;
}

void fees_free_ledger(LedgerNode *head) {
    while (head) {
        LedgerNode *next = head->next;
        free(head);
        head = next;
    }
}

/* Array of unpaid instalments sorted by due date */
void fees_print_sorted_instalments(MYSQL *conn, int assessment_id) {
    char q[256];
    snprintf(q, sizeof(q),
             "SELECT id, due_on, (amount_paise - paid_paise) FROM instalments "
             "WHERE assessment_id = %d AND amount_paise > paid_paise", assessment_id);
    if (mysql_query(conn, q) != 0) return;

    MYSQL_RES *res = mysql_store_result(conn);
    if (!res) return;

    int cap = 16, n = 0;
    DueItem *arr = (DueItem *)malloc((size_t)cap * sizeof(DueItem));
    MYSQL_ROW row;
    while ((row = mysql_fetch_row(res)) != NULL) {
        if (n >= cap) {
            cap *= 2;
            arr = (DueItem *)realloc(arr, (size_t)cap * sizeof(DueItem));
        }
        arr[n].instalment_id = row[0] ? atoi(row[0]) : 0;
        arr[n].assessment_id = assessment_id;
        snprintf(arr[n].due_on, sizeof(arr[n].due_on), "%s", row[1] ? row[1] : "");
        arr[n].paise = row[2] ? atoll(row[2]) : 0;
        n++;
    }
    mysql_free_result(res);

    for (int i = 0; i < n; i++) {
        for (int j = 0; j + 1 < n - i; j++) {
            if (strcmp(arr[j].due_on, arr[j + 1].due_on) > 0) {
                DueItem tmp = arr[j];
                arr[j] = arr[j + 1];
                arr[j + 1] = tmp;
            }
        }
    }

    printf("--- Unpaid Instalments Sorted by Due Date (Assessment #%d) ---\n", assessment_id);
    for (int i = 0; i < n; i++) {
        printf("  #%d | Due: %s | Remaining: %.2f INR\n",
               arr[i].instalment_id, arr[i].due_on, arr[i].paise / 100.0);
    }
    free(arr);
}

/* 3 Required Reports: collections by day, open assessments/arrears, scholarship credit totals */
void fees_print_reports(MYSQL *conn) {
    printf("\n[Report 1: Collections by Day]\n");
    if (mysql_query(conn,
        "SELECT DATE(at_time), COALESCE(SUM(amount_paise), 0) "
        "FROM fee_entries WHERE kind = 'PAYMENT' GROUP BY DATE(at_time) ORDER BY DATE(at_time)") == 0) {
        MYSQL_RES *res = mysql_store_result(conn);
        MYSQL_ROW row;
        while (res && (row = mysql_fetch_row(res))) {
            printf("  %s : %.2f INR\n", row[0], atoll(row[1]) / 100.0);
        }
        if (res) mysql_free_result(res);
    }

    printf("\n[Report 2: Open Assessments / Arrears]\n");
    if (mysql_query(conn,
        "SELECT id, registration_id, amount_paise, status FROM assessments ORDER BY id") == 0) {
        MYSQL_RES *res = mysql_store_result(conn);
        MYSQL_ROW row;
        while (res && (row = mysql_fetch_row(res))) {
            printf("  Assessment #%s (Reg #%s) : %.2f INR [%s]\n",
                   row[0], row[1], atoll(row[2]) / 100.0, row[3]);
        }
        if (res) mysql_free_result(res);
    }

    printf("\n[Report 3: Scholarship Credit Totals]\n");
    if (mysql_query(conn,
        "SELECT COALESCE(SUM(amount_paise), 0), COUNT(*) FROM fee_entries WHERE kind = 'CREDIT'") == 0) {
        MYSQL_RES *res = mysql_store_result(conn);
        MYSQL_ROW row = res ? mysql_fetch_row(res) : NULL;
        if (row) {
            printf("  Count: %s | Total: %.2f INR\n", row[1], atoll(row[0]) / 100.0);
        }
        if (res) mysql_free_result(res);
    }
}

void fees_show(MYSQL *conn, int assessment_id) {
    LedgerNode *head = fees_load_ledger(conn, assessment_id);
    printf("--- Ledger for Assessment #%d ---\n", assessment_id);
    for (LedgerNode *cur = head; cur; cur = cur->next) {
        printf("  #%d | %s | %s | %.2f INR | %s\n",
               cur->entry_id, cur->ref, cur->kind, cur->paise / 100.0, cur->at_time);
    }
    fees_free_ledger(head);
    fees_print_sorted_instalments(conn, assessment_id);
}