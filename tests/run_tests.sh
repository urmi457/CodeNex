#!/bin/bash
pass=0
fail=0
for file in tests/valid/*.cnx tests/errors/*.cnx; do
    name=$(basename "$file" .cnx)
    expected="tests/expected/$name.out"
    actual=$(./codenex "$file" 2>&1)
    if [ "$1" == "--update" ]; then
        echo "$actual" > "$expected"
        echo "saved $expected"
        continue
    fi
    if [ "$actual" == "$(cat "$expected" 2>/dev/null)" ]; then
        echo "PASS  $name"
        pass=$((pass + 1))
    else
        echo "FAIL  $name"
        fail=$((fail + 1))
    fi
done
if [ "$1" != "--update" ]; then
    echo ""
    echo "Passed: $pass   Failed: $fail"
    [ $fail -eq 0 ]
fi
