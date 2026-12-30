#ifndef DATABASE_H
#define DATABASE_H

#define MAX_COLS 8
#define COL_SIZE 256

/* Called once for every row returned by a SELECT. */
typedef void (*RowHandler)(char cols[][COL_SIZE], void *ctx);

int       db_connect(void);                 /* 1 = success, 0 = failure */
void      db_close(void);
long long db_execute(const char *sql, const char *params[], int count);
int       db_query(const char *sql, const char *params[], int count,
                   RowHandler handler, void *ctx);
#endif
