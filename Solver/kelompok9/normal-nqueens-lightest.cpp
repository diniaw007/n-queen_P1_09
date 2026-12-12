#include "nqueens.h"
#include <vector>

// Dipanggil dua kali: pertama hanya menghitung (out kosong), lalu menyimpan.
static std::size_t telusuri(int n, std::vector<std::vector<int> >* out) {
    const unsigned all = (1u << n) - 1u;
    unsigned C[32], L[32], R[32], A[32];
    int col[32];
    std::size_t total = 0;
    C[0] = L[0] = R[0] = 0;
    A[0] = (1u << ((n + 1) / 2)) - 1u;
    int k = 0;
    while (k >= 0) {
        unsigned a = A[k];
        if (a == 0) { --k; continue; }
        unsigned bit = a & (0u - a);
        A[k] = a ^ bit;
        col[k] = __builtin_ctz(bit);
        if (k == n - 1) {
            const bool cermin = !((n & 1) && col[0] == n / 2);
            total += cermin ? 2 : 1;
            if (out) {
                out->emplace_back(col, col + n);
                if (cermin) {
                    out->emplace_back(n);
                    int* m = out->back().data();
                    for (int r = 0; r < n; ++r) m[r] = n - 1 - col[r];
                }
            }
            continue;
        }
        C[k + 1] = C[k] | bit;
        L[k + 1] = (L[k] | bit) << 1;
        R[k + 1] = (R[k] | bit) >> 1;
        A[k + 1] = all & ~(C[k + 1] | L[k + 1] | R[k + 1]);
        ++k;
    }
    return total;
}

std::vector<std::vector<int> > solveNQueens(int n) {
    std::vector<std::vector<int> > out;
    if (n < 1 || n > 31) return out;
    out.reserve(telusuri(n, 0));          // pesan tempat tepat satu kali
    telusuri(n, &out);
    return out;
}