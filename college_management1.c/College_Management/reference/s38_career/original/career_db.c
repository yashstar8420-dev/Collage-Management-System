
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <mysql.h>
#include <stdbool.h>
#include "career_db.h"

static my_ulonglong last_affected;
static my_ulonglong last_insert_id;

static CareerResult db_error(MYSQL_STMT *stmt)
{
    if (stmt != NULL && mysql_stmt_errno(stmt) == 1062)
        return CAREER_DUPLICATE;

    return CAREER_ERROR;
}

static CareerResult execute_statement(
    MYSQL *connection,
    const char *query,
    MYSQL_BIND *params,
    unsigned long param_count
)
{
    MYSQL_STMT *stmt;
    CareerResult result = CAREER_ERROR;

    stmt = mysql_stmt_init(connection);

    if (stmt == NULL)
        return CAREER_ERROR;

    if (mysql_stmt_prepare(stmt, query, strlen(query)) != 0)
        goto cleanup;

    if (param_count > 0 &&
        mysql_stmt_bind_param(stmt, params) != 0)
        goto cleanup;

    if (mysql_stmt_execute(stmt) == 0) {
        last_affected = mysql_stmt_affected_rows(stmt);
        last_insert_id = mysql_stmt_insert_id(stmt);
        result = CAREER_SUCCESS;
    }
    else
        result = db_error(stmt);

cleanup:
    mysql_stmt_close(stmt);
    return result;
}

static void bind_int(MYSQL_BIND *bind, int *value)
{
    memset(bind, 0, sizeof(*bind));
    bind->buffer_type = MYSQL_TYPE_LONG;
    bind->buffer = value;
}

static void bind_double(MYSQL_BIND *bind, double *value)
{
    memset(bind, 0, sizeof(*bind));
    bind->buffer_type = MYSQL_TYPE_DOUBLE;
    bind->buffer = value;
}

static void bind_string(
    MYSQL_BIND *bind,
    char *value,
    unsigned long length
)
{
    memset(bind, 0, sizeof(*bind));
    bind->buffer_type = MYSQL_TYPE_STRING;
    bind->buffer = value;
    bind->buffer_length = length;
}

/* ---------------------------------------------------------
   Status conversion functions
   --------------------------------------------------------- */

static const char *application_status_name(
    CareerApplicationStatus status
)
{
    switch (status) {
        case APPLICATION_APPLIED:
            return "APPLIED";

        case APPLICATION_SHORTLISTED:
            return "SHORTLISTED";

        case APPLICATION_INTERVIEWED:
            return "INTERVIEWED";

        case APPLICATION_SELECTED:
            return "SELECTED";

        case APPLICATION_REJECTED:
            return "REJECTED";

        case APPLICATION_WITHDRAWN:
            return "WITHDRAWN";

        default:
            return NULL;
    }
}

static const char *offer_status_name(CareerOfferStatus status)
{
    switch (status) {
        case OFFER_PENDING:
            return "PENDING";

        case OFFER_ACCEPTED:
            return "ACCEPTED";

        case OFFER_DECLINED:
            return "DECLINED";

        default:
            return NULL;
    }
}

CareerResult career_db_connect(
    CareerDB *db,
    const char *host,
    const char *user,
    const char *password,
    const char *database,
    unsigned int port
)
{
    if (db == NULL || host == NULL || user == NULL ||
        password == NULL || database == NULL)
        return CAREER_INVALID_INPUT;

    db->connection = mysql_init(NULL);

    if (db->connection == NULL)
        return CAREER_ERROR;

    if (mysql_real_connect(
            db->connection,
            host,
            user,
            password,
            database,
            port,
            NULL,
            0
        ) == NULL) {

        fprintf(stderr, "MySQL connection failed: %s\n",
                mysql_error(db->connection));

        mysql_close(db->connection);
        db->connection = NULL;

        return CAREER_ERROR;
    }

    printf("Connected to Placement Drives database successfully!\n");

    return CAREER_SUCCESS;
}

void career_db_disconnect(CareerDB *db)
{
    if (db != NULL && db->connection != NULL) {
        mysql_close(db->connection);
        db->connection = NULL;
    }
}


