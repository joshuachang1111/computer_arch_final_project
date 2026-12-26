// miss_classifier.cpp
#include "miss_classifier.h"

#include <list>
#include <unordered_map>

std::vector<ReferenceOutcome> simulateFullyAssociativeLru(const std::vector<Access>& accesses,
                                                          const CacheConfig& cfg) {
    const size_t capacityBlocks = static_cast<size_t>(cfg.numSets) * cfg.associativity;

    // recency：最前面 = 最近用過，最後面 = 最久沒用
    std::list<uint32_t> recency;
    size_t cachedBlocks = 0;   // 自己計數：g++ 5 以前的 std::list::size() 是 O(n)，會非常慢
    // where：碰過的每個 block → 它在 recency 的位置；end() 表示碰過，但目前不在 cache 裡
    std::unordered_map<uint32_t, std::list<uint32_t>::iterator> where;

    std::vector<ReferenceOutcome> outcomes;
    outcomes.reserve(accesses.size());

    for (const Access& a : accesses) {
        const uint32_t block = a.addr >> cfg.offsetBits;
        auto found = where.find(block);

        if (found != where.end() && found->second != recency.end()) {
            recency.splice(recency.begin(), recency, found->second);   // hit：移到最前面
            outcomes.push_back(ReferenceOutcome::FullyAssocHit);
            continue;
        }

        outcomes.push_back(found == where.end() ? ReferenceOutcome::FirstTouch
                                                : ReferenceOutcome::FullyAssocMiss);
        if (cachedBlocks == capacityBlocks) {
            where[recency.back()] = recency.end();
            recency.pop_back();
        } else {
            ++cachedBlocks;
        }
        recency.push_front(block);
        where[block] = recency.begin();
    }
    return outcomes;
}
