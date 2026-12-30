#include "expenditure.h"
#include "transactions.h"

void expenditure_add(void)    { txn_add("EXPENSE"); }
void expenditure_view(void)   { txn_view("EXPENSE"); }
void expenditure_update(void) { txn_update("EXPENSE"); }
void expenditure_delete(void) { txn_delete("EXPENSE"); }
