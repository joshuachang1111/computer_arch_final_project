// cli.cpp
#include "cli.h"
#include "policy.h"
#include "util.h"

#include <stdexcept>

namespace {

// 取得某個選項後面接的值，例如 "-c file" 的 file
std::string takeValue(int argc, char** argv, int& i) {
    if (i + 1 >= argc) throw std::runtime_error(std::string("missing value after ") + argv[i]);
    return argv[++i];
}

}  // namespace

Options parseArgs(int argc, char** argv) {
    Options opt;
    std::string policyArg = "all";

    for (int i = 1; i < argc; ++i) {
        std::string a = argv[i];
        if (a == "-c" || a == "--config")        opt.configPaths.push_back(takeValue(argc, argv, i));
        else if (a == "-t" || a == "--trace")    opt.tracePaths.push_back(takeValue(argc, argv, i));
        else if (a == "-p" || a == "--policy")   policyArg = takeValue(argc, argv, i);
        else if (a == "-i" || a == "--indexing") opt.indexing = takeValue(argc, argv, i);
        else if (a == "-v" || a == "--verbose")  opt.verbose = true;
        else if (a == "--csv")                   opt.csv = true;
        else if (a == "--no-header")             opt.printHeader = false;
        else if (a == "-h" || a == "--help")     opt.showHelp = true;
        else throw std::runtime_error("unknown argument: " + a);
    }
    if (opt.showHelp) return opt;

    if (opt.configPaths.empty()) throw std::runtime_error("missing -c <config>");
    if (opt.tracePaths.empty()) throw std::runtime_error("missing -t <trace>");

    if (toUpper(policyArg) == "ALL") opt.policies = availablePolicies();
    else opt.policies = splitComma(policyArg);
    if (opt.policies.empty()) throw std::runtime_error("no policy given");
    for (const std::string& p : opt.policies) createPolicy(p);  // 提早檢查名稱是否正確

    return opt;
}

void printUsage(std::ostream& out) {
    out << "Usage: cachesim -c <config.org> [-c ...] -t <trace> [-t ...] [options]\n"
           "\n"
           "Runs every (trace x config x policy) combination; each run starts from\n"
           "an empty cache with fresh policy state.\n"
           "\n"
           "Options:\n"
           "  -c, --config <file>     cache configuration (.org); may be given multiple times\n"
           "  -t, --trace <file>      trace file; may be given multiple times\n"
           "  -p, --policy <list>     comma-separated policies, or 'all' (default: all)\n"
           "  -i, --indexing <name>   set indexing scheme (default: LSB)\n"
           "  -v, --verbose           print every access (hit/miss) to stderr\n"
           "      --csv               CSV output instead of text\n"
           "      --no-header         omit the CSV header line\n"
           "  -h, --help              show this help\n"
           "\n"
           "Policies:";
    for (const std::string& p : availablePolicies()) out << ' ' << p;
    out << "\n";
}
