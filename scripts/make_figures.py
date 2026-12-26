#!/usr/bin/env python3
"""make_figures.py：把實驗結果做成報告用的 Excel 檔（表格 + Excel 原生圖表）。

輸入：results/formal_results.csv（LSB）、results/xor_results.csv（XOR）
輸出：report/figures.xlsx

- Raw 工作表是 CSV 的原始數字，其他工作表都用公式從 Raw 計算。
- 只在自己的電腦上需要：pip install xlsxwriter（nthucad 上重現實驗不需要這支）。
"""
import csv
import os

import xlsxwriter

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
OUT = os.path.join(ROOT, "report", "figures.xlsx")
POLICIES = ["FIFO", "LRU", "NRU", "SRRIP", "BRRIP", "OPT"]
CONFIGS = [("4KB", "formal_4KiB_4way", "4KB, 4-way"), ("16KB", "formal_16KiB_4way", "16KB, 4-way"),
           ("64KB", "formal_64KiB_8way", "64KB, 8-way"), ("256KB", "formal_256KiB_8way", "256KB, 8-way")]
MAIN = "formal_16KiB_4way"
FIELDS = ["trace", "config", "indexing", "policy", "accesses", "misses", "amat",
          "compulsory_misses", "capacity_misses", "conflict_misses"]
# Office 2013–2022 的預設配色，依序套用
COLORS = ["#4472C4", "#ED7D31", "#A5A5A5", "#FFC000", "#5B9BD5", "#70AD47"]


def load():
    rows = []
    for name in ("formal_results.csv", "xor_results.csv"):
        with open(os.path.join(ROOT, "results", name)) as f:
            for r in csv.DictReader(f):
                rows.append([r[k] if i < 4 else float(r[k]) for i, k in enumerate(FIELDS)])
    return rows


