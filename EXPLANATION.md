# Explanation and viva guide

## How it works
    You (keyboard) -> C program -> MariaDB Connector/C -> MySQL Server -> personal_finance_db

## Database
- categories: fixed list (name, INCOME/EXPENSE, group).
- transactions: one row per entry (type, category_id, description, amount, date).
- Primary key `id` identifies a row. Foreign key (category_id, type) points to categories, so an income can't use an expense category.
- Month and year are not stored separately; they come from txn_date (MONTH(), YEAR()), so they can never disagree.
- DECIMAL is exact for money; float is not. CHECK blocks zero/negative amounts.
- Indexes on date and category make searches faster.

## Files
| File | Job |
|---|---|
| main.c | Connects, shows menu, calls the chosen function through a function-pointer array |
| database.c/.h | Connect, close, run prepared statements |
| transactions.c/.h | Shared add/view/update/delete. Added to the plan so income and expenditure don't duplicate code |
| income.c/.h, expenditure.c/.h | Pass "INCOME" or "EXPENSE" to the shared functions |
| reports.c/.h | Monthly, yearly, overall reports |
| search.c/.h | Search by date, month, year, category |
| export.c/.h | CSV files |
| utilities.c/.h | Safe input and validation |

Header (.h) = declarations (what exists). Source (.c) = definitions (how it works). `#ifndef ... #endif` is a header guard: stops double inclusion.

## Important functions
| Function | Meaning |
|---|---|
| mysql_init | Creates the connection object |
| mysql_real_connect | Logs in to the server |
| mysql_stmt_prepare | Sends SQL containing ? placeholders |
| mysql_stmt_bind_param | Attaches values to the ? |
| mysql_stmt_execute | Runs it |
| mysql_stmt_bind_result / fetch | Reads rows one by one into buffers |
| mysql_stmt_close, mysql_close | Free memory |
| fgets, strtol | Safe input (never gets or bare scanf) |

`RowHandler` is a function pointer (callback): db_query calls it once per row, so one query function serves printing, totals and CSV.

## Important SQL
- SUM(CASE WHEN type='INCOME' THEN amount END): adds only income.
- COALESCE(x, 0): shows 0 instead of NULL for empty months.
- GROUP BY: one total per category or month.
- JOIN: gets the category name from its id.
- BETWEEN first_day AND last_day: month/year filter that can use the date index.

## Example
Add income: choose "Monthly salary", type "Dec salary", 35000, 2026-12-01. C validates, binds the five values to INSERT, MySQL saves it. The monthly report for December then includes it in SUM().

## Algorithm / flow
    Start -> connect -> failed? -> show error, exit
                     -> ok -> show menu -> read choice -> 15? -> close, exit
                                  ^                        |
                                  +------ run function <---+

## Testing checklist (tick after YOU run it)
| Test | Expected |
|---|---|
| Report 12/2026 (sample data) | 45000 / 10700 / 34300 |
| Report 1/2025 | 30000 / 4000 / 26000 |
| Report 3/2030 | All 0.00, no transactions |
| Year 2026 | 12 months; Aug 35500/2500, Dec 45000/10700; total 80500 / 13200 / 67300 |
| Add 2 incomes and 2 expenses | Appear in view |
| Update then delete one | Totals change |
| Search by category | Only that category |
| Export 12/2026 and 2026 | CSV files in reports/ |
| Amount -5, date 2026-02-30, menu "abc" | Rejected, no crash |
| Close and reopen | Data still there |
| Stop MySQL, start app | Error message, clean exit |

Check in Workbench:

    SELECT type, SUM(amount) FROM personal_finance_db.transactions
    WHERE txn_date BETWEEN '2026-12-01' AND '2026-12-31' GROUP BY type;

## Viva questions
1. What is the project? A CLI app to record, search and report income and expenses, stored in MySQL.
2. Why is it needed? To track savings without manual calculation.
3. Why C? It's the assigned-style CLI project and shows memory, pointers and modular design clearly. Python would be shorter.
4. Why MySQL, not text files? Querying, constraints, safe updates, aggregate functions.
5. Primary vs foreign key? Primary identifies a row; foreign refers to a key in another table.
6. What is the MySQL C API? C functions for talking to a MySQL server. We use it through MariaDB Connector/C, which is compatible.
7. How does C talk to MySQL? Over TCP on port 3306 using the connector.
8. What is a prepared statement? SQL sent first with ? placeholders, values sent separately.
9. How do you prevent SQL injection? User input is only bound as values, never joined into SQL. The one built string in search.c uses fixed text from the code.
10. Where is the password? Typed at run time or read from an environment variable; not in code.
11. How are reports dynamic? The chosen month/year becomes a date range in a query; nothing is hardcoded.
12. How is savings calculated? Income sum minus expense sum, inside SQL.
13. Connection fails? mysql_error is printed and the program exits safely.
14. Invalid input? The program asks again.
15. Why a callback? To reuse one query function for different outputs.
16. How are empty months shown? The 12-row array starts at 0.00; only months with data are overwritten.
17. Why bind everything as strings? Simpler code; inputs are validated first and MySQL converts them.
18. Memory management? Statements and connection are closed; no malloc is needed in our code.
19. Why header files? To share declarations between source files.
20. What does the Makefile do? Compiles all files and links the library with one command.
21. Limitations? Single user, CLI only, no budgets or charts, fixed categories, local server.
22. Future scope? User login, budget alerts, GUI, graphs.
