# Cache Policy 評估框架：進度紀錄

> 每完成一個階段就更新這份檔案。最後更新：2026-12-26

## 目前狀態
**第 7 階段完成**：報告用的 1 張主表和 3 張圖都在 `report/figures.xlsx`（Excel 原生圖表，可直接編輯）。
**下一步**：第 8 階段，一起寫報告（篇幅上限：一張 A4 正反兩面，最多兩頁）。


---

## 階段總覽

| 階段 | 內容 | 狀態 |
|---|---|---|
| 0 | 專案結構、Makefile | ✅ 完成 |
| 1 | config/trace 讀取、Cache、FIFO/LRU/NRU、sanity 驗證 | ✅ 完成 |
| 2 | 批次自動化：`run_all.sh` → `results/*.csv`，自動檢查和摘要 | ✅ 完成 |
| 3 | Cost model：misses / cycles / AMAT / 記憶體流量（write-back、write-through），手算驗證 | ✅ 完成 |
| 4 | 延伸 policy：Belady OPT、SRRIP、BRRIP | ✅ 完成 |
| 5 | 3C miss 分類（compulsory / capacity / conflict） | ✅ 完成 |
| 6 | XOR indexing | ✅ 完成 |
| 7 | 實驗 E1～E7、畫圖 | ✅ 完成 |
| 8 | 報告：一張 A4 正反兩面，最多兩頁（含 LLM 使用說明） | ⬜ |
| 9 | 打包 `<學號>.tar.gz`、在 nthucad 上測試 | ⬜ |

---

## 怎麼用

```bash
make              # 編譯 → bin/cachesim
make sanity       # 跑 sanity 驗證（9 筆，和 expected_results.txt 比對）
make test         # sanity + 手算的 cost model、policy、3C、indexing 測試
make indexing     # LSB vs XOR 的比較（要先跑過 make experiments）
make crosscheck   # 和獨立的 Python 實作逐筆比對（需要 python3，約 3 秒）
make experiments  # 正式實驗 → results/formal_results.csv，自動檢查 + 摘要表
make ablation     # 矩陣乘法對照實驗：迴圈順序 vs 分塊
make clean
```

### 腳本（scripts/）
| 腳本 | 做什麼 |
|---|---|
| `run_sanity.sh` | 3 個 sanity trace × FIFO/LRU/NRU，和標準答案比對 |
| `run_all.sh` | 10 benchmark × 4 formal config × 全部 policy → `results/formal_results.csv`、`results/run_info.txt` |
| `check_results.sh` | 不需標準答案的檢查：hits+misses=accesses、access 數和 manifest 一致、1-way 時各 policy 結果相同 |
| `run_matmul_ablation.sh` | 產生 i-j-k、i-k-j、分塊三種矩陣乘法 trace，先確認能逐位元組重現 B04/B05，再比較 → `results/matmul_ablation.csv` |
| `run_tests.sh` | 手算的 cost model 和 policy 測試（`tests/expected_*.txt`） |
| `crosscheck.py` | 獨立 Python 實作交叉比對，並用窮舉驗證 OPT |
| `run_indexing.sh`、`compare_indexing.sh` | 跑 XOR 並和 LSB 並排比較（參數選 policy，預設 LRU） |
| `make_figures.py` | 由 CSV 產生 `report/figures.xlsx`（只在自己的電腦跑，需要 `xlsxwriter`） |
| `summarize_3c.sh` | 每個 benchmark 的 miss 原因（第二個參數選 policy，預設 LRU） |
| `summarize.sh` | CSV → 每個 config 一張表（`*` 標最低）；第二個參數選指標：`miss_rate`（預設）、`amat`、`traffic_wb_bytes`、`total_writebacks`… |

`-c` 和 `-t` 都可以給多次；程式依 trace → config → policy 的順序執行，每份 trace 只讀一次。

Cost 參數：`--hit-latency`、`--miss-penalty`、`--wb-penalty`、`--word-size`；
`run_all.sh` 用環境變數 `COST_ARGS="--miss-penalty 200"` 傳入。

