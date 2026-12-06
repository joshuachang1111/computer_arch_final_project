// indexer.cpp
#include "indexer.h"
#include "util.h"

#include <stdexcept>

std::unique_ptr<Indexer> createIndexer(const std::string& name, const CacheConfig& cfg) {
    std::string n = toUpper(name);
    if (n == "LSB") return std::unique_ptr<Indexer>(new LsbIndexer(cfg));
    throw std::runtime_error("unknown indexing scheme: " + name);
}
