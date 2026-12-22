// SPDX-License-Identifier: GPL-2.0-or-later
// Scalar columns: the C++ path and the last columns of the SIMD kernels.
// Internal linkage and no library calls, so no copy built for AVX2 can reach another path.
#pragma once

#include "core/kernels.hpp"

namespace exblend {
namespace {

inline int clampInt(int v, int lo, int hi) { return v < lo ? lo : v > hi ? hi : v; }
inline int absInt(int v) { return v < 0 ? -v : v; }

template <typename P>
void pairColumns(const P* const a[4], const P* const b[4], int begin, int width, const PairLimits& l, PairSums& s,
                 const PairValues* values) {
  for (int x = begin; x < width; ++x) {
    int q[4];
    for (int i = 0; i < 4; ++i) q[i] = clampInt(a[i][x], l.cmin, l.cmax) + clampInt(b[i][x], l.cmin, l.cmax);
    const int fd = absInt(q[1] - q[2]);
    const int ld = absInt(q[0] - q[3]);
    const int upa = q[1] * 2 - q[0];
    const int upb = q[2] * 2 - q[3];
    int md = absInt(upa - upb) / 2;
    if (md > l.lim || upa < l.ymin || upa > l.ymax || upb < l.ymin || upb > l.ymax) md = l.bad;
    s.md += static_cast<uint64_t>(md);
    s.fd += static_cast<uint64_t>(fd);
    s.ld += static_cast<uint64_t>(ld);
    if (values) {
      values->md[x] = static_cast<uint16_t>(md);
      values->fd[x] = static_cast<uint16_t>(fd);
      values->ld[x] = static_cast<uint16_t>(ld);
    }
  }
}

template <typename P>
void componentColumns(P* d, const P* const s[4], int begin, int width, int maxv) {
  for (int x = begin; x < width; ++x) d[x] = static_cast<P>(clampInt(s[1][x] * 2 - s[0][x], 0, maxv));
}

template <typename P>
void unblendColumns(P* d, const P* const s[4], int begin, int width, int maxv) {
  for (int x = begin; x < width; ++x) {
    const int ab = clampInt(s[1][x] * 2 - s[0][x], 0, maxv);
    const int cd = clampInt(s[2][x] * 2 - s[3][x], 0, maxv);
    d[x] = static_cast<P>((ab + cd + 1) / 2);
  }
}

}  // namespace
}  // namespace exblend
