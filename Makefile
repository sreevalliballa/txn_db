CC = gcc
CFLAGS = -Wall -Wextra -std=c11 -g

txndb: main.c txn_db.c txn_db.h
	$(CC) $(CFLAGS) -o txndb main.c txn_db.c

clean:
	rm -f txndb *.o

.PHONY: clean
