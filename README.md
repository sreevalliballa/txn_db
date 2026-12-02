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

## Example session
```
> SET a 10
OK
> BEGIN
OK (depth 1)
> SET a 20
OK
> GET a
20
> ROLLBACK
OK
> GET a
10
```

## Commands
| Command | What it does |
|---|---|
| `SET key value` | Store a value (no spaces in value) |
| `GET key` | Print the value, or `NULL` if missing |
| `DELETE key` | Remove a key |
| `BEGIN` | Open a new (nested) transaction |
| `ROLLBACK` | Undo the innermost transaction |
| `COMMIT` | Make all open transactions permanent |
| `EXIT` | Quit |

## Testing
    ./test.sh
