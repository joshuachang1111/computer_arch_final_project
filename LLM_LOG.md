# LLM 使用紀錄

> 報告要求說明「LLM 協助了哪些工作」以及「如何驗證輸出」。每個階段記一筆，寫報告時從這裡濃縮。
> 使用工具：Claude Code（Claude Opus 5.5）

| 日期 | 階段 | LLM 做了什麼 | 我怎麼驗證 | 發現或修正的問題 |
|---|---|---|---|---|
| 2026-12-01 | 規劃 | 閱讀規格，整理必做項目；提出模組架構、延伸項目、實驗設計 | 自己對照規格 PDF 逐項確認 | — |
| 2026-12-06 | 第 1 階段 | 產生模擬器骨架、FIFO/LRU/NRU、sanity 比對腳本 | ① sanity 9/9 自動比對 ② S02 逐筆輸出對照規格表格 ③ hits+misses=accesses ④ B10 access 數對照 manifest | 為了相容舊版 g++，把 `std::defaultfloat` 改成 `snprintf`；verbose 模式的 evict 位址從 block address 改成 byte 位址，比較好讀 |
| 2026-12-06 | 第 2 階段 | 產生 `run_all.sh`、`check_results.sh`、`summarize.sh`；CLI 改成可給多個 `-c` | ① 120 筆自動檢查（hits+misses、manifest access 數）② 反向測試：竄改資料 → 檢查腳本正確 FAIL ③ 1-way 時三個 policy 結果相同（理論預期）④ sanity 仍 9/9 | 第一版每個 config 重讀一次 trace（6.1 秒），改成每份 trace 只讀一次（2.9 秒） |
| 2026-12-07 | 第 2 階段 | — | **我自己**重新 clone 並執行；因為 nthucad 斷線，指令實際上在 Mac 上執行，而那裡沒有 benchmark 資料夾，意外觸發了錯誤處理的程式 | 發現 LLM 寫的腳本有 bug：`$EXPECTED（` 在 macOS 的 bash 3.2 會把全形括號誤認為變數名稱的一部分，觸發 `unbound variable`。LLM 只在「檔案存在」的情況下測過，錯誤處理那條路從沒執行過。改成 `${EXPECTED}` 並補測「資料夾不存在」的情況 |
| 2026-12-07 | 跨平台驗證 | 用 `diff` 比對兩個平台的輸出 | **我親手**在 nthucad 上 clone、編譯、跑 sanity 和正式實驗（AI 不得連上伺服器），再把輸出交給 LLM 和本機結果比對 | sanity 9/9；摘要表 55 行和 Mac 完全相同 → 結果在 Demo 平台可重現 |
| 2026-12-07 | 第 3 階段 | 設計 cost model（cycles、AMAT、WB/WT 流量）、CLI 參數、手算測試 trace 和測試腳本；summarize 改成可選任意指標 | ① 規格要求的手算驗證：8 次存取的小 trace，推導過程寫在檔案裡，兩組參數共 4 個情況全部一致 ② `-v` 逐筆輸出和手算表格逐行對照 ③ 反向測試：改錯預期值 → 正確 FAIL ④ sanity 仍 9/9 | 設計決定：結束時的 dirty block 也算 writeback（flush），否則「把 dirty 留到最後」的 policy 會被不公平地看好 |
| 2026-12-07 | 分析 | LLM 初版報告把 B04→B05 的改善寫成「改寫程式（分塊）」 | **我追問細節**，要求說明實際做了什麼 → LLM 查 manifest，發現 B05 還同時換了迴圈順序；寫產生器並先驗證能逐位元組重現 B04/B05，再產生「只換順序」的對照組 | **修正結論**：4KiB 時主要是迴圈順序的效果（25.5%→3.2%），分塊只有在 16KiB 以上才有幫助。人類追問抓出了 LLM 過度簡化的結論 |
| 2026-12-26 | 對照實驗 | 產生器改寫成 C++ 並加入 repo（`make ablation`） | 腳本每次執行都先確認產生的 trace 和官方 B04/B05 逐位元組相同；另外從全新 clone 執行測試 | 發現 LLM 先前的疏失：`.gitignore` 的 `*.trace` 把手算測試的 T01 也排除了，GitHub 版本的 `make test` 會失敗；B02「只剩 compulsory miss」的敘述也更正為 64KiB 以上才成立 |
| 2026-12-26 | 第 4 階段 | 實作 SRRIP、BRRIP、OPT、手算測試和 Python 交叉比對 | ① 手算 T02、T03 共 12 組逐筆序列 ② 用不同寫法的 Python 版比對 1800 次執行 ③ 窮舉確認 OPT 最少 ④ 故意改錯 BRRIP，確認會被抓到 ⑤ 舊 policy 的 120 筆結果不變 | 限制：C++ 和 Python 兩個版本都由 LLM 寫，可能對規則有相同的誤解，所以手算測試仍需要我親自驗算 |
| 2026-12-26 | 第 5 階段 | 實作 3C 分類、手算測試，擴充 Python 比對 | ① 手算 6 組 ② Python 用 stack distance 重算，1800 次一致 ③ 240 筆加總 = misses，compulsory = manifest 的不同 block 數 ④ 原有 29 個欄位完全不變 | **推翻 LLM 之前的解釋**：曾說 B04 在 4KiB 是「擠進 2 個 set」、B05 是「放不下 3 個 tile」，3C 數據顯示正好相反（B04 是 capacity、B05 是 conflict），已更正 |
| 2026-12-26 | 第 6 階段 | 實作 XOR indexing、手算測試、LSB / XOR 比較；先用 3C 寫下預測再跑實驗 | ① 手算 6 組 set 編號和 hit/miss ② Python 隨機比對 1800 次 ③ 故意改錯位移會被抓到 ④ 與 indexing 無關的計數，兩邊 240 筆相同 | **LLM 的預測錯了兩個**：說 B01、B08 在 16KiB 會改善，實際都沒變；分析 trace 後才找出原因。另外 BRRIP 的異常變化讓我們懷疑計數器有問題，改週期和用亂數重跑後排除，並更正了第 4 階段對 B09 的解釋 |
| 2026-12-26 | 第 7 階段 | 整理數據並製作報告的表格和圖表（圖表內容由我和 LLM 討論後決定） | 用 Excel 重算公式，和正式結果比對；逐張檢查外觀。我也在 nthucad 上重跑全部實驗，480 筆和 repo 相同 |  |

## 使用原則
- 遵守 nthucad 規定：AI 工具只在本機使用，不連上伺服器；伺服器上的操作全部由我親手執行。
- 版本管理：AI 修改的內容先由我確認，經同意後才 push 到 GitHub。

## 待我親自完成的驗證
- [ ] 手算 S01（7 筆）的 FIFO/LRU/NRU 逐筆結果，和 `-v` 輸出對照
- [ ] 驗算 `tests/traces/T02`、`T03` 註解裡的 SRRIP、BRRIP、OPT 逐筆結果
- [ ] 照 `tests/traces/T01_cost_writeback.trace` 的註解自己算一遍 cost，確認推導正確
- [ ] 讀懂 `cache.cpp` 的 `access()` 和三個 policy，能自己解釋每一行
