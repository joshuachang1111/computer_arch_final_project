#!/usr/bin/env python3
"""crosscheck.py：用獨立的 Python 實作驗證 C++ 模擬器。

1. 6 種 policy 都用和 C++ 不同的寫法重寫（list 順序，而不是時間戳記），
   在隨機的小 trace 上逐筆比對 hit/miss，並比對 writebacks 和 dirty_at_end。
2. OPT 另外用窮舉（每次 miss 嘗試所有 victim）確認它的 miss 數真的是最小值。

3. 3C 分類用 stack distance 的定義重算（和 C++ 的 linked list 寫法不同），
   並確認只有 1 個 set 時，LRU 的 conflict 一定是 0。

用法：python3 scripts/crosscheck.py [案例數，預設 300]
亂數種子固定，結果可重現。
"""
import os
import random
import subprocess
import sys
import tempfile

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SIM = os.path.join(ROOT, "bin", "cachesim")
POLICIES = ["FIFO", "LRU", "NRU", "SRRIP", "BRRIP", "OPT"]


def set_index(block, sets, indexing):
    """XOR：index 和 tag 最低的幾個 bit 做 XOR（用除法寫，和 C++ 的位移寫法不同）"""
    index, tag = block % sets, block // sets
    return index ^ (tag % sets) if indexing == "XOR" else index


def simulate(policy, accesses, sets, ways, indexing):
    """accesses = [(block, is_write)]；回傳 (HM 字串, writebacks, dirty_at_end)"""
    cache = [[None] * ways for _ in range(sets)]
    order = [[] for _ in range(sets)]             # FIFO/LRU：way 編號，最前面的先踢
    meta = [[None] * ways for _ in range(sets)]   # NRU：ref bit；RRIP：RRPV
    dirty, out, writebacks, fills = set(), [], 0, 0
    for t, (block, write) in enumerate(accesses):
        s = set_index(block, sets, indexing)
        lines, m = cache[s], meta[s]
        hit = block in lines
        if hit:
            w = lines.index(block)
        elif None in lines:
            w = lines.index(None)
        else:
            if policy in ("FIFO", "LRU"):
                w = order[s][0]
            elif policy == "NRU":
                if all(m):
                    m[:] = [0] * ways
                w = m.index(0)
            elif policy == "OPT":
                future = [b for b, _ in accesses[t + 1:]]
                dist = [future.index(b) if b in future else len(accesses) for b in lines]
                w = dist.index(max(dist))
            else:
                m[:] = [r + 3 - max(m) for r in m]   # 一次補足到最大值為 3
                w = m.index(3)
            if lines[w] in dirty:
                dirty.remove(lines[w])
                writebacks += 1
        if not hit:
            lines[w] = block
            fills += 1
        if policy == "LRU" or (policy == "FIFO" and not hit):
            if w in order[s]:
                order[s].remove(w)
            order[s].append(w)
        elif policy == "NRU":
            m[w] = 1
        elif policy == "SRRIP":
            m[w] = 0 if hit else 2
        elif policy == "BRRIP":
            m[w] = 0 if hit else (2 if fills % 32 == 0 else 3)
        if write:
            dirty.add(block)
        out.append("H" if hit else "M")
    return "".join(out), writebacks, len(dirty)


def exhaustive_min_misses(accesses, sets, ways, indexing):
    """窮舉所有可能的 victim 選擇，回傳最少 miss 數"""
    total = 0
    for s in range(sets):
        states = {frozenset(): 0}
        for block, _ in accesses:
            if set_index(block, sets, indexing) != s:
                continue
            nxt = {}
            for content, cost in states.items():
                if block in content:
                    options = [(content, cost)]
                elif len(content) < ways:
                    options = [(content | {block}, cost + 1)]
                else:
                    options = [((content - {v}) | {block}, cost + 1) for v in content]
                for c, k in options:
                    if k < nxt.get(c, 1 << 60):
                        nxt[c] = k
            states = nxt
        total += min(states.values())
    return total


def three_c(seq, accesses, blocks_total):
    """依定義分類；回傳 (compulsory, capacity, conflict, 全相聯 LRU misses)"""
    history, count, fa = [], [0, 0, 0], 0
    for (block, _), result in zip(accesses, seq):
        if block not in history:
            kind = 0
        else:
            last = len(history) - 1 - history[::-1].index(block)
            distance = len(set(history[last + 1:]))      # 上次使用之後碰過幾個不同的 block
            kind = 1 if distance >= blocks_total else 2
        fa += kind != 2
        if result == "M":
            count[kind] += 1
        history.append(block)
    return tuple(count) + (fa,)


def main():
    cases = int(sys.argv[1]) if len(sys.argv) > 1 else 300
    rng = random.Random(410000)
    compared = 0
    with tempfile.TemporaryDirectory() as tmp:
        cfg, trc = os.path.join(tmp, "c.org"), os.path.join(tmp, "t.trace")
        for n in range(cases):
            sets, ways = rng.choice([1, 2, 4]), rng.choice([1, 2, 3, 4])
            bs = rng.choice([4, 16, 64])
            indexing = rng.choice(["LSB", "XOR"])
            nblocks = rng.randint(2, 3 * sets * ways + 2)
            with open(cfg, "w") as f:
                f.write("Address_bits: 32\nBlock_size: %d\nCache_sets: %d\nAssociativity: %d\n" % (bs, sets, ways))
            accesses = []
            with open(trc, "w") as f:
                for _ in range(rng.randint(20, 200)):
                    op, block = rng.choice("LLSM"), rng.randrange(nblocks)
                    f.write("%s 0x%08x\n" % (op, block * bs + rng.randrange(bs)))
                    accesses += [(block, False), (block, True)] if op == "M" else [(block, op == "S")]
            p = subprocess.run([SIM, "-c", cfg, "-t", trc, "-p", ",".join(POLICIES), "-i", indexing, "-v", "--csv"],
                               stdout=subprocess.PIPE, stderr=subprocess.PIPE, universal_newlines=True, check=True)
            seqs = []
            for line in p.stderr.splitlines():
                if line.startswith("---"):
                    seqs.append("")
                elif line.startswith("#"):
                    seqs[-1] += line.split()[4][0]
            rows = [r.split(",") for r in p.stdout.splitlines()]
            head = rows.pop(0)
            for pol, seq, row in zip(POLICIES, seqs, rows):
                r = dict(zip(head, row))
                got = (seq, int(r["writebacks"]), int(r["dirty_at_end"]))
                want = simulate(pol, accesses, sets, ways, indexing)
                if got != want or int(r["misses"]) != seq.count("M"):
                    sys.exit("MISMATCH case %d %s %s (%d sets, %d ways)\n C++   : %s\n Python: %s" % (n, pol, indexing, sets, ways, got, want))
                got3 = tuple(int(r[k]) for k in ("compulsory_misses", "capacity_misses", "conflict_misses", "fa_lru_misses"))
                if got3 != three_c(seq, accesses, sets * ways):
                    sys.exit("3C MISMATCH case %d %s: %s" % (n, pol, got3))
                if pol == "LRU" and sets == 1 and got3[2] != 0:
                    sys.exit("LRU with one set must have no conflict misses (case %d)" % n)
                compared += 1
                if pol == "OPT" and seq.count("M") != exhaustive_min_misses(accesses, sets, ways, indexing):
                    sys.exit("OPT is not minimal in case %d" % n)
    print("Cross-check: %d cases x %d policies = %d runs match (incl. 3C, LSB/XOR), OPT minimal in all %d cases"
          % (cases, len(POLICIES), compared, cases))


if __name__ == "__main__":
    main()
