#!/usr/bin/env bash
# run_tests.sh
# 用手算的小例子驗證 cost model（規格要求：自訂 cost 要用手算例子驗證）。
# 預期值在 tests/expected_cost.txt，推導過程寫在 tests/traces/*.trace 的註解裡。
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
[ "$fail" -eq 0 ]
