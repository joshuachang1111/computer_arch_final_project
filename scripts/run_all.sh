#!/usr/bin/env bash
# run_all.sh
# 正式實驗：10 個 benchmark × 4 個 formal config × 全部 policy，
# 結果存成 CSV，跑完自動檢查結果，再印出摘要表。
#
# 用法：
#   ./scripts/run_all.sh                 # 結果寫到 results/formal_results.csv
#   POLICIES=FIFO,LRU ./scripts/run_all.sh
#   BENCH_DIR=/path/to/cache_benchmarks_student ./scripts/run_all.sh
#   COST_ARGS="--miss-penalty 200 --wb-penalty 50" ./scripts/run_all.sh   # 改 cost 參數
#
# 產生的檔案：
#   results/formal_results.csv   每一列 = 一次實驗 (trace, config, policy)
#   results/run_info.txt         執行環境紀錄（日期、編譯器、git 版本、耗時），方便重現

set -euo pipefail
cd "$(dirname "$0")/.."

BENCH_DIR="${BENCH_DIR:-../cache_benchmarks_student}"
POLICIES="${POLICIES:-all}"
COST_ARGS="${COST_ARGS:-}"      # 空白 = 用預設 cost 參數（hit 1、miss 100、writeback 100）
OUT_DIR="results"
OUT_CSV="$OUT_DIR/formal_results.csv"
INFO="$OUT_DIR/run_info.txt"
SIM=./bin/cachesim

# 由小到大排列的 4 個官方 config
CONFIGS=(
    "$BENCH_DIR/configs/formal_4KiB_4way.org"
    "$BENCH_DIR/configs/formal_16KiB_4way.org"
    "$BENCH_DIR/configs/formal_64KiB_8way.org"
    "$BENCH_DIR/configs/formal_256KiB_8way.org"
)

# ---------- 0. 前置檢查 ----------
if [ ! -d "$BENCH_DIR/benchmarks" ]; then
    echo "找不到 ${BENCH_DIR}/benchmarks（請用 BENCH_DIR 指定 benchmark 資料夾）" >&2
    exit 1
fi
echo "[1/4] 編譯"
make -s

# ---------- 1. 組合參數 ----------
ARGS=()
for c in "${CONFIGS[@]}"; do ARGS+=(-c "$c"); done
for t in "$BENCH_DIR"/benchmarks/B*.trace; do ARGS+=(-t "$t"); done

# ---------- 2. 執行 ----------
mkdir -p "$OUT_DIR"
echo "[2/4] 執行實驗：$(ls "$BENCH_DIR"/benchmarks/B*.trace | wc -l | tr -d ' ') benchmarks × ${#CONFIGS[@]} configs × policies=$POLICIES"
start=$(date +%s)
# shellcheck disable=SC2086  # COST_ARGS 要拆成多個參數
"$SIM" "${ARGS[@]}" -p "$POLICIES" $COST_ARGS --csv > "$OUT_CSV"
end=$(date +%s)
echo "      完成，耗時 $((end - start)) 秒 → $OUT_CSV ($(($(wc -l < "$OUT_CSV") - 1)) 筆)"

# ---------- 3. 自動檢查 ----------
echo "[3/4] 檢查結果"
./scripts/check_results.sh "$OUT_CSV" "$BENCH_DIR/manifest.csv"

# 紀錄執行環境（報告和 Demo 時證明結果可重現）
{
    echo "date      : $(date '+%Y-%m-%d %H:%M:%S')"
    echo "host      : $(uname -srm)"
    echo "compiler  : $(${CXX:-g++} --version 2>&1 | head -1)"
    # 檢查「程式」是否有未 commit 的改動；results/ 是這支腳本自己剛寫入的，要排除
    echo "git commit: $(git rev-parse --short HEAD 2>/dev/null || echo 'n/a')$(git diff --quiet HEAD -- . ':(exclude)results' 2>/dev/null || echo ' (with uncommitted changes)')"
    echo "policies  : $POLICIES"
    echo "cost args : ${COST_ARGS:-(defaults: hit 1, miss 100, writeback 100)}"
    echo "configs   : ${CONFIGS[*]##*/}"
    echo "elapsed   : $((end - start)) s"
} > "$INFO"

# ---------- 4. 摘要 ----------
echo "[4/4] 摘要（* = 該列最低）"
./scripts/summarize.sh "$OUT_CSV" miss_rate
echo
echo "其他指標：./scripts/summarize.sh $OUT_CSV amat | traffic_wb_bytes | total_writebacks"
echo "miss 的原因：./scripts/summarize_3c.sh $OUT_CSV [policy]"
