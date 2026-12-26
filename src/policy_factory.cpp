// policy_factory.cpp
// 名稱 → policy 物件。新增 policy 時只要在下面的表格加一行。
#include "policy.h"
#include "util.h"

#include "policies/fifo.h"
#include "policies/lru.h"
#include "policies/nru.h"
#include "policies/opt.h"
#include "policies/rrip.h"

#include <stdexcept>

namespace {

typedef ReplacementPolicy* (*PolicyMaker)();

struct PolicyEntry {
    const char* name;
    PolicyMaker make;
};

template <class T> ReplacementPolicy* makePolicy() { return new T(); }

// ===== 在這裡登記 policy =====
const PolicyEntry kPolicies[] = {
    {"FIFO", &makePolicy<FifoPolicy>},
    {"LRU",  &makePolicy<LruPolicy>},
    {"NRU",  &makePolicy<NruPolicy>},
    {"SRRIP", &makePolicy<SrripPolicy>},
    {"BRRIP", &makePolicy<BrripPolicy>},
    {"OPT",  &makePolicy<OptPolicy>},   // 理論下界，不是可實作的硬體 policy
};
// =============================

}  // namespace

std::unique_ptr<ReplacementPolicy> createPolicy(const std::string& name) {
    std::string n = toUpper(name);
    for (const PolicyEntry& e : kPolicies)
        if (n == e.name) return std::unique_ptr<ReplacementPolicy>(e.make());
    throw std::runtime_error("unknown policy: " + name);
}

std::vector<std::string> availablePolicies() {
    std::vector<std::string> names;
    for (const PolicyEntry& e : kPolicies) names.push_back(e.name);
    return names;
}
