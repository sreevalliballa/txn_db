#ifndef TXN_DB_H
#define TXN_DB_H

#include <stdbool.h>

#define TABLE_SIZE 1024

/* Main store: hash table with chaining */
typedef struct Entry {
    char *key;
    char *value;
    struct Entry *next;
} Entry;

/* One undo record: the value of `key` before the transaction first touched it.
   old_value == NULL means the key did not exist. */
typedef struct UndoEntry {
    char *key;
    char *old_value;
    struct UndoEntry *next;
} UndoEntry;

/* One open transaction = one node of the linked-list stack */
typedef struct Transaction {
    UndoEntry *undo;
    struct Transaction *next;
} Transaction;

typedef struct {
    Entry *table[TABLE_SIZE];
    Transaction *top;   /* top of the transaction stack */
    int depth;
} TxnDB;

TxnDB *db_create(void);
void db_destroy(TxnDB *db);

void db_set(TxnDB *db, const char *key, const char *value);
const char *db_get(const TxnDB *db, const char *key);  /* NULL if missing */
void db_delete(TxnDB *db, const char *key);

void db_begin(TxnDB *db);
bool db_rollback(TxnDB *db);   /* false if no open transaction */
bool db_commit(TxnDB *db);     /* commits ALL open levels; false if none */
int  db_depth(const TxnDB *db);

#endif