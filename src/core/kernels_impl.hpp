// SPDX-License-Identifier: GPL-2.0-or-later
// SIMD row kernels over the vector operations V, which each kernels_*.cpp defines (namespace exblend, unnamed).
// All vectors have the type V::R; the suffix of an operation names its lanes.
#pragma once

#include "core/kernels_scalar.hpp"

namespace exblend {
namespace {

inline V::R loadWide(const uint8_t* p) { return V::load8as16(p); }
inline V::R loadWide(const uint16_t* p) { return V::load(p); }

// Sums of a row pair in 16-bit lanes: every intermediate value fits up to 12 bit.
template <typename P>
int pairNarrow(const P* const a[4], const P* const b[4], int width, const PairLimits& l, PairSums& s,
               const PairValues* values) {
  using R = V::R;
  const R cmin = V::set16(l.cmin), cmax = V::set16(l.cmax), lim = V::set16(l.lim), bad = V::set16(l.bad);
  const R ymin = V::set16(l.ymin), ymax = V::set16(l.ymax);
  R smd = V::zero(), sfd = V::zero(), sld = V::zero();
  int x = 0;
  for (; x + V::N16 <= width; x += V::N16) {
    R q[4];
    for (int i = 0; i < 4; ++i)
      q[i] = V::add16(V::maxu16(V::minu16(loadWide(a[i] + x), cmax), cmin),
                      V::maxu16(V::minu16(loadWide(b[i] + x), cmax), cmin));
    const R fd = V::abs16(V::sub16(q[1], q[2]));
    const R ld = V::abs16(V::sub16(q[0], q[3]));
    const R upa = V::sub16(V::add16(q[1], q[1]), q[0]);
    const R upb = V::sub16(V::add16(q[2], q[2]), q[3]);
    R md = V::half16(V::abs16(V::sub16(upa, upb)));
    const R rangeA = V::or_(V::gt16(ymin, upa), V::gt16(upa, ymax));
    const R rangeB = V::or_(V::gt16(ymin, upb), V::gt16(upb, ymax));
    md = V::select(V::or_(V::gt16(md, lim), V::or_(rangeA, rangeB)), bad, md);
    smd = V::accumulate16(smd, md);
    sfd = V::accumulate16(sfd, fd);
    sld = V::accumulate16(sld, ld);
    if (values) {
      V::store(values->md + x, md);
      V::store(values->fd + x, fd);
      V::store(values->ld + x, ld);
    }
  }
  s.md += V::sum32(smd);
  s.fd += V::sum32(sfd);
  s.ld += V::sum32(sld);
  return x;
}

// The same in 32-bit lanes for 13..16 bit.
inline int pairWide(const uint16_t* const a[4], const uint16_t* const b[4], int width, const PairLimits& l,
                    PairSums& s) {
  using R = V::R;
  const R cmin = V::set16(l.cmin), cmax = V::set16(l.cmax), lim = V::set32(l.lim), bad = V::set32(l.bad);
  const R ymin = V::set32(l.ymin), ymax = V::set32(l.ymax);
  R smd = V::zero(), sfd = V::zero(), sld = V::zero();
  auto add = [&](const R q[4]) {
    const R upa = V::sub32(V::add32(q[1], q[1]), q[0]);
    const R upb = V::sub32(V::add32(q[2], q[2]), q[3]);
    const R md = V::half32(V::abs32(V::sub32(upa, upb)));
    const R rangeA = V::or_(V::gt32(ymin, upa), V::gt32(upa, ymax));
    const R rangeB = V::or_(V::gt32(ymin, upb), V::gt32(upb, ymax));
    smd = V::add32(smd, V::select(V::or_(V::gt32(md, lim), V::or_(rangeA, rangeB)), bad, md));
    sfd = V::add32(sfd, V::abs32(V::sub32(q[1], q[2])));
    sld = V::add32(sld, V::abs32(V::sub32(q[0], q[3])));
  };
  int x = 0;
  for (; x + V::N16 <= width; x += V::N16) {
    R lo[4], hi[4];
    for (int i = 0; i < 4; ++i) {
      const R va = V::maxu16(V::minu16(V::load(a[i] + x), cmax), cmin);
      const R vb = V::maxu16(V::minu16(V::load(b[i] + x), cmax), cmin);
      lo[i] = V::add32(V::widenLow(va), V::widenLow(vb));
      hi[i] = V::add32(V::widenHigh(va), V::widenHigh(vb));
    }
    add(lo);
    add(hi);
  }
  s.md += V::sum32(smd);
  s.fd += V::sum32(sfd);
  s.ld += V::sum32(sld);
  return x;
}

void pairRow8(const uint8_t* const a[4], const uint8_t* const b[4], int width, const PairLimits& l, PairSums& s,
              const PairValues* values) {
  pairColumns(a, b, pairNarrow(a, b, width, l, s, values), width, l, s, values);
}

void pairRow16(const uint16_t* const a[4], const uint16_t* const b[4], int width, const PairLimits& l, PairSums& s,
               const PairValues*) {
  const int done = l.bits <= 12 ? pairNarrow(a, b, width, l, s, nullptr) : pairWide(a, b, width, l, s);
  pairColumns(a, b, done, width, l, s, nullptr);
}

// clamp(2 * b - a): one of the two differences is zero, the saturation is the clamp at 0 and above maxv.
inline V::R component8(V::R a, V::R b) { return V::subs8(V::adds8(b, V::subs8(b, a)), V::subs8(a, b)); }
inline V::R component16(V::R a, V::R b, V::R maxv) {
  return V::minu16(V::subs16(V::adds16(b, V::subs16(b, a)), V::subs16(a, b)), maxv);
}

void componentRow8(uint8_t* d, const uint8_t* const s[4], int width, int maxv) {
  int x = 0;
  for (; x + 2 * V::N16 <= width; x += 2 * V::N16) V::store(d + x, component8(V::load(s[0] + x), V::load(s[1] + x)));
  componentColumns(d, s, x, width, maxv);
}

void componentRow16(uint16_t* d, const uint16_t* const s[4], int width, int maxv) {
  const V::R vmax = V::set16(maxv);
  int x = 0;
  for (; x + V::N16 <= width; x += V::N16)
    V::store(d + x, component16(V::load(s[0] + x), V::load(s[1] + x), vmax));
  componentColumns(d, s, x, width, maxv);
}

void unblendRow8(uint8_t* d, const uint8_t* const s[4], int width, int maxv) {
  int x = 0;
  for (; x + 2 * V::N16 <= width; x += 2 * V::N16)
    V::store(d + x, V::avg8(component8(V::load(s[0] + x), V::load(s[1] + x)),
                            component8(V::load(s[3] + x), V::load(s[2] + x))));
  unblendColumns(d, s, x, width, maxv);
}

void unblendRow16(uint16_t* d, const uint16_t* const s[4], int width, int maxv) {
  const V::R vmax = V::set16(maxv);
  int x = 0;
  for (; x + V::N16 <= width; x += V::N16)
    V::store(d + x, V::avg16(component16(V::load(s[0] + x), V::load(s[1] + x), vmax),
                             component16(V::load(s[3] + x), V::load(s[2] + x), vmax)));
  unblendColumns(d, s, x, width, maxv);
}

}  // namespace
}  // namespace exblend

#define EXBLEND_KERNEL_TABLE \
  { pairRow8, pairRow16, componentRow8, componentRow16, unblendRow8, unblendRow16 }
