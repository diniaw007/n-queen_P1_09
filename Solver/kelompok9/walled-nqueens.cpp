#include <bitset>
#include <cstdint>
#include <string>
#include <utility>
#include <vector>

#include "nqueens.h"

constexpr int MAX_N = 12;
constexpr int MAX_CELLS = MAX_N * MAX_N;
constexpr int MAX_SEGMENTS = 96;  

inline int popcount(std::uint64_t x) { return static_cast<int>(std::bitset<64>(x).count()); }
inline int lowestBit(std::uint64_t x) { return __builtin_ctzll(x); }

inline void put(std::vector<int>& solution, int row, int col) { solution[row] = col; }
inline void put(std::vector<std::pair<int, int>>& solution, int row, int col) { solution[row] = {row, col}; }

template <class Solution>
struct RowSearch {
  int n;
  bool flipped = false;      
  unsigned allowed[MAX_N];   
  unsigned chosen[MAX_N];    
  std::vector<Solution> found;

  void emit() {
    found.emplace_back(n);
    for (int r = 0; r < n; ++r) put(found.back(), flipped ? n - 1 - r : r, lowestBit(chosen[r]));
  }

  template <int LEFT>
  void place(int r, unsigned open, unsigned used, unsigned down, unsigned up) {
    do {
      const unsigned bit = open & (~open + 1);
      open ^= bit;
      chosen[r] = bit;
      if constexpr (LEFT == 1) {
        emit();
      } else {
        const unsigned u = used | bit, d = (down | bit) << 1, a = (up | bit) >> 1;
        const unsigned next = allowed[r + 1] & ~(u | d | a);
        if (next) place<LEFT - 1>(r + 1, next, u, d, a);
      }
    } while (open);
  }

  template <int SIZE>
  void start() {
    if (n == SIZE)
      place<SIZE>(0, allowed[0], 0, 0, 0);
    else if constexpr (SIZE > 1)
      start<SIZE - 1>();
  }

  std::vector<Solution> solve(const std::vector<std::string>& grid) {
    n = static_cast<int>(grid.size());
    int top = 0, bottom = 0; 
    for (int r = 0; r < n; ++r) {
      allowed[r] = 0;
      for (int c = 0; c < n; ++c) {
        if (grid[r][c] != 'H') {
          allowed[r] |= 1u << c;
        } else {
          top += (n - 1 - r) * (n - 1 - r);
          bottom += r * r;
        }
      }
      if (!allowed[r]) return {};
    }

    if (bottom > top) {
      flipped = true;
      for (int r = 0; r < n / 2; ++r) std::swap(allowed[r], allowed[n - 1 - r]);
    }
    start<MAX_N>();
    return std::move(found);
  }
};

std::vector<std::vector<int>> solveHoles(int, const std::vector<std::string>& grid) {
  RowSearch<std::vector<int>> s;
  return s.solve(grid);
}

template <int WORDS>
struct Cells {
  std::uint64_t w[4][WORDS];

  void keepOnly(const Cells& mask) {
    for (int d = 0; d < 4; ++d)
      for (int i = 0; i < WORDS; ++i) w[d][i] &= mask.w[d][i];
  }
};

template <int WORDS>
struct Segment {
  int word;
  std::uint64_t bits;
  Cells<WORDS> others;  
};

template <int WORDS>
struct WalledSearch {
  int n;
  int segmentCount[4] = {};
  Segment<WORDS> segments[4][MAX_SEGMENTS];
  Cells<WORDS> all = {};                       
  std::uint64_t guard[4][WORDS] = {};   
  unsigned char cellAt[4][WORDS * 64];  
  unsigned char bitOf[4][MAX_CELLS];    
  Cells<WORDS> safe[MAX_CELLS];                
  std::pair<int, int> queens[MAX_CELLS];
  int have = 0;
  std::vector<std::vector<std::pair<int, int>>> boards;
  int best = 0;
  bool collect = false;                

  static void removeBit(Cells<WORDS>& set, int d, int bit) { set.w[d][bit / 64] &= ~(std::uint64_t{1} << (bit % 64)); }

