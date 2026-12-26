// rrip.cpp
#include "rrip.h"

void RripPolicy::reset(uint32_t numSets, uint32_t numWays) {
    numWays_ = numWays;
    rrpv_.assign(static_cast<size_t>(numSets) * numWays, static_cast<uint8_t>(3));
}

void RripPolicy::onHit(uint32_t set, uint32_t way)  { rrpv_[set * numWays_ + way] = 0; }
void RripPolicy::onFill(uint32_t set, uint32_t way) { rrpv_[set * numWays_ + way] = insertionRrpv(); }

uint32_t RripPolicy::chooseVictim(uint32_t set) {
    uint8_t* r = &rrpv_[set * numWays_];
    while (true) {
        for (uint32_t w = 0; w < numWays_; ++w)
            if (r[w] == kDistant) return w;
        // 沒有 RRPV = 3 的 way：全部變老一級再找（最多重複 3 次）
        for (uint32_t w = 0; w < numWays_; ++w) ++r[w];
    }
}

void BrripPolicy::reset(uint32_t numSets, uint32_t numWays) {
    RripPolicy::reset(numSets, numWays);
    fillCount_ = 0;
}

uint8_t BrripPolicy::insertionRrpv() {
    if (++fillCount_ == kPeriod) {
        fillCount_ = 0;
        return kLong;
    }
    return kDistant;
}
