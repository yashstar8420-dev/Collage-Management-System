#include "course.h"
#include <mysql.h>

static MYSQL *course_connection = NULL;

int course_db_connect(const char *host, const char *user,
                      const char *password, const char *database,
                      unsigned int port)
{
    if (!host || !user || !password || !database) return COURSE_ERROR;
    if (course_connection) return COURSE_SUCCESS;

    course_connection = mysql_init(NULL);
    if (!course_connection) return COURSE_ERROR;

    if (!mysql_real_connect(course_connection, host, user, password,
                            database, port, NULL, 0)) {
        fprintf(stderr, "Connection failed: %s\n",
                mysql_error(course_connection));
        mysql_close(course_connection);
        course_connection = NULL;
        return COURSE_ERROR;
    }
    printf("Course Catalogue connected successfully!\n");
    return COURSE_SUCCESS;
}

int course_db_is_connected(void)
{
    return course_connection && mysql_ping(course_connection) == 0;
}

int course_db_load_all_data(void)
{
    MYSQL_RES *res = NULL;
    MYSQL_ROW row;
    struct Course c;
    struct Offering o;
    int rc = COURSE_ERROR;

    if (!course_db_is_connected()) return COURSE_ERROR;
    course_data_cleanup();

    if (mysql_query(course_connection,
        "SELECT id,code,title,department_id,duration_weeks,status "
        "FROM courses ORDER BY id") != 0) goto done;
    res = mysql_store_result(course_connection);
    if (!res || mysql_num_rows(res) > MAX_COURSES) goto done;
    while ((row = mysql_fetch_row(res)) != NULL) {
        memset(&c, 0, sizeof(c));
        c.id = atoi(row[0]);
        snprintf(c.code, sizeof(c.code), "%s", row[1]);
        snprintf(c.title, sizeof(c.title), "%s", row[2]);
        c.department_id = atoi(row[3]);
        c.duration_weeks = atoi(row[4]);
        c.status = atoi(row[5]);
        if (course_data_add_course(&c) != COURSE_SUCCESS) goto done;
    }
    mysql_free_result(res); res = NULL;

    if (mysql_query(course_connection,
        "SELECT id,course_id,term,fee,capacity,opens_on,closes_on,status "
        "FROM offerings ORDER BY id") != 0) goto done;
    res = mysql_store_result(course_connection);
    if (!res || mysql_num_rows(res) > MAX_OFFERINGS) goto done;
    while ((row = mysql_fetch_row(res)) != NULL) {
        memset(&o, 0, sizeof(o));
        o.id = atoi(row[0]);
        o.course_id = atoi(row[1]);
        snprintf(o.term, sizeof(o.term), "%s", row[2]);
        o.fee = atof(row[3]);
        o.capacity = atoi(row[4]);
        snprintf(o.opens_on, sizeof(o.opens_on), "%s", row[5]);
        snprintf(o.closes_on, sizeof(o.closes_on), "%s", row[6]);
        o.status = atoi(row[7]);
        if (course_data_add_offering(&o) != COURSE_SUCCESS) goto done;
    }
    mysql_free_result(res); res = NULL;

    if (mysql_query(course_connection,
        "SELECT id,offering_id,amount,since_date FROM fee_history "
        "ORDER BY offering_id,since_date,id") != 0) goto done;
    res = mysql_store_result(course_connection);
    if (!res) goto done;
    while ((row = mysql_fetch_row(res)) != NULL) {
        if (course_data_add_fee_revision(atoi(row[0]), atoi(row[1]),
                atof(row[2]), row[3]) != COURSE_SUCCESS) goto done;
    }
    rc = COURSE_SUCCESS;

done:
    if (res) mysql_free_result(res);
    if (rc != COURSE_SUCCESS) {
        fprintf(stderr, "Could not load Course Catalogue data: %s\n",
                mysql_error(course_connection));
        course_data_cleanup();
    } else {
        printf("\nDatabase records loaded successfully!\n");
        printf("Courses loaded: %d\n", course_data_get_course_count());
        printf("Offerings loaded: %d\n", course_data_get_offering_count());
    }
    return rc;
}

int course_db_insert_course(struct Course *c)
{
    char q[1024], ec[CODE_LENGTH * 2 + 1], et[TITLE_LENGTH * 2 + 1];
    if (!course_db_is_connected() || !c) return COURSE_ERROR;
    mysql_real_escape_string(course_connection, ec, c->code, strlen(c->code));
    mysql_real_escape_string(course_connection, et, c->title, strlen(c->title));
    snprintf(q, sizeof(q),
        "INSERT INTO courses(code,title,department_id,duration_weeks,status)"
        " VALUES('%s','%s',%d,%d,%d)",
        ec, et, c->department_id, c->duration_weeks, c->status);
    if (mysql_query(course_connection, q) != 0) {
        fprintf(stderr, "Course insert failed: %s\n", mysql_error(course_connection));
        return COURSE_ERROR;
    }
    c->id = (int)mysql_insert_id(course_connection);
    return COURSE_SUCCESS;
}

