# Makefile for cachesim
#   make          編譯 → bin/cachesim
#   make sanity       編譯並跑 sanity 驗證
#   make test         sanity + 手算的 cost model、policy、3C、indexing 測試
#   make crosscheck   和獨立的 Python 實作比對（需要 python3）
#   make experiments  跑正式實驗（10 benchmark × 4 config × 全部 policy）
#   make indexing     LSB vs XOR indexing 的比較（要先跑過 make experiments）
#   make ablation     矩陣乘法對照實驗（迴圈順序 vs 分塊）
#   make clean        清除編譯產物

CXX      ?= g++
CXXFLAGS ?= -std=c++11 -O2 -Wall -Wextra -pedantic
TARGET   := bin/cachesim

SRCS := $(wildcard src/*.cpp) $(wildcard src/policies/*.cpp)
OBJS := $(patsubst src/%.cpp,build/%.o,$(SRCS))
DEPS := $(OBJS:.o=.d)

.PHONY: all clean sanity test crosscheck experiments indexing ablation

all: $(TARGET)

$(TARGET): $(OBJS)
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) -o $@ $^

# -MMD -MP：自動產生標頭檔相依，改 .h 會自動重編相關的 .cpp
build/%.o: src/%.cpp
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) -MMD -MP -c $< -o $@

# trace 產生器：獨立的小工具，不屬於模擬器本體
bin/gen_matmul: tools/gen_matmul.cpp
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) -o $@ $<

sanity: $(TARGET)
	./scripts/run_sanity.sh

test: $(TARGET)
	./scripts/run_sanity.sh
	./scripts/run_tests.sh

crosscheck: $(TARGET)
	python3 scripts/crosscheck.py

experiments: $(TARGET)
	./scripts/run_all.sh

indexing: $(TARGET)
	./scripts/run_indexing.sh

ablation: $(TARGET) bin/gen_matmul
	./scripts/run_matmul_ablation.sh

clean:
	rm -rf build bin

-include $(DEPS)
