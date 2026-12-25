// JS BigInt: arbitrary-precision signed integers (sign and magnitude in 32-bit limbs), with JS's semantics for
// division (truncating), remainder (sign of the dividend), shifts (>> rounds toward -Infinity) and the bitwise
// operators (on the infinite two's complement form). Number(b) rounds to nearest, ties to even.
#pragma once

#include "js_core.hpp"
#include "js_array.hpp"

namespace js {

class BigInt {
 public:
  bool neg = false;
  std::vector<std::uint32_t> mag;  // little-endian, no leading zero limbs; zero is empty

  BigInt() = default;
  BigInt(int v) : BigInt(static_cast<long long>(v)) {}
  BigInt(long long v) {
    unsigned long long u = v < 0 ? 0ull - static_cast<unsigned long long>(v) : static_cast<unsigned long long>(v);
    neg = v < 0;
    while (u) {
      mag.push_back(static_cast<std::uint32_t>(u));
      u >>= 32;
    }
  }
  // BigInt(number): the number must be an integer
  static BigInt from_number(double d) {
    if (!js::fp::isfinite(d) || std::trunc(d) != d) throw RangeError("The number " + js::to_string(d) + " cannot be converted to a BigInt because it is not an integer");
    BigInt r;
    r.neg = d < 0;
    double a = std::fabs(d);
    int e;
    double m = std::frexp(a, &e);  // a = m 2^e, m in [0.5, 1)
    if (a == 0) return r;
    auto mant = static_cast<unsigned long long>(std::ldexp(m, 53));  // integer, a = mant 2^(e - 53)
    r = BigInt(static_cast<long long>(mant));
    r.neg = d < 0;
    int shift = e - 53;
    return shift >= 0 ? r << shift : r >> -shift;
  }
  static BigInt from_string(const String& s) {
    BigInt r;
    bool negative = false;
    std::size_t i = 0;
    if (i < s.size() && (s[i] == '-' || s[i] == '+')) negative = s[i++] == '-';
    if (s.size() > i + 1 && s[i] == '0' && (s[i + 1] == 'x' || s[i + 1] == 'X')) {
      for (i += 2; i < s.size(); ++i) {
        char c = s[i];
        int d = c <= '9' ? c - '0' : (c | 32) - 'a' + 10;
        r = (r << 4) + BigInt(d);
      }
    } else {
      for (; i < s.size(); ++i) r = r * BigInt(10) + BigInt(s[i] - '0');
    }
    r.neg = negative && !r.mag.empty();
    return r;
  }

  bool is_zero() const { return mag.empty(); }
  void trim() {
    while (!mag.empty() && mag.back() == 0) mag.pop_back();
    if (mag.empty()) neg = false;
  }
  std::size_t bit_length() const {
    if (mag.empty()) return 0;
    std::size_t n = (mag.size() - 1) * 32;
    std::uint32_t top = mag.back();
    while (top) {
      ++n;
      top >>= 1;
    }
    return n;
  }
  bool bit(std::size_t i) const {
    std::size_t limb = i / 32;
    return limb < mag.size() && ((mag[limb] >> (i % 32)) & 1u);
  }

  static int cmp_mag(const std::vector<std::uint32_t>& a, const std::vector<std::uint32_t>& b) {
    if (a.size() != b.size()) return a.size() < b.size() ? -1 : 1;
    for (std::size_t i = a.size(); i-- > 0;)
      if (a[i] != b[i]) return a[i] < b[i] ? -1 : 1;
    return 0;
  }
  static std::vector<std::uint32_t> add_mag(const std::vector<std::uint32_t>& a, const std::vector<std::uint32_t>& b) {
    std::vector<std::uint32_t> r(std::max(a.size(), b.size()) + 1, 0);
    unsigned long long carry = 0;
    for (std::size_t i = 0; i < r.size(); ++i) {
      unsigned long long s = carry;
      if (i < a.size()) s += a[i];
      if (i < b.size()) s += b[i];
      r[i] = static_cast<std::uint32_t>(s);
      carry = s >> 32;
    }
    return r;
  }
  // a - b with |a| >= |b|
  static std::vector<std::uint32_t> sub_mag(const std::vector<std::uint32_t>& a, const std::vector<std::uint32_t>& b) {
    std::vector<std::uint32_t> r(a.size(), 0);
    long long borrow = 0;
    for (std::size_t i = 0; i < a.size(); ++i) {
      long long d = static_cast<long long>(a[i]) - borrow - (i < b.size() ? static_cast<long long>(b[i]) : 0);
      borrow = d < 0;
      if (d < 0) d += 4294967296ll;
      r[i] = static_cast<std::uint32_t>(d);
    }
    return r;
  }

