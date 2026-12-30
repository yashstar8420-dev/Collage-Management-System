#include "unit.h"
#include <stdio.h>
int unit_seed_demo(sqlite3 *db){
 const char *sql=
 "INSERT OR IGNORE INTO departments(code,name,office) VALUES('CSE','Computer Science','Block A-101'),('ECE','Electronics','Block B-202');"
 "INSERT OR IGNORE INTO faculty(id,name,department_id,status) VALUES(1,'Asha Rao',1,'ACTIVE'),(2,'Vikram Shah',2,'ACTIVE');"
 "INSERT OR IGNORE INTO students(id,name,department_id,term,status) VALUES(1,'Student One',1,'2026-FALL','ACTIVE'),(2,'Student Two',2,'2026-FALL','ACTIVE');"
 "INSERT OR IGNORE INTO courses(id,code,title,department_id,term,status) VALUES(1,'CS101','Programming',1,'2026-FALL','ACTIVE'),(2,'EC101','Circuits',2,'2026-FALL','ACTIVE');";
 return unit_exec(db,sql);
}
