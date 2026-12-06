// fifo.h
// FIFO (First-In, First-Out)
//
// 狀態：每條 cache line 一個「放入時間戳記」insertTime。
// 規則：
//   - onFill：insertTime = 目前時間（新放入的 block 成為最新）
//   - onHit ：不做任何事（hit 不改變插入順序）
//   - victim：insertTime 最小（最早放入）的 way
#ifndef CACHESIM_POLICY_FIFO_H
#define CACHESIM_POLICY_FIFO_H

#include "../policy.h"

class FifoPolicy : public ReplacementPolicy {
public:
    std::string name() const override { return "FIFO"; }
    void reset(uint32_t numSets, uint32_t numWays) override;
    void onHit(uint32_t set, uint32_t way) override;
    void onFill(uint32_t set, uint32_t way) override;
    uint32_t chooseVictim(uint32_t set) override;

private:
    uint32_t numWays_ = 0;
    uint64_t clock_ = 0;                 // 每次 fill 加 1 的全域計數器
    std::vector<uint64_t> insertTime_;   // 大小 numSets*numWays，索引 = set*numWays + way
};

#endif
