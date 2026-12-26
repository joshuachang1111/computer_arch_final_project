// indexer.h
// [Cache Simulator 的一部分] 決定「一個 block 要放到哪個 set」。
// 把 indexing 獨立出來，要加新的分法只要新增一個子類別，cache 本體不用改。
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

// XOR indexing：把 tag 最低的 indexBits 位元和原本的 index 做 XOR。
//   block address = [ ... | tag 低位 | index ]
//   set           = index XOR tag 低位
// 間隔剛好是「set 數的倍數」的 block，LSB 會全部放進同一個 set，XOR 會把它們分開。
// 相對地，原本不衝突的 block 也可能被 XOR 放到一起。
class XorIndexer : public Indexer {
public:
    explicit XorIndexer(const CacheConfig& cfg) : bits_(cfg.indexBits), mask_(cfg.numSets - 1) {}
    std::string name() const override { return "XOR"; }
    uint32_t setIndex(uint32_t blockAddr) const override {
        return (blockAddr ^ (blockAddr >> bits_)) & mask_;
    }
private:
    int      bits_;
    uint32_t mask_;
};

// 依名稱建立 indexer："LSB" 或 "XOR"。
std::unique_ptr<Indexer> createIndexer(const std::string& name, const CacheConfig& cfg);

#endif
