// reporter.h
// [Output] 把實驗結果印成人看的文字，或機器讀的 CSV。
// 計算和輸出分開：要改輸出格式只動這個檔案。
#ifndef CACHESIM_REPORTER_H
#define CACHESIM_REPORTER_H

#include "runner.h"

#include <ostream>

class Reporter {
public:
    enum Format { TEXT, CSV };

    Reporter(std::ostream& out, Format fmt, bool printHeader = true)
        : out_(out), fmt_(fmt), printHeader_(printHeader) {}

    void begin();                       // CSV 模式下印表頭
    void report(const RunResult& r);    // 印一筆實驗結果

private:
    void reportText(const RunResult& r);
    void reportCsv(const RunResult& r);

    std::ostream& out_;
    Format fmt_;
    bool printHeader_;
};

#endif
