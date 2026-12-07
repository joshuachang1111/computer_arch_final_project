#!/usr/bin/env bash
# run_sanity.sh
# 跑 3 個 sanity trace × FIFO/LRU/NRU，自動和 expected_results.txt 比對。
#
# 用法：./scripts/run_sanity.sh
# 環境變數 BENCH_DIR 可指定 benchmark 資料夾位置（預設 ../cache_benchmarks_student）

set -u
cd "$(dirname "$0")/.."

BENCH_DIR="${BENCH_DIR:-../cache_benchmarks_student}"
SIM=./bin/cachesim
CONFIG="$BENCH_DIR/configs/sanity_cache.org"
EXPECTED="$BENCH_DIR/sanity/expected_results.txt"

# 注意：變數後面緊接中文時要寫成 ${VAR}，否則 macOS 的 bash 3.2 會把中文字元誤認為變數名稱的一部分
if [ ! -x "$SIM" ]; then echo "請先執行 make"; exit 1; fi
if [ ! -f "$EXPECTED" ]; then echo "找不到 ${EXPECTED}（請用 BENCH_DIR 指定 benchmark 資料夾）"; exit 1; fi

# 跑模擬器，輸出 CSV
ACTUAL=$("$SIM" -c "$CONFIG" \
              -t "$BENCH_DIR/sanity/S01_sanity_basic.trace" \
              -t "$BENCH_DIR/sanity/S02_sanity_policy_diff.trace" \
              -t "$BENCH_DIR/sanity/S03_sanity_nru_modify.trace" \
              -p FIFO,LRU,NRU --csv --no-header) || exit 1

pass=0
fail=0
printf "%-6s %-6s %-22s %-22s %s\n" "Trace" "Policy" "Expected(acc/hit/miss)" "Actual(acc/hit/miss)" "Result"

# expected_results.txt 的資料行格式：S01  FIFO  7  2  5
while read -r trace policy acc hit miss; do
    # CSV 欄位：1=trace 9=policy 10=accesses 11=hits 12=misses
    line=$(echo "$ACTUAL" | awk -F, -v t="$trace" -v p="$policy" \
           'substr($1,1,length(t))==t && $9==p {print $10, $11, $12}')
    read -r a_acc a_hit a_miss <<< "$line"

    result="PASS"
    if [ "$acc" != "${a_acc:-}" ] || [ "$hit" != "${a_hit:-}" ] || [ "$miss" != "${a_miss:-}" ]; then
        result="FAIL"
    fi
    # 不變量：hits + misses == accesses
    if [ -n "${a_acc:-}" ] && [ $((a_hit + a_miss)) -ne "$a_acc" ]; then
        result="FAIL (hits+misses != accesses)"
    fi

    if [ "$result" = "PASS" ]; then pass=$((pass + 1)); else fail=$((fail + 1)); fi
    printf "%-6s %-6s %-22s %-22s %s\n" "$trace" "$policy" "$acc/$hit/$miss" "${a_acc:-?}/${a_hit:-?}/${a_miss:-?}" "$result"
done < <(grep -E '^S[0-9]+[[:space:]]' "$EXPECTED")

echo "----------------------------------------"
echo "Sanity: $pass passed, $fail failed"
[ "$fail" -eq 0 ]
