// gen_matmul.cpp
// 產生 64x64 矩陣乘法 C += A * B 的記憶體存取 trace（輸出到 stdout）。
//
// 用途：官方的 B05 相對於 B04 同時改了「迴圈順序」和「分塊」兩件事，
//       這支工具多產生一個「只換迴圈順序」的版本，把兩個因素分開比較。
//
// 規格取自官方 manifest.json（B04、B05 的 parameters）：
//   A = 0x50000000、B = 0x50100000、C = 0x50200000，每個元素 8 bytes，row-major
//   最內層每次記錄：L A[i,k]; L B[k,j]; M C[i,j]
//
// 用法：gen_matmul <ijk | ikj | tiled_ikj>
//   ijk       ：和官方 B04 逐位元組相同
//   tiled_ikj ：和官方 B05 逐位元組相同（16x16 分塊，塊內 i-k-j）
//   ikj       ：對照組，只換迴圈順序、不分塊
#include <cstdint>
#include <cstdio>
#include <string>

namespace {

const int N = 64;             // 矩陣邊長
const int ELEMENT_BYTES = 8;
const int TILE = 16;

const uint32_t BASE_A = 0x50000000u;
const uint32_t BASE_B = 0x50100000u;
const uint32_t BASE_C = 0x50200000u;

unsigned addressOf(uint32_t base, int row, int col) {
    return static_cast<unsigned>(base + (row * N + col) * ELEMENT_BYTES);
}

// C[i][j] += A[i][k] * B[k][j] 的記憶體存取
void emit(int i, int j, int k) {
    std::printf("L 0x%08x\nL 0x%08x\nM 0x%08x\n",
                addressOf(BASE_A, i, k), addressOf(BASE_B, k, j), addressOf(BASE_C, i, j));
}

void printHeader(const char* name) {
    std::printf("# %s\n"
                "# Source: Generated kernel access sequence\n"
                "# L/S = 1 cache access; M = load then store, 2 cache accesses.\n", name);
}

void generateIjk() {
    for (int i = 0; i < N; ++i)
        for (int j = 0; j < N; ++j)
            for (int k = 0; k < N; ++k) emit(i, j, k);
}

void generateIkj() {
    for (int i = 0; i < N; ++i)
        for (int k = 0; k < N; ++k)
            for (int j = 0; j < N; ++j) emit(i, j, k);
}

void generateTiledIkj() {
    for (int ii = 0; ii < N; ii += TILE)
        for (int jj = 0; jj < N; jj += TILE)
            for (int kk = 0; kk < N; kk += TILE)
                for (int i = ii; i < ii + TILE; ++i)
                    for (int k = kk; k < kk + TILE; ++k)
                        for (int j = jj; j < jj + TILE; ++j) emit(i, j, k);
}

}  // namespace

int main(int argc, char** argv) {
    std::string mode = (argc == 2) ? argv[1] : "";
    if (mode == "ijk") {
        printHeader("B04_matmul_naive");
        generateIjk();
    } else if (mode == "ikj") {
        printHeader("matmul_ikj_untiled");
        generateIkj();
    } else if (mode == "tiled_ikj") {
        printHeader("B05_matmul_blocked");
        generateTiledIkj();
    } else {
        std::fprintf(stderr, "Usage: gen_matmul <ijk | ikj | tiled_ikj>  > output.trace\n");
        return 1;
    }
    return 0;
}