CareerResult career_db_save_student(
    CareerDB *db,
    const CareerStudentInfo *student
)
{
    MYSQL_BIND params[5] = {0};
    int student_id, department_id, published;
    double percentage;
    char current_status[10];

    if (db == NULL || db->connection == NULL || student == NULL)
        return CAREER_INVALID_INPUT;

    if (student->student_id <= 0 || student->department_id <= 0 ||
        (student->is_active != 0 && student->is_active != 1) ||
        (student->results_published != 0 &&
         student->results_published != 1) ||
        student->percentage < 0 || student->percentage > 100)
        return CAREER_INVALID_INPUT;

    student_id = student->student_id;
    department_id = student->department_id;
    published = student->results_published;
    percentage = student->percentage;

    strcpy(current_status,
           student->is_active ? "ACTIVE" : "INACTIVE");

    bind_int(&params[0], &student_id);
    bind_int(&params[1], &department_id);
    bind_string(&params[2], current_status,
                (unsigned long)strlen(current_status));
    bind_int(&params[3], &published);
    bind_double(&params[4], &percentage);

    return execute_statement(
        db->connection,
        "INSERT INTO career_students "
        "(student_id, department_id, current_status, "
        "published_results, percentage) "
        "VALUES (?, ?, ?, ?, ?) "
        "ON DUPLICATE KEY UPDATE "
        "department_id=VALUES(department_id), "
        "current_status=VALUES(current_status), "
        "published_results=VALUES(published_results), "
        "percentage=VALUES(percentage)",
        params,
        5
    );
}


CareerResult career_db_save_drive(
    CareerDB *db,
    const CareerDrive *drive,
    const int department_ids[],
    size_t department_count
)
{
    MYSQL_BIND params[5] = {0};

    MYSQL_STMT *stmt = NULL;
    MYSQL *connection;

    int drive_id;
    double min_pct;
    char employer[CAREER_NAME_LENGTH];
    char title[CAREER_TITLE_LENGTH];
    char deadline[CAREER_DATE_LENGTH];

    size_t i;
    CareerResult result = CAREER_ERROR;

    if (db == NULL || db->connection == NULL || drive == NULL ||
        drive->employer[0] == '\0' ||
        drive->title[0] == '\0' ||
        drive->deadline[0] == '\0' ||
        (department_count > 0 && department_ids == NULL) ||
        drive->min_pct < 0 || drive->min_pct > 100)
        return CAREER_INVALID_INPUT;

    connection = db->connection;

    drive_id = drive->drive_id;
    min_pct = drive->min_pct;

    snprintf(employer, sizeof(employer), "%s", drive->employer);
    snprintf(title, sizeof(title), "%s", drive->title);
    snprintf(deadline, sizeof(deadline), "%s", drive->deadline);

    if (mysql_query(connection, "START TRANSACTION") != 0)
        return CAREER_ERROR;

    stmt = mysql_stmt_init(connection);

    if (stmt == NULL)
        goto rollback;

    if (drive_id > 0) {
        if (mysql_stmt_prepare(
                stmt,
                "INSERT INTO drives "
                "(drive_id, employer, title, deadline, min_pct) "
                "VALUES (?, ?, ?, ?, ?)",
                strlen(
                    "INSERT INTO drives "
                    "(drive_id, employer, title, deadline, min_pct) "
                    "VALUES (?, ?, ?, ?, ?)"
                )
            ) != 0)
            goto rollback;
    } else {
        const char *query =
            "INSERT INTO drives "
            "(employer, title, deadline, min_pct) "
            "VALUES (?, ?, ?, ?)";

        if (mysql_stmt_prepare(stmt, query, strlen(query)) != 0)
            goto rollback;
    }

    if (drive_id > 0) {
        bind_int(&params[0], &drive_id);
        bind_string(&params[1], employer, strlen(employer));
        bind_string(&params[2], title, strlen(title));
        bind_string(&params[3], deadline, strlen(deadline));
        bind_double(&params[4], &min_pct);

        if (mysql_stmt_bind_param(stmt, params) != 0)
            goto rollback;
    } else {
        bind_string(&params[0], employer, strlen(employer));
        bind_string(&params[1], title, strlen(title));
        bind_string(&params[2], deadline, strlen(deadline));
        bind_double(&params[3], &min_pct);

        if (mysql_stmt_bind_param(stmt, params) != 0)
            goto rollback;
    }

    if (mysql_stmt_execute(stmt) != 0) {
        result = db_error(stmt);
        goto rollback;
    }

    if (drive_id <= 0)
        drive_id = (int)mysql_insert_id(connection);

    mysql_stmt_close(stmt);
    stmt = NULL;

    for (i = 0; i < department_count; i++) {

        if (department_ids[i] <= 0) {
            result = CAREER_INVALID_INPUT;
            goto rollback;
        }

        {
            MYSQL_BIND p[2] = {0};

            bind_int(&p[0], &drive_id);
            bind_int(&p[1], (int *)&department_ids[i]);

            result = execute_statement(
                connection,
                "INSERT INTO drive_depts "
                "(drive_id, department_id) VALUES (?, ?)",
                p,
                2
            );
        }

        if (result != CAREER_SUCCESS)
            goto rollback;
    }

    if (mysql_query(connection, "COMMIT") != 0) { result = CAREER_ERROR; goto rollback; }


    return CAREER_SUCCESS;

rollback:
    if (stmt != NULL)
        mysql_stmt_close(stmt);

    mysql_query(connection, "ROLLBACK");

    return result;
}


