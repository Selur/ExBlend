// SPDX-License-Identifier: GPL-2.0-or-later
// NEON kernels (AArch64).
#include <arm_neon.h>

#include "core/kernels.hpp"

namespace exblend {
namespace {

struct V {
  using R = uint16x8_t;
  static constexpr int N16 = 8;
  static int16x8_t s16(R a) { return vreinterpretq_s16_u16(a); }
  static int32x4_t s32(R a) { return vreinterpretq_s32_u16(a); }
  static uint32x4_t u32(R a) { return vreinterpretq_u32_u16(a); }
  static uint8x16_t u8(R a) { return vreinterpretq_u8_u16(a); }
  static R from(uint32x4_t a) { return vreinterpretq_u16_u32(a); }
  static R from(uint8x16_t a) { return vreinterpretq_u16_u8(a); }
  static R zero() { return vdupq_n_u16(0); }
  static R set16(int v) { return vdupq_n_u16(static_cast<uint16_t>(v)); }
  static R set32(int v) { return from(vdupq_n_u32(static_cast<uint32_t>(v))); }
  static R load(const uint8_t* p) { return from(vld1q_u8(p)); }
  static R load(const uint16_t* p) { return vld1q_u16(p); }
  static R load8as16(const uint8_t* p) { return vmovl_u8(vld1_u8(p)); }
  static void store(uint8_t* p, R v) { vst1q_u8(p, u8(v)); }
  static void store(uint16_t* p, R v) { vst1q_u16(p, v); }
  static R or_(R a, R b) { return vorrq_u16(a, b); }
  static R add16(R a, R b) { return vaddq_u16(a, b); }
  static R sub16(R a, R b) { return vsubq_u16(a, b); }
  static R gt16(R a, R b) { return vcgtq_s16(s16(a), s16(b)); }
  static R half16(R a) { return vshrq_n_u16(a, 1); }
  static R add32(R a, R b) { return from(vaddq_u32(u32(a), u32(b))); }
  static R sub32(R a, R b) { return from(vsubq_u32(u32(a), u32(b))); }
  static R gt32(R a, R b) { return from(vcgtq_s32(s32(a), s32(b))); }
  static R half32(R a) { return from(vshrq_n_u32(u32(a), 1)); }
  static R adds8(R a, R b) { return from(vqaddq_u8(u8(a), u8(b))); }
  static R subs8(R a, R b) { return from(vqsubq_u8(u8(a), u8(b))); }
  static R avg8(R a, R b) { return from(vrhaddq_u8(u8(a), u8(b))); }
  static R adds16(R a, R b) { return vqaddq_u16(a, b); }
  static R subs16(R a, R b) { return vqsubq_u16(a, b); }
  static R avg16(R a, R b) { return vrhaddq_u16(a, b); }
  static R minu16(R a, R b) { return vminq_u16(a, b); }
  static R maxu16(R a, R b) { return vmaxq_u16(a, b); }
  static R abs16(R a) { return vreinterpretq_u16_s16(vabsq_s16(s16(a))); }
  static R abs32(R a) { return vreinterpretq_u16_s32(vabsq_s32(s32(a))); }
  static R select(R mask, R a, R b) { return vbslq_u16(mask, a, b); }
  static R widenLow(R a) { return from(vmovl_u16(vget_low_u16(a))); }
  static R widenHigh(R a) { return from(vmovl_high_u16(a)); }
  static R accumulate16(R sum, R v) { return from(vpadalq_u16(u32(sum), v)); }
  static uint64_t sum32(R v) { return vaddlvq_u32(u32(v)); }
};

}  // namespace
}  // namespace exblend

#include "core/kernels_impl.hpp"

namespace exblend {
constexpr KernelSet kKernelsNeon = EXBLEND_KERNEL_TABLE;
}  // namespace exblend