---

## Cost model（src/cost_model.{h,cpp}）

**假設**：單層 cache、write-back + write-allocate、沒有 write buffer；所有 policy 用同一組參數。
預設參數：hit 1 cycle、miss +100 cycles、writeback +100 cycles、word 4 B。

| 指標 | 定義 | 意義 |
|---|---|---|
| `cost_misses` | misses | 規格要求的基本 cost |
| `total_writebacks` | 執行中被踢掉的 dirty block + 結束時還在 cache 的 dirty block | 每個 dirty block 最終都要寫回；計入 flush 才公平 |
| `total_cycles` | accesses×hit + misses×miss + total_writebacks×wb | 總共花多少時間 |
| `amat` | total_cycles / accesses | 平均每次存取花幾個 cycle |
| `traffic_wb_bytes` | (misses + total_writebacks) × block size | write-back 下記憶體搬了多少資料 |
| `traffic_wt_bytes` | misses × block size + writes × word size | 如果改成 write-through，記憶體搬多少資料（對照用） |

**驗證**：`tests/traces/T01_cost_writeback.trace`（8 次存取，含 dirty 踢出、M、flush），
推導過程寫在檔案註解裡；用兩組參數（1/100/100、2/50/20）測 4 種情況，全部和手算一致。

```bash
# 單一實驗（文字輸出）
./bin/cachesim -c ../cache_benchmarks_student/configs/sanity_cache.org \
               -t ../cache_benchmarks_student/sanity/S01_sanity_basic.trace -p LRU

# 多個 trace、多個 policy、CSV 輸出
./bin/cachesim -c ../cache_benchmarks_student/configs/formal_16KiB_4way.org \
               -t ../cache_benchmarks_student/benchmarks/B01_thrash_loop.trace \
               -t ../cache_benchmarks_student/benchmarks/B02_scan_pollute.trace \
               -p all --csv

# 逐筆印出 hit/miss（印到 stderr），手動驗證用
./bin/cachesim -c ... -t ... -p FIFO,LRU,NRU -v
```

---

## 程式架構（src/）

```
main.cpp            進入點，只做組裝：parseArgs → runFromOptions
cli.{h,cpp}         命令列參數 → Options
runner.{h,cpp}      [Experiment Driver] 每個 (trace, policy) 建立全新 Cache 並執行
config.{h,cpp}      [Input] 讀取 .org，檢查 2 的冪次，算 offsetBits / indexBits
trace.{h,cpp}       [Input] 讀取 .trace，M 拆成 load + store
indexer.{h,cpp}     地址 → set（LSB、XOR）
cache.{h,cpp}       [Cache Simulator] tag array、valid、dirty；透過 hooks 呼叫 policy
policy.h            [Policy Core] 抽象介面 reset / onHit / onFill / chooseVictim
policy_factory.cpp  名稱 → policy 物件（新增 policy 在這裡登記）
policies/           fifo / lru / nru / rrip（SRRIP、BRRIP）/ opt
stats.h             [Evaluator] 計數
miss_classifier.*    [Evaluator] 3C 分類（和同容量的全相聯 LRU 比較）
cost_model.{h,cpp}  [Evaluator] 由計數算 cycles、AMAT、流量
reporter.{h,cpp}    [Output] 文字 / CSV 輸出
util.{h,cpp}        字串小工具
```

### 一次存取的流程（cache.cpp `Cache::access`）
1. `blockAddr = addr >> offsetBits`，`set = indexer.setIndex(blockAddr)`
2. 在 set 內找 `valid && blockAddr 相同` 的 way → **HIT** → `policy.onHit`
3. MISS：找編號最小的 invalid way
4. 沒有 invalid way → `policy.chooseVictim(set)`，記錄是否 evict 或 writeback
5. 放入新 block（dirty = 是否為寫入）→ `policy.onFill`

