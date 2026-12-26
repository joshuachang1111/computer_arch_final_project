#!/usr/bin/env bash
# compare_indexing.sh
# 並排比較 LSB 和 XOR：miss rate 和 conflict miss（都是佔總存取次數的 %）。
# 同時檢查：accesses、compulsory、全相聯 LRU 的 miss 數和 indexing 無關，兩邊必須相同。
#
# 用法：./scripts/compare_indexing.sh <LSB csv> <XOR csv> [policy，預設 LRU]

set -euo pipefail
awk -F, -v policy="${3:-LRU}" '
FNR == 1 { file++; if (file == 1) for (i = 1; i <= NF; i++) col[$i] = i; next }
{
    c = $col["config"]; t = $col["trace"]; p = $col["policy"]; k = c SUBSEP t SUBSEP p
    same = $col["accesses"] " " $col["compulsory_misses"] " " $col["fa_lru_misses"]
    if (file == 1) {
        inv[k] = same; miss[k] = $col["misses"]; conf[k] = $col["conflict_misses"]
        next
    }
    if (inv[k] != same) { print "  FAIL indexing-independent counts differ: " c " " t " " p; bad++ }
    rows++
    tot1[c, p] += miss[k]; tot2[c, p] += $col["misses"]
    if (p != policy) next
    if (!(c in seen)) { seen[c] = 1; cfgs[++n] = c }
    a = $col["accesses"]; d = 100 * ($col["misses"] - miss[k]) / a
    text[c] = text[c] sprintf("%-22s %9.2f %9.2f %+9.2f   %9.2f %9.2f %9.2f\n", t,
        100 * miss[k] / a, 100 * $col["misses"] / a, d,
        100 * conf[k] / a, 100 * $col["conflict_misses"] / a, 100 * $col["fa_lru_misses"] / a)
}
END {
    if (!n) { print "no rows for policy " policy > "/dev/stderr"; exit 1 }
    if (bad) exit 1
    printf "  %d rows: accesses, compulsory and FA-LRU misses identical for LSB and XOR\n", rows
    for (i = 1; i <= n; i++) {
        c = cfgs[i]
        printf "\n== %s — %s ==\n%-22s %9s %9s %9s   %9s %9s %9s\n", c, policy,
               "benchmark", "miss LSB", "miss XOR", "change", "conf LSB", "conf XOR", "FA-LRU"
        printf "%sTOTAL misses           LSB %d  XOR %d  (%+.1f%%)\n", text[c],
               tot1[c, policy], tot2[c, policy], 100 * (tot2[c, policy] / tot1[c, policy] - 1)
    }
}' "$1" "$2"