  explicit WalledSearch(const std::vector<std::string>& grid) : n(static_cast<int>(grid.size())) {
    const int dr[4] = {0, 1, 1, 1}, dc[4] = {1, 0, 1, -1};
    auto open = [&](int r, int c) { return r >= 0 && r < n && c >= 0 && c < n && grid[r][c] != 'W'; };

    Cells<WORDS> full;
    for (auto& direction : full.w)
      for (auto& word : direction) word = ~std::uint64_t{0};
    for (auto& s : safe) s = full;

    for (int d = 0; d < 4; ++d) {
      int used[WORDS] = {};
      for (int r = 0; r < n; ++r) {
        for (int c = 0; c < n; ++c) {
          if (!open(r, c) || open(r - dr[d], c - dc[d])) continue;  
          int length = 0;
          while (open(r + length * dr[d], c + length * dc[d])) ++length;
          int word = 0;
          while (used[word] + length + 1 > 64) ++word;
          Segment<WORDS>& segment = segments[d][segmentCount[d]++];
          segment.word = word;
          segment.bits = 0;
          for (int i = 0; i < length; ++i) {
            const int bit = word * 64 + used[word] + i;
            const int cell = (r + i * dr[d]) * n + c + i * dc[d];
            segment.bits |= std::uint64_t{1} << (bit % 64);
            cellAt[d][bit] = static_cast<unsigned char>(cell);
            bitOf[d][cell] = static_cast<unsigned char>(bit);
          }
          guard[d][word] |= std::uint64_t{1} << (used[word] + length);
          used[word] += length + 1;
          all.w[d][word] |= segment.bits;
        }
      }
    }

    for (int d = 0; d < 4; ++d) {
      for (int i = 0; i < segmentCount[d]; ++i) {
        Segment<WORDS>& segment = segments[d][i];
        segment.others = full;
        for (std::uint64_t x = segment.bits; x; x &= x - 1) {
          const int cell = cellAt[d][segment.word * 64 + lowestBit(x)];
          for (int e = 0; e < 4; ++e) removeBit(segment.others, e, bitOf[e][cell]);
        }
        for (std::uint64_t x = segment.bits; x; x &= x - 1)
          safe[cellAt[d][segment.word * 64 + lowestBit(x)]].keepOnly(segment.others);
      }
    }
  }

  void finishWithOne(const Cells<WORDS>& free) {
    for (int i = 0; i < WORDS; ++i) {
      for (std::uint64_t x = free.w[0][i]; x; x &= x - 1) {
        const int cell = cellAt[0][i * 64 + lowestBit(x)];
        queens[have] = {cell / n, cell % n};
        boards.emplace_back(queens, queens + have + 1);
      }
    }
  }

  void search(Cells<WORDS> free) {
    while (true) {
      const int need = (collect ? best : best + 1) - have;  

      int live[4], fewest = MAX_CELLS;
      for (int d = 0; d < 4; ++d) {
        int count = 0;
        for (int i = 0; i < WORDS; ++i) count += popcount((free.w[d][i] + all.w[d][i]) & guard[d][i]);
        if (count < need) return;
        live[d] = count;
        if (count < fewest) fewest = count;
      }
      if (fewest == 0) {  
        if (collect)
          boards.emplace_back(queens, queens + have);
        else
          best = have;
        return;
      }
      if (collect && need == 1) {
        finishWithOne(free);
        return;
      }

      const Segment<WORDS>* pick = nullptr;
      int direction = 0, smallest = MAX_CELLS;
      for (int d = 0; d < 4 && smallest > 1; ++d) {
        if (live[d] != fewest) continue;
        for (int i = 0; i < segmentCount[d]; ++i) {
          const Segment<WORDS>& s = segments[d][i];
          const std::uint64_t x = free.w[d][s.word] & s.bits;
          if (!x) continue;
          const int size = popcount(x);
          if (size < smallest) {
            smallest = size, pick = &s, direction = d;
            if (size == 1) break;
          }
        }
      }

      for (std::uint64_t x = free.w[direction][pick->word] & pick->bits; x; x &= x - 1) {
        const int cell = cellAt[direction][pick->word * 64 + lowestBit(x)];
        const int childNeed = (collect ? best : best + 1) - have - 1;
        Cells<WORDS> next;
        bool alive = true;
        for (int d = 0; d < 4 && alive; ++d) {
          int count = 0;
          for (int i = 0; i < WORDS; ++i) {
            next.w[d][i] = free.w[d][i] & safe[cell].w[d][i];
            count += popcount((next.w[d][i] + all.w[d][i]) & guard[d][i]);
          }
          alive = count >= childNeed;
        }
        if (!alive) continue;
        queens[have++] = {cell / n, cell % n};
        search(next);
        --have;
      }
      free.keepOnly(pick->others);
    }
  }
};

