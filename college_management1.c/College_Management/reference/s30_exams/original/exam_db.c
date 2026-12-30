#include "exam.h"
#include <mysql.h>
#include <limits.h>
#include <stdbool.h>

struct ExamDatabase
{
    MYSQL *connection;
    int owns_connection;
    int transaction_active;
};

static int exam_db_valid(const ExamDatabase *db)
{
    return db != NULL && db->connection != NULL;
}

static int exam_db_error(ExamDatabase *db,
                         const char *operation)
{
    if (exam_db_valid(db))
    {
        fprintf(stderr, "%s: %s\n",
                operation,
                mysql_error(db->connection));
    }

    return EXAM_DB_ERROR;
}

ExamDatabase *exam_db_open(void *connection)
{
    ExamDatabase *db;
    const char *password;

    db = calloc(1, sizeof(*db));

    if (db == NULL)
        return NULL;

    if (connection != NULL)
    {
        db->connection = (MYSQL *)connection;
        db->owns_connection = 0;

        return db;
    }

    password = getenv("EXAM_DB_PASSWORD");

    if (password == NULL || password[0] == '\0')
    {
        fprintf(stderr, "EXAM_DB_PASSWORD is not set.\n");

        free(db);
        return NULL;
    }

    db->connection = mysql_init(NULL);

    if (db->connection == NULL)
    {
        fprintf(stderr, "MySQL initialization failed.\n");

        free(db);
        return NULL;
    }

    db->owns_connection = 1;

    if (mysql_options(db->connection,
                      MYSQL_SET_CHARSET_NAME,
                      "utf8mb4") != 0)
    {
        exam_db_error(db, "Charset configuration failed");

        mysql_close(db->connection);
        free(db);

        return NULL;
    }

    if (mysql_real_connect(
            db->connection,
            "127.0.0.1",
            "exam_app",
            password,
            "exam_dev_db",
            3306,
            NULL,
            0) == NULL)
    {
        exam_db_error(db, "Connection failed");

        mysql_close(db->connection);
        free(db);

        return NULL;
    }

    printf("Examination database connected successfully!\n");

    return db;
}

void exam_db_close(ExamDatabase *db)
{
    if (db == NULL)
        return;

    if (db->connection != NULL)
    {
        if (db->transaction_active)
            mysql_rollback(db->connection);

        if (db->owns_connection)
            mysql_close(db->connection);
    }

    free(db);
}

int exam_db_begin(ExamDatabase *db)
{
    if (!exam_db_valid(db))
        return EXAM_INVALID;

    if (db->transaction_active)
        return EXAM_INVALID_STATE;

    if (mysql_query(db->connection,
                    "START TRANSACTION") != 0)
    {
        return exam_db_error(
            db, "Transaction start failed");
    }

    db->transaction_active = 1;

    return EXAM_OK;
}

int exam_db_commit(ExamDatabase *db)
{
    if (!exam_db_valid(db))
        return EXAM_INVALID;

    if (!db->transaction_active)
        return EXAM_INVALID_STATE;

    if (mysql_commit(db->connection) != 0)
    {
        return exam_db_error(
            db, "Transaction commit failed");
    }

    db->transaction_active = 0;

    return EXAM_OK;
}

int exam_db_rollback(ExamDatabase *db)
{
    if (!exam_db_valid(db))
        return EXAM_INVALID;

    if (!db->transaction_active)
        return EXAM_INVALID_STATE;

    if (mysql_rollback(db->connection) != 0)
    {
        return exam_db_error(
            db, "Transaction rollback failed");
    }

    db->transaction_active = 0;

    return EXAM_OK;
}

static MYSQL_STMT *db_prepare(ExamDatabase *db,
                              const char *sql)
{
    MYSQL_STMT *stmt;

    if (!exam_db_valid(db) || sql == NULL)
        return NULL;

    stmt = mysql_stmt_init(db->connection);

    if (stmt == NULL)
    {
        exam_db_error(db, "Statement initialization failed");
        return NULL;
    }

    if (mysql_stmt_prepare(
            stmt, sql, (unsigned long)strlen(sql)) != 0)
    {
        fprintf(stderr, "Prepare failed: %s\n",
                mysql_stmt_error(stmt));

        mysql_stmt_close(stmt);

        return NULL;
    }

    return stmt;
}

static int db_statement_error(MYSQL_STMT *stmt)
{
    unsigned int error;

    error = mysql_stmt_errno(stmt);

    fprintf(stderr, "Statement failed: %s\n",
            mysql_stmt_error(stmt));

    if (error == 1062)
        return EXAM_DUPLICATE;

    return EXAM_DB_ERROR;
}

