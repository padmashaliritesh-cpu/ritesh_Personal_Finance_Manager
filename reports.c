#include <stdio.h>
#include <stdlib.h>
#include "database.h"
#include "reports.h"
#include "transactions.h"
#include "utilities.h"

#define SUMS "COALESCE(SUM(CASE WHEN type='INCOME' THEN amount END), 0.00), " \
             "COALESCE(SUM(CASE WHEN type='EXPENSE' THEN amount END), 0.00), " \
             "COALESCE(SUM(CASE WHEN type='INCOME' THEN amount ELSE -amount END), 0.00)"

/* First and last date of a month (or of a year when month is 0). */
void period_range(int year, int month, char *from, char *to)
{
    int days[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    if ((year % 4 == 0 && year % 100 != 0) || year % 400 == 0)
        days[1] = 29;
    snprintf(from, 16, "%04d-%02d-01", year, month ? month : 1);
    snprintf(to, 16, "%04d-%02d-%02d", year, month ? month : 12,
             month ? days[month - 1] : 31);
}

static void save_totals(char cols[][COL_SIZE], void *ctx)
{
    Totals *t = ctx;
    snprintf(t->income, sizeof t->income, "%.31s", cols[0]);
    snprintf(t->expense, sizeof t->expense, "%.31s", cols[1]);
    snprintf(t->savings, sizeof t->savings, "%.31s", cols[2]);
}

int get_totals(int year, int month, Totals *out)
{
    char from[16], to[16];
    const char *p[] = {from, to};
    period_range(year, month, from, to);
    return db_query("SELECT " SUMS " FROM transactions WHERE txn_date BETWEEN ? AND ?",
                    p, 2, save_totals, out) == 1;
}

static void save_month(char cols[][COL_SIZE], void *ctx)
{
    Totals *table = ctx;
    int m = atoi(cols[0]);
    if (m >= 1 && m <= 12)
        save_totals(cols + 1, &table[m - 1]);
}

int get_month_table(int year, Totals table[12])
{
    char from[16], to[16];
    const char *p[] = {from, to};
    int i;
    for (i = 0; i < 12; i++) {          /* empty months stay zero */
        snprintf(table[i].income, sizeof table[i].income, "0.00");
        snprintf(table[i].expense, sizeof table[i].expense, "0.00");
        snprintf(table[i].savings, sizeof table[i].savings, "0.00");
    }
    period_range(year, 0, from, to);
    return db_query("SELECT MONTH(txn_date), " SUMS " FROM transactions "
                    "WHERE txn_date BETWEEN ? AND ? GROUP BY MONTH(txn_date)",
                    p, 2, save_month, table) >= 0;
}

static void print_category(char cols[][COL_SIZE], void *ctx)
{
    (void)ctx;
    printf("  %-28s %15s   (%s entries)\n", cols[0], cols[1], cols[2]);
}

static void category_summary(const char *title, const char *type,
                             const char *from, const char *to)
{
    const char *p[] = {type, from, to};
    printf("\n%s\n", title);
    if (db_query("SELECT c.name, SUM(t.amount), COUNT(*) FROM transactions t "
                 "JOIN categories c ON c.id = t.category_id "
                 "WHERE t.type = ? AND t.txn_date BETWEEN ? AND ? "
                 "GROUP BY c.id, c.name ORDER BY SUM(t.amount) DESC",
                 p, 3, print_category, NULL) == 0)
        printf("  No records.\n");
}

static void print_totals(const Totals *t)
{
    printf("\nFINANCIAL SUMMARY (INR)\n");
    printf("  %-28s %15s\n", "Total Income", t->income);
    printf("  %-28s %15s\n", "Total Expenditure", t->expense);
    printf("  %-28s %15s\n", "Net Savings", t->savings);
}

static void monthly(int year, int month)
{
    char from[16], to[16];
    const char *p[] = {from, to};
    Totals t;

    if (!get_totals(year, month, &t))
        return;
    period_range(year, month, from, to);
    printf("\n===== PERSONAL FINANCIAL REPORT: %s %d =====\n", month_name(month), year);
    category_summary("INCOME SUMMARY", "INCOME", from, to);
    category_summary("EXPENDITURE SUMMARY", "EXPENSE", from, to);
    print_totals(&t);
    printf("\nTRANSACTION DETAILS");
    print_txn_header();
    if (db_query(TXN_SELECT "WHERE t.txn_date BETWEEN ? AND ? ORDER BY t.txn_date, t.id",
                 p, 2, print_txn_row, NULL) == 0)
        printf("No transactions in this month.\n");
}

void report_monthly(void)
{
    int month = read_month();
    int year = read_year();
    monthly(year, month);
}

void report_yearly(void)
{
    char from[16], to[16];
    Totals total, table[12];
    int year = read_year();
    int i, month;

    if (!get_totals(year, 0, &total) || !get_month_table(year, table))
        return;
    printf("\n===== YEARLY REPORT: %d =====\n\n", year);
    printf("%-12s %15s %15s %15s\n", "Month", "Income", "Expenditure", "Savings");
    for (i = 0; i < 12; i++)
        printf("%-12s %15s %15s %15s\n", month_name(i + 1),
               table[i].income, table[i].expense, table[i].savings);
    period_range(year, 0, from, to);
    category_summary("ANNUAL INCOME BY CATEGORY", "INCOME", from, to);
    category_summary("ANNUAL EXPENDITURE BY CATEGORY", "EXPENSE", from, to);
    print_totals(&total);

    while ((month = read_int("\nMonth to inspect (1-12, 0 = back): ", 0, 12)) != 0)
        monthly(year, month);
}

static void print_year(char cols[][COL_SIZE], void *ctx)
{
    (void)ctx;
    printf("%-12s %15s %15s %15s\n", cols[0], cols[1], cols[2], cols[3]);
}

void report_overall(void)
{
    Totals t;
    printf("\n===== OVERALL FINANCIAL SUMMARY =====\n\n");
    printf("%-12s %15s %15s %15s\n", "Year", "Income", "Expenditure", "Savings");
    if (db_query("SELECT YEAR(txn_date), " SUMS " FROM transactions "
                 "GROUP BY YEAR(txn_date) ORDER BY YEAR(txn_date)",
                 NULL, 0, print_year, NULL) == 0)
        printf("No records yet.\n");
    if (db_query("SELECT " SUMS " FROM transactions", NULL, 0, save_totals, &t) == 1)
        print_totals(&t);
}