### 重要設計決定（報告會用到）
- **XOR indexing**：`set = index XOR tag 最低的 indexBits 位元`。正式結果（`formal_results.csv`）維持 LSB，XOR 另存 `xor_results.csv`。
- **Tag 存完整的 block address**：不論用 LSB 或 XOR indexing 都能正確辨識 block。
- **invalid way 由 Cache 選（編號最小）**：符合 NRU 規格，FIFO/LRU 不受影響。
- **LRU recency 表示法**：每條 line 一個 64-bit 時間戳記，hit 和 fill 都更新，踢掉最小的。
- **FIFO**：每條 line 一個插入時間戳記，只有 fill 會更新。
- **NRU**：每條 line 1 個 reference bit；set 全為 1 時才清除；不用 rotating pointer。
- **SRRIP / BRRIP**：每條 line 一個 2-bit RRPV；hit → 0；踢編號最小、RRPV=3 的 way，沒有就全部 +1 再找。
  差別只在新 block 的 RRPV：SRRIP 一律 2；BRRIP 是 3，每 32 次 fill 才一次 2（論文是 1/32 機率，這裡用計數器以便重現）。
- **OPT**：踢掉下次使用最晚的 block。需要未來資訊，所以介面多了兩個可選 hook（`prepare`、`beginAccess`），其他 policy 不受影響。只保證 miss 最少，是比較基準，不是可實作的硬體。
- **Write-allocate**：miss（含 store miss）一律把 block 載入；store 會把 dirty 設為 1。
- **每次實驗都 new 一個 Cache**：保證從空 cache 和全新的 policy 狀態開始。
- **整份 trace 讀進記憶體**：多個 policy 共用，之後 OPT 也需要看未來。

---

## 驗證紀錄
| 項目 | 結果 |
|---|---|
| Sanity 3 trace × 3 policy 和 expected_results.txt 比對 | ✅ 9/9 PASS |
| hits + misses = accesses（sanity script 自動檢查） | ✅ |
| S02 逐筆輸出和規格第 7 頁的表格對照 | ✅ FIFO/NRU：M M H M M H；LRU：M M H M H H |
| B10 access 數 = manifest 的 2,000,000 | ✅ |
| 速度：B10（200 萬次存取）× 3 policy | 約 0.4 秒 |
| 編譯：`-std=c++11 -Wall -Wextra -pedantic` 無警告 | ✅ |
| 正式實驗 120 筆：hits+misses=accesses、10/10 trace 的 access 數和 manifest 一致 | ✅ |
| 檢查腳本的反向測試：竄改一筆 hits → 正確回報 FAIL | ✅ |
| 1-way（direct-mapped）16KiB：FIFO/LRU/NRU 的 misses 完全相同 | ✅ |
| **在 nthucad（Demo 平台，g++ 15.2）親手 clone、編譯、執行**：sanity 9/9，正式實驗 120 筆全部通過檢查 | ✅ 2026-12-07 |
| **跨平台重現**：nthucad 和 Mac（Apple clang 15）的摘要表用 `diff` 比對，55 行完全相同 | ✅ 2026-12-07 |
| Policy 手算測試（T02 循環、T03 scan）× 6 policy 逐筆比對：12/12 PASS | ✅ |
| 獨立 Python 實作交叉比對：300 個隨機案例 × 6 policy，逐筆 hit/miss、writeback、dirty 全部一致；故意改錯 BRRIP 週期會被抓到 | ✅ |
| OPT：300 個案例都等於窮舉的最少 miss；正式實驗 40 種組合都 ≤ 其他 policy | ✅ |
| 加入新 policy 後，FIFO/LRU/NRU 的 120 筆結果完全不變 | ✅ |
| nthucad 實機（使用者手動執行，版本 `42169a3`）：LSB + XOR 共 480 筆和 GitHub 上的結果完全相同 | ✅ |
| `report/figures.xlsx`：用 Excel 完整重算公式，數字和正式結果一致 | ✅ |
| Indexing 手算測試 6/6 PASS（逐筆比對 set 編號和 hit/miss）；Python 交叉比對隨機使用 LSB / XOR，1800 次一致；故意改錯位移會被抓到 | ✅ |
| XOR 240 筆：accesses、compulsory、全相聯 LRU misses 都和 LSB 相同（這些與 indexing 無關） | ✅ |
| 3C 手算測試 6/6 PASS；Python 用 stack distance 重算，1800 次全部一致；只有 1 個 set 時 LRU 的 conflict = 0 | ✅ |
| 正式實驗 240 筆：3C 加總 = misses，compulsory = manifest 的 unique_blocks64 | ✅ |
| Cost model 手算測試：4/4 PASS；反向測試（改錯預期值）→ 正確 FAIL | ✅ |

