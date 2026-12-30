#include <stdio.h>
#include <stdlib.h>
#include "transactions.h"
#include "utilities.h"

void print_txn_header(void)
{
    printf("\n%-6s %-11s %-8s %-25s %-25s %14s\n",
           "ID", "Date", "Type", "Category", "Description", "Amount (INR)");
    printf("-------------------------------------------------------------------------------------------\n");
}

void print_txn_row(char cols[][COL_SIZE], void *ctx)
{
    (void)ctx;
    printf("%-6s %-11s %-8s %-25.25s %-25.25s %14s\n",
           cols[0], cols[1], cols[2], cols[3], cols[4], cols[5]);
}

typedef struct { int ids[50]; int count; } CategoryList;

static void add_category(char cols[][COL_SIZE], void *ctx)
{
    CategoryList *list = ctx;
    if (list->count < 50) {
        list->ids[list->count++] = atoi(cols[0]);
        printf("%2d. %-10s %s\n", list->count, cols[2], cols[1]);
    }
}

int choose_category(const char *type)
{
    CategoryList list = {{0}, 0};
    const char *p[] = {type};
    printf("\n");
    db_query("SELECT id, name, group_name FROM categories WHERE type = ? ORDER BY id",
             p, 1, add_category, &list);
    if (list.count == 0) {
        printf("No categories found. Run database.sql first.\n");
        return 0;
    }
    return list.ids[read_int("Choose category: ", 1, list.count) - 1];
}

void txn_add(const char *type)
{
    char cat[16], desc[201], amount[32], date[16];
    int id = choose_category(type);
    if (id == 0)
        return;
    snprintf(cat, sizeof cat, "%d", id);
    read_text("Description: ", desc, sizeof desc);
    read_amount(amount, sizeof amount);
    read_date(date, sizeof date);
    {
        const char *p[] = {type, cat, desc, amount, date};
        if (db_execute("INSERT INTO transactions (type, category_id, description, amount, txn_date) "
                       "VALUES (?, ?, ?, ?, ?)", p, 5) == 1)
            printf("Saved successfully.\n");
    }
}

void txn_view(const char *type)
{
    const char *p[] = {type};
    print_txn_header();
    if (db_query(TXN_SELECT "WHERE t.type = ? ORDER BY t.txn_date, t.id",
                 p, 1, print_txn_row, NULL) == 0)
        printf("No records found.\n");
}

/* Shows the record; returns 1 only if this ID exists for this type. */
static int show_one(const char *id, const char *type)
{
    const char *p[] = {id, type};
    print_txn_header();
    if (db_query(TXN_SELECT "WHERE t.id = ? AND t.type = ?", p, 2, print_txn_row, NULL) == 1)
        return 1;
    printf("No record with that ID.\n");
    return 0;
}

void txn_update(const char *type)
{
    char id[16], cat[16], desc[201], amount[32], date[16];
    int cat_id;
    snprintf(id, sizeof id, "%d", read_int("Transaction ID to update: ", 1, 2000000000));
    if (!show_one(id, type))
        return;
    printf("\nEnter the new details.\n");
    cat_id = choose_category(type);
    if (cat_id == 0)
        return;
    snprintf(cat, sizeof cat, "%d", cat_id);
    read_text("Description: ", desc, sizeof desc);
    read_amount(amount, sizeof amount);
    read_date(date, sizeof date);
    {
        const char *p[] = {cat, desc, amount, date, id, type};
        if (db_execute("UPDATE transactions SET category_id = ?, description = ?, amount = ?, "
                       "txn_date = ? WHERE id = ? AND type = ?", p, 6) >= 0)
            printf("Updated successfully.\n");
    }
}

void txn_delete(const char *type)
{
    char id[16], answer[8];
    snprintf(id, sizeof id, "%d", read_int("Transaction ID to delete: ", 1, 2000000000));
    if (!show_one(id, type))
        return;
    read_line("Delete this record? (y/n): ", answer, sizeof answer);
    if (answer[0] == 'y' || answer[0] == 'Y') {
        const char *p[] = {id, type};
        if (db_execute("DELETE FROM transactions WHERE id = ? AND type = ?", p, 2) == 1)
            printf("Deleted.\n");
    } else {
        printf("Cancelled.\n");
    }
}
