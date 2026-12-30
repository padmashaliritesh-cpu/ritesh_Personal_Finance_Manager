#ifndef UTILITIES_H
#define UTILITIES_H
#include <stddef.h>

void read_line(const char *prompt, char *buf, size_t size);
int  read_int(const char *prompt, int min, int max);
void read_text(const char *prompt, char *buf, size_t size);
void read_amount(char *out, size_t size);
void read_date(char *out, size_t size);
int  read_month(void);
int  read_year(void);
const char *month_name(int month);
#endif