## 初步觀察（之後寫進分析）
資料來源：`results/formal_results.csv`
- **B01 循環**：4-way（4KiB、16KiB）三個 policy 都是 **100% miss**，循環長度（5、9 個衝突 block）大於 way 數 → 經典 thrashing。8-way 時降到 2.24% = 224 次 miss，**正好等於 manifest 的 224 個不同 block** → 只剩第一次碰到的 compulsory miss。（9 個 block 的循環在 64KiB/8-way 沒有 thrash，是因為 set 從 64 變成 128，9 個 block 分散成每個 set 最多 5 個，放得進 8-way。）
- **LRU 整體最好，NRU 很接近，FIFO 最差**：例如 16KiB 的總 misses：FIFO 2.57M、LRU 2.36M、NRU 2.33M（NRU 小勝，主要贏在 B08）。
- **B02 掃描汙染**：LRU 在 64KiB 以上都是 38.08% = 3808 次 miss（16KiB 是 38.18%，已經很接近），**正好等於 manifest 的 3808 個不同 block** → 全是 compulsory miss，加容量也救不了。但 FIFO 在 16KiB 是 43.76%，比 LRU 多 → FIFO 會把 hot set 踢掉（不知道它們常被用到）。4KiB 時 LRU 也失守（58.81%）→ 這正是 SRRIP 要解決的情境。
- **B04 vs B05（矩陣乘法）**：B05 同時做了「16×16 分塊」和「塊內迴圈改成 i-k-j」。用自寫產生器（已確認能逐位元組重現 B04、B05）多做一個「i-k-j 不分塊」版本來拆開兩個因素（LRU）：
  - 4KiB：i-j-k 25.52% → i-k-j 3.22% → 分塊 3.52%：**主要功臣是迴圈順序**。3C 顯示 i-j-k 在 4KiB 幾乎全是 **capacity** miss（25.38%，conflict 0%）：B 的一欄就要 64 個 block，剛好等於整個 cache
  - 16KiB：i-j-k 25.50% → i-k-j 3.22% → 分塊 **0.51%**。3C 顯示 4KiB 時分塊的 miss 主要是 **conflict**（2.93%；全相聯只要 0.59%）→ 容量其實夠，是 set 太擠讓分塊失效；16KiB 時 conflict 降到 0.14%，分塊才發揮效果
  - 64KiB 以上都只剩 1536 次 compulsory miss
  - i-k-j 的 33,792 次 miss 可以手算：B 的列每次重新載入 64×64×8 = 32,768，加上 A、C 各 512 → 完全吻合
  - → **軟體存取順序的影響（約 8 倍）遠大於 policy（幾個 %）**
  - 重現方式：`make ablation`（`tools/gen_matmul.cpp` + `scripts/run_matmul_ablation.sh` → `results/matmul_ablation.csv`）
- **B09**：4KiB 時 LRU 6.50% 明顯優於 FIFO/NRU 的 8.09%；容量加大後三者相同。
- **B08**：4KiB 時三個 policy 都約 99% miss（working set 遠大於 cache）；16KiB 時 NRU 35.9% < LRU 37.6% < FIFO 44.3%。
- **容量夠大時（256KiB），policy 差異幾乎消失** → policy 只有在「cache 裝不下但差一點」的時候才重要。

