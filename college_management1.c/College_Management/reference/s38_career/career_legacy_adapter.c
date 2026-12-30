#include "original/career.h"
#include <string.h>
int legacy_career_transition(const char *old,const char *next){
    const char *stages[]={"applied","shortlisted","interviewed","selected","rejected","withdrawn"};
    int a=-1,b=-1;
    for(int i=0;i<6;i++){if(!strcmp(old,stages[i]))a=i;if(!strcmp(next,stages[i]))b=i;}
    return a>=0&&b>=0&&career_validate_application_transition((CareerApplicationStatus)a,(CareerApplicationStatus)b)==CAREER_SUCCESS;
}