def main():
    rows = load()
    data = {(r[0], r[1], r[2], r[3]): dict(zip(FIELDS, r)) for r in rows}
    traces = sorted({r[0] for r in rows})
    short = [t[:3] for t in traces]
    last = len(rows) + 1

    wb = xlsxwriter.Workbook(OUT)
    # 不用 Calibri：中文版 Excel 會依佈景主題把儲存格的 Calibri 換成新細明體
    base = {"font_name": "Arial", "font_size": 10}
    fmt = lambda **k: wb.add_format(dict(base, **k))
    plain, bold = fmt(), fmt(bold=True)
    head = fmt(bold=True, border=1, align="center", bg_color="#D9D9D9")
    text = fmt(border=1)
    num, best = fmt(border=1, num_format="0.00"), fmt(border=1, num_format="0.00", bold=True)
    integer, intbest = fmt(border=1, num_format="#,##0"), fmt(border=1, num_format="#,##0", bold=True)
    one, onebest = fmt(border=1, num_format="0.0"), fmt(border=1, num_format="0.0", bold=True)

    names = ["Table1", "Fig1", "Fig2", "Fig3", "Raw"]
    ws = {n: wb.add_worksheet(n) for n in names}

    raw = ws["Raw"]
    raw.write_row(0, 0, FIELDS, head)
    for i, r in enumerate(rows, 1):
        raw.write_row(i, 0, r, plain)
    raw.set_column(0, 1, 22)
    raw.set_column(2, len(FIELDS), 13)
    raw.freeze_panes(1, 0)

    def col(field):
        c = chr(ord("A") + FIELDS.index(field))
        return "Raw!$%s$2:$%s$%d" % (c, c, last)

    def total(field, config, indexing, policy, trace=None):
        """一段 SUMIFS；參數是儲存格位址或加了引號的字串"""
        f = "SUMIFS(%s,%s,%s,%s,%s,%s,%s" % (col(field), col("config"), config,
                                             col("indexing"), indexing, col("policy"), policy)
        return f + (",%s,%s)" % (col("trace"), trace) if trace else ")")

    def pct(field, t, config, indexing, policy):
        d = data[t, config, indexing, policy]
        return 100 * d[field] / d["accesses"]

    # ---------- Table 1：16KB 主表 ----------
    s = ws["Table1"]
    s.write(0, 0, "Table 1. Miss rate (%) at 16KB, 4-way, 64B block, LSB indexing", bold)
    s.write_row(2, 0, ["Benchmark"] + POLICIES, head)
    def write_row(r, label, values, formulas, normal, strong):
        s.write(r, 0, label, text)
        low = min(round(v, 2) for v in values[:-1])        # OPT 不參與比較
        for j, (v, f) in enumerate(zip(values, formulas)):
            is_best = j < len(values) - 1 and round(v, 2) == low
            s.write_formula(r, j + 1, "=" + f, strong if is_best else normal, v)
    heads = [chr(ord("B") + j) + "$3" for j in range(len(POLICIES))]
    q = '"%s"' % MAIN
    for i, t in enumerate(traces):
        key = '$A%d' % (i + 4)
        write_row(i + 3, t, [pct("misses", t, MAIN, "LSB", p) for p in POLICIES],
                  ["100*%s/%s" % (total("misses", q, '"LSB"', h, key), total("accesses", q, '"LSB"', h, key))
                   for h in heads], num, best)
    r = 3 + len(traces)
    write_row(r, "Total misses", [sum(data[t, MAIN, "LSB", p]["misses"] for t in traces) for p in POLICIES],
              [total("misses", q, '"LSB"', h) for h in heads], integer, intbest)
    write_row(r + 1, "Average AMAT (cycles)",
              [sum(data[t, MAIN, "LSB", p]["amat"] for t in traces) / len(traces) for p in POLICIES],
              ["%s/%d" % (total("amat", q, '"LSB"', h), len(traces)) for h in heads], one, onebest)
    s.write(r + 3, 0, "Bold = lowest among implementable policies. OPT needs future knowledge and is only a lower bound.", plain)
    s.write(r + 4, 0, "AMAT assumes hit = 1, miss penalty = 100, write-back = 100 cycles; average gives each benchmark equal weight.", plain)
    s.set_column(0, 0, 24)
    s.set_column(1, 6, 11)
    for name in names[:-1]:                                # 列印時每張工作表一頁
        ws[name].set_landscape()
        ws[name].set_paper(9)
        ws[name].fit_to_pages(1, 1)

    def add_chart(sheet, subtype, title, nseries, nrows, colors, ytitle, ymax=None):
        c = wb.add_chart({"type": "column", "subtype": subtype} if subtype else {"type": "column"})
        for j in range(nseries):
            c.add_series({"name": [sheet, 2, j + 1], "categories": [sheet, 3, 0, 2 + nrows, 0],
                          "values": [sheet, 3, j + 1, 2 + nrows, j + 1],
                          "fill": {"color": colors[j]}, "gap": 80 if not subtype else 60})
        grey = {"name": "Calibri", "size": 10, "bold": False, "color": "#595959"}
        c.set_title({"name": title, "overlay": False, "name_font": dict(grey, size=14)})
        c.set_legend({"position": "bottom", "font": grey})
        c.set_x_axis({"num_font": grey, "line": {"color": "#D9D9D9"}})
        c.set_y_axis({"name": ytitle, "name_font": grey, "num_font": grey, "num_format": "0", "min": 0, "max": ymax,
                      "line": {"none": True}, "major_gridlines": {"visible": True, "line": {"color": "#D9D9D9", "width": 0.75}}})
        c.set_chartarea({"border": {"color": "#D9D9D9"}})
        c.set_size({"width": 560, "height": 320})
        ws[sheet].insert_chart(2, nseries + 2, c)

    # ---------- Fig 1：四種容量的平均 miss rate ----------
    s = ws["Fig1"]
    s.write(0, 0, "Average miss rate (%) of the 10 benchmarks (equal weight), LSB indexing", bold)
    s.write_row(2, 0, ["Cache"] + POLICIES + ["config"], head)
    n = len(traces)
    for i, (_, cfg, label) in enumerate(CONFIGS):
        s.write(i + 3, 0, label, text)
        s.write(i + 3, 7, cfg, text)
        for j, p in enumerate(POLICIES):
            mask = '(%s=$H%d)*(%s="LSB")*(%s=%s)' % (col("config"), i + 4, col("indexing"), col("policy"), heads[j])
            s.write_formula(i + 3, j + 1, "=100*SUMPRODUCT(%s*%s/%s)/%d" % (mask, col("misses"), col("accesses"), n),
                            num, sum(pct("misses", t, cfg, "LSB", p) for t in traces) / n)
    s.set_column(0, 0, 14)
    s.set_column(7, 7, 20)
    add_chart("Fig1", None, "Average Miss Rate vs. Cache Size", len(POLICIES), len(CONFIGS), COLORS,
              "Miss rate (%)")

    # ---------- Fig 2：16KB LRU 的 miss 原因 ----------
    s = ws["Fig2"]
    s.write(0, 0, "Causes of LRU misses at 16KB, 4-way (% of all accesses)", bold)
    kinds = [("Compulsory", "compulsory_misses"), ("Capacity", "capacity_misses"), ("Conflict", "conflict_misses")]
    s.write_row(2, 0, ["Benchmark"] + [k for k, _ in kinds], head)
    for i, t in enumerate(traces):
        s.write(i + 3, 0, short[i], text)
        key = '$A%d&"*"' % (i + 4)
        for j, (_, field) in enumerate(kinds):
            s.write_formula(i + 3, j + 1, "=100*%s/%s" % (total(field, q, '"LSB"', '"LRU"', key),
                            total("accesses", q, '"LSB"', '"LRU"', key)), num, pct(field, t, MAIN, "LSB", "LRU"))
    s.set_column(0, 3, 12)
    add_chart("Fig2", "stacked", "Causes of LRU Misses (16KB)", 3, n, COLORS, "% of accesses", 100)

    # ---------- Fig 3：16KB LRU，LSB 和 XOR ----------
    s = ws["Fig3"]
    s.write(0, 0, "LRU miss rate (%) at 16KB, 4-way: LSB vs. XOR indexing", bold)
    s.write_row(2, 0, ["Benchmark", "LSB", "XOR"], head)
    for i, t in enumerate(traces):
        s.write(i + 3, 0, short[i], text)
        key = '$A%d&"*"' % (i + 4)
        for j, idx in enumerate(["LSB", "XOR"]):
            h = "%s$3" % "BC"[j]
            s.write_formula(i + 3, j + 1, "=100*%s/%s" % (total("misses", q, h, '"LRU"', key),
                            total("accesses", q, h, '"LRU"', key)), num, pct("misses", t, MAIN, idx, "LRU"))
    s.set_column(0, 2, 12)
    add_chart("Fig3", None, "LSB vs. XOR Indexing (LRU, 16KB)", 2, n, COLORS, "Miss rate (%)", 100)

    wb.close()
    print("寫入 " + os.path.relpath(OUT, ROOT))


if __name__ == "__main__":
    main()
