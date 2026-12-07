// cost_model.cpp
#include "cost_model.h"

CostReport evaluateCost(const Stats& s, const CacheConfig& cfg, const CostParams& p) {
    CostReport c;
    c.misses = s.misses;
    c.totalWritebacks = s.writebacks + s.dirtyAtEnd;

    c.totalCycles = s.accesses * p.hitLatency
                  + s.misses * p.missPenalty
                  + c.totalWritebacks * p.writebackPenalty;
    c.amat = s.accesses ? c.totalCycles / s.accesses : 0.0;

    c.trafficWB = (s.misses + c.totalWritebacks) * static_cast<uint64_t>(cfg.blockSize);
    c.trafficWT = s.misses * static_cast<uint64_t>(cfg.blockSize) + s.writes * static_cast<uint64_t>(p.wordSize);
    return c;
}
