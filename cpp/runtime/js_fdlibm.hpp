// The elementary functions of JavaScript's Math (all but pow and sqrt), bit for bit: V8 computes Math.exp, Math.log, Math.sin, ... with the
// fdlibm algorithms (src/base/ieee754.cc, from Sun's fdlibm 5.3 and FreeBSD's msun), whose results differ from the
// C runtime's libm in the last bit for a few per cent of the arguments. The port here follows those algorithms,
// including the order of the operations (built with -ffp-contract=off, so that no fused multiply-add changes them).
//
// Derived from fdlibm:
//   Copyright (C) 1993 by Sun Microsystems, Inc. All rights reserved.
//   Developed at SunPro, a Sun Microsystems, Inc. business. Permission to use, copy, modify, and distribute this
//   software is freely granted, provided that this notice is preserved.
#pragma once

#include <cmath>
#include <cstdint>
#include <cstring>

namespace js::fdlibm {

inline std::uint64_t bits_of(double d) {
  std::uint64_t u;
  std::memcpy(&u, &d, 8);
  return u;
}
inline double from_bits(std::uint64_t u) {
  double d;
  std::memcpy(&d, &u, 8);
  return d;
}
inline std::int32_t high_word(double d) { return static_cast<std::int32_t>(bits_of(d) >> 32); }
inline std::uint32_t low_word(double d) { return static_cast<std::uint32_t>(bits_of(d) & 0xffffffffu); }
inline double with_words(std::int32_t hi, std::uint32_t lo) {
  return from_bits((static_cast<std::uint64_t>(static_cast<std::uint32_t>(hi)) << 32) | lo);
}
inline double set_high_word(double d, std::int32_t hi) { return with_words(hi, low_word(d)); }
inline double set_low_word(double d, std::uint32_t lo) { return with_words(high_word(d), lo); }

inline constexpr double kZero = 0.0;
inline constexpr double kOne = 1.0;
inline constexpr double kHuge = 1.0e300;
inline constexpr double kTiny = 1.0e-300;
inline constexpr double kTwo54 = 1.80143985094819840000e+16;   // 0x43500000, 0x00000000
inline constexpr double kTwom54 = 5.55111512312578270212e-17;  // 0x3C900000, 0x00000000
inline constexpr double kTwo53 = 9007199254740992.0;

// --------------------------------------------------------------------------------------------------------------
// exp (e_exp.c)

inline double exp(double x) {
  static const double halF[2] = {0.5, -0.5};
  static const double o_threshold = 7.09782712893383973096e+02;   // 0x40862E42, 0xFEFA39EF
  static const double u_threshold = -7.45133219101941108420e+02;  // 0xc0874910, 0xD52D3051
  static const double ln2HI[2] = {6.93147180369123816490e-01, -6.93147180369123816490e-01};
  static const double ln2LO[2] = {1.90821492927058770002e-10, -1.90821492927058770002e-10};
  static const double invln2 = 1.44269504088896338700e+00;
  static const double P1 = 1.66666666666666019037e-01;
  static const double P2 = -2.77777777770155933842e-03;
  static const double P3 = 6.61375632143793436117e-05;
  static const double P4 = -1.65339022054652515390e-06;
  static const double P5 = 4.13813679705723846039e-08;
  static const double E = 2.718281828459045;  // 0x4005BF0A, 0x8B145769

  double y, hi = 0.0, lo = 0.0, c, t, twopk;
  std::int32_t k = 0, xsb;
  std::uint32_t hx;

  hx = static_cast<std::uint32_t>(high_word(x));
  xsb = (hx >> 31) & 1;
  hx &= 0x7fffffff;

  if (hx >= 0x40862E42) {  // |x| >= 709.78
    if (hx >= 0x7ff00000) {
      std::uint32_t lx = low_word(x);
      if (((hx & 0xfffff) | lx) != 0) return x + x;  // NaN
      return (xsb == 0) ? x : 0.0;                    // exp(+-inf) = {inf, 0}
    }
    if (x > o_threshold) return kHuge * kHuge;  // overflow
    if (x < u_threshold) return 0.0;  // underflow (fdlibm: twom1000 * twom1000)
  }

  if (hx > 0x3fd62e42) {  // |x| > 0.5 ln2
    if (hx < 0x3FF0A2B2) {  // and |x| < 1.5 ln2
      // (V8: exp(1) is E exactly)
      if (x == 1.0) return E;
      hi = x - ln2HI[xsb];
      lo = ln2LO[xsb];
      k = 1 - xsb - xsb;
    } else {
      k = static_cast<std::int32_t>(invln2 * x + halF[xsb]);
      t = k;
      hi = x - t * ln2HI[0];  // t * ln2HI is exact here
      lo = t * ln2LO[0];
    }
    x = hi - lo;
  } else if (hx < 0x3e300000) {  // |x| < 2**-28
    if (kHuge + x > kOne) return kOne + x;  // trigger inexact
  } else {
    k = 0;
  }

  // x is now in primary range
  t = x * x;
  if (k >= -1021) {
    twopk = with_words(0x3ff00000 + (k << 20), 0);
  } else {
    twopk = with_words(0x3ff00000 + ((k + 1000) << 20), 0);
  }
  c = x - t * (P1 + t * (P2 + t * (P3 + t * (P4 + t * P5))));
  if (k == 0) return kOne - ((x * c) / (c - 2.0) - x);
  y = kOne - ((lo - (x * c) / (2.0 - c)) - hi);
  if (k >= -1021) {
    if (k == 1024) return y * 2.0 * 0x1p1023;
    return y * twopk;
  }
  return y * twopk * kTwom54 * 0x1p-946;  // 2^-1000: twom1000
}

// --------------------------------------------------------------------------------------------------------------
// log (e_log.c)

inline double log(double x) {
  static const double ln2_hi = 6.93147180369123816490e-01;  // 3fe62e42 fee00000
  static const double ln2_lo = 1.90821492927058770002e-10;  // 3dea39ef 35793c76
  static const double Lg1 = 6.666666666666735130e-01;
  static const double Lg2 = 3.999999999940941908e-01;
  static const double Lg3 = 2.857142874366239149e-01;
  static const double Lg4 = 2.222219843214978396e-01;
  static const double Lg5 = 1.818357216161805012e-01;
  static const double Lg6 = 1.531383769920937332e-01;
  static const double Lg7 = 1.479819860511658591e-01;

  double hfsq, f, s, z, R, w, t1, t2, dk;
  std::int32_t k, hx, i, j;
  std::uint32_t lx;

  hx = high_word(x);
  lx = low_word(x);

  k = 0;
  if (hx < 0x00100000) {  // x < 2**-1022
    if (((hx & 0x7fffffff) | lx) == 0) return -kTwo54 / kZero;  // log(+-0) = -inf
    if (hx < 0) return (x - x) / kZero;                            // log(-#) = NaN
    k -= 54;
    x *= kTwo54;  // subnormal number, scale up x
    hx = high_word(x);
  }
  if (hx >= 0x7ff00000) return x + x;
  k += (hx >> 20) - 1023;
  hx &= 0x000fffff;
  i = (hx + 0x95f64) & 0x100000;
  x = set_high_word(x, hx | (i ^ 0x3ff00000));  // normalize x or x/2
  k += (i >> 20);
  f = x - 1.0;
  if ((0x000fffff & (2 + hx)) < 3) {  // -2**-20 <= f < 2**-20
    if (f == kZero) {
      if (k == 0) {
        return kZero;
      } else {
        dk = static_cast<double>(k);
        return dk * ln2_hi + dk * ln2_lo;
      }
    }
    R = f * f * (0.5 - 0.33333333333333333 * f);
    if (k == 0) {
      return f - R;
    } else {
      dk = static_cast<double>(k);
      return dk * ln2_hi - ((R - dk * ln2_lo) - f);
    }
  }
  s = f / (2.0 + f);
  dk = static_cast<double>(k);
  z = s * s;
  i = hx - 0x6147a;
  w = z * z;
  j = 0x6b851 - hx;
  t1 = w * (Lg2 + w * (Lg4 + w * Lg6));
  t2 = z * (Lg1 + w * (Lg3 + w * (Lg5 + w * Lg7)));
  i |= j;
  R = t2 + t1;
  if (i > 0) {
    hfsq = 0.5 * f * f;
    if (k == 0) {
      return f - (hfsq - s * (hfsq + R));
    } else {
      return dk * ln2_hi - ((hfsq - (s * (hfsq + R) + dk * ln2_lo)) - f);
    }
  } else {
    if (k == 0) {
      return f - s * (f - R);
    } else {
      return dk * ln2_hi - ((s * (f - R) - dk * ln2_lo) - f);
    }
  }
}

// --------------------------------------------------------------------------------------------------------------
// log1p (s_log1p.c)

inline double log1p(double x) {
  static const double ln2_hi = 6.93147180369123816490e-01;
  static const double ln2_lo = 1.90821492927058770002e-10;
  static const double Lp1 = 6.666666666666735130e-01;
  static const double Lp2 = 3.999999999940941908e-01;
  static const double Lp3 = 2.857142874366239149e-01;
  static const double Lp4 = 2.222219843214978396e-01;
  static const double Lp5 = 1.818357216161805012e-01;
  static const double Lp6 = 1.531383769920937332e-01;
  static const double Lp7 = 1.479819860511658591e-01;

  double hfsq, f, c, s, z, R, u;
  std::int32_t k, hx, hu, ax;

  hx = high_word(x);
  ax = hx & 0x7fffffff;

  k = 1;
  if (hx < 0x3FDA827A) {  // 1+x < sqrt(2)+
    if (ax >= 0x3ff00000) {  // x <= -1.0
      if (x == -1.0) return -kTwo54 / kZero;  // log1p(-1)=-inf
      return (x - x) / (x - x);               // log1p(x<-1)=NaN
    }
    if (ax < 0x3e200000) {  // |x| < 2**-29
      if (kTwo54 + x > kZero && ax < 0x3c900000) return x;  // |x| < 2**-54
      return x - x * x * 0.5;
    }
    if (hx > 0 || hx <= static_cast<std::int32_t>(0xbfd2bec4)) {
      k = 0;
      f = x;
      hu = 1;
    }  // sqrt(2)/2- <= 1+x < sqrt(2)+
  }
  if (hx >= 0x7ff00000) return x + x;
  if (k != 0) {
    if (hx < 0x43400000) {
      u = 1.0 + x;
      hu = high_word(u);
      k = (hu >> 20) - 1023;
      c = (k > 0) ? 1.0 - (u - x) : x - (u - 1.0);  // correction term
      c /= u;
    } else {
      u = x;
      hu = high_word(u);
      k = (hu >> 20) - 1023;
      c = 0;
    }
    hu &= 0x000fffff;
    // The approximation to sqrt(2) used in thresholds is not critical.
    if (hu < 0x6a09e) {  // u ~< sqrt(2)
      u = set_high_word(u, hu | 0x3ff00000);  // normalize u
    } else {
      k += 1;
      u = set_high_word(u, hu | 0x3fe00000);  // normalize u/2
      hu = (0x00100000 - hu) >> 2;
    }
    f = u - 1.0;
  }
  hfsq = 0.5 * f * f;
  if (hu == 0) {  // |f| < 2**-20
    if (f == kZero) {
      if (k == 0) {
        return kZero;
      } else {
        c += k * ln2_lo;
        return k * ln2_hi + c;
      }
    }
    R = hfsq * (1.0 - 0.66666666666666666 * f);
    if (k == 0) {
      return f - R;
    } else {
      return k * ln2_hi - ((R - (k * ln2_lo + c)) - f);
    }
  }
  s = f / (2.0 + f);
  z = s * s;
  R = z * (Lp1 + z * (Lp2 + z * (Lp3 + z * (Lp4 + z * (Lp5 + z * (Lp6 + z * Lp7))))));
  if (k == 0) {
    return f - (hfsq - s * (hfsq + R));
  } else {
    return k * ln2_hi - ((hfsq - (s * (hfsq + R) + (k * ln2_lo + c))) - f);
  }
}

// --------------------------------------------------------------------------------------------------------------
// expm1 (s_expm1.c)

inline double expm1(double x) {
  static const double o_threshold = 7.09782712893383973096e+02;  // 0x40862E42, 0xFEFA39EF
  static const double ln2_hi = 6.93147180369123816490e-01;       // 0x3fe62e42, 0xfee00000
  static const double ln2_lo = 1.90821492927058770002e-10;       // 0x3dea39ef, 0x35793c76
  static const double invln2 = 1.44269504088896338700e+00;       // 0x3ff71547, 0x652b82fe
  // Scaled Q's: Qn_here = 2**n * Qn_above, for R(2*z) where z = hxs = x*x/2:
  static const double Q1 = -3.33333333333331316428e-02;  // BFA11111 111110F4
  static const double Q2 = 1.58730158725481460165e-03;   // 3F5A01A0 19FE5585
  static const double Q3 = -7.93650757867487942473e-05;  // BF14CE19 9EAADBB7
  static const double Q4 = 4.00821782732936239552e-06;   // 3ED0CFCA 86E65239
  static const double Q5 = -2.01099218183624371326e-07;  // BE8AFDB7 6E09C32D

  double y, hi, lo, c = 0.0, t, e, hxs, hfx, r1, twopk;
  std::int32_t k, xsb;
  std::uint32_t hx;

  hx = static_cast<std::uint32_t>(high_word(x));
  xsb = hx & 0x80000000;  // sign bit of x
  hx &= 0x7fffffff;       // high word of |x|

  // filter out huge and non-finite argument
  if (hx >= 0x4043687A) {  // if |x|>=56*ln2
    if (hx >= 0x40862E42) {  // if |x|>=709.78...
      if (hx >= 0x7ff00000) {
        std::uint32_t low = low_word(x);
        if (((hx & 0xfffff) | low) != 0) return x + x;  // NaN
        return (xsb == 0) ? x : -1.0;                   // exp(+-inf)={inf,-1}
      }
      if (x > o_threshold) return kHuge * kHuge;  // overflow
    }
    if (xsb != 0) {  // x < -56*ln2, return -1.0 with inexact
      if (x + kTiny < kZero) return kTiny - kOne;  // raise inexact
    }
  }

  // argument reduction
  if (hx > 0x3fd62e42) {  // if  |x| > 0.5 ln2
    if (hx < 0x3FF0A2B2) {  // and |x| < 1.5 ln2
      if (xsb == 0) {
        hi = x - ln2_hi;
        lo = ln2_lo;
        k = 1;
      } else {
        hi = x + ln2_hi;
        lo = -ln2_lo;
        k = -1;
      }
    } else {
      k = static_cast<std::int32_t>(invln2 * x + ((xsb == 0) ? 0.5 : -0.5));
      t = k;
      hi = x - t * ln2_hi;  // t*ln2_hi is exact here
      lo = t * ln2_lo;
    }
    x = hi - lo;
    c = (hi - x) - lo;
  } else if (hx < 0x3c900000) {  // when |x|<2**-54, return x
    t = kHuge + x;  // return x with inexact flags when x!=0
    return x - (t - (kHuge + x));
  } else {
    k = 0;
  }

  // x is now in primary range
  hfx = 0.5 * x;
  hxs = x * hfx;
  r1 = kOne + hxs * (Q1 + hxs * (Q2 + hxs * (Q3 + hxs * (Q4 + hxs * Q5))));
  t = 3.0 - r1 * hfx;
  e = hxs * ((r1 - t) / (6.0 - x * t));
  if (k == 0) {
    return x - (x * e - hxs);  // c is 0
  } else {
    twopk = with_words(0x3ff00000 + (k << 20), 0);  // 2^k
    e = (x * (e - c) - c);
    e -= hxs;
    if (k == -1) return 0.5 * (x - e) - 0.5;
    if (k == 1) {
      if (x < -0.25) {
        return -2.0 * (e - (x + 0.5));
      } else {
        return kOne + 2.0 * (x - e);
      }
    }
    if (k <= -2 || k > 56) {  // suffice to return exp(x)-1
      y = kOne - (e - x);
      // add k to y's exponent
      if (k == 1024) {
        y = y * 2.0 * 0x1p1023;
      } else {
        y = y * twopk;
      }
      return y - kOne;
    }
    t = kOne;
    if (k < 20) {
      t = with_words(0x3ff00000 - (0x200000 >> k), 0);  // t=1-2^-k
      y = t - (e - x);
      y = y * twopk;
    } else {
      t = with_words((0x3ff - k) << 20, 0);  // 2^-k
      y = x - (e + t);
      y += kOne;
      y = y * twopk;
    }
  }
  return y;
}

// --------------------------------------------------------------------------------------------------------------
// log2 / log10 (FreeBSD e_log2.c / e_log10.c with k_log.h)

namespace detail {
// Return log(1+f) - f for 1+f in ~[sqrt(2)/2, sqrt(2)] (k_log.h: k_log1p)
inline double k_log1p(double f) {
  static const double Lg1 = 6.666666666666735130e-01;
  static const double Lg2 = 3.999999999940941908e-01;
  static const double Lg3 = 2.857142874366239149e-01;
  static const double Lg4 = 2.222219843214978396e-01;
  static const double Lg5 = 1.818357216161805012e-01;
  static const double Lg6 = 1.531383769920937332e-01;
  static const double Lg7 = 1.479819860511658591e-01;
  double hfsq, s, z, R, w, t1, t2;
  s = f / (2.0 + f);
  z = s * s;
  w = z * z;
  t1 = w * (Lg2 + w * (Lg4 + w * Lg6));
  t2 = z * (Lg1 + w * (Lg3 + w * (Lg5 + w * Lg7)));
  R = t2 + t1;
  hfsq = 0.5 * f * f;
  return s * (hfsq + R);
}
}  // namespace detail

inline double log2(double x) {
  static const double ivln2hi = 1.44269504072144627571e+00;  // 0x3ff71547, 0x65200000
  static const double ivln2lo = 1.67517131648865118353e-10;  // 0x3de705fc, 0x2eefa200
  double f, hfsq, hi, lo, r, val_hi, val_lo, w, y;
  std::int32_t i, k, hx;
  std::uint32_t lx;

  hx = high_word(x);
  lx = low_word(x);

  k = 0;
  if (hx < 0x00100000) {  // x < 2**-1022
    if (((hx & 0x7fffffff) | lx) == 0) return -kTwo54 / kZero;  // log(+-0)=-inf
    if (hx < 0) return (x - x) / kZero;                            // log(-#) = NaN
    k -= 54;
    x *= kTwo54;  // subnormal number, scale up x
    hx = high_word(x);
  }
  if (hx >= 0x7ff00000) return x + x;
  if (hx == 0x3ff00000 && lx == 0) return kZero;  // log(1) = +0
  k += (hx >> 20) - 1023;
  hx &= 0x000fffff;
  i = (hx + 0x95f64) & 0x100000;
  x = set_high_word(x, hx | (i ^ 0x3ff00000));  // normalize x or x/2
  k += (i >> 20);
  y = static_cast<double>(k);
  f = x - 1.0;
  hfsq = 0.5 * f * f;
  r = detail::k_log1p(f);

  // f-hfsq must (for args near 1) be evaluated in extra precision to avoid a large cancellation when x is near
  // sqrt(2) or 1/sqrt(2).
  hi = f - hfsq;
  hi = set_low_word(hi, 0);
  lo = (f - hi) - hfsq + r;
  val_hi = hi * ivln2hi;
  val_lo = (lo + hi) * ivln2lo + lo * ivln2hi;

  // spadd(val_hi, val_lo, y), except for not using double_t:
  w = y + val_hi;
  val_lo += (y - w) + val_hi;
  val_hi = w;

  return val_lo + val_hi;
}

inline double log10(double x) {
  static const double ivln10 = 4.34294481903251816668e-01;    // 0x3FDBCB7B, 0x1526E50E
  static const double log10_2hi = 3.01029995663611771306e-01;  // 0x3FD34413, 0x509F6000
  static const double log10_2lo = 3.69423907715893078616e-13;  // 0x3D59FEF3, 0x11F12B36
  double y, z;
  std::int32_t i, k, hx;
  std::uint32_t lx;

  hx = high_word(x);
  lx = low_word(x);

  k = 0;
  if (hx < 0x00100000) {  // x < 2**-1022
    if (((hx & 0x7fffffff) | lx) == 0) return -kTwo54 / kZero;  // log(+-0)=-inf
    if (hx < 0) return (x - x) / kZero;                            // log(-#) = NaN
    k -= 54;
    x *= kTwo54;  // subnormal number, scale up x
    hx = high_word(x);
  }
  if (hx >= 0x7ff00000) return x + x;
  k += (hx >> 20) - 1023;
  i = (static_cast<std::uint32_t>(k) & 0x80000000) >> 31;
  hx = (hx & 0x000fffff) | ((0x3ff - i) << 20);
  y = static_cast<double>(k + i);
  x = set_high_word(x, hx);
  z = y * log10_2lo + ivln10 * log(x);
  return z + y * log10_2hi;
}

// --------------------------------------------------------------------------------------------------------------
// cbrt (s_cbrt.c, FreeBSD)

inline double cbrt(double x) {
  static const std::uint32_t B1 = 715094163;  // B1 = (1023-1023/3-0.03306235651)*2**20
  static const std::uint32_t B2 = 696219795;  // B2 = (1023-1023/3-54/3-0.03306235651)*2**20
  // |1/cbrt(x) - p(x)| < 2**-23.5 (~[-7.93e-8, 7.929e-8]).
  static const double P0 = 1.87595182427177009643;    // 0x3ffe03e6, 0x0f61e692
  static const double P1 = -1.88497979543377169875;   // 0xbffe28e0, 0x92f02420
  static const double P2 = 1.621429720105354466140;   // 0x3ff9f160, 0x4a49d6c2
  static const double P3 = -0.758397934778766047437;  // 0xbfe844cb, 0xbee751d9
  static const double P4 = 0.145996192886612446982;   // 0x3fc2b000, 0xd4e4edd7

  std::int32_t hx;
  double r, s, t = 0.0, w;
  std::uint32_t sign;
  std::uint32_t high, low;

  hx = high_word(x);
  low = low_word(x);
  sign = static_cast<std::uint32_t>(hx) & 0x80000000;  // sign= sign(x)
  hx ^= sign;
  if (hx >= 0x7ff00000) return (x + x);  // cbrt(NaN,INF) is itself

  // Rough cbrt to 5 bits:
  if (hx < 0x00100000) {  // zero or subnormal?
    if ((hx | low) == 0) return x;  // cbrt(0) is itself
    t = set_high_word(0.0, 0x43500000);  // set t= 2**54
    t *= x;
    high = static_cast<std::uint32_t>(high_word(t));
    t = with_words(static_cast<std::int32_t>(sign | ((high & 0x7fffffff) / 3 + B2)), 0);
  } else {
    t = with_words(static_cast<std::int32_t>(sign | (static_cast<std::uint32_t>(hx) / 3 + B1)), 0);
  }

  // New cbrt to 23 bits:
  r = (t * t) * (t / x);
  t = t * ((P0 + r * (P1 + r * P2)) + ((r * r) * r) * (P3 + r * P4));

  // Round t away from zero to 23 bits (sloppily except for ensuring that the result is larger in magnitude than
  // cbrt(x) but not much more than 2 23-bit ulps larger).
  {
    std::uint64_t u = bits_of(t);
    u = (u + 0x80000000u) & 0xffffffffc0000000ULL;
    t = from_bits(u);
  }

  // one step Newton iteration to 53 bits with error < 0.667 ulps
  s = t * t;              // t*t is exact
  r = x / s;              // error <= 0.5 ulps; |r| < |t|
  w = t + t;              // t+t is exact
  r = (r - t) / (w + r);  // r-t is exact; w+r ~= 3*t
  t = t + t * r;          // error <= 0.5 + 0.5/3 + epsilon
  return t;
}

// --------------------------------------------------------------------------------------------------------------
// sin / cos / tan: the kernels (k_sin.c, k_cos.c, k_tan.c) and the argument reduction (e_rem_pio2.c, k_rem_pio2.c)

namespace detail {

inline double k_sin(double x, double y, int iy) {
  static const double S1 = -1.66666666666666324348e-01;  // 0xBFC55555, 0x55555549
  static const double S2 = 8.33333333332248946124e-03;   // 0x3F811111, 0x1110F8A6
  static const double S3 = -1.98412698298579493134e-04;  // 0xBF2A01A0, 0x19C161D5
  static const double S4 = 2.75573137070700676789e-06;   // 0x3EC71DE3, 0x57B1FE7D
  static const double S5 = -2.50507602534068634195e-08;  // 0xBE5AE5E6, 0x8A2B9CEB
  static const double S6 = 1.58969099521155010221e-10;   // 0x3DE5D93A, 0x5ACFD57C
  double z, r, v;
  std::int32_t ix = high_word(x) & 0x7fffffff;
  if (ix < 0x3e400000) {  // |x| < 2**-27
    if (static_cast<int>(x) == 0) return x;  // generate inexact
  }
  z = x * x;
  v = z * x;
  r = S2 + z * (S3 + z * (S4 + z * (S5 + z * S6)));
  if (iy == 0) {
    return x + v * (S1 + z * r);
  } else {
    return x - ((z * (0.5 * y - v * r) - y) - v * S1);
  }
}

inline double k_cos(double x, double y) {
  static const double C1 = 4.16666666666666019037e-02;   // 0x3FA55555, 0x5555554C
  static const double C2 = -1.38888888888741095749e-03;  // 0xBF56C16C, 0x16C15177
  static const double C3 = 2.48015872894767294178e-05;   // 0x3EFA01A0, 0x19CB1590
  static const double C4 = -2.75573143513906633035e-07;  // 0xBE927E4F, 0x809C52AD
  static const double C5 = 2.08757232129817482790e-09;   // 0x3E21EE9E, 0xBDB4B1C4
  static const double C6 = -1.13596475577881948265e-11;  // 0xBDA8FAE9, 0xBE8838D4
  double a, hz, z, r, qx = 0.0;
  std::int32_t ix = high_word(x) & 0x7fffffff;
  if (ix < 0x3e400000) {  // if x < 2**27
    if (static_cast<int>(x) == 0) return kOne;  // generate inexact
  }
  z = x * x;
  r = z * (C1 + z * (C2 + z * (C3 + z * (C4 + z * (C5 + z * C6)))));
  if (ix < 0x3FD33333) {  // if |x| < 0.3
    return kOne - (0.5 * z - (z * r - x * y));
  } else {
    if (ix > 0x3fe90000) {  // x > 0.78125
      qx = 0.28125;
    } else {
      qx = with_words(ix - 0x00200000, 0);  // x/4
    }
    hz = 0.5 * z - qx;
    a = kOne - qx;
    return a - (hz - (z * r - x * y));
  }
}

inline double k_tan(double x, double y, int iy) {
  static const double T[] = {
      3.33333333333334091986e-01,   // 3FD55555, 55555563
      1.33333333333201242699e-01,   // 3FC11111, 1110FE7A
      5.39682539762260521377e-02,   // 3FABA1BA, 1BB341FE
      2.18694882948595424599e-02,   // 3F9664F4, 8406D637
      8.86323982359930005737e-03,   // 3F8226E3, E96E8493
      3.59207910759131235356e-03,   // 3F6D6D22, C9560328
      1.45620945432529025516e-03,   // 3F57DBC8, FEE08315
      5.88041240820264096874e-04,   // 3F4344D8, F2F26501
      2.46463134818469906812e-04,   // 3F3026F7, 1A8D1068
      7.81794442939557092300e-05,   // 3F147E88, A03792A6
      7.14072491382608190305e-05,   // 3F12B80F, 32F0A7E9
      -1.85586374855275456654e-05,  // BEF375CB, DB605373
      2.59073051863633712884e-05,   // 3EFB2A70, 74BF7AD4
  };
  static const double pio4 = 7.85398163397448278999e-01;    // 3FE921FB, 54442D18
  static const double pio4lo = 3.06161699786838301793e-17;  // 3C81A626, 33145C07

  double z, r, v, w, s;
  std::int32_t ix, hx;
  hx = high_word(x);
  ix = hx & 0x7fffffff;
  if (ix < 0x3e300000) {  // x < 2**-28
    if (static_cast<int>(x) == 0) {  // generate inexact
      if (((ix | low_word(x)) | (iy + 1)) == 0) {
        return kOne / std::fabs(x);
      } else {
        if (iy == 1) {
          return x;
        } else {  // compute -1 / (x+y) carefully
          double a, t;
          z = w = x + y;
          z = set_low_word(z, 0);
          v = y - (z - x);
          t = a = -kOne / w;
          t = set_low_word(t, 0);
          s = kOne + t * z;
          return t + a * (s + t * v);
        }
      }
    }
  }
  if (ix >= 0x3FE59428) {  // |x| >= 0.6744
    if (hx < 0) {
      x = -x;
      y = -y;
    }
    z = pio4 - x;
    w = pio4lo - y;
    x = z + w;
    y = 0.0;
  }
  z = x * x;
  w = z * z;
  // Break x^5*(T[1]+x^2*T[2]+...) into x^5(T[1]+x^4*T[3]+...+x^20*T[11]) + x^5(x^2*(T[2]+x^4*T[4]+...+x^22*[T12]))
  r = T[1] + w * (T[3] + w * (T[5] + w * (T[7] + w * (T[9] + w * T[11]))));
  v = z * (T[2] + w * (T[4] + w * (T[6] + w * (T[8] + w * (T[10] + w * T[12])))));
  s = z * x;
  r = y + z * (s * (r + v) + y);
  r += T[0] * s;
  w = x + r;
  if (ix >= 0x3FE59428) {
    v = iy;
    return (1 - ((hx >> 30) & 2)) * (v - 2.0 * (x - (w * w / (w + v) - r)));
  }
  if (iy == 1) {
    return w;
  } else {
    // if allow error up to 2 ulp, simply return -1.0 / (x+r) here
    // compute -1.0 / (x+r) accurately
    double a, t;
    z = w;
    z = set_low_word(z, 0);
    v = r - (z - x);   // z+v = r+x
    t = a = -1.0 / w;  // a = -1.0/w
    t = set_low_word(t, 0);
    s = 1.0 + t * z;
    return t + a * (s + t * v);
  }
}

// __kernel_rem_pio2(x, y, e0, nx, prec): the reduction of huge arguments (k_rem_pio2.c)
inline int k_rem_pio2(double* x, double* y, int e0, int nx, int prec) {
  static const int init_jk[] = {2, 3, 4, 6};  // initial value for jk
  static const std::int32_t ipio2[] = {
      0xA2F983, 0x6E4E44, 0x1529FC, 0x2757D1, 0xF534DD, 0xC0DB62, 0x95993C, 0x439041, 0xFE5163, 0xABDEBB, 0xC561B7,
      0x246E3A, 0x424DD2, 0xE00649, 0x2EEA09, 0xD1921C, 0xFE1DEB, 0x1CB129, 0xA73EE8, 0x8235F5, 0x2EBB44, 0x84E99C,
      0x7026B4, 0x5F7E41, 0x3991D6, 0x398353, 0x39F49C, 0x845F8B, 0xBDF928, 0x3B1FF8, 0x97FFDE, 0x05980F, 0xEF2F11,
      0x8B5A0A, 0x6D1F6D, 0x367ECF, 0x27CB09, 0xB74F46, 0x3F669E, 0x5FEA2D, 0x7527BA, 0xC7EBE5, 0xF17B3D, 0x0739F7,
      0x8A5292, 0xEA6BFB, 0x5FB11F, 0x8D5D08, 0x560330, 0x46FC7B, 0x6BABF0, 0xCFBC20, 0x9AF436, 0x1DA9E3, 0x91615E,
      0xE61B08, 0x659985, 0x5F14A0, 0x68408D, 0xFFD880, 0x4D7327, 0x310606, 0x1556CA, 0x73A8C9, 0x60E27B, 0xC08C6B,
  };
  static const double PIo2[] = {
      1.57079625129699707031e+00,  // 0x3FF921FB, 0x40000000
      7.54978941586159635335e-08,  // 0x3E74442D, 0x00000000
      5.39030252995776476554e-15,  // 0x3CF84698, 0x80000000
      3.28200341580791294123e-22,  // 0x3B78CC51, 0x60000000
      1.27065575308067607349e-29,  // 0x39F01B83, 0x80000000
      1.22933308981111328932e-36,  // 0x387A2520, 0x40000000
      2.73370053816464559624e-44,  // 0x36E38222, 0x80000000
      2.16741683877804819444e-51,  // 0x3569F31D, 0x00000000
  };
  static const double two24 = 1.67772160000000000000e+07;   // 0x41700000, 0x00000000
  static const double twon24 = 5.96046447753906250000e-08;  // 0x3E700000, 0x00000000

  std::int32_t jz, jx, jv, jp, jk, carry, n, iq[20], i, j, k, m, q0, ih;
  double z, fw, f[20], fq[20], q[20];

  // initialize jk
  jk = init_jk[prec];
  jp = jk;

  // determine jx,jv,q0, note that 3>q0
  jx = nx - 1;
  jv = (e0 - 3) / 24;
  if (jv < 0) jv = 0;
  q0 = e0 - 24 * (jv + 1);

  // set up f[0] to f[jx+jk] where f[jx+jk] = ipio2[jv+jk]
  j = jv - jx;
  m = jx + jk;
  for (i = 0; i <= m; i++, j++) f[i] = (j < 0) ? kZero : static_cast<double>(ipio2[j]);

  // compute q[0],q[1],...q[jk]
  for (i = 0; i <= jk; i++) {
    for (j = 0, fw = 0.0; j <= jx; j++) fw += x[j] * f[jx + i - j];
    q[i] = fw;
  }

  jz = jk;
recompute:
  // distill q[] into iq[] reversingly
  for (i = 0, j = jz, z = q[jz]; j > 0; i++, j--) {
    fw = static_cast<double>(static_cast<std::int32_t>(twon24 * z));
    iq[i] = static_cast<std::int32_t>(z - two24 * fw);
    z = q[j - 1] + fw;
  }

  // compute n
  z = std::scalbn(z, q0);  // actual value of z
  z -= 8.0 * std::floor(z * 0.125);  // trim off integer >= 8
  n = static_cast<std::int32_t>(z);
  z -= static_cast<double>(n);
  ih = 0;
  if (q0 > 0) {  // need iq[jz-1] to determine n
    i = (iq[jz - 1] >> (24 - q0));
    n += i;
    iq[jz - 1] -= i << (24 - q0);
    ih = iq[jz - 1] >> (23 - q0);
  } else if (q0 == 0) {
    ih = iq[jz - 1] >> 23;
  } else if (z >= 0.5) {
    ih = 2;
  }

  if (ih > 0) {  // q > 0.5
    n += 1;
    carry = 0;
    for (i = 0; i < jz; i++) {  // compute 1-q
      j = iq[i];
      if (carry == 0) {
        if (j != 0) {
          carry = 1;
          iq[i] = 0x1000000 - j;
        }
      } else {
        iq[i] = 0xffffff - j;
      }
    }
    if (q0 > 0) {  // rare case: chance is 1 in 12
      switch (q0) {
        case 1:
          iq[jz - 1] &= 0x7fffff;
          break;
        case 2:
          iq[jz - 1] &= 0x3fffff;
          break;
      }
    }
    if (ih == 2) {
      z = kOne - z;
      if (carry != 0) z -= std::scalbn(kOne, q0);
    }
  }

  // check if recomputation is needed
  if (z == kZero) {
    j = 0;
    for (i = jz - 1; i >= jk; i--) j |= iq[i];
    if (j == 0) {  // need recomputation
      for (k = 1; iq[jk - k] == 0; k++) {
      }  // k = no. of terms needed

      for (i = jz + 1; i <= jz + k; i++) {  // add q[jz+1] to q[jz+k]
        f[jx + i] = static_cast<double>(ipio2[jv + i]);
        for (j = 0, fw = 0.0; j <= jx; j++) fw += x[j] * f[jx + i - j];
        q[i] = fw;
      }
      jz += k;
      goto recompute;
    }
  }

  // chop off zero terms
  if (z == 0.0) {
    jz -= 1;
    q0 -= 24;
    while (iq[jz] == 0) {
      jz--;
      q0 -= 24;
    }
  } else {  // break z into 24-bit if necessary
    z = std::scalbn(z, -q0);
    if (z >= two24) {
      fw = static_cast<double>(static_cast<std::int32_t>(twon24 * z));
      iq[jz] = static_cast<std::int32_t>(z - two24 * fw);
      jz += 1;
      q0 += 24;
      iq[jz] = static_cast<std::int32_t>(fw);
    } else {
      iq[jz] = static_cast<std::int32_t>(z);
    }
  }

  // convert integer "bit" chunk to floating-point value
  fw = std::scalbn(kOne, q0);
  for (i = jz; i >= 0; i--) {
    q[i] = fw * static_cast<double>(iq[i]);
    fw *= twon24;
  }

  // compute PIo2[0,...,jp]*q[jz,...,0]
  for (i = jz; i >= 0; i--) {
    for (fw = 0.0, k = 0; k <= jp && k <= jz - i; k++) fw += PIo2[k] * q[i + k];
    fq[jz - i] = fw;
  }

  // compress fq[] into y[]
  switch (prec) {
    case 0:
      fw = 0.0;
      for (i = jz; i >= 0; i--) fw += fq[i];
      y[0] = (ih == 0) ? fw : -fw;
      break;
    case 1:
    case 2: {
      fw = 0.0;
      for (i = jz; i >= 0; i--) fw += fq[i];
      y[0] = (ih == 0) ? fw : -fw;
      fw = fq[0] - fw;
      for (i = 1; i <= jz; i++) fw += fq[i];
      y[1] = (ih == 0) ? fw : -fw;
      break;
    }
    case 3:  // painful
      for (i = jz; i > 0; i--) {
        fw = fq[i - 1] + fq[i];
        fq[i] += fq[i - 1] - fw;
        fq[i - 1] = fw;
      }
      for (i = jz; i > 1; i--) {
        fw = fq[i - 1] + fq[i];
        fq[i] += fq[i - 1] - fw;
        fq[i - 1] = fw;
      }
      for (fw = 0.0, i = jz; i >= 2; i--) fw += fq[i];
      if (ih == 0) {
        y[0] = fq[0];
        y[1] = fq[1];
        y[2] = fw;
      } else {
        y[0] = -fq[0];
        y[1] = -fq[1];
        y[2] = -fw;
      }
  }
  return n & 7;
}

// __ieee754_rem_pio2(x, y): return the remainder of x rem pi/2 in y[0]+y[1] (e_rem_pio2.c)
inline int rem_pio2(double x, double* y) {
  static const std::int32_t npio2_hw[] = {
      0x3FF921FB, 0x400921FB, 0x4012D97C, 0x401921FB, 0x401F6A7A, 0x4022D97C, 0x4025FDBB, 0x402921FB,
      0x402C463A, 0x402F6A7A, 0x4031475C, 0x4032D97C, 0x40346B9C, 0x4035FDBB, 0x40378FDB, 0x403921FB,
      0x403AB41B, 0x403C463A, 0x403DD85A, 0x403F6A7A, 0x40407E4C, 0x4041475C, 0x4042106C, 0x4042D97C,
      0x4043A28C, 0x40446B9C, 0x404534AC, 0x4045FDBB, 0x4046C6CB, 0x40478FDB, 0x404858EB, 0x404921FB,
  };
  static const double zero = 0.00000000000000000000e+00;
  static const double half = 5.00000000000000000000e-01;
  static const double two24 = 1.67772160000000000000e+07;
  static const double invpio2 = 6.36619772367581382433e-01;  // 0x3FE45F30, 0x6DC9C883
  static const double pio2_1 = 1.57079632673412561417e+00;   // 0x3FF921FB, 0x54400000
  static const double pio2_1t = 6.07710050650619224932e-11;  // 0x3DD0B461, 0x1A626331
  static const double pio2_2 = 6.07710050630396597660e-11;   // 0x3DD0B461, 0x1A600000
  static const double pio2_2t = 2.02226624879595063154e-21;  // 0x3BA3198A, 0x2E037073
  static const double pio2_3 = 2.02226624871116645580e-21;   // 0x3BA3198A, 0x2E000000
  static const double pio2_3t = 8.47842766036889956997e-32;  // 0x397B839A, 0x252049C1

  double z, w, t, r, fn;
  double tx[3];
  std::int32_t e0, i, j, nx, n, ix, hx;

  hx = high_word(x);  // high word of x
  ix = hx & 0x7fffffff;
  if (ix <= 0x3fe921fb) {  // |x| ~<= pi/4 , no need for reduction
    y[0] = x;
    y[1] = 0;
    return 0;
  }
  if (ix < 0x4002d97c) {  // |x| < 3pi/4, special case with n=+-1
    if (hx > 0) {
      z = x - pio2_1;
      if (ix != 0x3ff921fb) {  // 33+53 bit pi is good enough
        y[0] = z - pio2_1t;
        y[1] = (z - y[0]) - pio2_1t;
      } else {  // near pi/2, use 33+33+53 bit pi
        z -= pio2_2;
        y[0] = z - pio2_2t;
        y[1] = (z - y[0]) - pio2_2t;
      }
      return 1;
    } else {  // negative x
      z = x + pio2_1;
      if (ix != 0x3ff921fb) {  // 33+53 bit pi is good enough
        y[0] = z + pio2_1t;
        y[1] = (z - y[0]) + pio2_1t;
      } else {  // near pi/2, use 33+33+53 bit pi
        z += pio2_2;
        y[0] = z + pio2_2t;
        y[1] = (z - y[0]) + pio2_2t;
      }
      return -1;
    }
  }
  if (ix <= 0x413921fb) {  // |x| ~<= 2^19*(pi/2), medium size
    t = std::fabs(x);
    n = static_cast<std::int32_t>(t * invpio2 + half);
    fn = static_cast<double>(n);
    r = t - fn * pio2_1;
    w = fn * pio2_1t;  // 1st round good to 85 bit
    if (n < 32 && ix != npio2_hw[n - 1]) {
      y[0] = r - w;  // quick check no cancellation
    } else {
      std::uint32_t high;
      j = ix >> 20;
      y[0] = r - w;
      high = static_cast<std::uint32_t>(high_word(y[0]));
      i = j - ((high >> 20) & 0x7ff);
      if (i > 16) {  // 2nd iteration needed, good to 118
        t = r;
        w = fn * pio2_2;
        r = t - w;
        w = fn * pio2_2t - ((t - r) - w);
        y[0] = r - w;
        high = static_cast<std::uint32_t>(high_word(y[0]));
        i = j - ((high >> 20) & 0x7ff);
        if (i > 49) {  // 3rd iteration need, 151 bits acc
          t = r;       // will cover all possible cases
          w = fn * pio2_3;
          r = t - w;
          w = fn * pio2_3t - ((t - r) - w);
          y[0] = r - w;
        }
      }
    }
    y[1] = (r - y[0]) - w;
    if (hx < 0) {
      y[0] = -y[0];
      y[1] = -y[1];
      return -n;
    } else {
      return n;
    }
  }
  // all other (large) arguments
  if (ix >= 0x7ff00000) {  // x is inf or NaN
    y[0] = y[1] = x - x;
    return 0;
  }
  // set z = scalbn(|x|,ilogb(x)-23)
  z = set_low_word(0.0, low_word(x));
  e0 = (ix >> 20) - 1046;  // e0 = ilogb(z)-23;
  z = set_high_word(z, ix - (e0 << 20));
  for (i = 0; i < 2; i++) {
    tx[i] = static_cast<double>(static_cast<std::int32_t>(z));
    z = (z - tx[i]) * two24;
  }
  tx[2] = z;
  nx = 3;
  while (tx[nx - 1] == zero) nx--;  // skip zero term
  n = k_rem_pio2(tx, y, e0, nx, 2);
  if (hx < 0) {
    y[0] = -y[0];
    y[1] = -y[1];
    return -n;
  }
  return n;
}

}  // namespace detail

inline double sin(double x) {
  double y[2], z = 0.0;
  std::int32_t n, ix;

  ix = high_word(x);
  ix &= 0x7fffffff;
  if (ix <= 0x3fe921fb) {  // |x| ~< pi/4
    return detail::k_sin(x, z, 0);
  } else if (ix >= 0x7ff00000) {  // sin(Inf or NaN) is NaN
    return x - x;
  } else {  // argument reduction needed
    n = detail::rem_pio2(x, y);
    switch (n & 3) {
      case 0:
        return detail::k_sin(y[0], y[1], 1);
      case 1:
        return detail::k_cos(y[0], y[1]);
      case 2:
        return -detail::k_sin(y[0], y[1], 1);
      default:
        return -detail::k_cos(y[0], y[1]);
    }
  }
}

inline double cos(double x) {
  double y[2], z = 0.0;
  std::int32_t n, ix;

  ix = high_word(x);
  ix &= 0x7fffffff;
  if (ix <= 0x3fe921fb) {  // |x| ~< pi/4
    return detail::k_cos(x, z);
  } else if (ix >= 0x7ff00000) {  // cos(Inf or NaN) is NaN
    return x - x;
  } else {  // argument reduction needed
    n = detail::rem_pio2(x, y);
    switch (n & 3) {
      case 0:
        return detail::k_cos(y[0], y[1]);
      case 1:
        return -detail::k_sin(y[0], y[1], 1);
      case 2:
        return -detail::k_cos(y[0], y[1]);
      default:
        return detail::k_sin(y[0], y[1], 1);
    }
  }
}

inline double tan(double x) {
  double y[2], z = 0.0;
  std::int32_t n, ix;

  ix = high_word(x);
  ix &= 0x7fffffff;
  if (ix <= 0x3fe921fb) {  // |x| ~< pi/4
    return detail::k_tan(x, z, 1);
  } else if (ix >= 0x7ff00000) {  // tan(Inf or NaN) is NaN
    return x - x;
  } else {  // argument reduction needed
    n = detail::rem_pio2(x, y);
    return detail::k_tan(y[0], y[1], 1 - ((n & 1) << 1));  // 1 -- n even, -1 -- n odd
  }
}

// --------------------------------------------------------------------------------------------------------------
// atan / atan2 (s_atan.c, e_atan2.c)

inline double atan(double x) {
  static const double atanhi[] = {
      4.63647609000806093515e-01,  // atan(0.5)hi 0x3FDDAC67, 0x0561BB4F
      7.85398163397448278999e-01,  // atan(1.0)hi 0x3FE921FB, 0x54442D18
      9.82793723247329054082e-01,  // atan(1.5)hi 0x3FEF730B, 0xD281F69B
      1.57079632679489655800e+00,  // atan(inf)hi 0x3FF921FB, 0x54442D18
  };
  static const double atanlo[] = {
      2.26987774529616870924e-17,  // atan(0.5)lo 0x3C7A2B7F, 0x222F65E2
      3.06161699786838301793e-17,  // atan(1.0)lo 0x3C81A626, 0x33145C07
      1.39033110312309984516e-17,  // atan(1.5)lo 0x3C700788, 0x7AF0CBBD
      6.12323399573676603587e-17,  // atan(inf)lo 0x3C91A626, 0x33145C07
  };
  static const double aT[] = {
      3.33333333333329318027e-01,   // 0x3FD55555, 0x5555550D
      -1.99999999998764832476e-01,  // 0xBFC99999, 0x9998EBC4
      1.42857142725034663711e-01,   // 0x3FC24924, 0x920083FF
      -1.11111104054623557880e-01,  // 0xBFBC71C6, 0xFE231671
      9.09088713343650656196e-02,   // 0x3FB745CD, 0xC54C206E
      -7.69187620504482999495e-02,  // 0xBFB3B0F2, 0xAF749A6D
      6.66107313738753120669e-02,   // 0x3FB10D66, 0xA0D03D51
      -5.83357013379057348645e-02,  // 0xBFADDE2D, 0x52DEFD9A
      4.97687799461593236017e-02,   // 0x3FA97B4B, 0x24760DEB
      -3.65315727442169155270e-02,  // 0xBFA2B444, 0x2C6A6C2F
      1.62858201153657823623e-02,   // 0x3F90AD3A, 0xE322DA11
  };

  double w, s1, s2, z;
  std::int32_t ix, hx, id;

  hx = high_word(x);
  ix = hx & 0x7fffffff;
  if (ix >= 0x44100000) {  // if |x| >= 2^66
    std::uint32_t low = low_word(x);
    if (ix > 0x7ff00000 || (ix == 0x7ff00000 && (low != 0))) return x + x;  // NaN
    if (hx > 0) return atanhi[3] + *const_cast<volatile double*>(&atanlo[3]);
    return -atanhi[3] - *const_cast<volatile double*>(&atanlo[3]);
  }
  if (ix < 0x3fdc0000) {  // |x| < 0.4375
    if (ix < 0x3e400000) {  // |x| < 2^-27
      if (kHuge + x > kOne) return x;  // raise inexact
    }
    id = -1;
  } else {
    x = std::fabs(x);
    if (ix < 0x3ff30000) {  // |x| < 1.1875
      if (ix < 0x3fe60000) {  // 7/16 <=|x|<11/16
        id = 0;
        x = (2.0 * x - kOne) / (2.0 + x);
      } else {  // 11/16<=|x|< 19/16
        id = 1;
        x = (x - kOne) / (x + kOne);
      }
    } else {
      if (ix < 0x40038000) {  // |x| < 2.4375
        id = 2;
        x = (x - 1.5) / (kOne + 1.5 * x);
      } else {  // 2.4375 <= |x| < 2^66
        id = 3;
        x = -1.0 / x;
      }
    }
  }
  // end of argument reduction
  z = x * x;
  w = z * z;
  // break sum from i=0 to 10 aT[i]z**(i+1) into odd and even poly
  s1 = z * (aT[0] + w * (aT[2] + w * (aT[4] + w * (aT[6] + w * (aT[8] + w * aT[10])))));
  s2 = w * (aT[1] + w * (aT[3] + w * (aT[5] + w * (aT[7] + w * aT[9]))));
  if (id < 0) {
    return x - x * (s1 + s2);
  } else {
    z = atanhi[id] - ((x * (s1 + s2) - atanlo[id]) - x);
    return (hx < 0) ? -z : z;
  }
}

inline double atan2(double y, double x) {
  static const double tiny = 1.0e-300;
  static const double pi_o_4 = 7.8539816339744827900E-01;   // 0x3FE921FB, 0x54442D18
  static const double pi_o_2 = 1.5707963267948965580E+00;   // 0x3FF921FB, 0x54442D18
  static const double pi = 3.1415926535897931160E+00;       // 0x400921FB, 0x54442D18
  static const double pi_lo = 1.2246467991473531772E-16;    // 0x3CA1A626, 0x33145C07

  double z;
  std::int32_t k, m, hx, hy, ix, iy;
  std::uint32_t lx, ly;

  hx = high_word(x);
  ix = hx & 0x7fffffff;
  lx = low_word(x);
  hy = high_word(y);
  iy = hy & 0x7fffffff;
  ly = low_word(y);
  if (((ix | ((lx | -static_cast<std::int32_t>(lx)) >> 31)) > 0x7ff00000) ||
      ((iy | ((ly | -static_cast<std::int32_t>(ly)) >> 31)) > 0x7ff00000)) {  // x or y is NaN
    return x + y;
  }
  if (((hx - 0x3ff00000) | lx) == 0) return atan(y);  // x=1.0
  m = ((hy >> 31) & 1) | ((hx >> 30) & 2);          // 2*sign(x)+sign(y)

  // when y = 0
  if ((iy | ly) == 0) {
    switch (m) {
      case 0:
      case 1:
        return y;  // atan(+-0,+anything)=+-0
      case 2:
        return pi + tiny;  // atan(+0,-anything) = pi
      case 3:
        return -pi - tiny;  // atan(-0,-anything) =-pi
    }
  }
  // when x = 0
  if ((ix | lx) == 0) return (hy < 0) ? -pi_o_2 - tiny : pi_o_2 + tiny;

  // when x is INF
  if (ix == 0x7ff00000) {
    if (iy == 0x7ff00000) {
      switch (m) {
        case 0:
          return pi_o_4 + tiny;  // atan(+INF,+INF)
        case 1:
          return -pi_o_4 - tiny;  // atan(-INF,+INF)
        case 2:
          return 3.0 * pi_o_4 + tiny;  // atan(+INF,-INF)
        case 3:
          return -3.0 * pi_o_4 - tiny;  // atan(-INF,-INF)
      }
    } else {
      switch (m) {
        case 0:
          return kZero;  // atan(+...,+INF)
        case 1:
          return -kZero;  // atan(-...,+INF)
        case 2:
          return pi + tiny;  // atan(+...,-INF)
        case 3:
          return -pi - tiny;  // atan(-...,-INF)
      }
    }
  }
  // when y is INF
  if (iy == 0x7ff00000) return (hy < 0) ? -pi_o_2 - tiny : pi_o_2 + tiny;

  // compute y/x
  k = (iy - ix) >> 20;
  if (k > 60) {  // |y/x| >  2**60
    z = pi_o_2 + 0.5 * pi_lo;
    m &= 1;
  } else if (hx < 0 && k < -60) {
    z = 0.0;  // 0 > |y|/x > -2**-60
  } else {
    z = atan(std::fabs(y / x));  // safe to do y/x
  }
  switch (m) {
    case 0:
      return z;  // atan(+,+)
    case 1:
      return -z;  // atan(-,+)
    case 2:
      return pi - (z - pi_lo);  // atan(+,-)
    default:  // case 3
      return (z - pi_lo) - pi;  // atan(-,-)
  }
}

// --------------------------------------------------------------------------------------------------------------
// asin / acos (e_asin.c, e_acos.c)

inline double asin(double x) {
  static const double pio2_hi = 1.57079632679489655800e+00;  // 0x3FF921FB, 0x54442D18
  static const double pio2_lo = 6.12323399573676603587e-17;  // 0x3C91A626, 0x33145C07
  static const double pio4_hi = 7.85398163397448278999e-01;  // 0x3FE921FB, 0x54442D18
  // coefficient for R(x^2)
  static const double pS0 = 1.66666666666666657415e-01;   // 0x3FC55555, 0x55555555
  static const double pS1 = -3.25565818622400915405e-01;  // 0xBFD4D612, 0x03EB6F7D
  static const double pS2 = 2.01212532134862925881e-01;   // 0x3FC9C155, 0x0E884455
  static const double pS3 = -4.00555345006794114027e-02;  // 0xBFA48228, 0xB5688F3B
  static const double pS4 = 7.91534994289814532176e-04;   // 0x3F49EFE0, 0x7501B288
  static const double pS5 = 3.47933107596021167570e-05;   // 0x3F023DE1, 0x0DFDF709
  static const double qS1 = -2.40339491173441421878e+00;  // 0xC0033A27, 0x1C8A2D4B
  static const double qS2 = 2.02094576023350569471e+00;   // 0x40002AE5, 0x9C598AC8
  static const double qS3 = -6.88283971605453293030e-01;  // 0xBFE6066C, 0x1B8D0159
  static const double qS4 = 7.70381505559019352791e-02;   // 0x3FB3B8C5, 0xB12E9282

  double t = 0.0, w, p, q, c, r, s;
  std::int32_t hx, ix;

  hx = high_word(x);
  ix = hx & 0x7fffffff;
  if (ix >= 0x3ff00000) {  // |x|>= 1
    std::uint32_t lx = low_word(x);
    if (((ix - 0x3ff00000) | lx) == 0) {  // asin(1)=+-pi/2 with inexact
      return x * pio2_hi + x * pio2_lo;
    }
    return (x - x) / (x - x);  // asin(|x|>1) is NaN
  } else if (ix < 0x3fe00000) {  // |x|<0.5
    if (ix < 0x3e400000) {  // if |x| < 2**-27
      if (kHuge + x > kOne) return x;  // return x with inexact if x!=0
    } else {
      t = x * x;
    }
    p = t * (pS0 + t * (pS1 + t * (pS2 + t * (pS3 + t * (pS4 + t * pS5)))));
    q = kOne + t * (qS1 + t * (qS2 + t * (qS3 + t * qS4)));
    w = p / q;
    return x + x * w;
  }
  // 1> |x|>= 0.5
  w = kOne - std::fabs(x);
  t = w * 0.5;
  p = t * (pS0 + t * (pS1 + t * (pS2 + t * (pS3 + t * (pS4 + t * pS5)))));
  q = kOne + t * (qS1 + t * (qS2 + t * (qS3 + t * qS4)));
  s = std::sqrt(t);
  if (ix >= 0x3FEF3333) {  // if |x| > 0.975
    w = p / q;
    t = pio2_hi - (2.0 * (s + s * w) - pio2_lo);
  } else {
    w = s;
    w = set_low_word(w, 0);
    c = (t - w * w) / (s + w);
    r = p / q;
    p = 2.0 * s * r - (pio2_lo - 2.0 * c);
    q = pio4_hi - 2.0 * w;
    t = pio4_hi - (p - q);
  }
  if (hx > 0) {
    return t;
  } else {
    return -t;
  }
}

inline double acos(double x) {
  static const double pio2_hi = 1.57079632679489655800e+00;  // 0x3FF921FB, 0x54442D18
  static const double pio2_lo = 6.12323399573676603587e-17;  // 0x3C91A626, 0x33145C07
  static const double pS0 = 1.66666666666666657415e-01;      // 0x3FC55555, 0x55555555
  static const double pS1 = -3.25565818622400915405e-01;     // 0xBFD4D612, 0x03EB6F7D
  static const double pS2 = 2.01212532134862925881e-01;      // 0x3FC9C155, 0x0E884455
  static const double pS3 = -4.00555345006794114027e-02;     // 0xBFA48228, 0xB5688F3B
  static const double pS4 = 7.91534994289814532176e-04;      // 0x3F49EFE0, 0x7501B288
  static const double pS5 = 3.47933107596021167570e-05;      // 0x3F023DE1, 0x0DFDF709
  static const double qS1 = -2.40339491173441421878e+00;     // 0xC0033A27, 0x1C8A2D4B
  static const double qS2 = 2.02094576023350569471e+00;      // 0x40002AE5, 0x9C598AC8
  static const double qS3 = -6.88283971605453293030e-01;     // 0xBFE6066C, 0x1B8D0159
  static const double qS4 = 7.70381505559019352791e-02;      // 0x3FB3B8C5, 0xB12E9282

  double z, p, q, r, w, s, c, df;
  std::int32_t hx, ix;

  hx = high_word(x);
  ix = hx & 0x7fffffff;
  if (ix >= 0x3ff00000) {  // |x| >= 1
    std::uint32_t lx = low_word(x);
    if (((ix - 0x3ff00000) | lx) == 0) {  // |x|==1
      if (hx > 0) {
        return 0.0;  // acos(1) = 0
      } else {
        return 3.14159265358979311600e+00 + 2.0 * pio2_lo;  // acos(-1)= pi
      }
    }
    return (x - x) / (x - x);  // acos(|x|>1) is NaN
  }
  if (ix < 0x3fe00000) {  // |x| < 0.5
    if (ix <= 0x3c600000) return pio2_hi + pio2_lo;  // if|x|<2**-57
    z = x * x;
    p = z * (pS0 + z * (pS1 + z * (pS2 + z * (pS3 + z * (pS4 + z * pS5)))));
    q = kOne + z * (qS1 + z * (qS2 + z * (qS3 + z * qS4)));
    r = p / q;
    return pio2_hi - (x - (pio2_lo - x * r));
  } else if (hx < 0) {  // x < -0.5
    z = (kOne + x) * 0.5;
    p = z * (pS0 + z * (pS1 + z * (pS2 + z * (pS3 + z * (pS4 + z * pS5)))));
    q = kOne + z * (qS1 + z * (qS2 + z * (qS3 + z * qS4)));
    s = std::sqrt(z);
    r = p / q;
    w = r * s - pio2_lo;
    return 3.14159265358979311600e+00 - 2.0 * (s + w);
  } else {  // x > 0.5
    z = (kOne - x) * 0.5;
    s = std::sqrt(z);
    df = s;
    df = set_low_word(df, 0);
    c = (z - df * df) / (s + df);
    p = z * (pS0 + z * (pS1 + z * (pS2 + z * (pS3 + z * (pS4 + z * pS5)))));
    q = kOne + z * (qS1 + z * (qS2 + z * (qS3 + z * qS4)));
    r = p / q;
    w = r * s + c;
    return 2.0 * (df + w);
  }
}

// --------------------------------------------------------------------------------------------------------------
// sinh / cosh / tanh (e_sinh.c, e_cosh.c, s_tanh.c)

inline double sinh(double x) {
  static const double shuge = 1.0e307;
  double t, h;
  std::int32_t ix, jx;
  std::uint32_t lx;

  // High word of |x|.
  jx = high_word(x);
  ix = jx & 0x7fffffff;

  // x is INF or NaN
  if (ix >= 0x7ff00000) return x + x;

  h = 0.5;
  if (jx < 0) h = -h;
  // |x| in [0,22], return sign(x)*0.5*(E+E/(E+1)))
  if (ix < 0x40360000) {  // |x|<22
    if (ix < 0x3e300000) {  // |x|<2**-28
      if (shuge + x > kOne) return x;  // sinh(tiny) = tiny with inexact
    }
    t = expm1(std::fabs(x));
    if (ix < 0x3ff00000) return h * (2.0 * t - t * t / (t + kOne));
    return h * (t + t / (t + kOne));
  }

  // |x| in [22, log(maxdouble)] return 0.5*exp(|x|)
  if (ix < 0x40862E42) return h * exp(std::fabs(x));

  // |x| in [log(maxdouble), overflowthresold]
  lx = low_word(x);
  if (ix < 0x408633CE || ((ix == 0x408633ce) && (lx <= 0x8fb9f87d))) {
    double w = exp(0.5 * std::fabs(x));
    t = h * w;
    return t * w;
  }

  // |x| > overflowthresold, sinh(x) overflow
  return x * shuge;
}

inline double cosh(double x) {
  static const double KCOSH_OVERFLOW = 710.4758600739439;
  std::int32_t ix;

  // High word of |x|.
  ix = high_word(x);
  ix &= 0x7fffffff;

  // |x| in [0,0.5*log2], return 1+expm1(|x|)^2/(2*exp(|x|))
  if (ix < 0x3fd62e43) {
    double t = expm1(std::fabs(x));
    double w = kOne + t;
    // for tiny arguments return 1.
    if (ix < 0x3c800000) return w;
    return kOne + (t * t) / (w + w);
  }

  // |x| in [0.5*log2, 22], return (exp(|x|)+1/exp(|x|)/2
  if (ix < 0x40360000) {
    double t = exp(std::fabs(x));
    return 0.5 * t + 0.5 / t;
  }

  // |x| in [22, log(maxdouble)], return half*exp(|x|)
  if (ix < 0x40862e42) return 0.5 * exp(std::fabs(x));

  // |x| in [log(maxdouble), overflowthreshold]
  if (std::fabs(x) <= KCOSH_OVERFLOW) {
    double w = exp(0.5 * std::fabs(x));
    double t = 0.5 * w;
    return t * w;
  }

  // x is INF or NaN
  if (ix >= 0x7ff00000) return x * x;

  // |x| > overflowthreshold.
  return kHuge * kHuge;
}

inline double tanh(double x) {
  static const double tiny = 1.0e-300;
  double t, z;
  std::int32_t jx, ix;

  jx = high_word(x);
  ix = jx & 0x7fffffff;

  // x is INF or NaN
  if (ix >= 0x7ff00000) {
    if (jx >= 0) {
      return kOne / x + kOne;  // tanh(+-inf)=+-1
    } else {
      return kOne / x - kOne;  // tanh(NaN) = NaN
    }
  }

  // |x| < 22
  if (ix < 0x40360000) {  // |x|<22
    if (ix < 0x3e300000) {  // |x|<2**-28
      if (kHuge + x > kOne) return x;  // tanh(tiny) = tiny with inexact
    }
    if (ix >= 0x3ff00000) {  // |x|>=1
      t = expm1(2.0 * std::fabs(x));
      z = kOne - 2.0 / (t + 2.0);
    } else {
      t = expm1(-2.0 * std::fabs(x));
      z = -t / (t + 2.0);
    }
  } else {
    // |x| >= 22, return +-1
    z = kOne - tiny;  // raise inexact flag
  }
  return (jx >= 0) ? z : -z;
}

// --------------------------------------------------------------------------------------------------------------
// asinh / acosh / atanh (s_asinh.c, e_acosh.c, e_atanh.c)

inline double asinh(double x) {
  static const double ln2 = 6.93147180559945286227e-01;  // 0x3FE62E42, 0xFEFA39EF
  double t, w;
  std::int32_t hx, ix;
  hx = high_word(x);
  ix = hx & 0x7fffffff;
  if (ix >= 0x7ff00000) return x + x;  // x is inf or NaN
  if (ix < 0x3e300000) {  // |x|<2**-28
    if (kHuge + x > kOne) return x;  // return x inexact except 0
  }
  if (ix > 0x41b00000) {  // |x| > 2**28
    w = log(std::fabs(x)) + ln2;
  } else if (ix > 0x40000000) {  // 2**28 > |x| > 2.0
    t = std::fabs(x);
    w = log(2.0 * t + kOne / (std::sqrt(x * x + kOne) + t));
  } else {  // 2.0 > |x| > 2**-28
    t = x * x;
    w = log1p(std::fabs(x) + t / (kOne + std::sqrt(kOne + t)));
  }
  if (hx > 0) {
    return w;
  } else {
    return -w;
  }
}

inline double acosh(double x) {
  static const double ln2 = 6.93147180559945286227e-01;  // 0x3FE62E42, 0xFEFA39EF
  double t;
  std::int32_t hx;
  std::uint32_t lx;
  hx = high_word(x);
  lx = low_word(x);
  if (hx < 0x3ff00000) {  // x < 1
    return (x - x) / (x - x);
  } else if (hx >= 0x41b00000) {  // x > 2**28
    if (hx >= 0x7ff00000) {  // x is inf of NaN
      return x + x;
    } else {
      return log(x) + ln2;  // acosh(huge)=log(2x)
    }
  } else if (((hx - 0x3ff00000) | lx) == 0) {
    return 0.0;  // acosh(1) = 0
  } else if (hx > 0x40000000) {  // 2**28 > x > 2
    t = x * x;
    return log(2.0 * x - kOne / (x + std::sqrt(t - kOne)));
  } else {  // 1<x<2
    t = x - kOne;
    return log1p(t + std::sqrt(2.0 * t + t * t));
  }
}

inline double atanh(double x) {
  double t;
  std::int32_t hx, ix;
  std::uint32_t lx;
  hx = high_word(x);
  lx = low_word(x);
  ix = hx & 0x7fffffff;
  if ((ix | ((lx | (-static_cast<std::int32_t>(lx))) >> 31)) > 0x3ff00000) return (x - x) / (x - x);  // |x|>1
  if (ix == 0x3ff00000) return x / kZero;
  if (ix < 0x3e300000 && (kHuge + x) > kZero) return x;  // x<2**-28
  x = set_high_word(x, ix);  // x <- |x|
  if (ix < 0x3fe00000) {  // x < 0.5
    t = x + x;
    t = 0.5 * log1p(t + t * x / (kOne - x));
  } else {
    t = 0.5 * log1p((x + x) / (kOne - x));
  }
  if (hx >= 0) {
    return t;
  } else {
    return -t;
  }
}

}  // namespace js::fdlibm
