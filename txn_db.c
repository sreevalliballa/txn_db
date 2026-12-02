#include "txn_db.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* ---------- small helpers ---------- */

static void *xmalloc(size_t n) {
    void *p = malloc(n);
    if (!p) { fprintf(stderr, "out of memory\n"); exit(1); }
    return p;
}

static char *dup_str(const char *s) {
    size_t n = strlen(s) + 1;
    char *p = xmalloc(n);
    memcpy(p, s, n);
    return p;
}

static unsigned long hash(const char *s) {
    unsigned long h = 5381;
    int c;
    while ((c = (unsigned char)*s++)) h = h * 33 + c;
    return h % TABLE_SIZE;
}

/* ---------- raw hash table ops (no transaction logging) ---------- */

static Entry *find(const TxnDB *db, const char *key) {
    for (Entry *e = db->table[hash(key)]; e; e = e->next)
        if (strcmp(e->key, key) == 0) return e;
    return NULL;
}

static void raw_put(TxnDB *db, const char *key, const char *value) {
    Entry *e = find(db, key);
    if (e) {
        char *nv = dup_str(value);
        free(e->value);
        e->value = nv;
        return;
    }
    unsigned long i = hash(key);
    e = xmalloc(sizeof(Entry));
    e->key = dup_str(key);
    e->value = dup_str(value);
    e->next = db->table[i];
    db->table[i] = e;
}

static void raw_remove(TxnDB *db, const char *key) {
    Entry **pp = &db->table[hash(key)];
    while (*pp) {
        if (strcmp((*pp)->key, key) == 0) {
            Entry *dead = *pp;
            *pp = dead->next;
            free(dead->key);
            free(dead->value);
            free(dead);
            return;
        }
        pp = &(*pp)->next;
    }
}

/* ---------- undo log ---------- */

static void free_undo(UndoEntry *u) {
    while (u) {
        UndoEntry *next = u->next;
        free(u->key);
        free(u->old_value);
        free(u);
        u = next;
    }
}

/* Record the old value of `key` in the top transaction (first touch only). */
static void log_old(TxnDB *db, const char *key) {
    if (!db->top) return;
    for (UndoEntry *u = db->top->undo; u; u = u->next)
        if (strcmp(u->key, key) == 0) return;   /* already logged */

    Entry *e = find(db, key);
    UndoEntry *u = xmalloc(sizeof(UndoEntry));
    u->key = dup_str(key);
    u->old_value = e ? dup_str(e->value) : NULL;
    u->next = db->top->undo;
    db->top->undo = u;
}

/* Pop and free the top transaction node (does not apply the undo log). */
static Transaction *pop_txn(TxnDB *db) {
    Transaction *t = db->top;
    db->top = t->next;
    t->next = NULL;
    db->depth--;
    return t;
}

/* ---------- public API ---------- */

TxnDB *db_create(void) {
    TxnDB *db = xmalloc(sizeof(TxnDB));
    memset(db, 0, sizeof(TxnDB));
    return db;
}

void db_destroy(TxnDB *db) {
    while (db->top) {
        Transaction *t = pop_txn(db);
        free_undo(t->undo);
        free(t);
    }
    for (int i = 0; i < TABLE_SIZE; i++) {
        Entry *e = db->table[i];
        while (e) {
            Entry *next = e->next;
            free(e->key);
            free(e->value);
            free(e);
            e = next;
        }
    }
    free(db);
}

void db_set(TxnDB *db, const char *key, const char *value) {
    log_old(db, key);
    raw_put(db, key, value);
}

const char *db_get(const TxnDB *db, const char *key) {
    Entry *e = find(db, key);
    return e ? e->value : NULL;
}

void db_delete(TxnDB *db, const char *key) {
    log_old(db, key);
    raw_remove(db, key);
}

void db_begin(TxnDB *db) {
    Transaction *t = xmalloc(sizeof(Transaction));
    t->undo = NULL;
    t->next = db->top;
    db->top = t;
    db->depth++;
}

bool db_rollback(TxnDB *db) {
    if (!db->top) return false;
    Transaction *t = pop_txn(db);
    for (UndoEntry *u = t->undo; u; u = u->next) {
        if (u->old_value) raw_put(db, u->key, u->old_value);
        else              raw_remove(db, u->key);
    }
    free_undo(t->undo);
    free(t);
    return true;
}

bool db_commit(TxnDB *db) {
    if (!db->top) return false;
    while (db->top) {
        Transaction *t = pop_txn(db);
        free_undo(t->undo);
        free(t);
    }
    return true;
}

int db_depth(const TxnDB *db) { return db->depth; }