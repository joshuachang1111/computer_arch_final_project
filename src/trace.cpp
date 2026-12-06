// trace.cpp
#include "trace.h"
#include "util.h"

#include <cstdlib>
#include <fstream>
#include <stdexcept>

Trace loadTrace(const std::string& path) {
    std::ifstream in(path.c_str());
    if (!in) throw std::runtime_error("cannot open trace file: " + path);

    Trace t;
    t.name = fileStem(path);

    std::string line;
    uint64_t lineNo = 0;
    while (std::getline(in, line)) {
        ++lineNo;
        line = trim(line);
        if (line.empty() || line[0] == '#') continue;   // 空行與註解

        // 格式：<Op> <Hex_Address>
        char op = line[0];
        const char* p = line.c_str() + 1;
        char* end = nullptr;
        unsigned long value = std::strtoul(p, &end, 16);  // strtoul 接受 "0x" 前綴
        if (end == p || value > 0xFFFFFFFFul)
            throw std::runtime_error(path + ":" + std::to_string(lineNo) + ": invalid address in '" + line + "'");
        uint32_t addr = static_cast<uint32_t>(value);

        ++t.records;
        switch (op) {
            case 'L':
                ++t.loads;
                t.accesses.push_back(Access{addr, false});
                break;
            case 'S':
                ++t.stores;
                t.accesses.push_back(Access{addr, true});
                break;
            case 'M':  // modify = load 後緊接著 store 同一個位址，算兩次存取
                ++t.modifies;
                t.accesses.push_back(Access{addr, false});
                t.accesses.push_back(Access{addr, true});
                break;
            default:
                throw std::runtime_error(path + ":" + std::to_string(lineNo) + ": unknown op '" + std::string(1, op) + "'");
        }
    }
    return t;
}
