#!/usr/bin/env bash
# run_matmul_ablation.sh
# 對照實驗：B05 比 B04 好，是因為「換迴圈順序」還是「分塊」？
#   ijk       = 官方 B04
#   ikj       = 只換迴圈順序（自己產生）
#   tiled_ikj = 官方 B05（分塊 + 換迴圈順序）
#
# 會先確認產生器能逐位元組重現官方的 B04 和 B05，不一致就停止。
#
# 用法：./scripts/run_matmul_ablation.sh（或 make ablation）
# 輸出：results/matmul_ablation.csv

set -euo pipefail
cd "$(dirname "$0")/.."

BENCH_DIR="${BENCH_DIR:-../cache_benchmarks_student}"
GEN=./bin/gen_matmul
SIM=./bin/cachesim
TRACE_DIR=build/generated          # 產生的 trace 每個約 10 MB，不放進 repo
OUT_CSV=results/matmul_ablation.csv

if [ ! -d "$BENCH_DIR/benchmarks" ]; then
    echo "找不到 ${BENCH_DIR}/benchmarks（請用 BENCH_DIR 指定 benchmark 資料夾）" >&2
    exit 1
fi
make -s all bin/gen_matmul
mkdir -p "$TRACE_DIR" results

echo "[1/3] 產生 trace"
for mode in ijk ikj tiled_ikj; do
    "$GEN" "$mode" > "$TRACE_DIR/matmul_${mode}.trace"
done

echo "[2/3] 確認產生器能重現官方 trace"
check_same() {
    if cmp -s "$1" "$2"; then
        echo "  $(basename "$1") == $(basename "$2")：逐位元組相同"
    else
        echo "  FAIL：$(basename "$1") 和 $(basename "$2") 不同" >&2
        exit 1
    fi
}
check_same "$TRACE_DIR/matmul_ijk.trace"       "$BENCH_DIR/benchmarks/B04_matmul_naive.trace"
check_same "$TRACE_DIR/matmul_tiled_ikj.trace" "$BENCH_DIR/benchmarks/B05_matmul_blocked.trace"

echo "[3/3] 執行實驗 → $OUT_CSV"
"$SIM" -c "$BENCH_DIR/configs/formal_4KiB_4way.org"  -c "$BENCH_DIR/configs/formal_16KiB_4way.org" \
       -c "$BENCH_DIR/configs/formal_64KiB_8way.org" -c "$BENCH_DIR/configs/formal_256KiB_8way.org" \
       -t "$TRACE_DIR/matmul_ijk.trace" -t "$TRACE_DIR/matmul_ikj.trace" -t "$TRACE_DIR/matmul_tiled_ikj.trace" \
       -p all --csv > "$OUT_CSV"
./scripts/check_results.sh "$OUT_CSV"
./scripts/summarize.sh "$OUT_CSV"