static void db_bind_int(MYSQL_BIND *bind,
                        int *value)
{
    memset(bind, 0, sizeof(*bind));

    bind->buffer_type = MYSQL_TYPE_LONG;
    bind->buffer = value;
    bind->buffer_length = sizeof(*value);
}

static void db_bind_double(MYSQL_BIND *bind,
                           double *value)
{
    memset(bind, 0, sizeof(*bind));

    bind->buffer_type = MYSQL_TYPE_DOUBLE;
    bind->buffer = value;
    bind->buffer_length = sizeof(*value);
}

static void db_bind_string(MYSQL_BIND *bind,
                           char *value)
{
    memset(bind, 0, sizeof(*bind));

    bind->buffer_type = MYSQL_TYPE_STRING;
    bind->buffer = value;
    bind->buffer_length = (unsigned long)strlen(value);
}

static void db_bind_nullable_int(MYSQL_BIND *bind,
                                 int *value)
{
    if (*value == 0)
    {
        memset(bind, 0, sizeof(*bind));

        bind->buffer_type = MYSQL_TYPE_NULL;

        return;
    }

    db_bind_int(bind, value);
}

static int db_execute_write(ExamDatabase *db,
                            const char *sql,
                            MYSQL_BIND *params,
                            unsigned long count,
                            int *generated_id)
{
    MYSQL_STMT *stmt;
    unsigned long long id;
    int result;

    stmt = db_prepare(db, sql);

    if (stmt == NULL)
        return EXAM_DB_ERROR;

    if (mysql_stmt_param_count(stmt) != count)
    {
        mysql_stmt_close(stmt);

        return EXAM_INVALID;
    }

    if (count > 0)
    {
        if (mysql_stmt_bind_param(stmt, params) != 0)
        {
            result = db_statement_error(stmt);

            mysql_stmt_close(stmt);

            return result;
        }
    }

    if (mysql_stmt_execute(stmt) != 0)
    {
        result = db_statement_error(stmt);

        mysql_stmt_close(stmt);

        return result;
    }

    if (generated_id != NULL)
    {
        id = mysql_stmt_insert_id(stmt);

        if (id == 0 || id > INT_MAX)
        {
            mysql_stmt_close(stmt);

            return EXAM_DB_ERROR;
        }

        *generated_id = (int)id;
    }

    mysql_stmt_close(stmt);

    return EXAM_OK;
}

int exam_db_save_exam(ExamDatabase *db, Exam *exam)
{
    MYSQL_BIND params[7];

    const char *insert_sql =
        "INSERT INTO exams "
        "(offering_id, starts_at, duration_min, "
        "max_marks, threshold, status) "
        "VALUES (?, ?, ?, ?, ?, ?)";

    const char *update_sql =
        "UPDATE exams SET offering_id=?, starts_at=?, "
        "duration_min=?, max_marks=?, threshold=?, "
        "status=? WHERE id=?";

    if (!exam_db_valid(db) ||
        !exam_validate_exam(exam))
        return EXAM_INVALID;

    db_bind_int(&params[0], &exam->offering_id);

    db_bind_string(&params[1], exam->starts_at);

    db_bind_int(&params[2], &exam->duration_min);

    db_bind_int(&params[3], &exam->max_marks);

    db_bind_double(&params[4], &exam->threshold);

    db_bind_string(&params[5], exam->status);

    if (exam->id == 0)
    {
        return db_execute_write(
            db, insert_sql, params, 6, &exam->id);
    }

    db_bind_int(&params[6], &exam->id);

    return db_execute_write(
        db, update_sql, params, 7, NULL);
}

int exam_db_save_room(ExamDatabase *db, ExamRoom *room)
{
    MYSQL_BIND params[5];

    const char *insert_sql =
        "INSERT INTO exam_rooms "
        "(exam_id, room, capacity, faculty_id) "
        "VALUES (?, ?, ?, ?)";

    const char *update_sql =
        "UPDATE exam_rooms SET exam_id=?, room=?, "
        "capacity=?, faculty_id=? WHERE id=?";

    if (!exam_db_valid(db) ||
        !exam_validate_room(room))
        return EXAM_INVALID;

    db_bind_int(&params[0], &room->exam_id);

    db_bind_string(&params[1], room->room);

    db_bind_int(&params[2], &room->capacity);

    db_bind_int(&params[3], &room->faculty_id);

    if (room->id == 0)
    {
        return db_execute_write(
            db, insert_sql, params, 4, &room->id);
    }

    db_bind_int(&params[4], &room->id);

    return db_execute_write(
        db, update_sql, params, 5, NULL);
}