CareerResult career_db_save_application(
    CareerDB *db,
    const CareerApplication *application
)
{
    MYSQL_BIND params[3] = {0};

    int drive_id, student_id;
    const char *status;

    char status_buffer[20];

    if (db == NULL || db->connection == NULL ||
        application == NULL)
        return CAREER_INVALID_INPUT;

    status = application_status_name(application->status);

    if (status == NULL ||
        application->drive_id <= 0 ||
        application->student_id <= 0)
        return CAREER_INVALID_INPUT;

    drive_id = application->drive_id;
    student_id = application->student_id;

    strcpy(status_buffer, status);

    bind_int(&params[0], &drive_id);
    bind_int(&params[1], &student_id);
    bind_string(&params[2], status_buffer, strlen(status_buffer));

    return execute_statement(
        db->connection,
        "INSERT INTO applications_jobs "
        "(drive_id, student_id, status) VALUES (?, ?, ?)",
        params,
        3
    );
}



CareerResult career_db_update_application_status(
    CareerDB *db,
    int application_id,
    CareerApplicationStatus status
)
{
    MYSQL_BIND params[2] = {0};

    const char *status_name;
    char status_buffer[20];

    if (db == NULL || db->connection == NULL ||
        application_id <= 0)
        return CAREER_INVALID_INPUT;

    status_name = application_status_name(status);

    if (status_name == NULL)
        return CAREER_INVALID_STATUS;

    strcpy(status_buffer, status_name);

    bind_string(&params[0], status_buffer, strlen(status_buffer));
    bind_int(&params[1], &application_id);

    return execute_statement(
        db->connection,
        "UPDATE applications_jobs SET status=? "
        "WHERE application_id=?",
        params,
        2
    );
}
CareerResult career_db_save_interview_slot(
    CareerDB *db,
    int drive_id,
    const CareerInterviewSlot *slot
)
{
    MYSQL_BIND params[5] = {0};

    int capacity, booked_count, active;
    char date_time[CAREER_DATETIME_LENGTH];

    if (db == NULL || db->connection == NULL || slot == NULL ||
        drive_id <= 0 || slot->capacity <= 0 ||
        slot->booked_count < 0 ||
        slot->booked_count > slot->capacity ||
        (slot->is_active != 0 && slot->is_active != 1) ||
        slot->date_time[0] == '\0')
        return CAREER_INVALID_INPUT;

    capacity = slot->capacity;
    booked_count = slot->booked_count;
    active = slot->is_active;

    snprintf(date_time, sizeof(date_time), "%s", slot->date_time);

    bind_int(&params[0], &drive_id);
    bind_string(&params[1], date_time, strlen(date_time));
    bind_int(&params[2], &capacity);
    bind_int(&params[3], &booked_count);
    bind_int(&params[4], &active);

    return execute_statement(
        db->connection,
        "INSERT INTO interview_slots "
        "(drive_id, date_time, capacity, booked_count, is_active) "
        "VALUES (?, ?, ?, ?, ?)",
        params,
        5
    );
}
CareerResult career_db_log_round(
    CareerDB *db,
    int application_id,
    const char *stage,
    int slot_id,
    const char *outcome,
    int capacity
)
{
    MYSQL_STMT *stmt;
    MYSQL_BIND params[5] = {0};

    int app_id = application_id;
    int slot = slot_id;
    int cap = capacity;



    char stage_buffer[31];
    char outcome_buffer[31];

    CareerResult result = CAREER_ERROR;

    if (db == NULL || db->connection == NULL ||
        application_id <= 0 || stage == NULL ||
        outcome == NULL || stage[0] == '\0' ||
        outcome[0] == '\0' ||
        slot_id < 0 || capacity < 0)
        return CAREER_INVALID_INPUT;

    snprintf(stage_buffer, sizeof(stage_buffer), "%s", stage);
    snprintf(outcome_buffer, sizeof(outcome_buffer), "%s", outcome);

    stmt = mysql_stmt_init(db->connection);

    if (stmt == NULL)
        return CAREER_ERROR;

    {
        const char *query =
            "INSERT INTO rounds_log "
            "(application_id, stage, slot_id, outcome, capacity) "
            "VALUES (?, ?, ?, ?, ?)";

        if (mysql_stmt_prepare(stmt, query, strlen(query)) != 0)
            goto cleanup;
    }

    bind_int(&params[0], &app_id);
    bind_string(&params[1], stage_buffer, strlen(stage_buffer));

    if (slot_id == 0) {
        memset(&params[2], 0, sizeof(params[2]));
        params[2].buffer_type = MYSQL_TYPE_NULL;

    } else {
        bind_int(&params[2], &slot);
    }

    bind_string(&params[3], outcome_buffer, strlen(outcome_buffer));

    if (capacity == 0) {
        memset(&params[4], 0, sizeof(params[4]));
        params[4].buffer_type = MYSQL_TYPE_NULL;

    } else {
        bind_int(&params[4], &cap);
    }

    if (mysql_stmt_bind_param(stmt, params) != 0)
        goto cleanup;

    if (mysql_stmt_execute(stmt) == 0)
        result = CAREER_SUCCESS;
    else
        result = db_error(stmt);

cleanup:
    mysql_stmt_close(stmt);
    return result;
}

