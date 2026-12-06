// main.cpp
// 程式進入點：只負責「組裝」，實際工作都在其他模組。
//   cli      → 解析參數
//   runner   → 讀設定與 trace、跑實驗
//   reporter → 輸出結果
#include "cli.h"
#include "runner.h"

#include <exception>
#include <iostream>

int main(int argc, char** argv) {
    try {
        Options opt = parseArgs(argc, argv);
        if (opt.showHelp) {
            printUsage(std::cout);
            return 0;
        }
        return runFromOptions(opt);
    } catch (const std::exception& e) {
        std::cerr << "error: " << e.what() << "\n\n";
        printUsage(std::cerr);
        return 1;
    }
}