int exam_db_save_candidate(ExamDatabase *db,
                           Candidate *candidate)
{
    MYSQL_BIND params[8];

    const char *insert_sql =
        "INSERT INTO candidates "
        "(exam_id, student_id, room_id, seat, "
        "roll_no, student_name, status) "
        "VALUES (?, ?, ?, ?, ?, ?, ?)";

    const char *update_sql =
        "UPDATE candidates SET exam_id=?, "
        "student_id=?, room_id=?, seat=?, "
        "roll_no=?, student_name=?, status=? "
        "WHERE id=?";

    if (!exam_db_valid(db) ||
        !exam_validate_candidate(candidate))
        return EXAM_INVALID;

    if (memchr(candidate->student_name, '\0',
               sizeof(candidate->student_name)) == NULL)
        return EXAM_INVALID;

    db_bind_int(&params[0], &candidate->exam_id);

    db_bind_int(&params[1], &candidate->student_id);

    db_bind_nullable_int(
        &params[2], &candidate->room_id);

    db_bind_nullable_int(
        &params[3], &candidate->seat);

    db_bind_string(&params[4], candidate->roll_no);

    db_bind_string(&params[5], candidate->student_name);

    db_bind_string(&params[6], candidate->status);

    if (candidate->id == 0)
    {
        return db_execute_write(
            db, insert_sql, params, 7, &candidate->id);
    }

    db_bind_int(&params[7], &candidate->id);

    return db_execute_write(
        db, update_sql, params, 8, NULL);
}

int exam_db_get_attendance(ExamDatabase *db,
                            int student_id,
                            int offering_id,
                            AttendanceRecord *record)
{
    MYSQL_STMT *stmt;
    MYSQL_BIND params[2];
    MYSQL_BIND output[2];

    int present = 0;
    int total = 0;
    int result;

    const char *sql =
        "SELECT present, total "
        "FROM exam_dev_attendance "
        "WHERE student_id=? AND offering_id=?";

    if (!exam_db_valid(db) || record == NULL ||
        student_id <= 0 || offering_id <= 0)
        return EXAM_INVALID;

    memset(record, 0, sizeof(*record));

    record->student_id = student_id;
    record->offering_id = offering_id;
    record->decision = ELIGIBILITY_REVIEW;

    stmt = db_prepare(db, sql);

    if (stmt == NULL)
        return EXAM_DB_ERROR;

    db_bind_int(&params[0], &student_id);
    db_bind_int(&params[1], &offering_id);

    db_bind_int(&output[0], &present);
    db_bind_int(&output[1], &total);

    if (mysql_stmt_bind_param(stmt, params) != 0 ||
        mysql_stmt_execute(stmt) != 0 ||
        mysql_stmt_bind_result(stmt, output) != 0)
    {
        result = db_statement_error(stmt);

        mysql_stmt_close(stmt);

        return result;
    }

    result = mysql_stmt_fetch(stmt);

    if (result == MYSQL_NO_DATA)
    {
        mysql_stmt_close(stmt);

        return EXAM_REVIEW_REQUIRED;
    }

    if (result != 0)
    {
        mysql_stmt_close(stmt);

        return EXAM_DB_ERROR;
    }

    record->present = present;
    record->total = total;

    if (total > 0)
    {
        record->percentage =
            (100.0 * present) / total;
    }

    mysql_stmt_close(stmt);

    return EXAM_OK;
}

