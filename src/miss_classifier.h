// miss_classifier.h
// [Evaluator] 3C miss 分類：找出每個 miss 的「原因」。
//
//   Compulsory：這個 block 第一次被存取，任何 cache 都會 miss
//   Capacity  ：不是第一次，而且同容量的「全相聯 LRU cache」也會 miss → 容量不夠
//   Conflict  ：不是第一次，但全相聯 LRU 會 hit → 容量夠，是 set 太擠（或 policy 選錯）
//
// 逐筆分類，所以三類加總一定等於總 miss 數。
//
// 解讀時要注意：
//   - 基準是全相聯「LRU」。對 LRU 來說 conflict 就是 set mapping 的影響；
//     對其他 policy，conflict 還混有「policy 和 LRU 選擇不同」的影響。
//   - 實際的 cache 也可能 hit 到全相聯 LRU 會 miss 的 block（例如循環存取），
//     這種情況不會出現在三類裡，可以由 faLruMisses 看出來。
#ifndef CACHESIM_MISS_CLASSIFIER_H
#define CACHESIM_MISS_CLASSIFIER_H

#include "config.h"
#include "types.h"

#include <vector>

// 每一筆存取在「同容量全相聯 LRU」裡的結果
enum class ReferenceOutcome : unsigned char { FirstTouch, FullyAssocMiss, FullyAssocHit };

// 只和 trace、block size、總容量有關，和 policy 無關 → 每組 (trace, config) 算一次就好
std::vector<ReferenceOutcome> simulateFullyAssociativeLru(const std::vector<Access>& accesses,
                                                          const CacheConfig& cfg);

#endif