CareerResult career_db_save_offer(
    CareerDB *db,
    const CareerOffer *offer
)
{
    MYSQL_BIND params[2] = {0};

    int application_id;
    const char *status;
    char status_buffer[20];

    if (db == NULL || db->connection == NULL || offer == NULL)
        return CAREER_INVALID_INPUT;

    if (offer->application_id <= 0)
        return CAREER_INVALID_INPUT;

    status = offer_status_name(offer->status);

    if (status == NULL)
        return CAREER_INVALID_STATUS;

    application_id = offer->application_id;

    strcpy(status_buffer, status);

    bind_int(&params[0], &application_id);
    bind_string(&params[1], status_buffer, strlen(status_buffer));

    return execute_statement(
        db->connection,
        "INSERT INTO offers (application_id, offer_status) "
        "VALUES (?, ?)",
        params,
        2
    );
}
CareerResult career_db_update_offer_status(
    CareerDB *db,
    int offer_id,
    CareerOfferStatus status
)
{
    MYSQL_BIND params[2] = {0};

    const char *status_name;
    char status_buffer[20];

    if (db == NULL || db->connection == NULL || offer_id <= 0)
        return CAREER_INVALID_INPUT;

    status_name = offer_status_name(status);

    if (status_name == NULL)
        return CAREER_INVALID_STATUS;

    strcpy(status_buffer, status_name);

    bind_string(&params[0], status_buffer, strlen(status_buffer));
    bind_int(&params[1], &offer_id);

    return execute_statement(
        db->connection,
        "UPDATE offers SET offer_status=? WHERE offer_id=?",
        params,
        2
    );
}

