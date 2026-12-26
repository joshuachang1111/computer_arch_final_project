#!/usr/bin/env bash
# summarize_3c.sh
# 每個 benchmark 的 miss 原因（佔總存取次數的 %）：compulsory / capacity / conflict。
# 三欄加總 = miss rate。FA-LRU = 同容量、全相聯 LRU 的 miss rate（對照用）。
#
# 用法：./scripts/summarize_3c.sh results/formal_results.csv [policy，預設 LRU]

set -euo pipefail
awk -F, -v policy="${2:-LRU}" '
NR == 1 { for (i = 1; i <= NF; i++) col[$i] = i; next }
$col["policy"] == policy {
    if (!($col["config"] in seen)) { seen[$col["config"]] = 1; cfgs[++n] = $col["config"] }
    a = $col["accesses"]
    text[$col["config"]] = text[$col["config"]] sprintf("%-22s %10.2f %10.2f %10.2f %10.2f %10.2f\n", $col["trace"],
        100 * $col["compulsory_misses"] / a, 100 * $col["capacity_misses"] / a,
        100 * $col["conflict_misses"] / a, 100 * $col["misses"] / a, 100 * $col["fa_lru_misses"] / a)
}
END {
    if (!n) { print "no rows for policy " policy > "/dev/stderr"; exit 1 }
    for (i = 1; i <= n; i++) {
        printf "\n== %s — %s ==\n%-22s %10s %10s %10s %10s %10s\n", cfgs[i], policy, "benchmark", "compulsory", "capacity", "conflict", "miss rate", "FA-LRU"
        printf "%s", text[cfgs[i]]
    }
}' "$1"
