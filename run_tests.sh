#!/usr/bin/env bash
# Runs both copiers against known inputs and checks the output is identical.
# Build first with `make` (or just run `make test`).
#
#   TIMEOUT  seconds before a run counts as hung   (default 20)
#   REPEAT   runs per input / thread count, to shake out races (default 5)
set -u
cd "$(dirname "$0")"

OUT=test-out
TIMEOUT=${TIMEOUT:-20}
REPEAT=${REPEAT:-5}
pass=0
fail=0

ok()  { pass=$((pass + 1)); }
bad() { fail=$((fail + 1)); echo "FAIL: $*"; }

rm -rf "$OUT"
mkdir -p "$OUT"

# ---------------------------------------------------------------- Task 1
for n in 1 5 10; do
    dest="$OUT/task1-$n"
    timeout "$TIMEOUT" ./Task1/mmcopier "$n" Task1/source_dir "$dest" > /dev/null
    rc=$?
    if [ "$rc" -ne 0 ]; then
        bad "mmcopier n=$n exited with status $rc"
        continue
    fi
    count=$(find "$dest" -type f | wc -l)
    if [ "$count" -ne "$n" ]; then
        bad "mmcopier n=$n copied $count files, expected $n"
        continue
    fi
    differ=0
    for f in "$dest"/*; do
        cmp -s "$f" "Task1/source_dir/$(basename "$f")" || differ=$((differ + 1))
    done
    if [ "$differ" -eq 0 ]; then ok; else bad "mmcopier n=$n: $differ copied files differ from the source"; fi
done

for args in "0 Task1/source_dir $OUT/x" "11 Task1/source_dir $OUT/x" \
            "abc Task1/source_dir $OUT/x" "3 $OUT/missing-dir $OUT/x"; do
    # shellcheck disable=SC2086 # split on purpose
    if ./Task1/mmcopier $args > /dev/null 2>&1; then
        bad "mmcopier accepted bad arguments: $args"
    else
        ok
    fi
done

# ---------------------------------------------------------------- Task 2
big="$OUT/big.txt"
for _ in $(seq 20); do cat Task2/dictionary.txt; done > "$big"   # 200,000 lines
small="$OUT/small.txt"
head -n 5 Task2/dictionary.txt > "$small"                          # fewer lines than the queue holds
empty="$OUT/empty.txt"
: > "$empty"

for input in Task2/dictionary.txt "$big" "$small" "$empty"; do
    for n in 1 2 5 10; do
        for run in $(seq "$REPEAT"); do
            timeout "$TIMEOUT" ./Task2/mscopier "$n" "$input" "$OUT/task2.out"
            rc=$?
            if [ "$rc" -eq 124 ]; then
                bad "mscopier n=$n $(basename "$input") run $run hung (killed after ${TIMEOUT}s)"
            elif [ "$rc" -ne 0 ]; then
                bad "mscopier n=$n $(basename "$input") run $run exited with status $rc"
            elif ! cmp -s "$input" "$OUT/task2.out"; then
                bad "mscopier n=$n $(basename "$input") run $run: output differs from input"
            else
                ok
            fi
        done
    done
done

for args in "0 Task2/dictionary.txt $OUT/x" "11 Task2/dictionary.txt $OUT/x" \
            "abc Task2/dictionary.txt $OUT/x" "3 $OUT/missing.txt $OUT/x"; do
    # shellcheck disable=SC2086
    if ./Task2/mscopier $args > /dev/null 2>&1; then
        bad "mscopier accepted bad arguments: $args"
    else
        ok
    fi
done

echo "$pass passed, $fail failed"
[ "$fail" -eq 0 ]