**第 4 階段的觀察**
- **LRU 到 OPT 的差距**（總 miss 可再減少的比例）：4KiB 31.9%、16KiB 34.1%、64KiB 11.6%、256KiB 5.7% → 小 cache 的 policy 改進空間最大。
- **BRRIP 能救 thrashing，SRRIP 不行**：B01 在 4-way 時 FIFO/LRU/NRU/SRRIP 都是 100%，BRRIP 61.92%，OPT 44.66%。
- **抗 scan**：B02 在 4KiB，LRU 58.81% → SRRIP 50.95% → BRRIP 38.40%，幾乎等於 OPT 的 38.08%。
- **BRRIP 的失效案例 B09**：16KiB 時 6.50%（LRU）→ 36.75%。被踢掉的 block 有 93.8% 進來後從沒被 hit 過（LRU 0.0%、SRRIP 3.1%）：stencil 的 block 馬上會再用到，BRRIP 卻假設新 block 沒用。（第 6 階段補充：這只在多條資料流撞進同一個 set 時才發生，見下方。）
- **週期敏感度**（16KiB，1/8～1/128）：B01 55.9～70.0%、B09 26.2～38.5% → 數值會變，但「救 B01、傷 B09」的結論不變。32 是論文的值，沒有為了結果調整。
- **排名取決於怎麼加總**：16KiB 時 BRRIP 的平均 miss rate 最低（29.88%，LRU 34.68%），但總 miss 數反而比 LRU 多（2.43M vs 2.36M），因為 B09 有 200 萬次存取 → 報告要說明用哪種平均。
- **SRRIP 最穩**：四種大小的平均 miss rate 都和 LRU 差不多或略好（最多差 0.7 個百分點）。
- 加入新 policy 後，用 AMAT 評分的最佳 policy 仍和用 miss 評分相同（40/40）。

**第 6 階段的觀察（XOR indexing）**

事先的預測（由 3C 的 conflict 比例推得）和結果，LRU miss rate：

| 預測 | 結果 | |
|---|---|---|
| 16KiB 的 B03、B04、B10 會改善 | 49.25→27.68%、25.50→3.22%、54.00→48.89% | ✅ |
| 16KiB 的 B01 會改善 | 100→100%，完全沒變 | ❌ |
| 16KiB 的 B08 會改善 | 37.64→37.75%，沒變 | ❌ |
| 4KiB 的 B01 不會改善（capacity） | 100→100% | ✅ |
| B02、B09 沒差別 | LRU 最多差 0.08 個百分點 | ✅（但 BRRIP 的 B09 差很多，見下） |

- **B01 為什麼沒用**：間隔 64 個 block 的 5（9）個 block，XOR 後雖然分開，但其他位置的 block 又補進來，結果仍是同樣 16 個 set、每個剛好 5（9）個。XOR 只是重新排列，沒有用到另外 48 個空的 set。
- **B08 為什麼沒用**：指標追逐的位址本來就像亂數。連續 200 個不同 block 平均有 22.0 個超出 4-way，LSB 和 XOR 一樣，和純隨機放置（23.1）也差不多 → XOR 只能打散「規律」的衝突。
- **B04 在 4KiB 意外改善**（25.52→16.08%），儘管 3C 說 conflict = 0：B 的一欄在 LSB 只用到 2 個 set，XOR 剛好平均放進 16 個 set。XOR 甚至贏過全相聯 LRU（28.17%）→ 3C 的 capacity 是「相對於 LRU」，不代表一定省不掉。
- **整體**：16KiB 總 miss 少 14.3%（LRU），4KiB 少 3.8%，64KiB / 256KiB 幾乎不變（±0.1%）。16KiB 時，換 indexing 的效果大於把 LRU 換成 SRRIP（總 miss 少 5.3%）。
- **有代價**：B07 在 4KiB 變差（43.99→45.79%）；T05 是手算的反例。
- **更正第 4 階段對 B09 + BRRIP 的解釋**：B09 同時讀 4 條相隔 32 KiB 以上的資料流，LSB 在四種 config 都把它們放進同一個 set。LRU 有 4 個 way 剛好放得下；BRRIP 的新 block 會互相踢掉。XOR 分開後，BRRIP 在 B09：16KiB 36.75→21.43%、64KiB 29.32→6.50%、256KiB 22.70→3.38%（和 LRU 幾乎相同）→ BRRIP 的失敗是「policy × set mapping」一起造成的。
- **確認不是實作的假象**：BRRIP 的週期改成 31、33 或真的亂數 1/32，上述結論都不變（64KiB B09：LSB 29.3～29.4%，XOR 6.50%）。

