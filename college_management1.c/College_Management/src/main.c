#include "college.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static void print_rows(Rows *r){
 for(size_t i=0;i<r->rows;i++){for(size_t j=0;j<r->cols;j++)printf("%s%s",j?"\t":"",str(r,i,j));puts("");}
}
int main(int argc,char **argv){
 if(argc<2){fprintf(stderr,"Usage: college init | demo | verify | report MODULE 1..3 | summary TERM [DEPT] | module-test MODULE|all | modules | menu\n");return 2;}
 if(!strcmp(argv[1],"modules")&&argc==2){terminal_modules();return 0;}
 Db d;const char *path=getenv("CMS_SQLITE_PATH");
 if(!db_open(&d,path)){fprintf(stderr,"Connection failed: %s\n",d.error);return 1;}
 Status s=OK;Rows r={0};
 if(!strcmp(argv[1],"menu")&&argc==2){s=terminal_menu(&d);}
 else if(!strcmp(argv[1],"init")){
 #ifdef CMS_MYSQL
  s=db_file(&d,"sql/setup.sql")?seed_demo(&d):DB_ERROR;
 #else
  s=db_file(&d,"sql/setup_sqlite.sql")?seed_demo(&d):DB_ERROR;
 #endif
 }else if(!strcmp(argv[1],"demo")){
  if(SCALAR(&d,"SELECT COUNT(*) FROM departments")>0){fprintf(stderr,"Demo requires a fresh initialized LAB database. It never deletes existing data.\n");s=CONFLICT;}
  else s=demo_run(&d);
 }else if(!strcmp(argv[1],"verify")){
  s=summary_aggregate(&d,"DEMO-2030",0,&r);
  if(s==OK&&(r.rows!=1||cell(&r,0,2)!=1||cell(&r,0,4)!=3||cell(&r,0,5)!=4||cell(&r,0,6)!=100000||cell(&r,0,7)!=20000||cell(&r,0,8)!=80000))s=CONFLICT;
  if(s==OK){puts("Restart verification: confirmed=1 attendance=3/4 assessed=1000 credited=200 collected=800");print_rows(&r);}
 }else if(!strcmp(argv[1],"module-test")&&argc==3){
  char *end=NULL;long id=strtol(argv[2],&end,10);
  if(!strcmp(argv[2],"all"))s=module_tests(&d,0);
  else if(!end||*end||id<21||id>41)s=INVALID;
  else s=module_tests(&d,(int)id);
 }else if(!strcmp(argv[1],"report")&&argc==4){s=report_module(&d,atoi(argv[2]),atoi(argv[3]),&r);if(s==OK)print_rows(&r);}
 else if(!strcmp(argv[1],"summary")&&argc>=3){s=summary_aggregate(&d,argv[2],argc>3?atoi(argv[3]):0,&r);if(s==OK)print_rows(&r);}
 else s=INVALID;
 rows_free(&r);if(s!=OK)fprintf(stderr,"%s: %s\n",status_name(s),d.error);db_close(&d);return s==OK?0:1;
}
