CC = gcc
CFLAGS = -Wall -Wextra -std=c11 $(shell pkg-config --cflags libmariadb)
LIBS = $(shell pkg-config --libs libmariadb)
SRC = $(wildcard *.c)

finance.exe: $(SRC) $(wildcard *.h)
	$(CC) $(CFLAGS) $(SRC) -o $@ $(LIBS)

run: finance.exe
	./finance.exe