  friend BigInt operator-(const BigInt& a) {
    BigInt r = a;
    if (!r.is_zero()) r.neg = !r.neg;
    return r;
  }
  friend BigInt operator+(const BigInt& a, const BigInt& b) {
    BigInt r;
    if (a.neg == b.neg) {
      r.mag = add_mag(a.mag, b.mag);
      r.neg = a.neg;
    } else if (cmp_mag(a.mag, b.mag) >= 0) {
      r.mag = sub_mag(a.mag, b.mag);
      r.neg = a.neg;
    } else {
      r.mag = sub_mag(b.mag, a.mag);
      r.neg = b.neg;
    }
    r.trim();
    return r;
  }
  friend BigInt operator-(const BigInt& a, const BigInt& b) { return a + (-b); }
  friend BigInt operator*(const BigInt& a, const BigInt& b) {
    BigInt r;
    if (a.is_zero() || b.is_zero()) return r;
    r.mag.assign(a.mag.size() + b.mag.size(), 0);
    for (std::size_t i = 0; i < a.mag.size(); ++i) {
      unsigned long long carry = 0;
      for (std::size_t j = 0; j < b.mag.size(); ++j) {
        unsigned long long cur = r.mag[i + j] + static_cast<unsigned long long>(a.mag[i]) * b.mag[j] + carry;
        r.mag[i + j] = static_cast<std::uint32_t>(cur);
        carry = cur >> 32;
      }
      std::size_t k = i + b.mag.size();
      while (carry) {
        unsigned long long cur = r.mag[k] + carry;
        r.mag[k++] = static_cast<std::uint32_t>(cur);
        carry = cur >> 32;
      }
    }
    r.neg = a.neg != b.neg;
    r.trim();
    return r;
  }
  // Truncating division and remainder of the magnitudes (shift-subtract)
  static void divmod_mag(const BigInt& a, const BigInt& b, BigInt& q, BigInt& r) {
    if (b.is_zero()) throw RangeError("Division by zero");
    q = BigInt();
    r = BigInt();
    BigInt bm = b;
    bm.neg = false;
    std::size_t n = a.bit_length();
    q.mag.assign(a.mag.size(), 0);
    for (std::size_t i = n; i-- > 0;) {
      r = r << 1;
      if (a.bit(i)) {
        if (r.mag.empty()) r.mag.push_back(0);
        r.mag[0] |= 1u;
      }
      if (cmp_mag(r.mag, bm.mag) >= 0) {
        r.mag = sub_mag(r.mag, bm.mag);
        r.trim();
        q.mag[i / 32] |= 1u << (i % 32);
      }
    }
    q.trim();
  }
  friend BigInt operator/(const BigInt& a, const BigInt& b) {
    BigInt q, r;
    divmod_mag(a, b, q, r);
    q.neg = !q.is_zero() && a.neg != b.neg;
    return q;
  }
  friend BigInt operator%(const BigInt& a, const BigInt& b) {
    BigInt q, r;
    divmod_mag(a, b, q, r);
    r.neg = !r.is_zero() && a.neg;
    return r;
  }
  friend BigInt operator<<(const BigInt& a, long long n) {
    if (n < 0) return a >> -n;
    if (a.is_zero()) return a;
    BigInt r;
    std::size_t limbs = static_cast<std::size_t>(n / 32), bits = static_cast<std::size_t>(n % 32);
    r.mag.assign(limbs, 0);
    std::uint32_t carry = 0;
    for (std::uint32_t l : a.mag) {
      r.mag.push_back(bits ? (l << bits) | carry : l);
      carry = bits ? l >> (32 - bits) : 0;
    }
    if (carry) r.mag.push_back(carry);
    r.neg = a.neg;
    r.trim();
    return r;
  }
  // >> is floor(a / 2^n)
  friend BigInt operator>>(const BigInt& a, long long n) {
    if (n < 0) return a << -n;
    if (a.is_zero()) return a;
    std::size_t limbs = static_cast<std::size_t>(n / 32), bits = static_cast<std::size_t>(n % 32);
    bool lost = false;
    for (std::size_t i = 0; i < std::min(limbs, a.mag.size()); ++i) lost |= a.mag[i] != 0;
    if (limbs < a.mag.size() && bits) lost |= (a.mag[limbs] & ((1u << bits) - 1)) != 0;
    BigInt r;
    for (std::size_t i = limbs; i < a.mag.size(); ++i) {
      std::uint32_t lo = a.mag[i] >> bits;
      std::uint32_t hi = bits && i + 1 < a.mag.size() ? a.mag[i + 1] << (32 - bits) : 0;
      r.mag.push_back(lo | hi);
    }
    r.neg = a.neg;
    r.trim();
    if (a.neg && lost) r = r - BigInt(1);
    return r;
  }
  friend BigInt operator<<(const BigInt& a, const BigInt& n) { return a << n.to_ll(); }
  friend BigInt operator>>(const BigInt& a, const BigInt& n) { return a >> n.to_ll(); }