int exam_db_faculty_available(ExamDatabase *db,
                              int faculty_id,
                              const char *date)
{
    MYSQL_STMT *stmt;
    MYSQL_BIND params[2];
    MYSQL_BIND output[1];

    char date_value[EXAM_DATE_SIZE];

    int unavailable = 0;
    int result;

    const char *sql =
        "SELECT 1 "
        "FROM exam_dev_faculty_unavailable "
        "WHERE faculty_id=? AND day_on=? LIMIT 1";

    if (!exam_db_valid(db) ||
        faculty_id <= 0 ||
        !exam_validate_date(date))
        return EXAM_ERROR;

    strcpy(date_value, date);

    stmt = db_prepare(db, sql);

    if (stmt == NULL)
        return EXAM_ERROR;

    db_bind_int(&params[0], &faculty_id);

    db_bind_string(&params[1], date_value);

    db_bind_int(&output[0], &unavailable);

    if (mysql_stmt_bind_param(stmt, params) != 0 ||
        mysql_stmt_execute(stmt) != 0 ||
        mysql_stmt_bind_result(stmt, output) != 0)
    {
        db_statement_error(stmt);

        mysql_stmt_close(stmt);

        return EXAM_ERROR;
    }

    result = mysql_stmt_fetch(stmt);

    mysql_stmt_close(stmt);

    if (result == MYSQL_NO_DATA)
        return 1;

    if (result == 0)
        return 0;

    return EXAM_ERROR;
}
static int db_load_exams(ExamDatabase *db,
                         ExamContext *context)
{
    MYSQL_RES *result;
    MYSQL_ROW row;
    Exam exam;

    const char *sql =
        "SELECT id, offering_id, starts_at, "
        "duration_min, max_marks, threshold, status "
        "FROM exams ORDER BY id";

    if (mysql_query(db->connection, sql) != 0)
        return exam_db_error(db, "Exam loading failed");

    result = mysql_store_result(db->connection);

    if (result == NULL)
        return EXAM_DB_ERROR;

    while ((row = mysql_fetch_row(result)) != NULL)
    {
        if (context->exam_count >= MAX_EXAMS)
        {
            mysql_free_result(result);
            return EXAM_FULL;
        }

        memset(&exam, 0, sizeof(exam));

        exam.id = atoi(row[0]);
        exam.offering_id = atoi(row[1]);

        snprintf(exam.starts_at,
                 sizeof(exam.starts_at),
                 "%s", row[2]);

        exam.duration_min = atoi(row[3]);
        exam.max_marks = atoi(row[4]);
        exam.threshold = atof(row[5]);

        snprintf(exam.status,
                 sizeof(exam.status),
                 "%s", row[6]);

        if (!exam_validate_exam(&exam))
        {
            mysql_free_result(result);
            return EXAM_INVALID;
        }

        context->exams[context->exam_count] = exam;

        context->exam_count++;
    }

    mysql_free_result(result);

    return EXAM_OK;
}

static int db_load_rooms(ExamDatabase *db,
                         ExamContext *context)
{
    MYSQL_RES *result;
    MYSQL_ROW row;
    ExamRoom room;

    const char *sql =
        "SELECT id, exam_id, room, capacity, "
        "faculty_id FROM exam_rooms ORDER BY id";

    if (mysql_query(db->connection, sql) != 0)
        return exam_db_error(db, "Room loading failed");

    result = mysql_store_result(db->connection);

    if (result == NULL)
        return EXAM_DB_ERROR;

    while ((row = mysql_fetch_row(result)) != NULL)
    {
        if (context->room_count >= MAX_ROOMS)
        {
            mysql_free_result(result);
            return EXAM_FULL;
        }

        memset(&room, 0, sizeof(room));

        room.id = atoi(row[0]);
        room.exam_id = atoi(row[1]);

        snprintf(room.room,
                 sizeof(room.room),
                 "%s", row[2]);

        room.capacity = atoi(row[3]);
        room.faculty_id = atoi(row[4]);

        if (!exam_validate_room(&room))
        {
            mysql_free_result(result);
            return EXAM_INVALID;
        }

        context->rooms[context->room_count] = room;

        context->room_count++;
    }

    mysql_free_result(result);

    return EXAM_OK;
}

static int db_load_candidates(ExamDatabase *db,
                              ExamContext *context)
{
    MYSQL_RES *result;
    MYSQL_ROW row;
    Candidate candidate;

    const char *sql =
        "SELECT id, exam_id, student_id, "
        "room_id, seat, roll_no, student_name, status "
        "FROM candidates ORDER BY id";

    if (mysql_query(db->connection, sql) != 0)
        return exam_db_error(db, "Candidate loading failed");

    result = mysql_store_result(db->connection);

    if (result == NULL)
        return EXAM_DB_ERROR;

    while ((row = mysql_fetch_row(result)) != NULL)
    {
        if (context->candidate_count >= MAX_CANDIDATES)
        {
            mysql_free_result(result);
            return EXAM_FULL;
        }

        memset(&candidate, 0, sizeof(candidate));

        candidate.id = atoi(row[0]);
        candidate.exam_id = atoi(row[1]);
        candidate.student_id = atoi(row[2]);

        candidate.room_id =
            row[3] != NULL ? atoi(row[3]) : 0;

        candidate.seat =
            row[4] != NULL ? atoi(row[4]) : 0;

        snprintf(candidate.roll_no,
                 sizeof(candidate.roll_no),
                 "%s", row[5]);

        snprintf(candidate.student_name,
                 sizeof(candidate.student_name),
                 "%s", row[6]);

        snprintf(candidate.status,
                 sizeof(candidate.status),
                 "%s", row[7]);

        if (!exam_validate_candidate(&candidate))
        {
            mysql_free_result(result);
            return EXAM_INVALID;
        }

        context->candidates[
            context->candidate_count] = candidate;

        context->candidate_count++;
    }

    mysql_free_result(result);

    return EXAM_OK;
}

