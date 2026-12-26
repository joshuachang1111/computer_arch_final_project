#!/usr/bin/env bash
# summarize.sh
# 把結果 CSV 整理成好讀的表格：每個 config 一張表，
# 列 = benchmark，欄 = policy，* 標出該列數值最低（最好）的 policy。
# OPT 是理論下界、硬體做不到，只當參考，不參與 * 的比較。
#
# 用法：
#   ./scripts/summarize.sh results/formal_results.csv              # 預設：miss rate (%)
#   ./scripts/summarize.sh results/formal_results.csv amat         # 平均存取時間 (cycles)
#   ./scripts/summarize.sh results/formal_results.csv traffic_wb_bytes
# 第二個參數可以是 CSV 表頭裡的任何數值欄位名稱。

set -euo pipefail
CSV="$1"
METRIC="${2:-miss_rate}"

awk -F, -v metric="$METRIC" '
NR == 1 {
    # 依表頭名稱找欄位，之後 CSV 加欄位也不用改這支腳本
    for (i = 1; i <= NF; i++) col[$i] = i
    if (!(metric in col)) { print "unknown metric: " metric > "/dev/stderr"; bad = 1; exit 1 }
    mc = col[metric]; tc = col["trace"]; cc = col["config"]; pc = col["policy"]
    capc = col["capacity_bytes"]; misc = col["misses"]
    next
}
{
    if (!($cc in seenCfg)) { seenCfg[$cc] = 1; cfgs[++nc] = $cc; cap[$cc] = $capc }
    if (!($tc in seenTr))  { seenTr[$tc]  = 1; trs[++nt]  = $tc }
    if (!($pc in seenPol)) { seenPol[$pc] = 1; pols[++np] = $pc }
    val[$cc, $tc, $pc] = $mc
    totMiss[$cc, $pc] += $misc
}
END {
    if (bad) exit 1
    scale = (metric == "miss_rate") ? 100 : 1          # miss rate 以 % 顯示
    unit  = (metric == "miss_rate") ? "miss rate %" : metric
    for (c = 1; c <= nc; c++) {
        cfg = cfgs[c]
        printf "\n== %s (%d bytes) — %s ==\n", cfg, cap[cfg], unit
        printf "%-22s", "benchmark"
        for (p = 1; p <= np; p++) printf " %12s", pols[p]
        printf "\n"
        for (t = 1; t <= nt; t++) {
            tr = trs[t]
            best = ""
            for (p = 1; p <= np; p++) {
                if (pols[p] == "OPT") continue
                v = val[cfg, tr, pols[p]] + 0
                if (best == "" || v < best) best = v
            }
            printf "%-22s", tr
            for (p = 1; p <= np; p++) {
                v = val[cfg, tr, pols[p]] + 0
                mark = (pols[p] != "OPT" && v == best) ? "*" : " "
                if (v * scale >= 1e7) printf " %11d%s", v * scale, mark
                else                  printf " %11.2f%s", v * scale, mark
            }
            printf "\n"
        }
        printf "%-22s", "TOTAL misses"
        for (p = 1; p <= np; p++) printf " %12d", totMiss[cfg, pols[p]]
        printf "\n"
    }
}' "$CSV"