  // Two's complement limbs of the given width
  std::vector<std::uint32_t> twos(std::size_t width) const {
    std::vector<std::uint32_t> v(width, 0);
    for (std::size_t i = 0; i < mag.size() && i < width; ++i) v[i] = mag[i];
    if (neg) {
      unsigned long long carry = 1;
      for (auto& l : v) {
        unsigned long long s = static_cast<unsigned long long>(static_cast<std::uint32_t>(~l)) + carry;
        l = static_cast<std::uint32_t>(s);
        carry = s >> 32;
      }
    }
    return v;
  }
  static BigInt from_twos(std::vector<std::uint32_t> v) {
    BigInt r;
    bool negative = !v.empty() && (v.back() >> 31);
    if (negative) {
      unsigned long long carry = 1;
      for (auto& l : v) {
        unsigned long long s = static_cast<unsigned long long>(static_cast<std::uint32_t>(~l)) + carry;
        l = static_cast<std::uint32_t>(s);
        carry = s >> 32;
      }
    }
    r.mag = std::move(v);
    r.neg = negative;
    r.trim();
    return r;
  }
  // BigInt.asIntN(bits, x) / asUintN: x modulo 2^bits, signed or unsigned
  static BigInt asUintN(double bits, const BigInt& x) {
    std::size_t n = static_cast<std::size_t>(bits);
    std::size_t w = (n + 31) / 32 + 1;
    auto v = x.twos(w);
    for (std::size_t i = 0; i < w; ++i) {
      std::size_t lo = i * 32;
      if (lo >= n) v[i] = 0;
      else if (lo + 32 > n) v[i] &= (n - lo == 32) ? 0xFFFFFFFFu : ((1u << (n - lo)) - 1);
    }
    v.push_back(0);  // (non-negative)
    return from_twos(std::move(v));
  }
  static BigInt asIntN(double bits, const BigInt& x) {
    std::size_t n = static_cast<std::size_t>(bits);
    if (n == 0) return BigInt(0LL);
    BigInt u = asUintN(bits, x);
    // the top bit set: subtract 2^n
    BigInt half = from_twos([&] {
      std::vector<std::uint32_t> t((n - 1) / 32 + 2, 0);
      t[(n - 1) / 32] = 1u << ((n - 1) % 32);
      return t;
    }());
    if (!(u < half)) {
      BigInt two_n = half + half;
      return u - two_n;
    }
    return u;
  }
  template <class Op>
  static BigInt bitwise(const BigInt& a, const BigInt& b, Op op) {
    std::size_t w = std::max(a.mag.size(), b.mag.size()) + 1;
    auto x = a.twos(w), y = b.twos(w);
    for (std::size_t i = 0; i < w; ++i) x[i] = op(x[i], y[i]);
    return from_twos(std::move(x));
  }
  friend BigInt operator&(const BigInt& a, const BigInt& b) { return bitwise(a, b, [](std::uint32_t x, std::uint32_t y) { return x & y; }); }
  friend BigInt operator|(const BigInt& a, const BigInt& b) { return bitwise(a, b, [](std::uint32_t x, std::uint32_t y) { return x | y; }); }
  friend BigInt operator^(const BigInt& a, const BigInt& b) { return bitwise(a, b, [](std::uint32_t x, std::uint32_t y) { return x ^ y; }); }
  friend BigInt operator~(const BigInt& a) { return -a - BigInt(1); }

