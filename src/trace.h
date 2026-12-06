// trace.h
// [Input] 讀取 .trace 檔，轉成依序排列的 Access 陣列。
#ifndef CACHESIM_TRACE_H
#define CACHESIM_TRACE_H

#include "types.h"

#include <cstdint>
#include <string>
#include <vector>

struct Trace {
    std::string name;                // 檔名（不含副檔名）
    std::vector<Access> accesses;    // M 已經被展開成 load + store

    // 原始資料行統計，用來和 manifest.csv 交叉驗證
    uint64_t records  = 0;           // 資料行數
    uint64_t loads    = 0;           // L 行數
    uint64_t stores   = 0;           // S 行數
    uint64_t modifies = 0;           // M 行數
};

// 讀取整個 trace。整份讀進記憶體的原因：
//   1. 同一份 trace 要跑很多 policy，只解析一次比較快
//   2. 之後的 OPT policy 需要「看到未來」的存取
Trace loadTrace(const std::string& path);

#endif
