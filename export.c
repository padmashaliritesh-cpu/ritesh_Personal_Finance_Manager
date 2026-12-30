#include <stdio.h>
#include <string.h>
#include "export.h"
#include "reports.h"
#include "transactions.h"
#include "utilities.h"

/* Quote a text field for CSV and stop Excel treating it as a formula. */
static void csv_text(FILE *f, const char *s)
{
    fputc('"', f);
    if (*s && strchr("=+-@", *s))
        fputc('\'', f);
    for (; *s; s++) {
        if (*s == '"')
            fputc('"', f);
        fputc(*s, f);
    }
    fputc('"', f);
}

static void write_row(char cols[][COL_SIZE], void *ctx)
{
    FILE *f = ctx;
    fprintf(f, "%s,%s,%s,", cols[0], cols[1], cols[2]);
    csv_text(f, cols[3]);
    fputc(',', f);
    csv_text(f, cols[4]);
    fprintf(f, ",%s\n", cols[5]);
}

static void finish(FILE *f, const char *path)
{
    int bad = ferror(f);
    if (fclose(f) != 0 || bad)
        printf("Error while writing %s\n", path);
    else
        printf("Exported to %s\n", path);
}

static FILE *open_csv(const char *path)
{
    FILE *f = fopen(path, "w");
    if (f == NULL)
        printf("Cannot create %s (is the reports folder there, and the file closed in Excel?)\n", path);
    return f;
}

void export_monthly(void)
{
    char path[64], from[16], to[16];
    const char *p[] = {from, to};
    Totals t;
    FILE *f;
    int month = read_month();
    int year = read_year();

    if (!get_totals(year, month, &t))
        return;
    snprintf(path, sizeof path, "reports/monthly_%04d_%02d.csv", year, month);
    if ((f = open_csv(path)) == NULL)
        return;
    period_range(year, month, from, to);
    fprintf(f, "ID,Date,Type,Category,Description,Amount (INR)\n");
    if (db_query(TXN_SELECT "WHERE t.txn_date BETWEEN ? AND ? ORDER BY t.txn_date, t.id",
                 p, 2, write_row, f) < 0) {
        fclose(f);
        printf("Export failed.\n");
        return;
    }
    fprintf(f, "\nTotal Income,%s\nTotal Expenditure,%s\nNet Savings,%s\n",
            t.income, t.expense, t.savings);
    finish(f, path);
}

void export_yearly(void)
{
    char path[64];
    Totals total, table[12];
    FILE *f;
    int i;
    int year = read_year();

    if (!get_totals(year, 0, &total) || !get_month_table(year, table))
        return;
    snprintf(path, sizeof path, "reports/yearly_%04d.csv", year);
    if ((f = open_csv(path)) == NULL)
        return;
    fprintf(f, "Month,Income,Expenditure,Savings\n");
    for (i = 0; i < 12; i++)
        fprintf(f, "%s,%s,%s,%s\n", month_name(i + 1),
                table[i].income, table[i].expense, table[i].savings);
    fprintf(f, "TOTAL,%s,%s,%s\n", total.income, total.expense, total.savings);
    finish(f, path);
}