**第 5 階段的觀察（3C，LRU，佔總存取次數的 %）**
- **同樣是 100% miss，原因可以完全不同**：B01 在 4KiB 是 capacity 97.76%，在 16KiB 是 conflict 97.76%。16KiB 放得下全部，但每一輪循環只用到 64 個 set 裡的 16 個，每個 set 擠 5～9 個 block。
- **16KiB/4-way 的主要問題是 conflict**：B01 97.76%、B03 41.25%、B10 35.82%、B04 22.28%、B08 17.56% → 這些是第 6 階段 XOR indexing 的目標。
- **64KiB/8-way 時 conflict 幾乎消失**（最多 1.13%），剩下的是 compulsory 和 capacity。注意：容量、set 數、way 數同時改變，不能只歸因於 way。
- **B08 在 4KiB 約 99% miss** 是 capacity（96.13%）：working set 遠大於 cache。
- **B02 在 64KiB 以上全是 compulsory**（38.08%），換 policy 或加大容量都沒用。
- 對 LRU 以外的 policy，conflict 還混有 policy 選擇的影響，所以報告以 LRU 的分類為主。

**Cost model 的觀察**（預設參數 1/100/100）：
- **換成 AMAT 或流量評分，每一列的最佳 policy 都沒有改變**：writeback 數量和 miss 數量高度相關，只有次要名次會變（例如 16KiB 的 B05：FIFO 和 LRU 的 miss rate 同樣是 0.51%，但 AMAT 是 FIFO 1.66 < LRU 1.69）。
- **Write-back 不一定比 write-through 省流量**（16KiB、LRU）：
  - B05（blocked matmul）：WB 466 KB vs WT 1,388 KB → **WB 省 3 倍**（同一個 block 被反覆寫入，寫回一次就夠）
  - B07、B09、B10、B03：**WT 反而比較省**（寫入分散，每個 dirty block 都要整塊 64 B 寫回，write-through 只寫 4 B）
  - B01、B08 沒有寫入，兩者相同
  → 適合寫進報告的 trade-off：寫回策略的好壞取決於「每個 block 被寫幾次」。

---

## 版本管理
- GitHub：`joshuachang1111/computer_arch_final_project`（branch `main`），repo 根目錄就是 `cache_sim/`
- 課程教材（規格、投影片、benchmarks）**不放進 repo**
- 規則：每次更新先告知內容，**經你同意才 push**

## nthucad 注意事項
- 伺服器公告：**禁止在 nthucad 上使用 AI agent（包含 Claude Code），也禁止讓 AI 透過 SSH 連線**
  → AI 只在本機協助開發；上傳、編譯、Demo 都由我親手操作
- 入口機（登入後的那台）：Ubuntu 26.04，**g++ 15.2.0**（2026-12-07 親手確認）
- 運算主機 ic21～ic56 是 CentOS 7.9（預設 gcc 4.8.5）和 Rocky 8.10 → 程式維持 C++11，兩邊都能編譯

## 待辦和備忘
- [x] 在 nthucad 上親手執行 `g++ --version` → 15.2.0
- [x] 在 nthucad 上 clone repo，親手執行 `make sanity` 和 `make experiments` → 結果和 Mac 完全相同
  - 流程：`git clone ...` → `cd cache_sim && make` → `BENCH_DIR=~/cache_benchmarks_student make sanity`
  - benchmarks 已用 scp 傳到 nthucad 的 `~/cache_benchmarks_student`
  - 注意：nthucad 閒置太久會斷線，下指令前先確認提示字元是 `nthucad`
- [ ] 問清楚繳交期限、學號
