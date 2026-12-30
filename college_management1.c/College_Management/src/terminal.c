
#include "college.h"
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static const char *report_names[21][3] = {
    {"Module launches", "Failed launches", "Role configuration"},
    {"Users by role", "Permission denials", "Inactive accounts"},
    {"Student cohorts", "Paused students", "Missing contact details"},
    {"Teaching workload", "Faculty unavailability", "Unstaffed offerings"},
    {"Faculty by department", "Course counts", "Pending transfer requests"},
    {"Remaining seats", "Fee revisions", "Closed offerings"},
    {"Applications by intake", "Incomplete documents", "Converted applications"},
    {"Registration occupancy", "Waitlist counts", "Cancellations by term"},
    {"Attendance totals", "Unmarked attendance", "Low attendance"},
    {"Unassigned exam candidates", "Invigilator conflicts", "Candidate status"},
    {"Missing scores", "Average verified marks", "Score edit counts"},
    {"Grade distribution", "Published rankings", "Unverified candidates"},
    {"Payments by day", "Outstanding fees by term", "Scholarship credits"},
    {"Remaining scholarship budget", "Waiting applications", "Approved awards"},
    {"Book circulation", "Overdue loans", "Student fines"},
    {"Bed occupancy", "Waiting students", "Beds under inspection"},
    {"Trip occupancy", "Confirmed seat assignments", "Waiting passengers"},
    {"Applications by drive", "Accepted offers", "Selected students"},
    {"Event attendance percentage", "Events by venue", "Issued certificates"},
    {"Unresolved complaints", "Resolved complaints", "Reopened tickets"},
    {"Attendance by department", "Assessment balances", "Accepted placements"}
};

void terminal_modules(void)
{
    puts("\n================ COLLEGE MODULES ================");

    for (int i = 0; i < 21; i++)
    {
        printf("%2d - %s\n",
               campus_modules[i].number,
               campus_modules[i].title);
    }

    puts("--------------------------------------------------");
}

static int prompt(const char *message, char *line, size_t size)
{
    fputs(message, stdout);
    fflush(stdout);

    if (!fgets(line, (int)size, stdin))
        return 0;

    if (!strchr(line, '\n') && !feof(stdin))
    {
        int ch;

        while ((ch = getchar()) != '\n' && ch != EOF)
        {
        }

        line[0] = '\0';
        return 1;
    }

    line[strcspn(line, "\r\n")] = '\0';

    return 1;
}

static int number(const char *s, int low, int high, int *out)
{
    char *end;
    long n = strtol(s, &end, 10);

    if (end == s)
        return 0;

    while (isspace((unsigned char)*end))
        end++;

    if (*end || n < low || n > high)
        return 0;

    *out = (int)n;

    return 1;
}

static void display(const Rows *r)
{
    if (!r->rows)
    {
        puts("(No matching records.)");
        return;
    }

    for (size_t i = 0; i < r->rows; i++)
    {
        for (size_t j = 0; j < r->cols; j++)
        {
            printf("%s%s", j ? " | " : "", str(r, i, j));
        }

        putchar('\n');
    }

    printf("Rows: %zu\n", r->rows);
}

static void reset_read_error(Db *d)
{
    d->failed = 0;
    d->error[0] = '\0';
}

static void show_report(Db *d, int module, int report)
{
    Rows rows = {0};

    reset_read_error(d);

    printf("\nModule %d: %s | %s\n",
           module,
           campus_modules[module - 1].title,
           report_names[module - 1][report - 1]);

    Status s = report_module(d, module, report, &rows);

    if (s == OK)
        display(&rows);
    else
        fprintf(stderr, "%s: %s\n", status_name(s), d->error);

    rows_free(&rows);
}

Status terminal_menu(Db *d)
{
    char line[128];

    for (;;)
    {
        terminal_modules();

        puts("Select a module number to view its reports.");
        puts("S - College summary | T - Run module checks | Q - Exit");

        if (!prompt("Select: ", line, sizeof line))
            return OK;

        if (!strcmp(line, "q") || !strcmp(line, "Q"))
            return OK;

        if (!strcmp(line, "s") || !strcmp(line, "S"))
        {
            char term[64];

            if (!prompt("Term [DEMO-2030]: ", term, sizeof term))
                return OK;

            if (!*term)
                strcpy(term, "DEMO-2030");

            Rows r = {0};

            reset_read_error(d);

            Status s = summary_aggregate(d, term, 0, &r);

            if (s == OK)
            {
                puts("department ID | department code | confirmed registrations | "
                     "distinct students | present | sessions | assessed (paise) | "
                     "credits (paise) | payments (paise) | published results | placements");

                display(&r);
            }
            else
            {
                fprintf(stderr, "%s: %s\n", status_name(s), d->error);
            }

            rows_free(&r);

            continue;
        }

        if (!strcmp(line, "t") || !strcmp(line, "T"))
        {
            reset_read_error(d);

            Status s = module_tests(d, 0);

            if (s != OK)
                puts("Module checks require the original fictional demonstration data.");

            continue;
        }

        int module;

        if (!number(line, 1, 21, &module))
        {
            puts("Enter a number from 1 to 21, S, T or Q.");
            continue;
        }

        for (;;)
        {
            printf("\nModule %d: %s\n",
                   module,
                   campus_modules[module - 1].title);

            for (int i = 0; i < 3; i++)
            {
                printf("%d - %s\n",
                       i + 1,
                       report_names[module - 1][i]);
            }

            puts("0 - Back");

            if (!prompt("Report: ", line, sizeof line))
                return OK;

            int report;

            if (!number(line, 0, 3, &report))
            {
                puts("Select 0, 1, 2 or 3.");
                continue;
            }

            if (!report)
                break;

            show_report(d, module, report);
        }
    }
}
