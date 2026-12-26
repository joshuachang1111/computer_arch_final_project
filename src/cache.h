// cache.h
// [Cache Simulator] 只負責 cache 的狀態：tag array、valid、dirty。
// 它不知道自己用的是哪一種 replacement policy，只透過 policy hooks 溝通。
#ifndef CACHESIM_CACHE_H
#define CACHESIM_CACHE_H

#include "config.h"
#include "indexer.h"
#include "policy.h"
#include "types.h"

#include <cstdint>
#include <memory>
#include <vector>

struct CacheLine {
    bool     valid = false;
    bool     dirty = false;      // 被寫過（write-back 成本模型會用到）
    uint32_t blockAddr = 0;      // 存完整的 block address 當作 tag。
                                 // 這樣不論用哪種 indexing（LSB / XOR）都能正確辨識 block。
};

// 單次存取的結果，交給 Evaluator 統計，也用於 verbose 逐筆輸出。
struct AccessResult {
    bool     hit = false;
    uint32_t set = 0;
    uint32_t way = 0;
    bool     evicted = false;    // miss 且 set 已滿 → 踢掉了一個 valid block
    uint32_t victimBlock = 0;    // 被踢掉的 block address（evicted 時有效）
    bool     writeback = false;  // 被踢掉的 block 是 dirty → 需要寫回記憶體
};

class Cache {
public:
    Cache(const CacheConfig& cfg,
          std::unique_ptr<Indexer> indexer,
          std::unique_ptr<ReplacementPolicy> policy);

    // 回到空 cache、全新 policy 狀態
    void reset();

    // 把整份 trace 交給 policy（只有 OPT 會用到；其他 policy 會忽略）
    void prepare(const std::vector<Access>& accesses) { policy_->prepare(accesses, cfg_.offsetBits); }

    // 處理一次存取（依 trace 順序呼叫）
    AccessResult access(const Access& a);

    const CacheConfig& config() const { return cfg_; }
    const ReplacementPolicy& policy() const { return *policy_; }
    const Indexer& indexer() const { return *indexer_; }

    // 目前 cache 內 dirty 的 block 數（實驗結束時尚未寫回的部分）
    uint64_t countDirtyLines() const;

private:
    CacheLine& line(uint32_t set, uint32_t way) { return lines_[set * cfg_.associativity + way]; }

    CacheConfig cfg_;
    std::unique_ptr<Indexer> indexer_;
    std::unique_ptr<ReplacementPolicy> policy_;
    uint64_t accessIndex_ = 0;       // 目前是第幾筆存取（從 0 開始）
    std::vector<CacheLine> lines_;   // numSets * associativity，以 set 為主排列
};

#endif