static CareerDB *active_db;
void career_db_attach(CareerDB *db) { active_db = db; }

static MYSQL_RES *read_rows(CareerDB *db, const char *sql)
{
    if (mysql_query(db->connection, sql)) return NULL;
    return mysql_store_result(db->connection);
}

static int copy_field(char *dest, size_t size, const char *src)
{
    if (!src || strlen(src) >= size) return 0;
    strcpy(dest, src);
    return 1;
}

CareerResult career_db_load(CareerDB *db, CareerStore *store)
{
    CareerStore temp;
    MYSQL_RES *res = NULL;
    MYSQL_ROW row;
    career_store_init(&temp);
#define READ(sql) do { res = read_rows(db, sql); if (!res) goto fail; } while (0)
#define END_READ() do { mysql_free_result(res); res = NULL; } while (0)
    READ("SELECT drive_id,employer,title,deadline,min_pct FROM drives ORDER BY drive_id");
    while ((row = mysql_fetch_row(res))) {
        if (temp.drive_count >= CAREER_MAX_DRIVES) goto fail;
        CareerDrive *d = &temp.drives[temp.drive_count++];
        d->drive_id = atoi(row[0]);
        if (!copy_field(d->employer,sizeof d->employer,row[1]) || !copy_field(d->title,sizeof d->title,row[2]) || !copy_field(d->deadline,sizeof d->deadline,row[3])) goto fail;
        d->min_pct = atof(row[4]);
        temp.next_drive_id = d->drive_id + 1;
    }
    END_READ();
    READ("SELECT drive_id,department_id FROM drive_depts ORDER BY drive_id,department_id");
    while ((row = mysql_fetch_row(res))) {
        if (temp.department_count >= CAREER_MAX_DEPARTMENTS) goto fail;
        temp.departments[temp.department_count++] = (CareerDriveDepartment){atoi(row[0]),atoi(row[1])};
    }
    END_READ();
    READ("SELECT application_id,drive_id,student_id,status FROM applications_jobs ORDER BY application_id");
    while ((row = mysql_fetch_row(res))) {
        if (temp.application_count >= CAREER_MAX_APPLICATIONS) goto fail;
        int status;
        for (status=0;status<=APPLICATION_WITHDRAWN;status++) if (!strcmp(row[3],application_status_name(status))) break;
        if (status>APPLICATION_WITHDRAWN) goto fail;
        temp.applications[temp.application_count++] = (CareerApplication){atoi(row[0]),atoi(row[1]),atoi(row[2]),status};
        temp.next_application_id = atoi(row[0])+1;
    }
    END_READ();
    READ("SELECT slot_id,drive_id,DATE_FORMAT(date_time,'%Y-%m-%d %H:%i'),capacity,booked_count,is_active FROM interview_slots ORDER BY slot_id");
    while ((row = mysql_fetch_row(res))) {
        if (temp.slot_count >= CAREER_MAX_SLOTS) goto fail;
        CareerInterviewSlot *s = &temp.slots[temp.slot_count++];
        s->slot_id=atoi(row[0]); s->drive_id=atoi(row[1]);
        if (!copy_field(s->date_time,sizeof s->date_time,row[2])) goto fail;
        s->capacity=atoi(row[3]); s->booked_count=atoi(row[4]); s->is_active=atoi(row[5]);
    }
    END_READ();
    READ("SELECT application_id,slot_id FROM career_bookings ORDER BY application_id");
    while ((row = mysql_fetch_row(res))) {
        if (temp.booking_count >= CAREER_MAX_APPLICATIONS) goto fail;
        temp.bookings[temp.booking_count++] = (CareerInterviewBooking){atoi(row[0]),atoi(row[1])};
    }
    END_READ();
    READ("SELECT offer_id,application_id,offer_status FROM offers ORDER BY offer_id");
    while ((row = mysql_fetch_row(res))) {
        if (temp.offer_count >= CAREER_MAX_OFFERS) goto fail;
        int status;
        for(status=0;status<=OFFER_DECLINED;status++) if (!strcmp(row[2],offer_status_name(status))) break;
        if(status>OFFER_DECLINED) goto fail;
        temp.offers[temp.offer_count++] = (CareerOffer){atoi(row[0]),atoi(row[1]),status};
        temp.next_offer_id=atoi(row[0])+1;
    }
    END_READ();
    if (career_rebuild_queue(&temp)!=CAREER_SUCCESS) goto fail;
    *store=temp;
    return CAREER_SUCCESS;
fail:
    if(res) mysql_free_result(res);
    fprintf(stderr,"Database load failed: %s\n",mysql_error(db->connection));
    return CAREER_ERROR;
#undef READ
#undef END_READ
}

