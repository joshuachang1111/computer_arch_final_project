// policy.h
// [Policy Core] Replacement policy 的抽象介面。
//
// Cache 只在以下時機呼叫 policy（這就是 "policy hooks"）：
//   - reset()        ：每次實驗開始，清空所有狀態
//   - onHit()        ：命中 (set, way)
//   - onFill()       ：一個新 block 被放進 (set, way)（不論是填空位還是取代）
//   - chooseVictim() ：set 已滿，請 policy 選一個 way 踢掉
//
// 「填空位時選哪個 invalid way」由 Cache 決定（一律選編號最小的 invalid way），
// 所以 policy 只需要處理「set 已滿」的情況。
//
// 另外有兩個「可選」的 hook，預設什麼都不做，只有 OPT 需要：
//   - prepare()      ：實驗開始前，把整份 trace 交給 policy（讓它能看到未來）
//   - beginAccess()  ：每次存取開始前，告訴 policy 現在是第幾筆
//
// 新增 policy 的步驟：
//   1. 在 src/policies/ 新增一個類別，實作下面五個純虛擬函式
//   2. 在 policy_factory.cpp 登記一行
#ifndef CACHESIM_POLICY_H
#define CACHESIM_POLICY_H

#include "types.h"

#include <cstdint>
#include <memory>
#include <string>
#include <vector>

class ReplacementPolicy {
public:
    virtual ~ReplacementPolicy() {}

    virtual std::string name() const = 0;
    virtual void reset(uint32_t numSets, uint32_t numWays) = 0;
    virtual void onHit(uint32_t set, uint32_t way) = 0;
    virtual void onFill(uint32_t set, uint32_t way) = 0;
    virtual uint32_t chooseVictim(uint32_t set) = 0;

    // 可選 hook（一般的 policy 不需要覆寫）
    virtual void prepare(const std::vector<Access>& /*accesses*/, int /*offsetBits*/) {}
    virtual void beginAccess(uint64_t /*index*/) {}
};

// 依名稱（不分大小寫）建立 policy；名稱不存在時丟出 std::runtime_error。
std::unique_ptr<ReplacementPolicy> createPolicy(const std::string& name);

// 目前支援的所有 policy 名稱（給 "-p all" 和 --help 使用）。
std::vector<std::string> availablePolicies();

#endif
