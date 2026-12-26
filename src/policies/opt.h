// opt.h
// OPT (Belady's MIN)：理論上 miss 最少的策略，用來當比較的基準。
//
// 規則：踢掉「下一次被用到的時間最晚」的 block；以後不會再用到的最優先踢。
// 需要知道未來的存取，真實硬體做不到。
//
// 狀態：
//   - nextUse_[i] ：第 i 筆存取的 block，下一次出現在第幾筆（prepare 時由後往前掃描一次算好）
//   - lineNext_   ：每條 cache line 裡的 block 下一次被用到的時間
//
// 注意：
//   - 前提和其他 policy 相同：miss 一定要把 block 放進 cache（不能 bypass）
//   - 只保證 miss 最少，不保證 writeback、AMAT 或流量最少
#ifndef CACHESIM_POLICY_OPT_H
#define CACHESIM_POLICY_OPT_H

#include "../policy.h"

class OptPolicy : public ReplacementPolicy {
public:
    std::string name() const override { return "OPT"; }
    void prepare(const std::vector<Access>& accesses, int offsetBits) override;
    void beginAccess(uint64_t index) override;
    void reset(uint32_t numSets, uint32_t numWays) override;
    void onHit(uint32_t set, uint32_t way) override;
    void onFill(uint32_t set, uint32_t way) override;
    uint32_t chooseVictim(uint32_t set) override;

private:
    uint32_t numWays_ = 0;
    uint64_t now_ = 0;
    std::vector<uint64_t> nextUse_;
    std::vector<uint64_t> lineNext_;
};

#endif