int wordsNeeded(const std::vector<std::string>& grid) {
  const int n = static_cast<int>(grid.size());
  const int dr[4] = {0, 1, 1, 1}, dc[4] = {1, 0, 1, -1};
  auto open = [&](int r, int c) { return r >= 0 && r < n && c >= 0 && c < n && grid[r][c] != 'W'; };
  int words = 1;
  for (int d = 0; d < 4; ++d) {
    int used[4] = {};
    for (int r = 0; r < n; ++r) {
      for (int c = 0; c < n; ++c) {
        if (!open(r, c) || open(r - dr[d], c - dc[d])) continue;
        int length = 0;
        while (open(r + length * dr[d], c + length * dc[d])) ++length;
        int word = 0;
        while (used[word] + length + 1 > 64) ++word;
        used[word] += length + 1;
        if (word + 1 > words) words = word + 1;
      }
    }
  }
  return words;
}

template <int WORDS>
std::vector<std::vector<std::pair<int, int>>> runWalled(const std::vector<std::string>& grid) {
  WalledSearch<WORDS> s(grid);
  s.search(s.all); 
  s.collect = true;
  s.search(s.all);  
  return std::move(s.boards);
}


static void expandPairs(int n, int first, bool mirror, std::vector<std::vector<std::pair<int, int> > >& out) {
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
        if (a == 0) { --k; continue; }
        unsigned int bit = a & (0u - a);
        A[k] = a ^ bit;
        col[k + 1] = __builtin_ctz(bit);
        if (k == rows - 1) {
            if (mirror) {
                std::vector<std::pair<int, int> > m(n);
                for (int r = 0; r < n; ++r) m[r] = std::make_pair(r, n - 1 - col[r]);
                out.push_back(std::move(m));
            }
            std::vector<std::pair<int, int> > v(n);
            for (int r = 0; r < n; ++r) v[r] = std::make_pair(r, col[r]);
            out.push_back(std::move(v));
            continue;
        }
        C[k + 1] = C[k] | bit;
        L[k + 1] = ((L[k] | bit) << 1) & all;
        R[k + 1] = (R[k] | bit) >> 1;
        A[k + 1] = all & ~(C[k + 1] | L[k + 1] | R[k + 1]);
        ++k;
    }
}

std::vector<std::vector<std::pair<int, int>>> solveWalled(int n, const std::vector<std::string>& grid) {
  bool walls = false;
  for (const auto& row : grid)
    if (row.find('W') != std::string::npos) walls = true;
  if (!walls && n >= 4) {
    std::vector<std::vector<std::pair<int, int> > > out;
    const int half = n / 2;
    for (int i = 0; i < half; ++i) expandPairs(n, i, true, out);
    if (n & 1) expandPairs(n, half, false, out);
    return out;
  }
  if (!walls) {
    RowSearch<std::vector<std::pair<int, int>>> rows;
    auto boards = rows.solve(grid);
    if (!boards.empty()) return boards;
  }
  const int words = wordsNeeded(grid);
  if (words <= 2) return runWalled<2>(grid);
  if (words == 3) return runWalled<3>(grid);
  return runWalled<4>(grid);
}