CareerResult career_db_student(int id, CareerStudentInfo *student)
{
    if (!active_db || id<=0 || !student) return CAREER_INVALID_INPUT;
    char sql[256];
    snprintf(sql,sizeof sql,"SELECT student_id,department_id,current_status,published_results,percentage FROM career_students WHERE student_id=%d",id);
    MYSQL_RES *res=read_rows(active_db,sql);
    if(!res) return CAREER_ERROR;
    MYSQL_ROW row=mysql_fetch_row(res);
    if(!row) { mysql_free_result(res); return CAREER_NOT_FOUND; }
    *student=(CareerStudentInfo){atoi(row[0]),atoi(row[1]),!strcmp(row[2],"ACTIVE"),atoi(row[3]) && row[4]!=NULL,row[4]?atof(row[4]):0,row[4]?atof(row[4]):0};
    mysql_free_result(res);
    return CAREER_SUCCESS;
}

static CareerResult begin_change(CareerStore *store)
{
    if(!active_db) return CAREER_ERROR;
    MYSQL *c=active_db->connection;
    if(mysql_query(c,"START TRANSACTION")) return CAREER_ERROR;
    MYSQL_RES *r=read_rows(active_db,"SELECT drive_id FROM drives ORDER BY drive_id FOR UPDATE");
    if(!r) { mysql_rollback(c); return CAREER_ERROR; }
    mysql_free_result(r);
    if(career_db_load(active_db,store)!=CAREER_SUCCESS) { mysql_rollback(c); return CAREER_ERROR; }
    return CAREER_SUCCESS;
}

static CareerResult finish_change(CareerStore *store,CareerResult result)
{
    MYSQL *c=active_db->connection;
    if(result==CAREER_SUCCESS && mysql_commit(c)==0) return CAREER_SUCCESS;
    if(result==CAREER_SUCCESS) result=CAREER_ERROR;
    mysql_rollback(c);
    if(career_db_load(active_db,store)!=CAREER_SUCCESS) { fprintf(stderr,"Cannot reload database; exiting.\n"); exit(EXIT_FAILURE); }
    return result;
}

static CareerResult ints(const char *sql,int a,int b,int count)
{
    MYSQL_BIND p[2]; bind_int(&p[0],&a); bind_int(&p[1],&b);
    return execute_statement(active_db->connection,sql,p,count);
}

