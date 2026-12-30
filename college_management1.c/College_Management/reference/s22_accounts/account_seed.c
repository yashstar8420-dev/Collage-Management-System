#include "internal.h"

Status seed_demo(Db *d)
{
    START(d);

    if (!HAS(d, "SELECT COUNT(*) FROM accounts WHERE alias='demo_admin'"))
        WRITE(d, "INSERT INTO accounts(alias,role,status) VALUES(?,'admin','active')", S("demo_admin"));

    const char *roles[] = {"admin", "faculty", "student"};

    for (int i = 0; i < 3; i++) {
        for (int m = 1; m <= 21; m++) {
            if (!HAS(d, "SELECT COUNT(*) FROM campus_rights WHERE role=? AND module_no=?",
                     S(roles[i]), I(m))) {
                int can_read = i < 2 || m == 3 || m == 8 || m == 9 ||
                               m == 10 || m == 12 || m == 13 || m == 14 ||
                               (m >= 15 && m <= 20);
                int can_edit = i == 0 ||
                               (i == 1 && (m == 4 || m == 9 || m == 10 || m == 11));

                WRITE(d,
                      "INSERT INTO campus_rights(role,module_no,can_read,can_edit) VALUES(?,?,?,?)",
                      S(roles[i]), I(m), I(can_read), I(can_edit));
            }
        }
    }

    END(d, OK);
}
