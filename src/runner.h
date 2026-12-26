// runner.h
// [Experiment Driver] 執行實驗：每組 (trace, config, policy) 都建立全新的 Cache，
// 保證「每次實驗都從空 cache 和全新 policy 狀態開始」。
#ifndef CACHESIM_RUNNER_H
#define CACHESIM_RUNNER_H

#include "cli.h"
#include "config.h"
#include "cost_model.h"
#include "miss_classifier.h"
#include "stats.h"
#include "trace.h"

#include <ostream>
#include <string>
#include <vector>

struct RunResult {
    std::string traceName;
    uint64_t    traceRecords = 0;
    CacheConfig config;
    std::string indexing;
    std::string policy;
    Stats       stats;
    CostParams  costParams;
    CostReport  cost;
};

// 跑一次實驗。reference 是同一組 (trace, cfg) 的全相聯 LRU 結果，用來做 3C 分類。
// verboseOut 不是 nullptr 時，逐筆印出每次存取的 hit/miss。
RunResult runExperiment(const Trace& trace, const CacheConfig& cfg,
                        const std::vector<ReferenceOutcome>& reference,
                        const std::string& policyName, const std::string& indexingName,
                        const CostParams& costParams, std::ostream* verboseOut);

// 依照命令列參數跑完所有 (trace × policy) 組合並輸出結果。回傳 process exit code。
int runFromOptions(const Options& opt);

#endif
