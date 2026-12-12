#include <bitset>
#include <string>
#include <utility>
#include <vector>

#include "nqueens.h"

constexpr int MAX_N = 12;

struct RowSearch {
  int n = 0;
  bool flipped = false;     
  bool mirror = false;      
  unsigned allowed[MAX_N];  
  unsigned chosen[MAX_N];   
  std::vector<std::vector<int>> found;

  static int column(unsigned bit) { return static_cast<int>(std::bitset<32>(bit - 1).count()); }

  void add(const int* cols) { found.emplace_back(cols, cols + n); }

  void emit() {
    int cols[MAX_N];
    for (int r = 0; r < n; ++r) cols[flipped ? n - 1 - r : r] = column(chosen[r]);
    add(cols);
    if (mirror && !(n % 2 && chosen[0] == 1u << (n / 2))) {
      for (int r = 0; r < n; ++r) cols[r] = n - 1 - cols[r];
      add(cols);
    }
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
        if (!next) continue;
        if constexpr (LEFT >= 4) {
          if (!(allowed[r + 2] & ~(u | (d << 1) | (a >> 1)))) continue;
          if (!(allowed[r + 3] & ~(u | (d << 2) | (a >> 2)))) continue;
        }
        place<LEFT - 1>(r + 1, next, u, d, a);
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

  std::vector<std::vector<int>> solve(const std::vector<std::string>& grid) {
    n = static_cast<int>(grid.size());
    int top = 0, bottom = 0;
    mirror = true;
    for (int r = 0; r < n; ++r) {
      allowed[r] = 0;
      for (int c = 0; c < n; ++c) {
        if (grid[r][c] != 'H') {
          allowed[r] |= 1u << c;
        } else {
          top += (n - 1 - r) * (n - 1 - r);
          bottom += r * r;
        }
        if ((grid[r][c] == 'H') != (grid[r][n - 1 - c] == 'H')) mirror = false;
      }
      if (!allowed[r]) return {};
    }
    if (bottom > top) {
      flipped = true;
      for (int r = 0; r < n / 2; ++r) std::swap(allowed[r], allowed[n - 1 - r]);
    }
    if (mirror) allowed[0] &= (1u << ((n + 1) / 2)) - 1;
    if (!allowed[0]) return {};
    start<MAX_N>();
    return std::move(found);
  }
};

std::vector<std::vector<int>> solveHoles(int, const std::vector<std::string>& grid) {
  RowSearch s;
  return s.solve(grid);
}