// nru.cpp
#include "nru.h"

void NruPolicy::reset(uint32_t numSets, uint32_t numWays) {
    numWays_ = numWays;
    refBit_.assign(static_cast<size_t>(numSets) * numWays, 0);
}

void NruPolicy::onHit(uint32_t set, uint32_t way)  { refBit_[set * numWays_ + way] = 1; }
void NruPolicy::onFill(uint32_t set, uint32_t way) { refBit_[set * numWays_ + way] = 1; }

uint32_t NruPolicy::chooseVictim(uint32_t set) {
    uint8_t* bits = &refBit_[set * numWays_];

    // 1. 找編號最小、bit 為 0 的 way
    for (uint32_t w = 0; w < numWays_; ++w)
        if (bits[w] == 0) return w;

    // 2. 全部都是 1：清除整個 set 的 bit，再選 way 0（清完後編號最小的 0）
    for (uint32_t w = 0; w < numWays_; ++w) bits[w] = 0;
    return 0;
}
