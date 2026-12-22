// SPDX-License-Identifier: GPL-2.0-or-later
// AVX2 kernels.
#include <immintrin.h>

#include "core/kernels.hpp"

namespace exblend {
namespace {

struct V {
  using R = __m256i;
  static constexpr int N16 = 16;
  static R zero() { return _mm256_setzero_si256(); }
  static R set16(int v) { return _mm256_set1_epi16(static_cast<short>(v)); }
  static R set32(int v) { return _mm256_set1_epi32(v); }
  static R load(const void* p) { return _mm256_loadu_si256(static_cast<const R*>(p)); }
  static R load8as16(const uint8_t* p) {
    return _mm256_cvtepu8_epi16(_mm_loadu_si128(reinterpret_cast<const __m128i*>(p)));
  }
  static void store(void* p, R v) { _mm256_storeu_si256(static_cast<R*>(p), v); }
  static R or_(R a, R b) { return _mm256_or_si256(a, b); }
  static R add16(R a, R b) { return _mm256_add_epi16(a, b); }
  static R sub16(R a, R b) { return _mm256_sub_epi16(a, b); }
  static R gt16(R a, R b) { return _mm256_cmpgt_epi16(a, b); }
  static R half16(R a) { return _mm256_srli_epi16(a, 1); }
  static R add32(R a, R b) { return _mm256_add_epi32(a, b); }
  static R sub32(R a, R b) { return _mm256_sub_epi32(a, b); }
  static R gt32(R a, R b) { return _mm256_cmpgt_epi32(a, b); }
  static R half32(R a) { return _mm256_srli_epi32(a, 1); }
  static R adds8(R a, R b) { return _mm256_adds_epu8(a, b); }
  static R subs8(R a, R b) { return _mm256_subs_epu8(a, b); }
  static R avg8(R a, R b) { return _mm256_avg_epu8(a, b); }
  static R adds16(R a, R b) { return _mm256_adds_epu16(a, b); }
  static R subs16(R a, R b) { return _mm256_subs_epu16(a, b); }
  static R avg16(R a, R b) { return _mm256_avg_epu16(a, b); }
  static R minu16(R a, R b) { return _mm256_min_epu16(a, b); }
  static R maxu16(R a, R b) { return _mm256_max_epu16(a, b); }
  static R abs16(R a) { return _mm256_abs_epi16(a); }
  static R abs32(R a) { return _mm256_abs_epi32(a); }
  static R select(R mask, R a, R b) { return _mm256_blendv_epi8(b, a, mask); }
  static R widenLow(R a) { return _mm256_unpacklo_epi16(a, zero()); }
  static R widenHigh(R a) { return _mm256_unpackhi_epi16(a, zero()); }
  // Adds 16-bit lanes (below 2^15) to 32-bit sums.
  static R accumulate16(R sum, R v) { return add32(sum, _mm256_madd_epi16(v, set16(1))); }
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
constexpr KernelSet kKernelsAvx2 = EXBLEND_KERNEL_TABLE;
}  // namespace exblend
