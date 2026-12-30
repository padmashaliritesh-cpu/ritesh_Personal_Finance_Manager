#include "income.h"
#include "transactions.h"

void income_add(void)    { txn_add("INCOME"); }
void income_view(void)   { txn_view("INCOME"); }
void income_update(void) { txn_update("INCOME"); }
void income_delete(void) { txn_delete("INCOME"); }
