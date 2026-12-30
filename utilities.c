#include <ctype.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "utilities.h"

/* Reads one line safely. Extra characters are thrown away. */
void read_line(const char *prompt, char *buf, size_t size)
{
    size_t len;
    int c;
    printf("%s", prompt);
    fflush(stdout);
    if (fgets(buf, (int)size, stdin) == NULL) {   /* Ctrl+Z: exit cleanly */
        printf("\nInput closed. Goodbye!\n");
        exit(0);
    }
    len = strlen(buf);
    if (len > 0 && buf[len - 1] == '\n')
        buf[len - 1] = '\0';
    else
        while ((c = getchar()) != '\n' && c != EOF) { }
}

int read_int(const char *prompt, int min, int max)
{
    char buf[32], *end;
    long v;
    for (;;) {
        read_line(prompt, buf, sizeof buf);
        errno = 0;
        v = strtol(buf, &end, 10);
        if (end != buf && *end == '\0' && errno == 0 && v >= min && v <= max)
            return (int)v;
        printf("Invalid input. Enter a number from %d to %d.\n", min, max);
    }
}

void read_text(const char *prompt, char *buf, size_t size)
{
    for (;;) {
        read_line(prompt, buf, size);
        if (buf[0] != '\0')
            return;
        printf("This cannot be empty.\n");
    }
}

/* Digits with at most 2 decimals, greater than zero (rejects -5, abc, 1e9). */
static int valid_amount(const char *s)
{
    int whole = 0, frac = 0, dot = 0, nonzero = 0;
    for (; *s; s++) {
        if (isdigit((unsigned char)*s)) {
            if (dot) frac++; else whole++;
            if (*s != '0') nonzero = 1;
        } else if (*s == '.' && !dot) {
            dot = 1;
        } else {
            return 0;
        }
    }
    return whole >= 1 && whole <= 10 && frac <= 2 && nonzero;
}

void read_amount(char *out, size_t size)
{
    for (;;) {
        read_line("Amount (INR): ", out, size);
        if (valid_amount(out))
            return;
        printf("Enter a positive amount, e.g. 1500 or 249.50 (no commas).\n");
    }
}

static int valid_date(const char *s)
{
    int days[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    int i, y, m, d;
    if (strlen(s) != 10 || s[4] != '-' || s[7] != '-')
        return 0;
    for (i = 0; i < 10; i++)
        if (i != 4 && i != 7 && !isdigit((unsigned char)s[i]))
            return 0;
    y = atoi(s);
    m = atoi(s + 5);
    d = atoi(s + 8);
    if (y < 1900 || y > 2100 || m < 1 || m > 12)
        return 0;
    if ((y % 4 == 0 && y % 100 != 0) || y % 400 == 0)
        days[1] = 29;                              /* leap year */
    return d >= 1 && d <= days[m - 1];
}

void read_date(char *out, size_t size)
{
    for (;;) {
        read_line("Date (YYYY-MM-DD): ", out, size);
        if (valid_date(out))
            return;
        printf("Invalid date.\n");
    }
}

int read_month(void) { return read_int("Month (1-12): ", 1, 12); }
int read_year(void)  { return read_int("Year (1900-2100): ", 1900, 2100); }

const char *month_name(int month)
{
    static const char *names[] = {"January", "February", "March", "April",
        "May", "June", "July", "August", "September", "October",
        "November", "December"};
    return (month >= 1 && month <= 12) ? names[month - 1] : "?";
}