  BigInt& operator+=(const BigInt& b) { return *this = *this + b; }
  BigInt& operator-=(const BigInt& b) { return *this = *this - b; }
  BigInt& operator*=(const BigInt& b) { return *this = *this * b; }
  BigInt& operator/=(const BigInt& b) { return *this = *this / b; }
  BigInt& operator%=(const BigInt& b) { return *this = *this % b; }
  BigInt& operator|=(const BigInt& b) { return *this = *this | b; }
  BigInt& operator&=(const BigInt& b) { return *this = *this & b; }
  BigInt& operator^=(const BigInt& b) { return *this = *this ^ b; }
  BigInt& operator<<=(const BigInt& b) { return *this = *this << b; }
  BigInt& operator>>=(const BigInt& b) { return *this = *this >> b; }
  BigInt& operator++() { return *this = *this + BigInt(1); }
  BigInt& operator--() { return *this = *this - BigInt(1); }
  BigInt operator++(int) {
    BigInt old = *this;
    ++*this;
    return old;
  }
  BigInt operator--(int) {
    BigInt old = *this;
    --*this;
    return old;
  }

  static int cmp(const BigInt& a, const BigInt& b) {
    if (a.neg != b.neg) return a.neg ? -1 : 1;
    int c = cmp_mag(a.mag, b.mag);
    return a.neg ? -c : c;
  }
  friend bool operator==(const BigInt& a, const BigInt& b) { return cmp(a, b) == 0; }
  friend bool operator!=(const BigInt& a, const BigInt& b) { return cmp(a, b) != 0; }
  friend bool operator<(const BigInt& a, const BigInt& b) { return cmp(a, b) < 0; }
  friend bool operator<=(const BigInt& a, const BigInt& b) { return cmp(a, b) <= 0; }
  friend bool operator>(const BigInt& a, const BigInt& b) { return cmp(a, b) > 0; }
  friend bool operator>=(const BigInt& a, const BigInt& b) { return cmp(a, b) >= 0; }