int course_db_get_course(int id, struct Course *c)
{
    char q[256]; MYSQL_RES *r; MYSQL_ROW row;
    if (!course_db_is_connected() || !c || id <= 0) return COURSE_ERROR;
    snprintf(q, sizeof(q), "SELECT id,code,title,department_id,duration_weeks,status FROM courses WHERE id=%d", id);
    if (mysql_query(course_connection, q) != 0) return COURSE_ERROR;
    r = mysql_store_result(course_connection);
    if (!r) return COURSE_ERROR;
    row = mysql_fetch_row(r);
    if (!row) { mysql_free_result(r); return COURSE_ERROR; }
    memset(c, 0, sizeof(*c));
    c->id=atoi(row[0]); snprintf(c->code,sizeof(c->code),"%s",row[1]);
    snprintf(c->title,sizeof(c->title),"%s",row[2]);
    c->department_id=atoi(row[3]); c->duration_weeks=atoi(row[4]); c->status=atoi(row[5]);
    mysql_free_result(r); return COURSE_SUCCESS;
}

int course_db_insert_offering(struct Offering *o)
{
    char q[1024], et[TERM_LENGTH * 2 + 1];
    if (!course_db_is_connected() || !o) return COURSE_ERROR;
    mysql_real_escape_string(course_connection, et, o->term, strlen(o->term));
    snprintf(q, sizeof(q),
        "INSERT INTO offerings(course_id,term,fee,capacity,opens_on,closes_on,status)"
        " VALUES(%d,'%s',%.2f,%d,'%s','%s',%d)",
        o->course_id, et, o->fee, o->capacity, o->opens_on, o->closes_on, o->status);
    if (mysql_query(course_connection, q) != 0) {
        fprintf(stderr, "Offering insert failed: %s\n", mysql_error(course_connection));
        return COURSE_ERROR;
    }
    o->id = (int)mysql_insert_id(course_connection);
    return COURSE_SUCCESS;
}

int course_db_get_offering(int id, struct Offering *o)
{
    char q[256]; MYSQL_RES *r; MYSQL_ROW row;
    if (!course_db_is_connected() || !o || id <= 0) return COURSE_ERROR;
    snprintf(q, sizeof(q), "SELECT id,course_id,term,fee,capacity,opens_on,closes_on,status FROM offerings WHERE id=%d", id);
    if (mysql_query(course_connection, q) != 0) return COURSE_ERROR;
    r = mysql_store_result(course_connection);
    if (!r) return COURSE_ERROR;
    row = mysql_fetch_row(r);
    if (!row) { mysql_free_result(r); return COURSE_ERROR; }
    memset(o, 0, sizeof(*o));
    o->id=atoi(row[0]); o->course_id=atoi(row[1]);
    snprintf(o->term,sizeof(o->term),"%s",row[2]); o->fee=atof(row[3]);
    o->capacity=atoi(row[4]); snprintf(o->opens_on,sizeof(o->opens_on),"%s",row[5]);
    snprintf(o->closes_on,sizeof(o->closes_on),"%s",row[6]); o->status=atoi(row[7]);
    mysql_free_result(r); return COURSE_SUCCESS;
}

int course_db_update_capacity(int id, int capacity)
{
    char q[256];
    if (!course_db_is_connected() || id <= 0 || capacity <= 0) return COURSE_ERROR;
    snprintf(q,sizeof(q),"UPDATE offerings SET capacity=%d WHERE id=%d",capacity,id);
    if (mysql_query(course_connection,q)!=0 || mysql_affected_rows(course_connection)==0)
        return COURSE_ERROR;
    return COURSE_SUCCESS;
}

int course_db_update_fee(int id, double fee)
{
    char q[256];
    if (!course_db_is_connected() || id <= 0 || fee < 0) return COURSE_ERROR;
    snprintf(q,sizeof(q),"UPDATE offerings SET fee=%.2f WHERE id=%d",fee,id);
    if (mysql_query(course_connection,q)!=0 || mysql_affected_rows(course_connection)==0)
        return COURSE_ERROR;
    return COURSE_SUCCESS;
}

int course_db_insert_fee_revision(struct FeeHistory *fee)
{
    char q[512];
    if (!course_db_is_connected() || !fee || fee->offering_id <= 0 ||
        fee->amount < 0 || !course_rules_valid_date(fee->since_date))
        return COURSE_ERROR;
    snprintf(q,sizeof(q),
        "INSERT INTO fee_history(offering_id,amount,since_date) VALUES(%d,%.2f,'%s')",
        fee->offering_id,fee->amount,fee->since_date);
    if (mysql_query(course_connection,q)!=0) {
        fprintf(stderr,"Fee revision insert failed: %s\n",mysql_error(course_connection));
        return COURSE_ERROR;
    }
    fee->id=(int)mysql_insert_id(course_connection);
    return COURSE_SUCCESS;
}

int course_db_close_offering(int id)
{
    char q[256];
    if (!course_db_is_connected() || id <= 0) return COURSE_ERROR;
    snprintf(q,sizeof(q),"UPDATE offerings SET status=0 WHERE id=%d",id);
    if (mysql_query(course_connection,q)!=0 || mysql_affected_rows(course_connection)==0)
        return COURSE_ERROR;
    return COURSE_SUCCESS;
}

void course_db_disconnect(void)
{
    if (course_connection) {
        mysql_close(course_connection);
        course_connection = NULL;
        printf("MySQL connection closed.\n");
    }
}
