#include <stdio.h>
#include "database.h"
#include "expenditure.h"
#include "export.h"
#include "income.h"
#include "reports.h"
#include "search.h"
#include "utilities.h"

static void show_menu(void)
{
    printf("\n==============================================\n"
           " PERSONAL INCOME & EXPENDITURE MANAGEMENT\n"
           "==============================================\n"
           "  1. Add Income\n  2. View Income\n  3. Update Income\n  4. Delete Income\n"
           "  5. Add Expenditure\n  6. View Expenditure\n  7. Update Expenditure\n"
           "  8. Delete Expenditure\n  9. Monthly Financial Report\n"
           " 10. Yearly Financial Report\n 11. Overall Financial Summary\n"
           " 12. Search Transactions\n 13. Export Monthly Report to CSV\n"
           " 14. Export Yearly Report to CSV\n 15. Exit\n"
           "==============================================\n");
}

int main(void)
{
    /* Array of function pointers: menu number -> function */
    void (*actions[])(void) = {
        income_add, income_view, income_update, income_delete,
        expenditure_add, expenditure_view, expenditure_update, expenditure_delete,
        report_monthly, report_yearly, report_overall,
        search_menu, export_monthly, export_yearly
    };
    int choice;

    if (!db_connect())
        return 1;
    for (;;) {
        show_menu();
        choice = read_int("Enter choice: ", 1, 15);
        if (choice == 15)
            break;
        actions[choice - 1]();
    }
    db_close();
    printf("Goodbye!\n");
    return 0;
}
