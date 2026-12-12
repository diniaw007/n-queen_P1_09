#include "nqueens.h"
#include <vector>


static void bentuk(int n, const int* p, const int* q, int t, int* hasil) {
    const int* asal = (t & 4) ? q : p;                  
    for (int r = 0; r < n; ++r) {
        int k = asal[(t & 2) ? n - 1 - r : r];          
        hasil[r] = (t & 1) ? n - 1 - k : k;             
    }
}

static bool sama(int n, const int* a, const int* b) {
    for (int r = 0; r < n; ++r)
        if (a[r] != b[r]) return false;
    return true;
}

static void simpan(int n, const int* p, std::vector<std::vector<int> >& hasil) {
    int q[32], x[32];
    for (int r = 0; r < n; ++r) q[p[r]] = r;

    for (int t = 1; t < 8; ++t) {
        const int* asal = (t & 4) ? q : p;
        int k = asal[(t & 2) ? n - 1 : 0];
        if (((t & 1) ? n - 1 - k : k) > p[0]) continue;  
        bentuk(n, p, q, t, x);
        for (int r = 0; r < n; ++r) {
            if (x[r] < p[r]) return;
            if (x[r] > p[r]) break;
        }
    }

    const int semuaBentuk[8] = {0, 1, 4, 5, 2, 3, 6, 7};
    int banyak = 8;
    bentuk(n, p, q, 5, x);                 
    if (sama(n, p, x)) {
        banyak = 2;
    } else {
        bentuk(n, p, q, 3, x);             
        if (sama(n, p, x)) banyak = 4;
    }

    for (int i = 0; i < banyak; ++i) {
        hasil.emplace_back(n);
        bentuk(n, p, q, semuaBentuk[i], hasil.back().data());
    }
}

std::vector<std::vector<int> > solveNQueens(int n) {
    std::vector<std::vector<int> > hasil;
    if (n < 1 || n > 31) return hasil;
    if (n == 1) {
        hasil.emplace_back(1, 0);
        return hasil;
    }

    const unsigned semua = (1u << n) - 1u;
    const unsigned pinggir = 1u | (1u << (n - 1));
    unsigned K[32], L[32], R[32], A[32], boleh[32];
    int p[32];

    for (int c = 0; c < n / 2 + n % 2; ++c) {
        for (int r = 0; r < n; ++r)
            boleh[r] = (r < c || r > n - 1 - c) ? semua & ~pinggir : semua;
        for (int k = 0; k < n; ++k)
            if (k < c || k > n - 1 - c) boleh[n - 1] &= ~(1u << k);

        const unsigned awal = 1u << c;
        p[0] = c;
        K[1] = awal;
        L[1] = awal << 1;
        R[1] = awal >> 1;
        A[1] = boleh[1] & ~(K[1] | L[1] | R[1]);

        int b = 1;
        while (b >= 1) {
            unsigned a = A[b];
            if (a == 0) { --b; continue; }
            unsigned bit = a & (0u - a);
            A[b] = a ^ bit;
            p[b] = __builtin_ctz(bit);
            if (b == n - 1) {
                simpan(n, p, hasil);
                continue;
            }
            K[b + 1] = K[b] | bit;
            L[b + 1] = (L[b] | bit) << 1;
            R[b + 1] = (R[b] | bit) >> 1;
            A[b + 1] = boleh[b + 1] & ~(K[b + 1] | L[b + 1] | R[b + 1]);
            ++b;
        }
    }
    return hasil;
}