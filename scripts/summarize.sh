#!/usr/bin/env bash
# summarize.sh
# 把結果 CSV 整理成好讀的表格：每個 config 一張表，
# 列 = benchmark，欄 = policy，值 = miss rate (%)，* 標出該列最低的 policy。
#
# 用法：./scripts/summarize.sh results/formal_results.csv

set -euo pipefail
CSV="$1"

# CSV 欄位：1=trace 2=config 7=capacity 9=policy 10=accesses 12=misses
awk -F, '
NR == 1 { next }
{
    if (!($2 in seenCfg)) { seenCfg[$2] = 1; cfgs[++nc] = $2; cap[$2] = $7 }
    if (!($1 in seenTr))  { seenTr[$1]  = 1; trs[++nt]  = $1 }
    if (!($9 in seenPol)) { seenPol[$9] = 1; pols[++np] = $9 }
    miss[$2, $1, $9] = $12
    acc[$2, $1, $9]  = $10
    totMiss[$2, $9] += $12
}
END {
    for (c = 1; c <= nc; c++) {
        cfg = cfgs[c]
        printf "\n== %s (%d bytes) ==\n", cfg, cap[cfg]
        printf "%-22s", "benchmark"
        for (p = 1; p <= np; p++) printf " %9s", pols[p]
        printf "\n"
        for (t = 1; t <= nt; t++) {
            tr = trs[t]
            best = -1
            for (p = 1; p <= np; p++) {
                m = miss[cfg, tr, pols[p]]
                if (best < 0 || m < best) best = m
            }
            printf "%-22s", tr
            for (p = 1; p <= np; p++) {
                m = miss[cfg, tr, pols[p]]
                rate = 100.0 * m / acc[cfg, tr, pols[p]]
                printf " %8.2f%s", rate, (m == best ? "*" : " ")
            }
            printf "\n"
        }
        printf "%-22s", "TOTAL misses"
        for (p = 1; p <= np; p++) printf " %9d", totMiss[cfg, pols[p]]
        printf "\n"
    }
}' "$CSV"
