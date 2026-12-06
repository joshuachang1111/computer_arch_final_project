// fifo.cpp
#include "fifo.h"

void FifoPolicy::reset(uint32_t numSets, uint32_t numWays) {
    numWays_ = numWays;
    clock_ = 0;
    insertTime_.assign(static_cast<size_t>(numSets) * numWays, 0);
}

void FifoPolicy::onHit(uint32_t /*set*/, uint32_t /*way*/) {
    // FIFO：hit 不改變插入順序
}

void FifoPolicy::onFill(uint32_t set, uint32_t way) {
    insertTime_[set * numWays_ + way] = ++clock_;
}

uint32_t FifoPolicy::chooseVictim(uint32_t set) {
    const uint64_t* t = &insertTime_[set * numWays_];
    uint32_t victim = 0;
    for (uint32_t w = 1; w < numWays_; ++w)
        if (t[w] < t[victim]) victim = w;
    return victim;
}
