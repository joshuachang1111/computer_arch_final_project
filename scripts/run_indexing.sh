#!/usr/bin/env bash
# run_indexing.sh
# 延伸實驗：同樣的 benchmark、config、policy，只把 set indexing 從 LSB 換成 XOR。
# LSB 的數字直接用 results/formal_results.csv，所以要先跑過 run_all.sh。
#
# 用法：./scripts/run_indexing.sh [policy，預設 LRU]（或 make indexing）
# 輸出：results/xor_results.csv（全部 policy；螢幕上的比較表只顯示一個 policy）

set -euo pipefail
cd "$(dirname "$0")/.."

BENCH_DIR="${BENCH_DIR:-../cache_benchmarks_student}"
SHOW_POLICY="${1:-LRU}"
LSB_CSV=results/formal_results.csv
XOR_CSV=results/xor_results.csv

if [ ! -d "$BENCH_DIR/benchmarks" ]; then
    echo "找不到 ${BENCH_DIR}/benchmarks（請用 BENCH_DIR 指定 benchmark 資料夾）" >&2
    exit 1
fi
if [ ! -f "$LSB_CSV" ]; then
    echo "找不到 ${LSB_CSV}，請先執行 ./scripts/run_all.sh" >&2
    exit 1
fi
make -s

ARGS=()
for c in 4KiB_4way 16KiB_4way 64KiB_8way 256KiB_8way; do ARGS+=(-c "$BENCH_DIR/configs/formal_$c.org"); done
for t in "$BENCH_DIR"/benchmarks/B*.trace; do ARGS+=(-t "$t"); done

echo "[1/3] 執行 XOR indexing → $XOR_CSV"
./bin/cachesim "${ARGS[@]}" -p all -i XOR --csv > "$XOR_CSV"

echo "[2/3] 檢查結果"
./scripts/check_results.sh "$XOR_CSV" "$BENCH_DIR/manifest.csv"

echo "[3/3] 比較"
./scripts/compare_indexing.sh "$LSB_CSV" "$XOR_CSV" "$SHOW_POLICY"
