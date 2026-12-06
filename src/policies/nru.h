// nru.h
// NRU (Not Recently Used)，完全依照規格的 baseline 版本。
//
// 狀態：每條 cache line 一個 reference bit，初始為 0。
// 規則：
//   - onHit / onFill：該 way 的 bit 設為 1
//   - victim（set 已滿時）：
//       若該 set 所有 bit 都是 1 → 先全部清為 0
//       然後選「編號最小、bit 為 0」的 way
//   - 不使用 rotating pointer，也不會定期清 bit；上面是唯一的清除時機。
//   - 「先填編號最小的 invalid way」由 Cache 負責。
#ifndef CACHESIM_POLICY_NRU_H
#define CACHESIM_POLICY_NRU_H

#include "../policy.h"

class NruPolicy : public ReplacementPolicy {
public:
    std::string name() const override { return "NRU"; }
    void reset(uint32_t numSets, uint32_t numWays) override;
    void onHit(uint32_t set, uint32_t way) override;
    void onFill(uint32_t set, uint32_t way) override;
    uint32_t chooseVictim(uint32_t set) override;

private:
    uint32_t numWays_ = 0;
    std::vector<uint8_t> refBit_;   // 0 或 1
};

#endif
