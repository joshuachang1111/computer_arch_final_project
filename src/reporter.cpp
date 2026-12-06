// reporter.cpp
#include "reporter.h"

#include <cstdio>
#include <string>

namespace {

// 固定小數位數輸出（不改動 stream 狀態，相容舊版 g++）
std::string formatDouble(double v, int digits) {
    char buf[64];
    std::snprintf(buf, sizeof(buf), "%.*f", digits, v);
    return buf;
}

}  // namespace

void Reporter::begin() {
    if (fmt_ == CSV && printHeader_) {
        out_ << "trace,config,address_bits,block_size,sets,ways,capacity_bytes,indexing,policy,"
                "accesses,hits,misses,miss_rate,reads,writes,read_misses,write_misses,"
                "evictions,writebacks,dirty_at_end,cost_misses\n";
    }
}

void Reporter::report(const RunResult& r) {
    if (fmt_ == CSV) reportCsv(r);
    else reportText(r);
}

void Reporter::reportText(const RunResult& r) {
    const CacheConfig& c = r.config;
    const Stats& s = r.stats;
    out_ << "==================================================\n"
         << "Trace       : " << r.traceName << " (" << r.traceRecords << " records)\n"
         << "Config      : " << c.name << "  [" << c.addressBits << "-bit addr, "
         << c.blockSize << " B block, " << c.numSets << " sets, " << c.associativity
         << "-way, " << c.capacityBytes() << " B total]\n"
         << "Indexing    : " << r.indexing << "\n"
         << "Policy      : " << r.policy << "\n"
         << "Accesses    : " << s.accesses << "  (reads " << s.reads << ", writes " << s.writes << ")\n"
         << "Hits        : " << s.hits << "\n"
         << "Misses      : " << s.misses << "  (read " << s.readMisses << ", write " << s.writeMisses << ")\n"
         << "Miss rate   : " << formatDouble(s.missRate() * 100, 4) << " %\n"
         << "Evictions   : " << s.evictions << "  (writebacks " << s.writebacks
         << ", dirty at end " << s.dirtyAtEnd << ")\n"
         << "Cost(misses): " << s.costMisses() << "\n";
}

void Reporter::reportCsv(const RunResult& r) {
    const CacheConfig& c = r.config;
    const Stats& s = r.stats;
    out_ << r.traceName << ',' << c.name << ',' << c.addressBits << ',' << c.blockSize << ','
         << c.numSets << ',' << c.associativity << ',' << c.capacityBytes() << ','
         << r.indexing << ',' << r.policy << ','
         << s.accesses << ',' << s.hits << ',' << s.misses << ','
         << formatDouble(s.missRate(), 6) << ','
         << s.reads << ',' << s.writes << ',' << s.readMisses << ',' << s.writeMisses << ','
         << s.evictions << ',' << s.writebacks << ',' << s.dirtyAtEnd << ','
         << s.costMisses() << '\n';
}
