// config.cpp
#include "config.h"
#include "util.h"

#include <fstream>
#include <map>
#include <stdexcept>

namespace {

bool isPowerOfTwo(uint32_t x) { return x != 0 && (x & (x - 1)) == 0; }

int log2u(uint32_t x) {
    int n = 0;
    while (x > 1) { x >>= 1; ++n; }
    return n;
}

}  // namespace

CacheConfig makeConfig(const std::string& name, int addressBits,
                       uint32_t blockSize, uint32_t numSets, uint32_t associativity) {
    if (addressBits <= 0 || addressBits > 32)
        throw std::runtime_error("Address_bits must be in 1..32");
    if (!isPowerOfTwo(blockSize))
        throw std::runtime_error("Block_size must be a power of two");
    if (!isPowerOfTwo(numSets))
        throw std::runtime_error("Cache_sets must be a power of two");
    if (associativity == 0)
        throw std::runtime_error("Associativity must be >= 1");

    CacheConfig c;
    c.name = name;
    c.addressBits = addressBits;
    c.blockSize = blockSize;
    c.numSets = numSets;
    c.associativity = associativity;
    c.offsetBits = log2u(blockSize);
    c.indexBits = log2u(numSets);
    if (c.offsetBits + c.indexBits > addressBits)
        throw std::runtime_error("offset bits + index bits exceed Address_bits");
    return c;
}

CacheConfig loadConfig(const std::string& path) {
    std::ifstream in(path.c_str());
    if (!in) throw std::runtime_error("cannot open config file: " + path);

    std::map<std::string, long> fields;
    std::string line;
    int lineNo = 0;
    while (std::getline(in, line)) {
        ++lineNo;
        line = trim(line);
        if (line.empty() || line[0] == '#') continue;
        size_t colon = line.find(':');
        if (colon == std::string::npos)
            throw std::runtime_error(path + ":" + std::to_string(lineNo) + ": expected '<Field>: <value>'");
        std::string key = trim(line.substr(0, colon));
        std::string value = trim(line.substr(colon + 1));
        try {
            fields[key] = std::stol(value);
        } catch (...) {
            throw std::runtime_error(path + ":" + std::to_string(lineNo) + ": invalid number '" + value + "'");
        }
    }

    const char* required[] = {"Block_size", "Cache_sets", "Associativity"};
    for (const char* key : required)
        if (!fields.count(key))
            throw std::runtime_error(path + ": missing field " + key);

    int addressBits = fields.count("Address_bits") ? static_cast<int>(fields["Address_bits"]) : 32;
    return makeConfig(fileStem(path), addressBits,
                      static_cast<uint32_t>(fields["Block_size"]),
                      static_cast<uint32_t>(fields["Cache_sets"]),
                      static_cast<uint32_t>(fields["Associativity"]));
}