  long long to_ll() const {
    unsigned long long u = 0;
    for (std::size_t i = std::min<std::size_t>(mag.size(), 2); i-- > 0;) u = (u << 32) | mag[i];
    return neg ? -static_cast<long long>(u) : static_cast<long long>(u);
  }
  // Number(b): correctly rounded (to nearest, ties to even)
  double to_number() const {
    std::size_t L = bit_length();
    if (L == 0) return 0;
    double r;
    if (L <= 64) {
      unsigned long long u = 0;
      for (std::size_t i = mag.size(); i-- > 0;) u = (u << 32) | mag[i];
      if (L <= 53) r = static_cast<double>(u);
      else {
        // keep 53 bits, round half to even on the rest
        int drop = static_cast<int>(L - 53);
        unsigned long long top = u >> drop, rest = u & ((1ull << drop) - 1), half = 1ull << (drop - 1);
        if (rest > half || (rest == half && (top & 1))) ++top;
        r = std::ldexp(static_cast<double>(top), drop);
      }
    } else {
      if (L > 1024) return neg ? -Infinity : Infinity;
      std::size_t drop = L - 53;
      unsigned long long top = 0;
      for (std::size_t i = L; i-- > drop;) top = (top << 1) | (bit(i) ? 1u : 0u);
      bool halfBit = bit(drop - 1);
      bool sticky = false;
      for (std::size_t i = 0; i + 1 < drop && !sticky; ++i) sticky = bit(i);
      if (halfBit && (sticky || (top & 1))) ++top;
      r = std::ldexp(static_cast<double>(top), static_cast<int>(drop));
    }
    return neg ? -r : r;
  }
  String to_string() const {
    if (is_zero()) return "0";
    BigInt a = *this;
    a.neg = false;
    String digits;
    BigInt ten(1000000000);
    while (!a.is_zero()) {
      BigInt q, r;
      divmod_mag(a, ten, q, r);
      long long chunk = r.to_ll();
      String part = std::to_string(chunk);
      if (!q.is_zero()) part = String(9 - part.size(), '0') + part;
      digits = part + digits;
      a = q;
    }
    return (neg ? "-" : "") + digits;
  }
};

inline String to_string(const BigInt& b) { return b.to_string(); }
inline bool truthy(const BigInt& b) { return !b.is_zero(); }
inline double to_number(const BigInt& b) { return b.to_number(); }
// The mixed comparisons a < b of a BigInt and a number
inline int cmp_mixed(const BigInt& a, double b) {
  if (js::fp::isnan(b)) return 2;
  if (js::fp::isinf(b)) return b > 0 ? -1 : 1;
  double fb = std::floor(b);
  int c = BigInt::cmp(a, BigInt::from_number(fb));
  if (c != 0) return c;
  return fb == b ? 0 : -1;
}
inline bool operator<(const BigInt& a, double b) { return cmp_mixed(a, b) == -1; }
inline bool operator>(const BigInt& a, double b) { return cmp_mixed(a, b) == 1; }
inline bool operator<=(const BigInt& a, double b) { int c = cmp_mixed(a, b); return c == -1 || c == 0; }
inline bool operator>=(const BigInt& a, double b) { int c = cmp_mixed(a, b); return c == 1 || c == 0; }
inline bool operator<(double a, const BigInt& b) { return b > a; }
inline bool operator>(double a, const BigInt& b) { return b < a; }
inline bool operator<=(double a, const BigInt& b) { return b >= a; }
inline bool operator>=(double a, const BigInt& b) { return b <= a; }
// BigInt ** BigInt
inline BigInt pow(const BigInt& base, const BigInt& e) {
  if (e.neg) throw RangeError("Exponent must be non-negative");
  BigInt r(1), b = base;
  long long n = e.to_ll();
  while (n) {
    if (n & 1) r = r * b;
    b = b * b;
    n >>= 1;
  }
  return r;
}

// ---------------------------------------------------------------------------------------------------------------
// ArrayBuffer and DataView (big-endian by default, as JS)

// (ArrayBuffer is in js_array.hpp, next to the typed arrays that view it)
class DataView {
 public:
  ArrayBuffer buf;
  std::size_t off_ = 0, len_ = 0;  // byteOffset, byteLength
  DataView() = default;
  // new DataView(buffer, byteOffset?, byteLength?)
  explicit DataView(const ArrayBuffer& b, double byteOffset = 0, Opt<double> byteLength = std::nullopt) : buf(b) {
    std::size_t o = index_of_number(byteOffset);
    if (o == npos || o > b.size()) throw RangeError("Start offset " + to_string(byteOffset) + " is outside the bounds of the buffer");
    off_ = o;
    if (!byteLength) len_ = b.size() - o;
    else {
      std::size_t k = index_of_number(*byteLength);
      if (k == npos || o + k > b.size()) throw RangeError("Invalid DataView length " + to_string(*byteLength));
      len_ = k;
    }
  }
  ArrayBuffer buffer() const { return buf; }
  double byteOffset() const { return static_cast<double>(off_); }
  double byteLength() const { return static_cast<double>(len_); }
  std::size_t offset_of(double off, std::size_t n) const {
    std::size_t o = index_of_number(off);
    if (o == npos || o + n > len_) throw RangeError("Offset is outside the bounds of the DataView");
    return off_ + o;
  }
  template <class T>
  T read(double off, bool little) const {
    T v;
    unsigned char tmp[sizeof(T)];
    std::size_t o = offset_of(off, sizeof(T));
    for (std::size_t i = 0; i < sizeof(T); ++i) tmp[i] = (*buf.bytes)[o + (little ? i : sizeof(T) - 1 - i)];
    std::memcpy(&v, tmp, sizeof(T));
    return v;
  }
  template <class T>
  void write(double off, T v, bool little) const {
    unsigned char tmp[sizeof(T)];
    std::memcpy(tmp, &v, sizeof(T));
    std::size_t o = offset_of(off, sizeof(T));
    for (std::size_t i = 0; i < sizeof(T); ++i) (*buf.bytes)[o + (little ? i : sizeof(T) - 1 - i)] = tmp[i];
  }
  void setFloat64(double off, double v, Opt<bool> little = std::nullopt) const { write<double>(off, v, little.value_or(false)); }
  double getFloat64(double off, Opt<bool> little = std::nullopt) const { return read<double>(off, little.value_or(false)); }
  void setUint32(double off, double v, Opt<bool> little = std::nullopt) const { write<std::uint32_t>(off, toUint32(v), little.value_or(false)); }
  double getUint32(double off, Opt<bool> little = std::nullopt) const { return read<std::uint32_t>(off, little.value_or(false)); }
  void setInt32(double off, double v, Opt<bool> little = std::nullopt) const { write<std::int32_t>(off, toInt32(v), little.value_or(false)); }
  double getInt32(double off, Opt<bool> little = std::nullopt) const { return read<std::int32_t>(off, little.value_or(false)); }
  void setUint16(double off, double v, Opt<bool> little = std::nullopt) const { write<std::uint16_t>(off, static_cast<std::uint16_t>(toUint32(v)), little.value_or(false)); }
  double getUint16(double off, Opt<bool> little = std::nullopt) const { return read<std::uint16_t>(off, little.value_or(false)); }
  void setInt16(double off, double v, Opt<bool> little = std::nullopt) const { write<std::int16_t>(off, static_cast<std::int16_t>(toInt32(v)), little.value_or(false)); }
  double getInt16(double off, Opt<bool> little = std::nullopt) const { return read<std::int16_t>(off, little.value_or(false)); }
  void setUint8(double off, double v, Opt<bool> = std::nullopt) const { write<std::uint8_t>(off, static_cast<std::uint8_t>(toUint32(v)), false); }
  double getUint8(double off, Opt<bool> = std::nullopt) const { return read<std::uint8_t>(off, false); }
  void setInt8(double off, double v, Opt<bool> = std::nullopt) const { write<std::int8_t>(off, static_cast<std::int8_t>(toInt32(v)), false); }
  double getInt8(double off, Opt<bool> = std::nullopt) const { return read<std::int8_t>(off, false); }
  void setFloat32(double off, double v, Opt<bool> little = std::nullopt) const { write<float>(off, static_cast<float>(v), little.value_or(false)); }
  double getFloat32(double off, Opt<bool> little = std::nullopt) const { return read<float>(off, little.value_or(false)); }
  void setBigInt64(double off, const BigInt& v, Opt<bool> little = std::nullopt) const {
    auto w = v.twos(2);
    write<std::uint64_t>(off, (static_cast<std::uint64_t>(w[1]) << 32) | w[0], little.value_or(false));
  }
  BigInt getBigInt64(double off, Opt<bool> little = std::nullopt) const {
    std::uint64_t u = read<std::uint64_t>(off, little.value_or(false));
    return BigInt::from_twos({static_cast<std::uint32_t>(u), static_cast<std::uint32_t>(u >> 32)});
  }
  void setBigUint64(double off, const BigInt& v, Opt<bool> little = std::nullopt) const {
    auto w = v.twos(2);
    write<std::uint64_t>(off, (static_cast<std::uint64_t>(w[1]) << 32) | w[0], little.value_or(false));
  }
  BigInt getBigUint64(double off, Opt<bool> little = std::nullopt) const {
    std::uint64_t u = read<std::uint64_t>(off, little.value_or(false));
    BigInt r;
    r.mag = {static_cast<std::uint32_t>(u), static_cast<std::uint32_t>(u >> 32)};
    r.trim();
    return r;
  }
};

// BigInt(x) of a number | bigint (emit.mjs): the bigint itself, or the number's (a RangeError for a fraction)
template <class... A>
BigInt to_bigint(const std::variant<A...>& x) {
  return std::visit([](const auto& a) -> BigInt {
    using X = std::decay_t<decltype(a)>;
    if constexpr (std::is_same_v<X, BigInt>) return a;
    else if constexpr (std::is_same_v<X, double>) return BigInt::from_number(a);
    else if constexpr (std::is_same_v<X, String>) return BigInt::from_string(a);
    else throw TypeError("Cannot convert the value to a BigInt");
  }, x);
}

}  // namespace js
