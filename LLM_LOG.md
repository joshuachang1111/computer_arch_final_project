# LLM 使用紀錄

> 報告要求說明「LLM 協助了哪些工作」以及「如何驗證輸出」。每個階段記一筆，寫報告時從這裡濃縮。
> 使用工具：Claude Code（Claude Opus 5.5）

| 日期 | 階段 | LLM 做了什麼 | 我怎麼驗證 | 發現或修正的問題 |
|---|---|---|---|---|
| 2026-12-01 | 規劃 | 閱讀規格，整理必做項目；提出模組架構、延伸項目、實驗設計 | 自己對照規格 PDF 逐項確認 | — |
| 2026-12-06 | 第 1 階段 | 產生模擬器骨架、FIFO/LRU/NRU、sanity 比對腳本 | ① sanity 9/9 自動比對 ② S02 逐筆輸出對照規格表格 ③ hits+misses=accesses ④ B10 access 數對照 manifest | 為了相容舊版 g++，把 `std::defaultfloat` 改成 `snprintf`；verbose 模式的 evict 位址從 block address 改成 byte 位址，比較好讀 |
| 2026-12-06 | 第 2 階段 | 產生 `run_all.sh`、`check_results.sh`、`summarize.sh`；CLI 改成可給多個 `-c` | ① 120 筆自動檢查（hits+misses、manifest access 數）② 反向測試：竄改資料 → 檢查腳本正確 FAIL ③ 1-way 時三個 policy 結果相同（理論預期）④ sanity 仍 9/9 | 第一版每個 config 重讀一次 trace（6.1 秒），改成每份 trace 只讀一次（2.9 秒） |

## 使用原則
- 遵守 nthucad 規定：AI 工具只在本機使用，不連上伺服器；伺服器上的操作全部由我親手執行。
- 版本管理：AI 修改的內容先由我確認，經同意後才 push 到 GitHub。

## 待我親自完成的驗證
- [ ] 手算 S01（7 筆）的 FIFO/LRU/NRU 逐筆結果，和 `-v` 輸出對照
- [ ] 讀懂 `cache.cpp` 的 `access()` 和三個 policy，能自己解釋每一行
