# Cache Policy Evaluation Framework

NTHU CS 410000 Computer Architecture — Final Project

A configurable, trace-driven cache simulator in C++11 for comparing replacement
policies (FIFO, LRU, NRU, SRRIP, BRRIP, and Belady's OPT as a lower bound) on the course benchmark suite.

## Build

```bash
make            # builds bin/cachesim (g++, C++11)
make sanity       # runs the 3 sanity traces x 3 policies against expected results
make test         # sanity + hand-checked cost-model and policy tests
make indexing     # LSB vs XOR set indexing (run make experiments first)
make crosscheck   # compare with an independent Python model (needs python3)
make ablation     # matmul loop-order vs tiling study -> results/matmul_ablation.csv
make experiments  # 10 benchmarks x 4 formal configs x all policies -> results/formal_results.csv
```

The benchmark suite is not included in this repository. Place the course-provided
`cache_benchmarks_student/` next to this folder, or set `BENCH_DIR`:

```
final project/
├── cache_benchmarks_student/   # course-provided traces and configs
└── cache_sim/                  # this repository
```

## Usage

```bash
./bin/cachesim -c <config.org> -t <trace> [-t <trace> ...] [-p FIFO,LRU,NRU,SRRIP,BRRIP,OPT|all] [--csv] [-v]
```

See `PROGRESS.md` for the architecture, design decisions and current status,
and `LLM_LOG.md` for how LLM tools were used and verified.
