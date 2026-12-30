#include <mysql.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifdef _WIN32
#include <conio.h>
#endif
#include "database.h"
#include "utilities.h"

#define MAX_PARAMS 8

static MYSQL *conn = NULL;

/* The password is never stored in the code. */
static void read_password(char *buf, size_t size)
{
    const char *env = getenv("PFM_DB_PASS");
    if (env != NULL) {
        snprintf(buf, size, "%s", env);
        return;
    }
#ifdef _WIN32
    {
        size_t n = 0;
        int c;
        printf("MySQL password: ");
        fflush(stdout);
        while ((c = _getch()) != '\r' && c != '\n') {
            if (c == '\b') { if (n > 0) n--; }
            else if (n < size - 1) buf[n++] = (char)c;
        }
        buf[n] = '\0';
        printf("\n");
    }
#else
    read_line("MySQL password: ", buf, size);
#endif
}

int db_connect(void)
{
    char pass[128];
    const char *host = getenv("PFM_DB_HOST");
    const char *user = getenv("PFM_DB_USER");
    my_bool verify = 0;   /* local server uses a self-signed certificate */

    if (host == NULL) host = "127.0.0.1";
    if (user == NULL) user = "root";
    read_password(pass, sizeof pass);

    conn = mysql_init(NULL);
    if (conn == NULL) {
        printf("Error: out of memory.\n");
        return 0;
    }
    if (strcmp(host, "127.0.0.1") == 0)
        mysql_optionsv(conn, MYSQL_OPT_SSL_VERIFY_SERVER_CERT, &verify);
    mysql_optionsv(conn, MYSQL_SET_CHARSET_NAME, "utf8mb4");

    if (mysql_real_connect(conn, host, user, pass, "personal_finance_db",
                           3306, NULL, 0) == NULL) {
        printf("Connection failed: %s\n", mysql_error(conn));
        db_close();
        memset(pass, 0, sizeof pass);
        return 0;
    }
    memset(pass, 0, sizeof pass);
    return 1;
}

void db_close(void)
{
    if (conn != NULL) {
        mysql_close(conn);
        conn = NULL;
    }
}

/* Prepare the SQL, bind the ? values, execute. */
static MYSQL_STMT *run(const char *sql, const char *params[], int count)
{
    MYSQL_BIND bind[MAX_PARAMS];
    unsigned long len[MAX_PARAMS];
    MYSQL_STMT *stmt = mysql_stmt_init(conn);
    int i;

    if (stmt == NULL) {
        printf("Database error: out of memory.\n");
        return NULL;
    }
    if (mysql_stmt_prepare(stmt, sql, (unsigned long)strlen(sql)))
        goto fail;

    memset(bind, 0, sizeof bind);
    for (i = 0; i < count && i < MAX_PARAMS; i++) {
        len[i] = (unsigned long)strlen(params[i]);
        bind[i].buffer_type = MYSQL_TYPE_STRING;
        bind[i].buffer = (void *)params[i];
        bind[i].buffer_length = len[i];
        bind[i].length = &len[i];
    }
    if (count > 0 && mysql_stmt_bind_param(stmt, bind))
        goto fail;
    if (mysql_stmt_execute(stmt))
        goto fail;
    return stmt;

fail:
    printf("Database error: %s\n", mysql_stmt_error(stmt));
    mysql_stmt_close(stmt);
    return NULL;
}

/* For INSERT / UPDATE / DELETE. Returns rows affected, or -1 on error. */
long long db_execute(const char *sql, const char *params[], int count)
{
    MYSQL_STMT *stmt = run(sql, params, count);
    long long rows;
    if (stmt == NULL)
        return -1;
    rows = (long long)mysql_stmt_affected_rows(stmt);
    mysql_stmt_close(stmt);
    return rows;
}

/* For SELECT. Returns number of rows, or -1 on error. */
int db_query(const char *sql, const char *params[], int count,
             RowHandler handler, void *ctx)
{
    MYSQL_STMT *stmt = run(sql, params, count);
    MYSQL_BIND bind[MAX_COLS];
    char cols[MAX_COLS][COL_SIZE];
    unsigned long len[MAX_COLS];
    my_bool is_null[MAX_COLS];
    unsigned int i, n;
    int rows = 0, status;

    if (stmt == NULL)
        return -1;
    n = mysql_stmt_field_count(stmt);
    if (n > MAX_COLS) {
        mysql_stmt_close(stmt);
        return -1;
    }
    memset(bind, 0, sizeof bind);
    for (i = 0; i < n; i++) {
        bind[i].buffer_type = MYSQL_TYPE_STRING;
        bind[i].buffer = cols[i];
        bind[i].buffer_length = COL_SIZE - 1;
        bind[i].length = &len[i];
        bind[i].is_null = &is_null[i];
    }
    if (mysql_stmt_bind_result(stmt, bind) || mysql_stmt_store_result(stmt)) {
        printf("Database error: %s\n", mysql_stmt_error(stmt));
        mysql_stmt_close(stmt);
        return -1;
    }
    while ((status = mysql_stmt_fetch(stmt)) == 0 || status == MYSQL_DATA_TRUNCATED) {
        for (i = 0; i < n; i++) {
            unsigned long end = is_null[i] ? 0 : len[i];
            if (end > COL_SIZE - 1) end = COL_SIZE - 1;
            cols[i][end] = '\0';
        }
        handler(cols, ctx);
        rows++;
    }
    if (status != MYSQL_NO_DATA) {
        printf("Database error: %s\n", mysql_stmt_error(stmt));
        rows = -1;
    }
    mysql_stmt_close(stmt);
    return rows;
}
