// cache.cpp
#include "cache.h"

Cache::Cache(const CacheConfig& cfg,
             std::unique_ptr<Indexer> indexer,
             std::unique_ptr<ReplacementPolicy> policy)
    : cfg_(cfg), indexer_(std::move(indexer)), policy_(std::move(policy)) {
    reset();
}

void Cache::reset() {
    accessIndex_ = 0;
    lines_.assign(static_cast<size_t>(cfg_.numSets) * cfg_.associativity, CacheLine());
    policy_->reset(cfg_.numSets, cfg_.associativity);
}

AccessResult Cache::access(const Access& a) {
    AccessResult r;
    const uint32_t ways = cfg_.associativity;
    policy_->beginAccess(accessIndex_++);

    // 1. 位址切割：去掉 offset 得到 block address，再由 indexer 算出 set
    uint32_t blockAddr = a.addr >> cfg_.offsetBits;
    r.set = indexer_->setIndex(blockAddr);

    // 2. 在 set 內比對 tag（valid 且 block address 相同 → hit）
    for (uint32_t w = 0; w < ways; ++w) {
        CacheLine& l = line(r.set, w);
        if (l.valid && l.blockAddr == blockAddr) {
            r.hit = true;
            r.way = w;
            if (a.isWrite) l.dirty = true;
            policy_->onHit(r.set, w);
            return r;
        }
    }

    // 3. Miss：先找編號最小的 invalid way
    bool foundInvalid = false;
    for (uint32_t w = 0; w < ways; ++w) {
        if (!line(r.set, w).valid) {
            r.way = w;
            foundInvalid = true;
            break;
        }
    }

    // 4. Set 已滿：交給 replacement policy 選 victim
    if (!foundInvalid) {
        r.way = policy_->chooseVictim(r.set);
        CacheLine& victim = line(r.set, r.way);
        r.evicted = true;
        r.victimBlock = victim.blockAddr;
        r.writeback = victim.dirty;
    }

    // 5. 把新 block 放進去（miss 時一律把 block 載入 cache：write-allocate）
    CacheLine& l = line(r.set, r.way);
    l.valid = true;
    l.blockAddr = blockAddr;
    l.dirty = a.isWrite;
    policy_->onFill(r.set, r.way);
    return r;
}

uint64_t Cache::countDirtyLines() const {
    uint64_t n = 0;
    for (const CacheLine& l : lines_)
        if (l.valid && l.dirty) ++n;
    return n;
}
