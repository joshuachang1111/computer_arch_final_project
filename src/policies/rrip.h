// rrip.h
// RRIP (Re-Reference Interval Prediction)，Jaleel et al., ISCA 2010。
// 這裡實作 2-bit、Hit Priority 版本的 SRRIP 和 BRRIP。
//
// 狀態：每條 cache line 一個 2-bit 的 RRPV（預測「多久之後會再被用到」）
//   0 = 很快會再用到   2 = 要很久   3 = 非常久（優先踢掉）
// 規則：
//   - onHit ：RRPV = 0（證明有用，優先保留）
//   - victim：選編號最小、RRPV = 3 的 way；沒有的話整個 set 的 RRPV 都 +1，再找一次
//   - onFill：SRRIP 和 BRRIP 唯一的差別
//       SRRIP：一律設為 2 → 新 block 要被 hit 過才會受到保護（抗 scan）
//       BRRIP：大多設為 3，每 32 次 fill 才有一次設為 2 → 新 block 幾乎馬上被踢，
//              讓一部分舊 block 能留下來（抗 thrashing）
//   論文以 1/32 的低機率決定；這裡用計數器固定每 32 次一次，結果才能完全重現。
#ifndef CACHESIM_POLICY_RRIP_H
#define CACHESIM_POLICY_RRIP_H

#include "../policy.h"

// SRRIP 和 BRRIP 共用的部分
class RripPolicy : public ReplacementPolicy {
public:
    void reset(uint32_t numSets, uint32_t numWays) override;
    void onHit(uint32_t set, uint32_t way) override;
    void onFill(uint32_t set, uint32_t way) override;
    uint32_t chooseVictim(uint32_t set) override;

protected:
    static const uint8_t kLong = 2;      // 要很久才會再用到
    static const uint8_t kDistant = 3;   // 2-bit 的最大值，優先踢掉

    virtual uint8_t insertionRrpv() = 0; // 新 block 放進來時的 RRPV

private:
    uint32_t numWays_ = 0;
    std::vector<uint8_t> rrpv_;
};

class SrripPolicy : public RripPolicy {
public:
    std::string name() const override { return "SRRIP"; }
protected:
    uint8_t insertionRrpv() override { return kLong; }
};

class BrripPolicy : public RripPolicy {
public:
    std::string name() const override { return "BRRIP"; }
    void reset(uint32_t numSets, uint32_t numWays) override;
protected:
    uint8_t insertionRrpv() override;
private:
    static const uint32_t kPeriod = 32;
    uint32_t fillCount_ = 0;             // 所有 set 共用一個計數器
};

#endif
