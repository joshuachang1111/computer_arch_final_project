// lru.cpp
#include "lru.h"

void LruPolicy::reset(uint32_t numSets, uint32_t numWays) {
    numWays_ = numWays;
    clock_ = 0;
    lastUse_.assign(static_cast<size_t>(numSets) * numWays, 0);
}

void LruPolicy::onHit(uint32_t set, uint32_t way)  { touch(set, way); }
void LruPolicy::onFill(uint32_t set, uint32_t way) { touch(set, way); }

uint32_t LruPolicy::chooseVictim(uint32_t set) {
    const uint64_t* t = &lastUse_[set * numWays_];
    uint32_t victim = 0;
    for (uint32_t w = 1; w < numWays_; ++w)
        if (t[w] < t[victim]) victim = w;
    return victim;
}
