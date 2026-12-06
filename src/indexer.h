// indexer.h
// [Cache Simulator 的一部分] 決定「一個 block 要放到哪個 set」。
// 把 indexing 獨立出來，之後加 XOR indexing 時只要新增一個子類別。
#ifndef CACHESIM_INDEXER_H
#define CACHESIM_INDEXER_H

#include "config.h"

#include <cstdint>
#include <memory>
#include <string>

class Indexer {
public:
    virtual ~Indexer() {}
    virtual std::string name() const = 0;
    // blockAddr = byte address >> offsetBits（已經去掉 block 內的 offset）
    virtual uint32_t setIndex(uint32_t blockAddr) const = 0;
};

// 教科書標準做法：取 block address 的最低 indexBits 位元當 set index。
class LsbIndexer : public Indexer {
public:
    explicit LsbIndexer(const CacheConfig& cfg) : mask_(cfg.numSets - 1) {}
    std::string name() const override { return "LSB"; }
    uint32_t setIndex(uint32_t blockAddr) const override { return blockAddr & mask_; }
private:
    uint32_t mask_;
};

// 依名稱建立 indexer（目前只有 "LSB"）。
std::unique_ptr<Indexer> createIndexer(const std::string& name, const CacheConfig& cfg);

#endif