CareerResult career_persist_drive(CareerStore *s,const CareerDrive *d,const int *deps,size_t n,int *id)
{
    CareerResult r=career_validate_drive_fields(d,deps,n);
    if(r!=CAREER_SUCCESS) return r;
    if(career_db_load(active_db,s)!=CAREER_SUCCESS) return CAREER_ERROR;
    r=career_register_drive(s,d,deps,n,id);
    if(r!=CAREER_SUCCESS) return r;
    r=career_db_save_drive(active_db,&s->drives[s->drive_count-1],deps,n);
    if(career_db_load(active_db,s)!=CAREER_SUCCESS) exit(EXIT_FAILURE);
    return r;
}
#define BEGIN() CareerResult r=begin_change(s); if(r!=CAREER_SUCCESS) return r
#define FINISH() return finish_change(s,r)
CareerResult career_persist_apply(CareerStore *s,int drive,const CareerStudentInfo *student,const char *today,int *id)
{
    BEGIN();
    CareerStudentInfo verified;
    r=career_db_student(student->student_id,&verified);
    if(r==CAREER_SUCCESS) r=career_apply(s,drive,&verified,today,id);
    if(r==CAREER_SUCCESS) {
        r=career_db_save_application(active_db,&s->applications[s->application_count-1]);
        if(r==CAREER_SUCCESS) { *id=(int)last_insert_id; s->applications[s->application_count-1].application_id=*id; s->next_application_id=*id+1; }
    }
    FINISH();
}
static CareerResult remove_booking(int app,int slot)
{
    CareerResult r=ints("DELETE FROM career_bookings WHERE application_id=?",app,0,1);
    if(r==CAREER_SUCCESS) r=ints("UPDATE interview_slots SET booked_count=booked_count-1 WHERE slot_id=? AND booked_count>0",slot,0,1);
    return r;
}
CareerResult career_persist_progress(CareerStore *s,int app,CareerApplicationStatus status)
{
    BEGIN();
    int b=career_get_booking_index(s,app),slot=b<0?0:s->bookings[b].slot_id;
    r=career_progress(s,app,status);
    if(r==CAREER_SUCCESS) r=career_db_update_application_status(active_db,app,status);
    if(r==CAREER_SUCCESS && slot && career_get_booking_index(s,app)<0) r=remove_booking(app,slot);
    if(r==CAREER_SUCCESS) r=career_db_log_round(active_db,app,application_status_name(status),0,application_status_name(status),0);
    FINISH();
}
CareerResult career_persist_slot(CareerStore *s,const CareerInterviewSlot *slot)
{
    BEGIN();
    r=career_validate_interview_slot(slot);
    if(r==CAREER_SUCCESS) r=career_add_interview_slot(s,slot);
    if(r==CAREER_SUCCESS) {
        MYSQL_BIND p[5]; int id=slot->slot_id,drive=slot->drive_id,cap=slot->capacity,active=slot->is_active;
        bind_int(&p[0],&id); bind_int(&p[1],&drive); bind_string(&p[2],(char*)slot->date_time,strlen(slot->date_time)); bind_int(&p[3],&cap); bind_int(&p[4],&active);
        r=execute_statement(active_db->connection,"INSERT INTO interview_slots(slot_id,drive_id,date_time,capacity,is_active) VALUES(?,?,?,?,?)",p,5);
    }
    FINISH();
}
CareerResult career_persist_schedule(CareerStore *s,int app)
{
    BEGIN();
    r=career_schedule_interview(s,app);
    if(r==CAREER_SUCCESS) {
        int slot=s->bookings[career_get_booking_index(s,app)].slot_id;
        r=ints("UPDATE interview_slots SET booked_count=booked_count+1 WHERE slot_id=? AND booked_count<capacity AND is_active=1",slot,0,1);
        if(r==CAREER_SUCCESS && last_affected!=1) r=CAREER_CAPACITY_FULL;
        if(r==CAREER_SUCCESS) r=ints("INSERT INTO career_bookings(application_id,slot_id) VALUES(?,?)",app,slot,2);
        if(r==CAREER_SUCCESS) r=career_db_log_round(active_db,app,"INTERVIEW",slot,"SCHEDULED",s->slots[career_get_slot_index(s,slot)].capacity);
    }
    FINISH();
}
CareerResult career_persist_release(CareerStore *s,int app)
{
    BEGIN();
    int b=career_get_booking_index(s,app),slot=b<0?0:s->bookings[b].slot_id;
    r=career_release_slot(s,app);
    if(r==CAREER_SUCCESS && slot) r=remove_booking(app,slot);
    FINISH();
}
CareerResult career_persist_offer(CareerStore *s,int app,int *id)
{
    BEGIN();
    r=career_record_offer(s,app,id);
    if(r==CAREER_SUCCESS) {
        r=career_db_save_offer(active_db,&s->offers[s->offer_count-1]);
        if(r==CAREER_SUCCESS) { *id=(int)last_insert_id; s->offers[s->offer_count-1].offer_id=*id; s->next_offer_id=*id+1; }
    }
    FINISH();
}
CareerResult career_persist_offer_status(CareerStore *s,int id,CareerOfferStatus status)
{
    BEGIN();
    r=career_update_offer_status(s,id,status);
    if(r==CAREER_SUCCESS) r=career_db_update_offer_status(active_db,id,status);
    FINISH();
}
