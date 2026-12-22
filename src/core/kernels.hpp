// SPDX-License-Identifier: GPL-2.0-or-later
// Row kernels of the pair detector and of unblending, one set per instruction set.
#pragma once

#include <cstdint>

namespace exblend {

// Detection constants at the bit depth of the clip.
struct PairLimits {
  int cmin, cmax;  // clamp of a sample
  int lim, bad;    // merge delta above lim counts as bad
  int ymin, ymax;  // valid range of an unblended vertical pixel pair
  int bits;
};

// Sums of merge delta, frame delta and lock delta.
struct PairSums {
  uint64_t md = 0, fd = 0, ld = 0;
};

// Values of the single pixels of a row (8 bit only), for the v1.04 float accumulation.
struct PairValues {
  uint16_t *md, *fd, *ld;
};

struct KernelSet {
  // Adds one row pair (a, b) of the four frames to the sums; values may be nullptr.
  void (*pair8)(const uint8_t* const a[4], const uint8_t* const b[4], int width, const PairLimits& l, PairSums& s,
                const PairValues* values);
  void (*pair16)(const uint16_t* const a[4], const uint16_t* const b[4], int width, const PairLimits& l, PairSums& s,
                 const PairValues* values);
  // d = clamp(2 * s[1] - s[0])
  void (*component8)(uint8_t* d, const uint8_t* const s[4], int width, int maxv);
  void (*component16)(uint16_t* d, const uint16_t* const s[4], int width, int maxv);
  // d = (clamp(2 * s[1] - s[0]) + clamp(2 * s[2] - s[3]) + 1) / 2
  void (*unblend8)(uint8_t* d, const uint8_t* const s[4], int width, int maxv);
  void (*unblend16)(uint16_t* d, const uint16_t* const s[4], int width, int maxv);
};

constexpr const char* kOptError = "opt must be -1 (auto), 0 (C++), 1 (SSE2), 2 (AVX2) or 3 (NEON) and available on this CPU";

// opt: -1 = fastest available, 0 = C++, 1 = SSE2, 2 = AVX2, 3 = NEON. nullptr if this CPU or build lacks it.
const KernelSet* selectKernels(int opt);

extern const KernelSet kKernelsC;
#if defined(EXBLEND_X86)
extern const KernelSet kKernelsSse2;
extern const KernelSet kKernelsAvx2;
#elif defined(EXBLEND_NEON)
extern const KernelSet kKernelsNeon;
#endif

}  // namespace exblend
