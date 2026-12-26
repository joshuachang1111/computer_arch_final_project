#!/usr/bin/env bash
# check_results.sh
# 檢查實驗結果 CSV 的正確性（不需要標準答案也能做的檢查）：
#   1. 每一列 hits + misses == accesses
#   2. 每個 trace 的 accesses 等於 manifest.csv 的 access_count（確認 trace 讀取正確）
#   3. 同一個 trace 在所有 config / policy 下的 accesses 都相同
#   4. OPT 的 misses 不能比任何 policy 多（理論下界）
#   5. 3C 三類加總 == misses；block 為 64 B 時 compulsory == manifest 的 unique_blocks64
#   6. direct-mapped（ways=1）時，所有 policy 的 misses 必須相同（沒有選擇空間）
#
# 用法：./scripts/check_results.sh <results.csv> [manifest.csv]

set -euo pipefail
CSV="$1"
MANIFEST="${2:-}"

# CSV 欄位：1=trace 2=config 6=ways 8=indexing 9=policy 10=accesses 11=hits 12=misses
awk -F, -v manifest="$MANIFEST" '
BEGIN {
    # 讀 manifest：path 欄 (5) 取檔名去副檔名當 key，access_count 在第 9 欄
    if (manifest != "") {
        while ((getline line < manifest) > 0) {
            split(line, f, ",")
            if (f[1] == "id") continue
            n = split(f[5], parts, "/"); name = parts[n]; sub(/\.trace$/, "", name)
            expected[name] = f[9]; unique[name] = f[14]
        }
    }
}
NR == 1 { next }   # 表頭
{
    rows++
    if ($11 + $12 != $10) { print "  FAIL hits+misses != accesses: " $1 " " $2 " " $9; bad++ }

    if (!($1 in acc)) acc[$1] = $10
    else if (acc[$1] != $10) { print "  FAIL accesses differ across runs: " $1; bad++ }

    if (manifest != "" && ($1 in expected) && expected[$1] != $10) {
        print "  FAIL " $1 " accesses=" $10 " but manifest says " expected[$1]; bad++
    }

    if ($30 + $31 + $32 != $12) { print "  FAIL 3C sum != misses: " $1 " " $2 " " $9; bad++ }
    if (($1 in unique) && $4 == 64 && $30 != unique[$1]) {
        print "  FAIL " $1 " compulsory=" $30 " but manifest unique_blocks64=" unique[$1]; bad++
    }

    k = $1 SUBSEP $2 SUBSEP $8
    if ($9 == "OPT") opt[k] = $12
    else if (!(k in low) || $12 < low[k]) { low[k] = $12; lowName[k] = $9 }

    if ($6 == 1) {
        key = $1 SUBSEP $2 SUBSEP $8
        if (!(key in dm)) dm[key] = $12
        else if (dm[key] != $12) { print "  FAIL direct-mapped misses differ between policies: " $1 " " $2; bad++ }
    }
}
END {
    for (k in opt) if ((k in low) && opt[k] + 0 > low[k] + 0) {
        split(k, q, SUBSEP); print "  FAIL OPT has more misses than " lowName[k] ": " q[1] " " q[2]; bad++
    }
    ntrace = 0; for (t in acc) ntrace++
    checked = 0; for (t in acc) if (t in expected) checked++
    printf "  %d rows, %d traces; hits+misses=accesses: %s; consistent accesses: %s",
           rows, ntrace, (bad ? "see above" : "OK"), (bad ? "see above" : "OK")
    if (manifest != "") printf "; matches manifest: %d/%d", checked, ntrace
    nopt = 0; for (k in opt) nopt++
    if (nopt) printf "; OPT <= all policies: %s (%d cases)", (bad ? "see above" : "OK"), nopt
    printf "; 3C sums and compulsory counts: %s", (bad ? "see above" : "OK")
    printf "\n"
    if (bad) { printf "  %d check(s) FAILED\n", bad; exit 1 }
    print "  All checks passed."
}' "$CSV"