int exam_db_load(ExamDatabase *db,
                 ExamContext *context)
{
    ExamContext *temporary;
    int result;

    if (!exam_db_valid(db) || context == NULL)
        return EXAM_INVALID;

    temporary = malloc(sizeof(ExamContext));

    if (temporary == NULL)
        return EXAM_ERROR;

    exam_context_init(temporary);

    result = db_load_exams(db, temporary);

    if (result != EXAM_OK)
    {
        free(temporary);
        return result;
    }

    result = db_load_rooms(db, temporary);

    if (result != EXAM_OK)
    {
        free(temporary);
        return result;
    }

    result = db_load_candidates(db, temporary);

    if (result != EXAM_OK)
    {
        free(temporary);
        return result;
    }

    *context = *temporary;

    free(temporary);

    return EXAM_OK;
}
int exam_db_save_roster(ExamDatabase *db,
                        const RosterVersion *version)
{
    MYSQL_BIND params[6];
    MYSQL_BIND entries[2];

    RosterVersion data;

    int version_id = 0;
    int result;

    const char *version_sql =
        "INSERT INTO exam_roster_versions "
        "(exam_id, version_no, starts_at, "
        "duration_min, max_marks, candidate_count) "
        "VALUES (?, ?, ?, ?, ?, ?)";

    const char *entries_sql =
        "INSERT INTO exam_roster_entries "
        "(version_id, candidate_id, student_id, "
        "roll_no, student_name, room_name, "
        "faculty_id, seat, status) "
        "SELECT ?, c.id, c.student_id, "
        "c.roll_no, c.student_name, r.room, "
        "r.faculty_id, c.seat, c.status "
        "FROM candidates c "
        "LEFT JOIN exam_rooms r "
        "ON c.room_id = r.id "
        "AND c.exam_id = r.exam_id "
        "WHERE c.exam_id = ?";

    if (!exam_db_valid(db) || version == NULL)
        return EXAM_INVALID;

    if (!db->transaction_active)
        return EXAM_INVALID_STATE;

    data = *version;

    if (data.exam_id <= 0 ||
        data.version_no <= 0 ||
        data.candidate_count < 0)
        return EXAM_INVALID;

    if (!exam_validate_datetime(data.starts_at) ||
        !exam_validate_duration(data.duration_min) ||
        !exam_validate_marks(data.max_marks))
        return EXAM_INVALID;

    db_bind_int(&params[0], &data.exam_id);

    db_bind_int(&params[1], &data.version_no);

    db_bind_string(&params[2], data.starts_at);

    db_bind_int(&params[3], &data.duration_min);

    db_bind_int(&params[4], &data.max_marks);

    db_bind_int(&params[5], &data.candidate_count);

    result = db_execute_write(
        db,
        version_sql,
        params,
        6,
        &version_id);

    if (result != EXAM_OK)
        return result;

    db_bind_int(&entries[0], &version_id);

    db_bind_int(&entries[1], &data.exam_id);

    result = db_execute_write(
        db,
        entries_sql,
        entries,
        2,
        NULL);

    return result;
}

int exam_db_next_version(ExamDatabase *db,
                         int exam_id)
{
    MYSQL_STMT *stmt;
    MYSQL_BIND params[1];
    MYSQL_BIND output[1];

    int version = 0;
    int result;

    const char *sql =
        "SELECT COALESCE(MAX(version_no), 0) "
        "FROM exam_roster_versions "
        "WHERE exam_id = ?";

    if (!exam_db_valid(db) || exam_id <= 0)
        return EXAM_ERROR;

    stmt = db_prepare(db, sql);

    if (stmt == NULL)
        return EXAM_ERROR;

    db_bind_int(&params[0], &exam_id);

    db_bind_int(&output[0], &version);

    if (mysql_stmt_bind_param(stmt, params) != 0 ||
        mysql_stmt_execute(stmt) != 0 ||
        mysql_stmt_bind_result(stmt, output) != 0)
    {
        db_statement_error(stmt);

        mysql_stmt_close(stmt);

        return EXAM_ERROR;
    }

    result = mysql_stmt_fetch(stmt);

    mysql_stmt_close(stmt);

    if (result != 0 ||
        version < 0 ||
        version == INT_MAX)
        return EXAM_ERROR;

    return version + 1;
}