// config.h
// [Input] Cache 組態：讀取 .org 檔，並算出位址切割需要的位元數。
#ifndef CACHESIM_CONFIG_H
#define CACHESIM_CONFIG_H

#include <cstdint>
#include <string>

struct CacheConfig {
    std::string name;          // 設定檔名稱（例如 formal_16KiB_4way），用於輸出
    int      addressBits = 32;
    uint32_t blockSize   = 0;  // bytes，必須是 2 的冪次
    uint32_t numSets     = 0;  // 必須是 2 的冪次
    uint32_t associativity = 0;

    // 由上面三個值推導出來
    int offsetBits = 0;        // log2(blockSize)
    int indexBits  = 0;        // log2(numSets)

    uint64_t capacityBytes() const {
        return static_cast<uint64_t>(blockSize) * numSets * associativity;
    }
};

// 讀取 "<Field>: <整數>" 格式的 .org 檔；格式錯誤或數值不合法時丟出 std::runtime_error。
CacheConfig loadConfig(const std::string& path);

// 直接用數值建立組態（之後做 sweep 實驗時不用每組都寫一個檔案）。
CacheConfig makeConfig(const std::string& name, int addressBits,
                       uint32_t blockSize, uint32_t numSets, uint32_t associativity);

#endif
