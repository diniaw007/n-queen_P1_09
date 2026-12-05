#include "nqueens.h"
#include <vector>

// Mengisi papan baris demi baris (backtracking).
// kolom, diagKiri, diagKanan: bit 1 berarti kolom itu terancam di baris ini.
static void cari(int n, int baris, unsigned kolom, unsigned diagKiri, unsigned diagKanan,
                 std::vector<int>& posisi, std::vector<std::vector<int> >& hasil) {
    if (baris == n) {                       // semua baris terisi: simpan solusi
        hasil.push_back(posisi);
        return;
    }
    unsigned semua = (1u << n) - 1;         // n buah bit 1
    unsigned aman = semua & ~(kolom | diagKiri | diagKanan);

    // Ratu pertama cukup dicari di separuh kiri (dan tengah jika n ganjil)
    if (baris == 0) aman &= (1u << ((n + 1) / 2)) - 1;

    while (aman != 0) {                     // selama masih ada kolom aman
        unsigned bit = aman & (0u - aman);  // ambil satu kolom aman
        aman -= bit;                        // tandai sudah dicoba
        posisi[baris] = __builtin_ctz(bit); // ubah bit menjadi nomor kolom
        cari(n, baris + 1,
             kolom | bit,
             (diagKiri | bit) << 1,
             (diagKanan | bit) >> 1,
             posisi, hasil);
    }
}

std::vector<std::vector<int> > solveNQueens(int n) {
    std::vector<std::vector<int> > hasil;
    if (n < 1 || n > 31) return hasil;      // di luar jangkauan bitmask

    std::vector<int> posisi(n);             // posisi[r] = kolom ratu di baris r
    cari(n, 0, 0, 0, 0, posisi, hasil);

    // Lengkapi separuh kanan dengan cermin
    int jumlah = hasil.size();
    hasil.reserve(2 * jumlah);              // pesan tempat sekaligus
    for (int i = 0; i < jumlah; ++i) {
        // solusi dengan ratu pertama di tengah sudah lengkap, jangan dicerminkan
        if (n % 2 == 1 && hasil[i][0] == n / 2) continue;

        std::vector<int> cermin(n);
        for (int r = 0; r < n; ++r) cermin[r] = n - 1 - hasil[i][r];
        hasil.push_back(cermin);
    }
    return hasil;
}