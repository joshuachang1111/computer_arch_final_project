# Makefile for cachesim
#   make          編譯 → bin/cachesim
#   make sanity       編譯並跑 sanity 驗證
#   make test         sanity + 手算的 cost model 測試
#   make experiments  跑正式實驗（10 benchmark × 4 config × 全部 policy）
#   make clean        清除編譯產物

CXX      ?= g++
CXXFLAGS ?= -std=c++11 -O2 -Wall -Wextra -pedantic
TARGET   := bin/cachesim

SRCS := $(wildcard src/*.cpp) $(wildcard src/policies/*.cpp)
OBJS := $(patsubst src/%.cpp,build/%.o,$(SRCS))
DEPS := $(OBJS:.o=.d)

.PHONY: all clean sanity test experiments

all: $(TARGET)

$(TARGET): $(OBJS)
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) -o $@ $^

# -MMD -MP：自動產生標頭檔相依，改 .h 會自動重編相關的 .cpp
build/%.o: src/%.cpp
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) -MMD -MP -c $< -o $@

sanity: $(TARGET)
	./scripts/run_sanity.sh

test: $(TARGET)
	./scripts/run_sanity.sh
	./scripts/run_tests.sh

experiments: $(TARGET)
	./scripts/run_all.sh

clean:
	rm -rf build bin

-include $(DEPS)
