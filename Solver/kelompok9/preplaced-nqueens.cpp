// Preplaced N-Queens: backtracking + MRV (Minimum Remaining Values) + forward checking.
// Pendekatan CSP: tiap baris bebas punya "kandidat" (bitmask kolom yang masih aman).
//  - MRV             : pilih baris bebas dengan kandidat PALING SEDIKIT (fail-first).
//  - Forward checking: setelah menaruh ratu, kandidat semua baris bebas diperbarui;
//                      jika ada baris yang kandidatnya kosong, cabang langsung dibuang.
#include "nqueens.h"
#include <vector>
#include <utility>

struct Pencari {
    int n;
    bool cermin;                                // true: tiap solusi juga disimpan versi cerminnya
    int kolomDiBaris[32];                       // kolomDiBaris[r] = kolom ratu pada baris r
    std::vector<std::vector<int> >* hasil;
};

// kandidat[r]: bit c = 1 jika kolom c masih aman pada baris r (hanya dibaca untuk baris di barisSisa).
// barisSisa  : bit r = 1 jika baris r belum terisi.
static void cari(Pencari& p, const unsigned int* kandidat, unsigned int barisSisa) {
    if (barisSisa == 0) {                       // semua baris terisi -> satu solusi lengkap
        p.hasil->push_back(std::vector<int>(p.kolomDiBaris, p.kolomDiBaris + p.n));
        if (p.cermin) {
            std::vector<int> cerminan(p.n);
            for (int r = 0; r < p.n; ++r) cerminan[r] = p.n - 1 - p.kolomDiBaris[r];
            p.hasil->push_back(std::move(cerminan));
        }
        return;
    }

    // MRV: baris sisa dengan kandidat paling sedikit.
    int barisPilih = 0, terkecil = 99;
    for (unsigned int m = barisSisa; m != 0; m &= m - 1) {
        const int r = __builtin_ctz(m);
        const int jumlah = __builtin_popcount(kandidat[r]);
        if (jumlah < terkecil) {
            terkecil = jumlah;
            barisPilih = r;
            if (jumlah <= 1) break;             // tidak mungkin lebih kecil lagi
        }
    }
    const unsigned int barisBerikut = barisSisa & ~(1u << barisPilih);

    for (unsigned int a = kandidat[barisPilih]; a != 0; a &= a - 1) {
        const unsigned int bit = a & (0u - a);
        p.kolomDiBaris[barisPilih] = __builtin_ctz(bit);

        // Forward checking: perbarui kandidat tiap baris sisa.
        unsigned int baru[32];
        bool layak = true;
        for (unsigned int m = barisBerikut; m != 0; m &= m - 1) {
            const int r2 = __builtin_ctz(m);
            const int jarak = r2 > barisPilih ? r2 - barisPilih : barisPilih - r2;
            const unsigned int dilarang = bit | (bit << jarak) | (bit >> jarak);  // kolom + 2 diagonal
            const unsigned int sisa = kandidat[r2] & ~dilarang;
            if (sisa == 0) { layak = false; break; }   // ada baris buntu -> potong cabang
            baru[r2] = sisa;
        }
        if (layak) cari(p, baru, barisBerikut);
    }
}

// Letakkan satu ratu (baris, kolom) lalu perbarui kandidat. Mengembalikan false jika ada baris buntu
// atau ratu bentrok dengan ratu sebelumnya.
static bool letakkan(unsigned int* kandidat, unsigned int& barisSisa, int baris, int kolom) {
    if (((barisSisa >> baris) & 1u) == 0) return false;          // baris sudah dipakai
    if (((kandidat[baris] >> kolom) & 1u) == 0) return false;    // kolom/diagonal sudah diserang
    const unsigned int bit = 1u << kolom;
    barisSisa &= ~(1u << baris);
    for (unsigned int m = barisSisa; m != 0; m &= m - 1) {
        const int r2 = __builtin_ctz(m);
        const int jarak = r2 > baris ? r2 - baris : baris - r2;
        kandidat[r2] &= ~(bit | (bit << jarak) | (bit >> jarak));
        if (kandidat[r2] == 0) return false;
    }
    return true;
}

std::vector<std::vector<int> > solvePreplaced(int n, const std::vector<std::pair<int, int> >& preplaced) {
    std::vector<std::vector<int> > hasil;
    if (n < 1 || n > 31) return hasil;
    if (n == 1) {
        if (preplaced.empty() || (preplaced.size() == 1 && preplaced[0].first == 0 && preplaced[0].second == 0))
            hasil.push_back(std::vector<int>(1, 0));
        return hasil;
    }

    Pencari p;
    p.n = n;
    p.cermin = false;
    p.hasil = &hasil;
    const unsigned int semuaKolom = (1u << n) - 1u;

    unsigned int kandidat[32];
    for (int r = 0; r < n; ++r) kandidat[r] = semuaKolom;
    unsigned int barisSisa = semuaKolom;

    // Kunci semua ratu preplaced; jika bentrok / ada baris buntu -> tidak ada solusi.
    for (size_t i = 0; i < preplaced.size(); ++i) {
        const int r = preplaced[i].first, c = preplaced[i].second;
        if (r < 0 || r >= n || c < 0 || c >= n) return hasil;
        if (!letakkan(kandidat, barisSisa, r, c)) return hasil;
        p.kolomDiBaris[r] = c;
    }

    if (!preplaced.empty()) {
        cari(p, kandidat, barisSisa);
        return hasil;
    }

    // P = 0: simetri cermin. Ratu baris 0 hanya di separuh kiri, solusi dicerminkan.
    const int separuh = n / 2;
    for (int c = 0; c <= separuh && c < n; ++c) {
        if (c == separuh && (n % 2 == 0)) break;                 // n genap: tidak ada kolom tengah
        unsigned int kand2[32], sisa2 = semuaKolom;
        for (int r = 0; r < n; ++r) kand2[r] = semuaKolom;
        if (!letakkan(kand2, sisa2, 0, c)) continue;
        p.kolomDiBaris[0] = c;
        p.cermin = (c < separuh);                                // kolom tengah (n ganjil) tidak dicerminkan
        cari(p, kand2, sisa2);
    }
    return hasil;
}