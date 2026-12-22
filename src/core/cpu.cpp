// SPDX-License-Identifier: GPL-2.0-or-later
// Runtime instruction set selection.
#include "core/kernels.hpp"

#if defined(EXBLEND_X86)
#if defined(_MSC_VER)
#include <intrin.h>
#else
#include <cpuid.h>
#endif

namespace {

void cpuid(int leaf, int sub, unsigned r[4]) {
#if defined(_MSC_VER)
  int t[4];
  __cpuidex(t, leaf, sub);
  for (int i = 0; i < 4; i++)
    r[i] = static_cast<unsigned>(t[i]);
#else
  __cpuid_count(leaf, sub, r[0], r[1], r[2], r[3]);
#endif
}

unsigned long long xgetbv0() {
#if defined(_MSC_VER)
  return _xgetbv(0);
#else
  unsigned lo, hi;
  __asm__ volatile("xgetbv" : "=a"(lo), "=d"(hi) : "c"(0));
  return (static_cast<unsigned long long>(hi) << 32) | lo;
#endif
}

struct Features {
  bool sse2 = false, avx2 = false;
};

Features detect() {
  Features f;
  unsigned r[4];
  cpuid(0, 0, r);
  const unsigned maxLeaf = r[0];
  cpuid(1, 0, r);
  f.sse2 = (r[3] >> 26) & 1;
  const bool osxsave = (r[2] >> 27) & 1, avx = (r[2] >> 28) & 1;
  // OS saves XMM and YMM state
  const bool ymm = f.sse2 && osxsave && avx && (xgetbv0() & 0x6) == 0x6;
  if (ymm && maxLeaf >= 7) {
    cpuid(7, 0, r);
    f.avx2 = (r[1] >> 5) & 1;
  }
  return f;
}

}  // namespace
#endif

namespace exblend {

const KernelSet* selectKernels(int opt) {
  if (opt == 0) return &kKernelsC;
#if defined(EXBLEND_X86)
  static const Features f = detect();
  if (opt == -1) return f.avx2 ? &kKernelsAvx2 : f.sse2 ? &kKernelsSse2 : &kKernelsC;
  if (opt == 1 && f.sse2) return &kKernelsSse2;
  if (opt == 2 && f.avx2) return &kKernelsAvx2;
#elif defined(EXBLEND_NEON)
  if (opt == -1 || opt == 3) return &kKernelsNeon;
#else
  if (opt == -1) return &kKernelsC;
#endif
  return nullptr;
}

}  // namespace exblend
