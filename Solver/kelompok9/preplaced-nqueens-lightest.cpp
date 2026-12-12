
#include "nqueens.h"
#include <vector>
#include <utility>

static void expandNormal(int n, int first, bool mirror, std::vector<std::vector<int> >& out) {
    const unsigned int all = (1u << n) - 1u;
    const int rows = n - 1;  
    unsigned int C[32], L[32], R[32], A[32];
    int col[32];
    const unsigned int b = 1u << first;
    col[0] = first;
    C[0] = b;
    L[0] = (b << 1) & all;
    R[0] = b >> 1;
    A[0] = all & ~(C[0] | L[0] | R[0]);
    int k = 0;  
    while (k >= 0) {
        unsigned int a = A[k];
        if (a == 0) {
            --k;
            continue;
        }
        unsigned int bit = a & (0u - a);
        A[k] = a ^ bit;
        col[k + 1] = __builtin_ctz(bit);
        if (k == rows - 1) {
            if (mirror) {
                std::vector<int> m(n);
                for (int r = 0; r < n; ++r) m[r] = n - 1 - col[r];
                out.push_back(std::move(m));
            }
            out.push_back(std::vector<int>(col, col + n));
            continue;
        }
        C[k + 1] = C[k] | bit;
        L[k + 1] = ((L[k] | bit) << 1) & all;
        R[k + 1] = (R[k] | bit) >> 1;
        A[k + 1] = all & ~(C[k + 1] | L[k + 1] | R[k + 1]);
        ++k;
    }
}

static void allSolutions(int n, std::vector<std::vector<int> >& out) {
    if (n == 1) {
        out.push_back(std::vector<int>(1, 0));
        return;
    }
    const int half = n / 2;
    for (int i = 0; i < half; ++i) expandNormal(n, i, true, out);
    if (n & 1) expandNormal(n, half, false, out);
}

struct Board {
    int n;
    unsigned long long all;
    int col[32];
    std::vector<std::vector<int> >* out;
};

static void search(Board& s, unsigned long long cols, unsigned long long d1, unsigned long long d2,
                   unsigned int rem) {
    if (rem == 0) {
        s.out->push_back(std::vector<int>(s.col, s.col + s.n));
        return;
    }
    const int r = __builtin_ctz(rem);
    const int sh2 = s.n - 1 - r;
    const unsigned int next = rem & (rem - 1);
    for (unsigned long long a = s.all & ~(cols | (d1 >> r) | (d2 >> sh2)); a != 0; a &= a - 1) {
        const unsigned long long bit = a & (0ULL - a);
        s.col[r] = __builtin_ctzll(bit);
        search(s, cols | bit, d1 | (bit << r), d2 | (bit << sh2), next);
    }
}

std::vector<std::vector<int> > solvePreplaced(int n, const std::vector<std::pair<int, int> >& preplaced) {
    std::vector<std::vector<int> > out;
    if (n < 1 || n > 31) return out;
    if (preplaced.empty()) {
        allSolutions(n, out);
        return out;
    }
    Board s;
    s.n = n;
    s.all = (1ULL << n) - 1ULL;
    s.out = &out;
    unsigned long long cols = 0, d1 = 0, d2 = 0;
    unsigned int rem = (unsigned int)((1ULL << n) - 1ULL);
    for (size_t i = 0; i < preplaced.size(); ++i) {
        const int r = preplaced[i].first, c = preplaced[i].second;
        if (r < 0 || r >= n || c < 0 || c >= n) return out;       
        if (((rem >> r) & 1u) == 0) return out;                   
        if ((cols >> c) & 1ULL) return out;                      
        if ((d1 >> (r + c)) & 1ULL) return out;                  
        if ((d2 >> (c - r + n - 1)) & 1ULL) return out;          
        cols |= 1ULL << c;
        d1 |= 1ULL << (r + c);
        d2 |= 1ULL << (c - r + n - 1);
        rem &= ~(1u << r);
        s.col[r] = c;
    }
    search(s, cols, d1, d2, rem);
    return out;
}