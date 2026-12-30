#ifndef TRANSACTIONS_H
#define TRANSACTIONS_H
#include "database.h"

/* Columns: id, date, type, category, description, amount */
#define TXN_SELECT "SELECT t.id, t.txn_date, t.type, c.name, t.description, t.amount " \
                   "FROM transactions t JOIN categories c ON c.id = t.category_id "

void print_txn_header(void);
void print_txn_row(char cols[][COL_SIZE], void *ctx);
int  choose_category(const char *type);     /* returns category id, 0 if none */
void txn_add(const char *type);
void txn_view(const char *type);
void txn_update(const char *type);
void txn_delete(const char *type);
#endif
