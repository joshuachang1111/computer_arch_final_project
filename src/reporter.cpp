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

// 整數就印整數，有小數才印小數（cycles 在參數是整數時一定是整數）
std::string formatCompact(double v) {
    char buf[64];
    std::snprintf(buf, sizeof(buf), "%.12g", v);
    return buf;
}

}  // namespace

void Reporter::begin() {
    if (fmt_ == CSV && printHeader_) {
        out_ << "trace,config,address_bits,block_size,sets,ways,capacity_bytes,indexing,policy,"
                "accesses,hits,misses,miss_rate,reads,writes,read_misses,write_misses,"
                "evictions,writebacks,dirty_at_end,cost_misses,"
                "total_writebacks,hit_latency,miss_penalty,wb_penalty,"
                "total_cycles,amat,traffic_wb_bytes,traffic_wt_bytes,"
                "compulsory_misses,capacity_misses,conflict_misses,fa_lru_misses\n";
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
         << "Miss causes : compulsory " << s.compulsoryMisses << ", capacity " << s.capacityMisses
         << ", conflict " << s.conflictMisses << "  (fully-assoc LRU: " << s.faLruMisses << " misses)\n"
         << "Miss rate   : " << formatDouble(s.missRate() * 100, 4) << " %\n"
         << "Evictions   : " << s.evictions << "  (writebacks " << s.writebacks
         << ", dirty at end " << s.dirtyAtEnd << ")\n"
         << "Cost(misses): " << s.costMisses() << "\n";

    const CostReport& k = r.cost;
    const CostParams& p = r.costParams;
    out_ << "-- Cost model (hit " << formatCompact(p.hitLatency) << ", miss +"
         << formatCompact(p.missPenalty) << ", writeback +" << formatCompact(p.writebackPenalty)
         << " cycles) --\n"
         << "Writebacks  : " << k.totalWritebacks << "  (evicted dirty " << s.writebacks
         << " + flushed at end " << s.dirtyAtEnd << ")\n"
         << "Total cycles: " << formatCompact(k.totalCycles) << "\n"
         << "AMAT        : " << formatDouble(k.amat, 4) << " cycles/access\n"
         << "Mem traffic : " << k.trafficWB << " B (write-back), "
         << k.trafficWT << " B (if write-through, " << p.wordSize << " B/store)\n";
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
         << s.costMisses() << ','
         << r.cost.totalWritebacks << ','
         << formatCompact(r.costParams.hitLatency) << ',' << formatCompact(r.costParams.missPenalty) << ','
         << formatCompact(r.costParams.writebackPenalty) << ','
         << formatCompact(r.cost.totalCycles) << ',' << formatDouble(r.cost.amat, 6) << ','
         << r.cost.trafficWB << ',' << r.cost.trafficWT << ','
         << s.compulsoryMisses << ',' << s.capacityMisses << ',' << s.conflictMisses << ','
         << s.faLruMisses << '\n';
}
