#!/bin/bash
# Runs txndb with scripted input and compares the output with what we expect.

make -s || { echo "Build failed"; exit 1; }

pass=0
fail=0

check() {
  name="$1"; input="$2"; expected="$3"
  actual=$(printf "$input" | ./txndb | tail -n +2 | sed 's/^> //')
  want=$(printf "$expected")
  if [ "$actual" == "$want" ]; then
    echo "PASS: $name"
    pass=$((pass + 1))
  else
    echo "FAIL: $name"
    echo "  expected:"; echo "$want" | sed 's/^/    /'
    echo "  actual:";   echo "$actual" | sed 's/^/    /'
    fail=$((fail + 1))
  fi
}

check "basic set/get/missing" \
  "SET a 10\nGET a\nGET zzz\nEXIT\n" \
  "OK\n10\nNULL"

check "rollback restores old value" \
  "SET a 10\nBEGIN\nSET a 20\nGET a\nROLLBACK\nGET a\nEXIT\n" \
  "OK\nOK (depth 1)\nOK\n20\nOK\n10"

check "nested rollback" \
  "SET a 10\nBEGIN\nSET a 30\nBEGIN\nDELETE a\nGET a\nROLLBACK\nGET a\nROLLBACK\nGET a\nEXIT\n" \
  "OK\nOK (depth 1)\nOK\nOK (depth 2)\nOK\nNULL\nOK\n30\nOK\n10"

check "commit is permanent" \
  "BEGIN\nSET a 99\nCOMMIT\nROLLBACK\nGET a\nEXIT\n" \
  "OK (depth 1)\nOK\nOK\nNO TRANSACTION\n99"

check "rollback removes a key created in the transaction" \
  "BEGIN\nSET b 5\nROLLBACK\nGET b\nEXIT\n" \
  "OK (depth 1)\nOK\nOK\nNULL"

check "rollback and commit with no transaction" \
  "ROLLBACK\nCOMMIT\nEXIT\n" \
  "NO TRANSACTION\nNO TRANSACTION"

check "same key set twice in one transaction" \
  "SET a 1\nBEGIN\nSET a 2\nSET a 3\nROLLBACK\nGET a\nEXIT\n" \
  "OK\nOK (depth 1)\nOK\nOK\nOK\n1"

echo
echo "Passed: $pass   Failed: $fail"
[ "$fail" -eq 0 ]
