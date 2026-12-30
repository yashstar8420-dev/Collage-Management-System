#include "internal.h"
Status campus_modules_search(const char *query,int *matches,size_t max,size_t *count){
 if(!query||!matches||!count)return INVALID;
 *count=0;
 for(int i=0;i<21;i++)if(strstr(campus_modules[i].title,query)||strstr(campus_modules[i].prefix,query)){
  if(*count==max)return CONFLICT;
  matches[(*count)++]=campus_modules[i].number;
 }
 return OK;
}
