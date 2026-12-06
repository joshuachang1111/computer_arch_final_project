// types.h
// 整個專案共用的基本資料型別。
#ifndef CACHESIM_TYPES_H
#define CACHESIM_TYPES_H

#include <cstdint>

// 一次 cache 存取。trace 裡的 M (modify) 會被拆成兩筆 Access：
// 先一筆 load (isWrite=false)，再一筆 store (isWrite=true)。
struct Access {
    uint32_t addr;     // 32-bit byte address
    bool     isWrite;  // false = load (L), true = store (S)
};

#endif
