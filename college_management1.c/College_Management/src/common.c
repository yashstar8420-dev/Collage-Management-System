#include "internal.h"
#include <ctype.h>
extern int course_rules_valid_date(const char *);
extern int exam_validate_datetime(const char *);
int valid_text(const char *s,size_t max){
    if(!s||!s[0]||strlen(s)>max)return 0;
    for(;*s;s++)if(!isspace((unsigned char)*s))return 1;
    return 0;
}
int valid_date(const char *s){return course_rules_valid_date(s);}
int valid_datetime(const char *s){return exam_validate_datetime(s);}
int active_student(Db *d,int i){return HAS(d,"SELECT COUNT(*) FROM students WHERE id=? AND status='active'",I(i));}
int active_faculty(Db *d,int i){return HAS(d,"SELECT COUNT(*) FROM faculty WHERE id=? AND status='active'",I(i));}
int active_unit(Db *d,int i){return HAS(d,"SELECT COUNT(*) FROM departments WHERE id=? AND status='active'",I(i));}
int confirmed_count(Db *d,int i){return (int)VAL(d,"SELECT COUNT(*) FROM registrations WHERE offering_id=? AND status='confirmed'",I(i));}
int id_last(Db *d){return (int)d->last_id;}
