#!/usr/bin/env bash
# run_tests.sh
# 用手算的小例子驗證 cost model（規格要求）、每個 policy 的逐筆 hit/miss、3C 分類、
# 以及 LSB / XOR indexing。
# 預期值在 tests/expected_{cost,policy,3c,indexing}.txt，
# 推導過程寫在 tests/traces/*.trace 的註解裡。
#
# 用法：./scripts/run_tests.sh

set -u
cd "$(dirname "$0")/.."

SIM=./bin/cachesim
CONFIG=tests/configs/tiny_16B_2set_2way.org
if [ ! -x "$SIM" ]; then echo "請先執行 make"; exit 1; fi

pass=0
fail=0
# CSV 欄位：10=accesses 11=hits 12=misses 15=writes 22=total_writebacks
#           26=total_cycles 27=amat 28=traffic_wb 29=traffic_wt
while read -r trace policy hit miss wb e_acc e_hit e_miss e_wr e_wb e_cyc e_amat e_twb e_twt; do
    case "$trace" in ''|\#*) continue ;; esac
    file=$(ls tests/traces/"${trace}"_*.trace 2>/dev/null | head -1)
    if [ -z "$file" ]; then echo "找不到 ${trace} 的 trace 檔"; fail=$((fail + 1)); continue; fi

    expected="$e_acc $e_hit $e_miss $e_wr $e_wb $e_cyc $e_amat $e_twb $e_twt"
    actual=$("$SIM" -c "$CONFIG" -t "$file" -p "$policy" --csv --no-header \
                 --hit-latency "$hit" --miss-penalty "$miss" --wb-penalty "$wb" \
             | awk -F, '{print $10, $11, $12, $15, $22, $26, $27, $28, $29}')

    if [ "$expected" = "$actual" ]; then
        result="PASS"; pass=$((pass + 1))
    else
        result="FAIL"; fail=$((fail + 1))
    fi
    printf "%-4s %-5s cost(%s/%s/%s)  %s\n" "$trace" "$policy" "$hit" "$miss" "$wb" "$result"
    if [ "$result" = "FAIL" ]; then
        echo "     expected: $expected"
        echo "     actual  : $actual"
    fi
done < tests/expected_cost.txt

echo "----------------------------------------"
echo "Cost tests: $pass passed, $fail failed"

# ---------- policy：逐筆比對 hit/miss 序列 ----------
ppass=0
pfail=0
while read -r trace policy expected; do
    case "$trace" in ''|\#*) continue ;; esac
    file=$(ls tests/traces/"${trace}"_*.trace 2>/dev/null | head -1)
    if [ -z "$file" ]; then echo "找不到 ${trace} 的 trace 檔"; pfail=$((pfail + 1)); continue; fi
    # -v 的逐筆輸出在 stderr，每行第 5 欄是 HIT 或 MISS
    actual=$("$SIM" -c "$CONFIG" -t "$file" -p "$policy" -v --csv 2>&1 >/dev/null \
             | awk '/^#/ { printf "%s", substr($5, 1, 1) }')
    if [ "$expected" = "$actual" ]; then
        result="PASS"; ppass=$((ppass + 1))
    else
        result="FAIL (actual $actual)"; pfail=$((pfail + 1))
    fi
    printf "%-4s %-6s %-10s %s\n" "$trace" "$policy" "$expected" "$result"
done < tests/expected_policy.txt

echo "----------------------------------------"
echo "Policy tests: $ppass passed, $pfail failed"

# ---------- 3C 分類 ----------
cpass=0
cfail=0
# CSV 欄位：12=misses 30=compulsory 31=capacity 32=conflict 33=fa_lru_misses
while read -r trace policy e_miss e_comp e_cap e_conf e_fa; do
    case "$trace" in ''|\#*) continue ;; esac
    file=$(ls tests/traces/"${trace}"_*.trace 2>/dev/null | head -1)
    if [ -z "$file" ]; then echo "找不到 ${trace} 的 trace 檔"; cfail=$((cfail + 1)); continue; fi
    expected="$e_miss $e_comp $e_cap $e_conf $e_fa"
    actual=$("$SIM" -c "$CONFIG" -t "$file" -p "$policy" --csv --no-header | awk -F, '{print $12, $30, $31, $32, $33}')
    if [ "$expected" = "$actual" ]; then
        result="PASS"; cpass=$((cpass + 1))
    else
        result="FAIL (actual $actual)"; cfail=$((cfail + 1))
    fi
    printf "%-4s %-6s %-12s %s\n" "$trace" "$policy" "$expected" "$result"
done < tests/expected_3c.txt

echo "----------------------------------------"
echo "3C tests: $cpass passed, $cfail failed"

# ---------- indexing：逐筆比對 set 編號和 hit/miss（LRU） ----------
ipass=0
ifail=0
while read -r trace indexing e_sets e_hits; do
    case "$trace" in ''|\#*) continue ;; esac
    file=$(ls tests/traces/"${trace}"_*.trace 2>/dev/null | head -1)
    if [ -z "$file" ]; then echo "找不到 ${trace} 的 trace 檔"; ifail=$((ifail + 1)); continue; fi
    expected="$e_sets $e_hits"
    # -v 每行第 4 欄是 set=N，第 5 欄是 HIT 或 MISS
    actual=$("$SIM" -c "$CONFIG" -t "$file" -p LRU -i "$indexing" -v --csv 2>&1 >/dev/null \
             | awk '/^#/ { sub(/^set=/, "", $4); s = s $4; h = h substr($5, 1, 1) } END { print s, h }')
    if [ "$expected" = "$actual" ]; then
        result="PASS"; ipass=$((ipass + 1))
    else
        result="FAIL (actual $actual)"; ifail=$((ifail + 1))
    fi
    printf "%-4s %-4s %-20s %s\n" "$trace" "$indexing" "$expected" "$result"
done < tests/expected_indexing.txt

echo "----------------------------------------"
echo "Indexing tests: $ipass passed, $ifail failed"
[ "$fail" -eq 0 ] && [ "$pfail" -eq 0 ] && [ "$cfail" -eq 0 ] && [ "$ifail" -eq 0 ]
