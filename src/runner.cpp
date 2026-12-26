// runner.cpp
#include "runner.h"
#include "cache.h"
#include "indexer.h"
#include "policy.h"
#include "reporter.h"

#include <cstdio>
#include <iostream>

namespace {

// verbose 模式：印一行描述單次存取
void printAccess(std::ostream& out, uint64_t idx, const Access& a, const AccessResult& r,
                 int offsetBits) {
    char buf[160];
    std::snprintf(buf, sizeof(buf), "#%-6llu %c 0x%08x  set=%-4u %-4s way=%u",
                  static_cast<unsigned long long>(idx), a.isWrite ? 'S' : 'L',
                  a.addr, r.set, r.hit ? "HIT" : "MISS", r.way);
    out << buf;
    if (r.evicted) {
        // victimBlock 是 block address，左移 offsetBits 還原成 block 起始的 byte 位址
        std::snprintf(buf, sizeof(buf), "  evict 0x%08x%s", r.victimBlock << offsetBits,
                      r.writeback ? " (dirty, writeback)" : "");
        out << buf;
    }
    out << "\n";
}

}  // namespace

RunResult runExperiment(const Trace& trace, const CacheConfig& cfg,
                        const std::vector<ReferenceOutcome>& reference,
                        const std::string& policyName, const std::string& indexingName,
                        const CostParams& costParams, std::ostream* verboseOut) {
    // 每次實驗都建立全新的 cache 與 policy → 不會殘留上一次的狀態
    Cache cache(cfg, createIndexer(indexingName, cfg), createPolicy(policyName));

    cache.prepare(trace.accesses);

    RunResult result;
    result.traceName = trace.name;
    result.traceRecords = trace.records;
    result.config = cfg;
    result.indexing = cache.indexer().name();
    result.policy = cache.policy().name();

    if (verboseOut)
        *verboseOut << "--- " << trace.name << " / " << result.policy << " ---\n";

    for (size_t i = 0; i < trace.accesses.size(); ++i) {
        const Access& a = trace.accesses[i];
        AccessResult r = cache.access(a);
        result.stats.record(a, r, reference[i]);
        if (verboseOut) printAccess(*verboseOut, i + 1, a, r, cfg.offsetBits);
    }
    result.stats.dirtyAtEnd = cache.countDirtyLines();
    result.costParams = costParams;
    result.cost = evaluateCost(result.stats, cfg, costParams);
    return result;
}

int runFromOptions(const Options& opt) {
    // 先讀完所有 config：任何一個寫錯都會在跑實驗之前就報錯
    std::vector<CacheConfig> configs;
    for (const std::string& path : opt.configPaths) configs.push_back(loadConfig(path));

    Reporter reporter(std::cout, opt.csv ? Reporter::CSV : Reporter::TEXT, opt.printHeader);
    reporter.begin();

    // 迴圈順序：trace → config → policy
    // 讀 trace 檔是最慢的步驟，放在最外層，每份 trace 只解析一次
    for (const std::string& tracePath : opt.tracePaths) {
        Trace trace = loadTrace(tracePath);
        for (const CacheConfig& cfg : configs) {
            // 3C 分類的基準和 policy 無關，每組 (trace, config) 只算一次
            const std::vector<ReferenceOutcome> reference =
                simulateFullyAssociativeLru(trace.accesses, cfg);
            for (const std::string& policy : opt.policies) {
                RunResult r = runExperiment(trace, cfg, reference, policy, opt.indexing, opt.cost,
                                            opt.verbose ? &std::cerr : nullptr);
                reporter.report(r);
            }
        }
    }
    return 0;
}
