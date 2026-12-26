// cli.h
// 解析命令列參數。新增參數時只動 cli.h / cli.cpp。
#ifndef CACHESIM_CLI_H
#define CACHESIM_CLI_H

#include "cost_model.h"

#include <ostream>
#include <string>
#include <vector>

struct Options {
    std::vector<std::string> configPaths;   // -c（可以給多次）
    std::vector<std::string> tracePaths;    // -t（可以給多次）
    std::vector<std::string> policies;      // -p FIFO,LRU,NRU 或 all
    std::string indexing = "LSB";           // -i LSB 或 XOR
    bool verbose = false;                   // -v：逐筆印出 hit/miss（印到 stderr）
    bool csv = false;                       // --csv
    bool printHeader = true;                // --no-header：CSV 不印表頭（方便多次輸出接在一起）
    bool showHelp = false;                  // -h
    CostParams cost;                        // --hit-latency / --miss-penalty / --wb-penalty / --word-size
};

// 解析失敗時丟出 std::runtime_error
Options parseArgs(int argc, char** argv);

void printUsage(std::ostream& out);

#endif
