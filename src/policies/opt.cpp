// opt.cpp
#include "opt.h"

#include <limits>
#include <stdexcept>
#include <unordered_map>

namespace {
const uint64_t kNever = std::numeric_limits<uint64_t>::max();   // 以後不會再用到
}

void OptPolicy::prepare(const std::vector<Access>& accesses, int offsetBits) {
    nextUse_.assign(accesses.size(), kNever);
    std::unordered_map<uint32_t, uint64_t> seenLater;   // block → 目前掃到的最近一次「未來」使用
    for (size_t i = accesses.size(); i-- > 0;) {
        uint32_t block = accesses[i].addr >> offsetBits;
        std::unordered_map<uint32_t, uint64_t>::iterator it = seenLater.find(block);
        if (it != seenLater.end()) {
            nextUse_[i] = it->second;
            it->second = i;
        } else {
            seenLater[block] = i;
        }
    }
}

void OptPolicy::beginAccess(uint64_t index) {
    if (index >= nextUse_.size())
        throw std::runtime_error("OPT needs prepare() with the full trace before simulation");
    now_ = index;
}

void OptPolicy::reset(uint32_t numSets, uint32_t numWays) {
    numWays_ = numWays;
    now_ = 0;
    lineNext_.assign(static_cast<size_t>(numSets) * numWays, kNever);
}

void OptPolicy::onHit(uint32_t set, uint32_t way)  { lineNext_[set * numWays_ + way] = nextUse_[now_]; }
void OptPolicy::onFill(uint32_t set, uint32_t way) { lineNext_[set * numWays_ + way] = nextUse_[now_]; }

uint32_t OptPolicy::chooseVictim(uint32_t set) {
    const uint64_t* next = &lineNext_[set * numWays_];
    uint32_t victim = 0;
    for (uint32_t w = 1; w < numWays_; ++w)
        if (next[w] > next[victim]) victim = w;
    return victim;
}
