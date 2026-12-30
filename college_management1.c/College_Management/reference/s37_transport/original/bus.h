#ifndef BUS_H
#define BUS_H
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <mysql.h>
#define BUS_SUCCESS 0
#define BUS_INVALID 1
#define BUS_NOT_FOUND 2
#define BUS_CONFLICT 3
#define BUS_DB_ERROR 4
typedef struct {int id; char label[100],direction[20];} BusRoute;
typedef struct BusStop {int id,route_id,position; char name[100],dep_time[10]; struct BusStop *prev,*next;} BusStop;
typedef struct {int id,route_id; char vehicle[50],term[30]; int capacity;} BusTrip;
typedef struct {int id,trip_id,student_id,stop_id,seat; char status[20];} BusPass;
typedef struct BusWaitNode {int pass_id,student_id; struct BusWaitNode *next;} BusWaitNode;
typedef struct {BusWaitNode *front,*rear;} BusQueue;
MYSQL *bus_connect(void); void bus_disconnect(MYSQL *db);
int bus_add_stop_node(BusStop **head,BusStop stop); void bus_display_stops(BusStop *head); void bus_display_reverse(BusStop *head); void bus_free_stops(BusStop **head);
void bus_queue_init(BusQueue *q); int bus_enqueue(BusQueue *q,int pass_id,int student_id); int bus_dequeue(BusQueue *q); void bus_free_queue(BusQueue *q);
int bus_valid_capacity(int capacity); void bus_seat_report(MYSQL *db);
int bus_create_route(MYSQL*,const char*,const char*);
int bus_add_stop(MYSQL*,int,int,const char*,const char*);
int bus_create_trip(MYSQL*,int,const char*,const char*,int);
int bus_reserve(MYSQL*,int,int,int,int,int*);
int bus_cancel(MYSQL*,int); int bus_transfer(MYSQL*,int,int,int);
void bus_show(MYSQL*); int bus_input(const char*,char*,size_t); int bus_number(const char*);
void bus_list(MYSQL*,const char*); void bus_stops(MYSQL*,int);
/* Internal helpers: prepared writes, integer-only generated reads. */
int bus_write(MYSQL*,const char*,int,const char**);
int bus_exec(MYSQL*,const char*); int bus_scalar(MYSQL*,const char*);
int bus_lock_trip(MYSQL*,int); int bus_eligible(MYSQL*,int,int,int);
int bus_free_seat(MYSQL*,int,int); int bus_finish(MYSQL*,int);
#endif
