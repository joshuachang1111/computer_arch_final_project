// util.h
// 小工具函式：字串處理。
#ifndef CACHESIM_UTIL_H
#define CACHESIM_UTIL_H

#include <string>
#include <vector>

// 去掉前後空白（含 \r，避免 Windows 換行造成問題）
std::string trim(const std::string& s);

// "a/b/S01_sanity_basic.trace" -> "S01_sanity_basic"
std::string fileStem(const std::string& path);

// "FIFO,LRU,NRU" -> {"FIFO","LRU","NRU"}
std::vector<std::string> splitComma(const std::string& s);

// 轉大寫（讓 -p lru 和 -p LRU 都能用）
std::string toUpper(std::string s);

#endif
