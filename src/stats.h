// stats.h
// [Evaluator] 統計每次實驗的計數，cost 都從這些計數算出來。
#ifndef CACHESIM_STATS_H
#define CACHESIM_STATS_H

#include "cache.h"
#include "miss_classifier.h"
#include "types.h"

#include <cstdint>

struct Stats {
    uint64_t accesses    = 0;
    uint64_t hits        = 0;
    uint64_t misses      = 0;
    uint64_t reads       = 0;   // load 次數（M 的 load 也算）
    uint64_t writes      = 0;   // store 次數（M 的 store 也算）
    uint64_t readMisses  = 0;
    uint64_t writeMisses = 0;
    uint64_t evictions   = 0;   // 取代掉 valid block 的次數
    uint64_t writebacks  = 0;   // 被取代的 block 是 dirty 的次數
    uint64_t dirtyAtEnd  = 0;   // 實驗結束時仍在 cache 中的 dirty block 數

    // 3C 分類（定義見 miss_classifier.h）；三類加總 = misses
    uint64_t compulsoryMisses = 0;
    uint64_t capacityMisses   = 0;
    uint64_t conflictMisses   = 0;
    uint64_t faLruMisses      = 0;   // 同容量全相聯 LRU 的總 miss 數（對照用）

    void record(const Access& a, const AccessResult& r, ReferenceOutcome ref) {
        ++accesses;
        if (a.isWrite) ++writes; else ++reads;
        if (r.hit) {
            ++hits;
        } else {
            ++misses;
            if (a.isWrite) ++writeMisses; else ++readMisses;
        }
        if (ref != ReferenceOutcome::FullyAssocHit) ++faLruMisses;
        if (!r.hit) {
            switch (ref) {
                case ReferenceOutcome::FirstTouch:     ++compulsoryMisses; break;
                case ReferenceOutcome::FullyAssocMiss: ++capacityMisses;   break;
                case ReferenceOutcome::FullyAssocHit:  ++conflictMisses;   break;
            }
        }
        if (r.evicted) ++evictions;
        if (r.writeback) ++writebacks;
    }

    double missRate() const { return accesses ? static_cast<double>(misses) / accesses : 0.0; }
    double hitRate()  const { return accesses ? static_cast<double>(hits) / accesses : 0.0; }

    // 基本 cost function（規格 II.5）：Cost = total cache misses
    uint64_t costMisses() const { return misses; }
};

#endif
