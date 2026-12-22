// SPDX-License-Identifier: GPL-2.0-or-later
// Plain C++ kernels.
#include "core/kernels_scalar.hpp"

namespace exblend {
namespace {

template <typename P>
void pairRow(const P* const a[4], const P* const b[4], int width, const PairLimits& l, PairSums& s,
             const PairValues* values) {
  pairColumns(a, b, 0, width, l, s, values);
}

template <typename P>
void componentRow(P* d, const P* const s[4], int width, int maxv) {
  componentColumns(d, s, 0, width, maxv);
}

template <typename P>
void unblendRow(P* d, const P* const s[4], int width, int maxv) {
  unblendColumns(d, s, 0, width, maxv);
}

}  // namespace

constexpr KernelSet kKernelsC = {pairRow<uint8_t>,      pairRow<uint16_t>,   componentRow<uint8_t>,
                                 componentRow<uint16_t>, unblendRow<uint8_t>, unblendRow<uint16_t>};

}  // namespace exblend
