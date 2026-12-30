#ifndef REPORTS_H
#define REPORTS_H

typedef struct { char income[32], expense[32], savings[32]; } Totals;

int  get_totals(int year, int month, Totals *out);        /* month 0 = whole year */
int  get_month_table(int year, Totals table[12]);
void period_range(int year, int month, char *from, char *to);
void report_monthly(void);
void report_yearly(void);
void report_overall(void);
#endif
