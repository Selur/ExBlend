// SPDX-License-Identifier: GPL-2.0-or-later
// SSE2 kernels.
#include <emmintrin.h>

#include "core/kernels.hpp"

namespace exblend {
namespace {

struct V {
  using R = __m128i;
  static constexpr int N16 = 8;
  static R zero() { return _mm_setzero_si128(); }
  static R set16(int v) { return _mm_set1_epi16(static_cast<short>(v)); }
  static R set32(int v) { return _mm_set1_epi32(v); }
  static R load(const void* p) { return _mm_loadu_si128(static_cast<const R*>(p)); }
  static R load8as16(const uint8_t* p) {
    return _mm_unpacklo_epi8(_mm_loadl_epi64(reinterpret_cast<const R*>(p)), zero());
  }
  static void store(void* p, R v) { _mm_storeu_si128(static_cast<R*>(p), v); }
  static R or_(R a, R b) { return _mm_or_si128(a, b); }
  static R add16(R a, R b) { return _mm_add_epi16(a, b); }
  static R sub16(R a, R b) { return _mm_sub_epi16(a, b); }
  static R gt16(R a, R b) { return _mm_cmpgt_epi16(a, b); }
  static R half16(R a) { return _mm_srli_epi16(a, 1); }
  static R add32(R a, R b) { return _mm_add_epi32(a, b); }
  static R sub32(R a, R b) { return _mm_sub_epi32(a, b); }
  static R gt32(R a, R b) { return _mm_cmpgt_epi32(a, b); }
  static R half32(R a) { return _mm_srli_epi32(a, 1); }
  static R adds8(R a, R b) { return _mm_adds_epu8(a, b); }
  static R subs8(R a, R b) { return _mm_subs_epu8(a, b); }
  static R avg8(R a, R b) { return _mm_avg_epu8(a, b); }
  static R adds16(R a, R b) { return _mm_adds_epu16(a, b); }
  static R subs16(R a, R b) { return _mm_subs_epu16(a, b); }
  static R avg16(R a, R b) { return _mm_avg_epu16(a, b); }
  static R minu16(R a, R b) { return sub16(a, subs16(a, b)); }
  static R maxu16(R a, R b) { return add16(subs16(a, b), b); }
  static R abs16(R a) { return _mm_max_epi16(a, sub16(zero(), a)); }
  static R abs32(R a) {
    const R sign = _mm_srai_epi32(a, 31);
    return sub32(_mm_xor_si128(a, sign), sign);
  }
  static R select(R mask, R a, R b) { return or_(_mm_and_si128(mask, a), _mm_andnot_si128(mask, b)); }
  static R widenLow(R a) { return _mm_unpacklo_epi16(a, zero()); }
  static R widenHigh(R a) { return _mm_unpackhi_epi16(a, zero()); }
  // Adds 16-bit lanes (below 2^15) to 32-bit sums.
  static R accumulate16(R sum, R v) { return add32(sum, _mm_madd_epi16(v, set16(1))); }
  static uint64_t sum32(R v) {
    uint32_t t[N16 / 2];
    store(t, v);
    uint64_t s = 0;
    for (uint32_t e : t) s += e;
    return s;
  }
};

}  // namespace
}  // namespace exblend

#include "core/kernels_impl.hpp"

namespace exblend {
constexpr KernelSet kKernelsSse2 = EXBLEND_KERNEL_TABLE;
}  // namespace exblend
