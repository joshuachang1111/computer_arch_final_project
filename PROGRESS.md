# Cache Policy 評估框架：進度紀錄

> 每完成一個階段就更新這份檔案。最後更新：2026-12-06

## 目前狀態
**第 1 階段完成**：模擬器骨架、FIFO/LRU/NRU 都已完成，sanity 9/9 PASS。
**下一步**：第 2 階段，批次自動化（`run_all.sh`，跑 10 benchmark × policy × config → CSV）。

---

## 階段總覽

| 階段 | 內容 | 狀態 |
|---|---|---|
| 0 | 專案結構、Makefile | ✅ 完成 |
| 1 | config/trace 讀取、Cache、FIFO/LRU/NRU、sanity 驗證 | ✅ 完成 |
| 2 | 批次自動化：`run_all.sh` → `results/*.csv` | ⬜ 未開始 |
| 3 | Cost model：misses / AMAT / 記憶體流量（write-back） | ⬜ |
| 4 | 延伸 policy：Belady OPT、SRRIP、BRRIP | ⬜ |
| 5 | 3C miss 分類（compulsory / capacity / conflict） | ⬜ |
| 6 | XOR indexing | ⬜ |
| 7 | 實驗 E1～E7、畫圖 | ⬜ |
| 8 | 1 頁報告（含 LLM 使用說明） | ⬜ |
| 9 | 打包 `<學號>.tar.gz`、在 nthucad 上測試 | ⬜ |

---

## 怎麼用

```bash
make              # 編譯 → bin/cachesim
make sanity       # 跑 sanity 驗證（9 筆，和 expected_results.txt 比對）
make clean
```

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
indexer.{h,cpp}     地址 → set（目前：LSB）
cache.{h,cpp}       [Cache Simulator] tag array、valid、dirty；透過 hooks 呼叫 policy
policy.h            [Policy Core] 抽象介面 reset / onHit / onFill / chooseVictim
policy_factory.cpp  名稱 → policy 物件（新增 policy 在這裡登記）
policies/           fifo / lru / nru（每個 policy 一組 .h/.cpp）
stats.h             [Evaluator] 計數與 cost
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
- **Tag 存完整的 block address**：不論用 LSB 或 XOR indexing 都能正確辨識 block。
- **invalid way 由 Cache 選（編號最小）**：符合 NRU 規格，FIFO/LRU 不受影響。
- **LRU recency 表示法**：每條 line 一個 64-bit 時間戳記，hit 和 fill 都更新，踢掉最小的。
- **FIFO**：每條 line 一個插入時間戳記，只有 fill 會更新。
- **NRU**：每條 line 1 個 reference bit；set 全為 1 時才清除；不用 rotating pointer。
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

## 初步觀察（之後寫進分析）
- B01 在 16KiB/4-way 下，三個 policy 都是 **100% miss**：循環存取長度（5、9 個衝突 block）大於 way 數 4，屬於 LRU/FIFO 的經典 thrashing 情境。

---

## 版本管理
- GitHub：`joshuachang1111/computer_arch_final_project`（branch `main`），repo 根目錄就是 `cache_sim/`
- 課程教材（規格、投影片、benchmarks）**不放進 repo**
- 規則：每次更新先告知內容，**經你同意才 push**

## nthucad 注意事項
- 伺服器公告：**禁止在 nthucad 上使用 AI agent（包含 Claude Code），也禁止讓 AI 透過 SSH 連線**
  → AI 只在本機協助開發；上傳、編譯、Demo 都由我親手操作
- 運算主機是 CentOS 7.9（預設 gcc 4.8.5）和 Rocky 8.10 → 程式維持 C++11

## 待辦和備忘
- [ ] 在 nthucad 上親手執行 `g++ --version`，確認編譯器版本
- [ ] 問清楚繳交期限、學號
