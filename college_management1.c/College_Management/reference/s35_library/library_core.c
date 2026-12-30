#include "internal.h"
static long days(const char *s){
 int y=atoi(s),m=atoi(s+5),d=atoi(s+8);y-=m<=2;int era=y/400,yo=y-era*400;int mp=m+(m>2?-3:9);
 return era*146097L+yo*365+yo/4-yo/100+(153*mp+2)/5+d-1;
}
Status library_book(Db *d,const char *code,const char *title,const char *author){
 if(!valid_text(code,32)||!TEXT(title)||!TEXT(author))return INVALID;
 START(d);CHECK(d,!HAS(d,"SELECT COUNT(*) FROM books WHERE code=?",S(code)),CONFLICT);
 WRITE(d,"INSERT INTO books(code,title,author) VALUES(?,?,?)",S(code),S(title),S(author));END(d,OK);
}
Status library_copy(Db *d,int book,const char *tag){
 if(!valid_text(tag,32))return INVALID;
 START(d);CHECK(d,HAS(d,"SELECT COUNT(*) FROM books WHERE id=?",I(book)),MISSING);CHECK(d,!HAS(d,"SELECT COUNT(*) FROM copies WHERE tag=?",S(tag)),CONFLICT);
 WRITE(d,"INSERT INTO copies(book_id,tag) VALUES(?,?)",I(book),S(tag));END(d,OK);
}
Status library_hold(Db *d,int book,int stu,int cancel){
 START(d);CHECK(d,active_student(d,stu)&&HAS(d,"SELECT COUNT(*) FROM books WHERE id=?",I(book)),MISSING);
 if(cancel){WRITE(d,"UPDATE holds SET status='cancelled' WHERE book_id=? AND student_id=? AND status='waiting'",I(book),I(stu));}
 else{CHECK(d,!HAS(d,"SELECT COUNT(*) FROM holds WHERE book_id=? AND student_id=?",I(book),I(stu)),CONFLICT);WRITE(d,"INSERT INTO holds(book_id,student_id) VALUES(?,?)",I(book),I(stu));}
 END(d,OK);
}
Status library_issue(Db *d,int copy,int stu,const char *today,const char *due,int limit){
 if(!valid_date(today)||!valid_date(due)||strcmp(today,due)>=0||limit<1)return INVALID;
 START(d);int book=(int)VAL(d,"SELECT book_id FROM copies WHERE id=? AND status='free'",I(copy));CHECK(d,book&&active_student(d,stu),CONFLICT);
 CHECK(d,VAL(d,"SELECT COUNT(*) FROM loans WHERE student_id=? AND returned_on IS NULL",I(stu))<limit,CONFLICT);
 int first=(int)VAL(d,"SELECT h.student_id FROM holds h JOIN students s ON s.id=h.student_id WHERE h.book_id=? AND h.status='waiting' AND s.status='active' ORDER BY h.requested_at,h.id LIMIT 1",I(book));
 CHECK(d,!first||first==stu,CONFLICT);
 WRITE(d,"INSERT INTO loans(copy_id,student_id,due_on,issued_on) VALUES(?,?,?,?)",I(copy),I(stu),S(due),S(today));
 WRITE(d,"UPDATE copies SET status='loaned' WHERE id=?",I(copy));
 WRITE(d,"UPDATE holds SET status='fulfilled' WHERE book_id=? AND student_id=? AND status='waiting'",I(book),I(stu));END(d,OK);
}
Status library_renew(Db *d,int loan,const char *due){
 if(!valid_date(due))return INVALID;
 START(d);CHECK(d,HAS(d,"SELECT COUNT(*) FROM loans WHERE id=? AND returned_on IS NULL AND due_on<?",I(loan),S(due)),CONFLICT);
 CHECK(d,!HAS(d,"SELECT COUNT(*) FROM holds h JOIN copies c ON c.book_id=h.book_id JOIN loans l ON l.copy_id=c.id WHERE l.id=? AND h.status='waiting' AND h.student_id<>l.student_id",I(loan)),CONFLICT);
 WRITE(d,"UPDATE loans SET due_on=? WHERE id=?",S(due),I(loan));END(d,OK);
}
Status library_return_copy(Db *d,int loan,const char *date,Money daily){
 if(!valid_date(date)||!CASH(daily))return INVALID;
 START(d);Rows r={0};GET(d,&r,"SELECT copy_id,due_on,issued_on FROM loans WHERE id=? AND returned_on IS NULL",I(loan));int copy=(int)cell(&r,0,0);long diff=copy?days(date)-days(str(&r,0,1)):0;int good=strcmp(date,str(&r,0,2))>=0;rows_free(&r);
 CHECK(d,copy&&good,CONFLICT);
 CHECK(d,diff<=0||daily<=999999999999LL/diff,INVALID);
 WRITE(d,"UPDATE loans SET returned_on=?,fine=? WHERE id=?",S(date),I(diff>0?diff*daily:0),I(loan));
 WRITE(d,"UPDATE copies SET status='free' WHERE id=?",I(copy));END(d,OK);
}
