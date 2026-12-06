// lru.h
// LRU (Least Recently Used)
//
// Recency 表示法：每條 cache line 一個「最後使用時間戳記」lastUse（64-bit 計數器）。
// 規則：
//   - onFill：lastUse = 目前時間
//   - onHit ：lastUse = 目前時間（hit 和 fill 都會更新 recency）
//   - victim：lastUse 最小（最久沒被用到）的 way
// 64-bit 計數器在本專案的 trace 長度下不可能溢位。
#ifndef CACHESIM_POLICY_LRU_H
#define CACHESIM_POLICY_LRU_H

#include "../policy.h"

class LruPolicy : public ReplacementPolicy {
public:
    std::string name() const override { return "LRU"; }
    void reset(uint32_t numSets, uint32_t numWays) override;
    void onHit(uint32_t set, uint32_t way) override;
    void onFill(uint32_t set, uint32_t way) override;
    uint32_t chooseVictim(uint32_t set) override;

private:
    void touch(uint32_t set, uint32_t way) { lastUse_[set * numWays_ + way] = ++clock_; }

    uint32_t numWays_ = 0;
    uint64_t clock_ = 0;
    std::vector<uint64_t> lastUse_;
};

#endif
