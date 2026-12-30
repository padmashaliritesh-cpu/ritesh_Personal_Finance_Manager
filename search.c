#include <stdio.h>
#include "reports.h"
#include "search.h"
#include "transactions.h"
#include "utilities.h"

static void show(const char *where, const char *p[], int count)
{
    char sql[512];
    int rows;
    snprintf(sql, sizeof sql, "%sWHERE %s ORDER BY t.txn_date, t.id", TXN_SELECT, where);
    print_txn_header();
    rows = db_query(sql, p, count, print_txn_row, NULL);
    if (rows >= 0)
        printf("%d record(s) found.\n", rows);
}

void search_menu(void)
{
    char a[16], b[16];
    int choice, type, month, year, id;

    printf("\nSearch by: 1.Date  2.Month  3.Year  4.Category  0.Back\n");
    choice = read_int("Choice: ", 0, 4);
    if (choice == 0)
        return;

    if (choice == 1) {
        const char *p[] = {a};
        read_date(a, sizeof a);
        show("t.txn_date = ?", p, 1);
    } else if (choice == 2 || choice == 3) {
        const char *p[] = {a, b};
        month = choice == 2 ? read_month() : 0;
        year = read_year();
        period_range(year, month, a, b);
        show("t.txn_date BETWEEN ? AND ?", p, 2);
    } else {
        const char *p[] = {a};
        type = read_int("1.Income  2.Expenditure: ", 1, 2);
        id = choose_category(type == 1 ? "INCOME" : "EXPENSE");
        if (id == 0)
            return;
        snprintf(a, sizeof a, "%d", id);
        show("t.category_id = ?", p, 1);
    }
}
