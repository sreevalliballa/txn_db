# txn_db

In-memory key-value database in C with nested transactions, built on a
linked-list stack.

## Design
- Main store: hash table with chaining
- Transaction stack: singly linked list; BEGIN pushes a node, ROLLBACK pops one
- Each transaction node holds a linked list of undo records (old values),
  so ROLLBACK restores them and GET stays O(1)
- COMMIT flushes all open transactions

## Build and run
    make
    ./txndb
