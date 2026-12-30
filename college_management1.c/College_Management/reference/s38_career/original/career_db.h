#ifndef CAREER_DB_H
#define CAREER_DB_H

#include "career.h"
#include <mysql.h>

typedef struct {
    MYSQL *connection;
} CareerDB;

CareerResult career_db_connect(
    CareerDB *db,
    const char *host,
    const char *user,
    const char *password,
    const char *database,
    unsigned int port
);

void career_db_disconnect(CareerDB *db);

CareerResult career_db_save_student(
    CareerDB *db,
    const CareerStudentInfo *student
);

CareerResult career_db_save_drive(
    CareerDB *db,
    const CareerDrive *drive,
    const int department_ids[],
    size_t department_count
);

CareerResult career_db_save_application(
    CareerDB *db,
    const CareerApplication *application
);

CareerResult career_db_update_application_status(
    CareerDB *db,
    int application_id,
    CareerApplicationStatus status
);

CareerResult career_db_save_interview_slot(
    CareerDB *db,
    int drive_id,
    const CareerInterviewSlot *slot
);

CareerResult career_db_log_round(
    CareerDB *db,
    int application_id,
    const char *stage,
    int slot_id,
    const char *outcome,
    int capacity
);

CareerResult career_db_save_offer(
    CareerDB *db,
    const CareerOffer *offer
);

CareerResult career_db_update_offer_status(
    CareerDB *db,
    int offer_id,
    CareerOfferStatus status
);

CareerResult career_db_load(
    CareerDB *db,
    CareerStore *store
);

CareerResult career_db_student(
    int id,
    CareerStudentInfo *student
);

void career_db_attach(CareerDB *db);

CareerResult career_persist_drive(
    CareerStore *,
    const CareerDrive *,
    const int *,
    size_t,
    int *
);

CareerResult career_persist_apply(
    CareerStore *,
    int,
    const CareerStudentInfo *,
    const char *,
    int *
);

CareerResult career_persist_progress(
    CareerStore *,
    int,
    CareerApplicationStatus
);

CareerResult career_persist_slot(
    CareerStore *,
    const CareerInterviewSlot *
);

CareerResult career_persist_schedule(
    CareerStore *,
    int
);

CareerResult career_persist_release(
    CareerStore *,
    int
);

CareerResult career_persist_offer(
    CareerStore *,
    int,
    int *
);

CareerResult career_persist_offer_status(
    CareerStore *,
    int,
    CareerOfferStatus
);

#endif