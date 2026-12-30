
#include "internal.h"

const Module campus_modules[21] = {
    {1, "Application & integration", "campus"},
    {2, "User management", "account"},
    {3, "Student records", "student"},
    {4, "Faculty records", "faculty"},
    {5, "Departments", "unit"},
    {6, "Course catalogue", "course"},
    {7, "Admissions", "admit"},
    {8, "Course registration", "reg"},
    {9, "Attendance", "attendance"},
    {10, "Examination planning", "exam"},
    {11, "Marks management", "marks"},
    {12, "Results & rankings", "result"},
    {13, "Fee ledger", "fees"},
    {14, "Scholarships", "award"},
    {15, "Library circulation", "library"},
    {16, "Hostel accommodation", "hostel"},
    {17, "Transport passes", "bus"},
    {18, "Placement drives", "career"},
    {19, "Campus events", "event"},
    {20, "Complaint desk", "ticket"},
    {21, "College reports", "summary"}
};

Status campus_login(Db *d, Campus *c,
                    const char *alias, const char *term)
{
    if (!c || !TEXT(alias) || !TERM(term))
        return INVALID;

    campus_logout(c);

    int id = (int)VAL(
        d,
        "SELECT id FROM accounts WHERE alias=? AND status='active'",
        S(alias)
    );

    if (!id)
        return d->failed ? DB_ERROR : DENIED;

    c->account = id;

    snprintf(c->term, sizeof c->term, "%s", term);

    return OK;
}

void campus_logout(Campus *c)
{
    if (c)
        memset(c, 0, sizeof *c);
}

Status campus_route(Db *d, Campus *c,
                    int module, int edit, int target)
{
    if (!c || !c->account || module < 1 || module > 21)
        return INVALID;

    Status s = account_permit(
        d, c->account, module, edit, target
    );

    if (!RUN(
        d,
        "INSERT INTO screen_log(account_id,module_no,term,outcome) "
        "VALUES(?,?,?,?)",
        I(c->account),
        I(module),
        S(c->term),
        S(status_name(s))
    ))
        return DB_ERROR;

    if (s == OK)
    {
        if (c->depth == 64)
            return CONFLICT;

        c->history[c->depth] = module;
        c->records[c->depth] = target;
        c->depth++;
    }

    return s;
}

Status campus_resume(Db *d, Campus *c,
                     int *module, int *target)
{
    if (!c || !module || !target || c->depth < 2)
        return MISSING;

    c->depth--;

    int i = c->depth - 1;

    Status s = account_permit(
        d,
        c->account,
        c->history[i],
        0,
        c->records[i]
    );

    if (s == OK)
    {
        *module = c->history[i];
        *target = c->records[i];
    }

    return s;
}

Status campus_pin(Db *d, Campus *c,
                  int module, int position)
{
    if (!c || !c->account || position < 0 ||
        module < 1 || module > 21)
        return INVALID;

    if (account_permit(d, c->account, module, 0, 0) != OK)
        return DENIED;

    START(d);

    WRITE(
        d,
        "DELETE FROM campus_pins WHERE account_id=? AND module_no=?",
        I(c->account),
        I(module)
    );

    WRITE(
        d,
        "INSERT INTO campus_pins(account_id,module_no,position) "
        "VALUES(?,?,?)",
        I(c->account),
        I(module),
        I(position)
    );

    END(d, OK);
}
