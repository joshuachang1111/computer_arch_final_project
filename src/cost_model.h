// cost_model.h
// [Evaluator] 由 Stats 計算各種 cost。所有 policy 都用同一組參數比較（規格 II.5 要求）。
//
// 模型假設（報告要寫）：
//   - 單層 cache，write-back + write-allocate（miss 一律把 block 載入，store 只把 block 標成 dirty）
//   - 每次存取都要付 hitLatency（先查 cache）；miss 再加 missPenalty（從記憶體載入整個 block）
//   - dirty block 被踢掉時要寫回記憶體，付 writebackPenalty；沒有 write buffer，不和其他動作重疊
//   - 實驗結束時還留在 cache 裡的 dirty block 最終也必須寫回 → 一併計入（flush）
//     否則「把 dirty block 留到最後」的 policy 會被不公平地看好
//
// 定義：
//   totalWritebacks = writebacks（執行中被踢掉的 dirty block）+ dirtyAtEnd
//   totalCycles     = accesses × hitLatency + misses × missPenalty + totalWritebacks × writebackPenalty
//   AMAT            = totalCycles / accesses              （平均每次存取花幾個 cycle）
//   trafficWB       = (misses + totalWritebacks) × blockSize   （write-back 下記憶體搬了多少 bytes）
//   trafficWT       = misses × blockSize + writes × wordSize    （假設改用 write-through：每次 store 都寫一個 word 到記憶體）
#ifndef CACHESIM_COST_MODEL_H
#define CACHESIM_COST_MODEL_H

#include "config.h"
#include "stats.h"

#include <cstdint>

struct CostParams {
    double   hitLatency       = 1;     // cycles
    double   missPenalty      = 100;   // cycles，DRAM 約比 SRAM 慢百倍
    double   writebackPenalty = 100;   // cycles，寫回一個 block 和載入一個 block 一樣慢
    uint32_t wordSize         = 4;     // bytes，write-through 每次 store 寫回的大小
};

struct CostReport {
    uint64_t misses          = 0;      // 基本 cost（規格要求）
    uint64_t totalWritebacks = 0;
    double   totalCycles     = 0;
    double   amat            = 0;
    uint64_t trafficWB       = 0;      // bytes
    uint64_t trafficWT       = 0;      // bytes
};

CostReport evaluateCost(const Stats& s, const CacheConfig& cfg, const CostParams& p);

#endif
