#include <stdio.h>
#include <string.h>
#include <strings.h>
#include "txn_db.h"

int main(void) {
    TxnDB *db = db_create();
    char line[512];
    const char *delim = " \t\r\n";

    puts("Commands: SET k v | GET k | DELETE k | BEGIN | ROLLBACK | COMMIT | EXIT");

    for (;;) {
        printf("> ");
        fflush(stdout);
        if (!fgets(line, sizeof line, stdin)) break;

        char *cmd = strtok(line, delim);
        if (!cmd) continue;

        if (strcasecmp(cmd, "SET") == 0) {
            char *k = strtok(NULL, delim);
            char *v = strtok(NULL, delim);
            if (!k || !v) puts("Usage: SET key value");
            else { db_set(db, k, v); puts("OK"); }
        } else if (strcasecmp(cmd, "GET") == 0) {
            char *k = strtok(NULL, delim);
            if (!k) puts("Usage: GET key");
            else {
                const char *v = db_get(db, k);
                puts(v ? v : "NULL");
            }
        } else if (strcasecmp(cmd, "DELETE") == 0) {
            char *k = strtok(NULL, delim);
            if (!k) puts("Usage: DELETE key");
            else { db_delete(db, k); puts("OK"); }
        } else if (strcasecmp(cmd, "BEGIN") == 0) {
            db_begin(db);
            printf("OK (depth %d)\n", db_depth(db));
        } else if (strcasecmp(cmd, "ROLLBACK") == 0) {
            puts(db_rollback(db) ? "OK" : "NO TRANSACTION");
        } else if (strcasecmp(cmd, "COMMIT") == 0) {
            puts(db_commit(db) ? "OK" : "NO TRANSACTION");
        } else if (strcasecmp(cmd, "EXIT") == 0) {
            break;
        } else {
            puts("Unknown command");
        }
    }

    db_destroy(db);
    return 0;
}