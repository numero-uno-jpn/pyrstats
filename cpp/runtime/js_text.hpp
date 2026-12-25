// Text and time: TextDecoder (utf-8, windows-1252, shift_jis, euc-jp: the encodings rStats.js's io/ reads, with
// Node's own byte -> character tables, see js_encodings_table.hpp), String.fromCharCode / fromCodePoint, Date (UTC
// only: rStats.js uses the UTC getters and Date.UTC), and the .buffer / .byteOffset / .byteLength of the views.
#pragma once

#include "js_value.hpp"
#include "js_encodings_table.hpp"

namespace js {

// ---------------------------------------------------------------------------------------------------------------
// UTF-8 output of code points (strings are UTF-8 byte strings)

inline void append_code_point(String& out, std::uint32_t c) {
  if (c < 0x80) out += static_cast<char>(c);
  else if (c < 0x800) {
    out += static_cast<char>(0xC0 | (c >> 6));
    out += static_cast<char>(0x80 | (c & 0x3F));
  } else if (c < 0x10000) {
    out += static_cast<char>(0xE0 | (c >> 12));
    out += static_cast<char>(0x80 | ((c >> 6) & 0x3F));
    out += static_cast<char>(0x80 | (c & 0x3F));
  } else {
    out += static_cast<char>(0xF0 | (c >> 18));
    out += static_cast<char>(0x80 | ((c >> 12) & 0x3F));
    out += static_cast<char>(0x80 | ((c >> 6) & 0x3F));
    out += static_cast<char>(0x80 | (c & 0x3F));
  }
}
// UTF-16 code units to UTF-8 (a surrogate pair is one code point; a lone surrogate is kept as its 3-byte form)
inline String from_code_units(const std::vector<std::uint16_t>& u) {
  String out;
  for (std::size_t i = 0; i < u.size(); ++i) {
    std::uint32_t c = u[i];
    if (c >= 0xD800 && c <= 0xDBFF && i + 1 < u.size() && u[i + 1] >= 0xDC00 && u[i + 1] <= 0xDFFF) {
      c = 0x10000 + ((c - 0xD800) << 10) + (u[i + 1] - 0xDC00);
      ++i;
    }
    append_code_point(out, c);
  }
  return out;
}
// String.fromCharCode(...codes): each argument ToUint16
template <class... A>
String String_fromCharCode(const A&... a) {
  std::vector<std::uint16_t> u;
  (u.push_back(static_cast<std::uint16_t>(toUint32(to_number(a)))), ...);
  return from_code_units(u);
}
template <class Src>
String String_fromCharCode_of(const Src& src) {
  std::vector<std::uint16_t> u;
  for (double d : elements_of<double>(src)) u.push_back(static_cast<std::uint16_t>(toUint32(d)));
  return from_code_units(u);
}
template <class... A>
String String_fromCodePoint(const A&... a) {
  String out;
  auto one = [&](double d) {
    if (!(d >= 0 && d <= 0x10FFFF) || std::trunc(d) != d) throw RangeError("Invalid code point " + to_string(d));
    append_code_point(out, static_cast<std::uint32_t>(d));
  };
  (one(to_number(a)), ...);
  return out;
}
template <class Src>
String String_fromCodePoint_of(const Src& src) {
  String out;
  for (double d : elements_of<double>(src)) {
    if (!(d >= 0 && d <= 0x10FFFF) || std::trunc(d) != d) throw RangeError("Invalid code point " + to_string(d));
    append_code_point(out, static_cast<std::uint32_t>(d));
  }
  return out;
}

// ---------------------------------------------------------------------------------------------------------------
// The bytes of a view: a typed array (its bytes, not its numbers), a DataView, an ArrayBuffer, or those inside a
// dynamic value / optional / union

struct ByteSpan {
  const unsigned char* p = nullptr;
  std::size_t n = 0;
};
template <class T>
ByteSpan bytes_of(const T& x) {
  using X = bare_t<T>;
  if constexpr (is_typed_array_v<X>) return {x.bytes_->data() + x.boff_, x.len_ * X::BYTES};
  else if constexpr (std::is_same_v<X, BigInt64Array>) return {x.bytes_->data() + x.boff_, x.len_ * 8};
  else if constexpr (std::is_same_v<X, DataView>) return {x.buf.data() + x.off_, x.len_};
  else if constexpr (std::is_same_v<X, ArrayBuffer>) return {x.data(), x.size()};
  else if constexpr (std::is_same_v<X, Undefined>) return {};
  else if constexpr (is_optional_v<X>) return x ? bytes_of(*x) : ByteSpan{};
  else if constexpr (is_variant_v<X>) return std::visit([](const auto& a) { return bytes_of(a); }, x);
  else if constexpr (std::is_same_v<X, Value>) {
    if (x.template is<Uint8Array>()) return bytes_of(x.template as<Uint8Array>());
    if (x.template is<Float64Array>()) return bytes_of(x.template as<Float64Array>());
    if (x.template is<Undefined>()) return {};
    throw TypeError("The \"input\" argument must be an instance of ArrayBuffer or ArrayBufferView");
  } else throw TypeError("The \"input\" argument must be an instance of ArrayBuffer or ArrayBufferView");
}

// x.buffer, x.byteOffset, x.byteLength
template <class T>
ArrayBuffer buffer_of(const T& x) {
  using X = bare_t<T>;
  if constexpr (is_typed_array_v<X> || std::is_same_v<X, DataView> || std::is_same_v<X, BigInt64Array>) return x.buffer();
  else if constexpr (std::is_same_v<X, ArrayBuffer>) return x;
  else if constexpr (is_optional_v<X>) {
    if (!x) throw TypeError("Cannot read properties of undefined (reading 'buffer')");
    return buffer_of(*x);
  } else if constexpr (is_variant_v<X>) return std::visit([](const auto& a) { return buffer_of(a); }, x);
  else if constexpr (std::is_same_v<X, Value>) {
    if (x.template is<Uint8Array>()) return x.template as<Uint8Array>().buffer();
    if (x.template is<Float64Array>()) return x.template as<Float64Array>().buffer();
    throw TypeError("Cannot read properties of a value that is not a view (reading 'buffer')");
  } else throw TypeError("Cannot read properties of a value that is not a view (reading 'buffer')");
}
template <class T>
double byte_offset_of(const T& x) {
  using X = bare_t<T>;
  if constexpr (is_typed_array_v<X> || std::is_same_v<X, DataView> || std::is_same_v<X, BigInt64Array>) return x.byteOffset();
  else if constexpr (std::is_same_v<X, ArrayBuffer>) return NaN;  // (an ArrayBuffer has no byteOffset: undefined)
  else if constexpr (is_optional_v<X>) {
    if (!x) throw TypeError("Cannot read properties of undefined (reading 'byteOffset')");
    return byte_offset_of(*x);
  } else if constexpr (is_variant_v<X>) return std::visit([](const auto& a) { return byte_offset_of(a); }, x);
  else if constexpr (std::is_same_v<X, Value>) {
    if (x.template is<Uint8Array>()) return x.template as<Uint8Array>().byteOffset();
    if (x.template is<Float64Array>()) return x.template as<Float64Array>().byteOffset();
    return NaN;
  } else return NaN;
}
template <class T>
double byte_length_of(const T& x) {
  using X = bare_t<T>;
  if constexpr (is_typed_array_v<X> || std::is_same_v<X, DataView> || std::is_same_v<X, BigInt64Array> || std::is_same_v<X, ArrayBuffer>) return x.byteLength();
  else if constexpr (is_optional_v<X>) {
    if (!x) throw TypeError("Cannot read properties of undefined (reading 'byteLength')");
    return byte_length_of(*x);
  } else if constexpr (is_variant_v<X>) return std::visit([](const auto& a) { return byte_length_of(a); }, x);
  else if constexpr (std::is_same_v<X, Value>) {
    if (x.template is<Uint8Array>()) return x.template as<Uint8Array>().byteLength();
    if (x.template is<Float64Array>()) return x.template as<Float64Array>().byteLength();
    return NaN;
  } else return NaN;
}

// ---------------------------------------------------------------------------------------------------------------
// TextDecoder

class TextDecoder {
 public:
  enum Kind { UTF8, WINDOWS_1252, SHIFT_JIS, EUC_JP, UTF16LE, UTF16BE, ISO2022JP };
  Kind kind = UTF8;
  bool fatal = false, ignoreBOM = false;

  TextDecoder() = default;
  // new TextDecoder(label): the WHATWG labels of the four encodings; any other label is Node's RangeError
  explicit TextDecoder(const String& label) : kind(kind_of(label)) {}
  explicit TextDecoder(const char* label) : kind(kind_of(label)) {}
  template <class O>
  TextDecoder(const String& label, const O& options) : kind(kind_of(label)) {
    Value o = to_value(options);
    if (o.is<Dict<Value>>()) {
      fatal = truthy(o.as<Dict<Value>>().get("fatal"));
      ignoreBOM = truthy(o.as<Dict<Value>>().get("ignoreBOM"));
    }
  }
  explicit TextDecoder(const Opt<String>& label) : kind(label ? kind_of(*label) : UTF8) {}

  static Kind kind_of(String label) {
    // (ASCII whitespace trimmed, ASCII lower-cased, as the Encoding standard's "get an encoding")
    auto ws = [](char c) { return c == ' ' || c == '\t' || c == '\n' || c == '\f' || c == '\r'; };
    std::size_t a = 0, b = label.size();
    while (a < b && ws(label[a])) ++a;
    while (b > a && ws(label[b - 1])) --b;
    label = label.substr(a, b - a);
    for (char& c : label)
      if (c >= 'A' && c <= 'Z') c = static_cast<char>(c + 32);
    static const char* const utf8[] = {"unicode-1-1-utf-8", "unicode11utf8", "unicode20utf8", "utf-8", "utf8", "x-unicode20utf8"};
    static const char* const w1252[] = {"ansi_x3.4-1968", "ascii", "cp1252", "cp819", "csisolatin1", "ibm819", "iso-8859-1", "iso-ir-100", "iso8859-1",
                                        "iso88591", "iso_8859-1", "iso_8859-1:1987", "l1", "latin1", "us-ascii", "windows-1252", "x-cp1252"};
    static const char* const sjis[] = {"csshiftjis", "ms932", "ms_kanji", "shift-jis", "shift_jis", "sjis", "windows-31j", "x-sjis"};
    static const char* const eucjp[] = {"cseucpkdfmtjapanese", "euc-jp", "x-euc-jp"};
    static const char* const u16le[] = {"csunicode", "iso-10646-ucs-2", "ucs-2", "unicode", "unicodefeff", "utf-16", "utf-16le"};
    static const char* const u16be[] = {"unicodefffe", "utf-16be"};
    static const char* const jis[] = {"csiso2022jp", "iso-2022-jp"};
    auto in = [&](const auto& list) {
      for (const char* l : list)
        if (label == l) return true;
      return false;
    };
    if (in(utf8)) return UTF8;
    if (in(w1252)) return WINDOWS_1252;
    if (in(sjis)) return SHIFT_JIS;
    if (in(eucjp)) return EUC_JP;
    if (in(u16le)) return UTF16LE;
    if (in(u16be)) return UTF16BE;
    if (in(jis)) return ISO2022JP;
    // (the other WHATWG encodings are not implemented here: they are reported as unknown)
    throw RangeError("The \"" + label + "\" encoding is not supported");
  }
  String encoding() const {
    switch (kind) {
      case UTF8: return "utf-8";
      case WINDOWS_1252: return "windows-1252";
      case SHIFT_JIS: return "shift_jis";
      case UTF16LE: return "utf-16le";
      case UTF16BE: return "utf-16be";
      case ISO2022JP: return "iso-2022-jp";
      default: return "euc-jp";
    }
  }

  template <class T>
  String decode(const T& x) const {
    ByteSpan b = bytes_of(x);
    return decode_bytes(b.p, b.n);
  }
  String decode() const { return String(); }

  String decode_bytes(const unsigned char* p, std::size_t n) const {
    switch (kind) {
      case UTF8: return utf8(p, n);
      case WINDOWS_1252: {
        String out;
        for (std::size_t i = 0; i < n; ++i) append_code_point(out, enc::WINDOWS_1252[p[i]]);
        return out;
      }
      case SHIFT_JIS: return multibyte(p, n, enc::SJIS_SINGLE, enc::SJIS_LEAD, &enc::SJIS_PAIRS[0], nullptr);
      case UTF16LE: return utf16(p, n, false);
      case UTF16BE: return utf16(p, n, true);
      case ISO2022JP: return iso2022jp(p, n);
      default: return multibyte(p, n, enc::EUCJP_SINGLE, enc::EUCJP_LEAD, &enc::EUCJP_PAIRS[0], enc::EUCJP_TRIPLES);
    }
  }

 private:
  // The WHATWG utf-16le / utf-16be decoders (readDelim's "UTF-16" and byte-order-marked bytes): a leading BOM is
  // dropped unless ignoreBOM, a lone surrogate or an odd last byte is U+FFFD (fatal: a TypeError)
  String utf16(const unsigned char* p, std::size_t n, bool be) const {
    String out;
    out.reserve(n);
    auto unit = [&](std::size_t i) -> unsigned { return be ? (p[i] << 8) | p[i + 1] : p[i] | (p[i + 1] << 8); };
    std::size_t i = 0;
    if (!ignoreBOM && n >= 2 && unit(0) == 0xFEFF) i = 2;
    auto bad = [&]() {
      if (fatal) throw TypeError("The encoded data was not valid for encoding " + encoding());
      append_code_point(out, 0xFFFD);
    };
    while (i + 1 < n) {
      unsigned u = unit(i);
      i += 2;
      if (u >= 0xD800 && u < 0xDC00) {
        if (i + 1 < n && unit(i) >= 0xDC00 && unit(i) < 0xE000) {
          append_code_point(out, 0x10000 + ((u - 0xD800) << 10) + (unit(i) - 0xDC00));
          i += 2;
        } else bad();
      } else if (u >= 0xDC00 && u < 0xE000) bad();
      else append_code_point(out, u);
    }
    if (i < n) bad();
    return out;
  }
  // The WHATWG iso-2022-jp decoder (readCsv's detection of JIS bytes): ESC ( B ASCII, ESC ( J JIS X 0201 Roman, ESC ( I
  // katakana, ESC $ @ / ESC $ B JIS X 0208, whose pairs are read through the Shift_JIS table (the same JIS X 0208
  // characters at the Shift_JIS bytes of each pair). An invalid byte or pair is U+FFFD
  String iso2022jp(const unsigned char* p, std::size_t n) const {
    enum { ASCII, ROMAN, KATAKANA, LEAD } st = ASCII;
    String out;
    auto bad = [&]() {
      if (fatal) throw TypeError("The encoded data was not valid for encoding iso-2022-jp");
      append_code_point(out, 0xFFFD);
    };
    for (std::size_t i = 0; i < n; ++i) {
      unsigned char b = p[i];
      if (b == 0x1B) {
        if (i + 2 < n && p[i + 1] == '(' && (p[i + 2] == 'B' || p[i + 2] == 'J' || p[i + 2] == 'I')) {
          st = p[i + 2] == 'B' ? ASCII : p[i + 2] == 'J' ? ROMAN : KATAKANA;
          i += 2;
        } else if (i + 2 < n && p[i + 1] == '$' && (p[i + 2] == '@' || p[i + 2] == 'B')) {
          st = LEAD;
          i += 2;
        } else bad();
        continue;
      }
      if (b == 0x0E || b == 0x0F || b >= 0x80) {
        bad();
        continue;
      }
      switch (st) {
        case ASCII: out += static_cast<char>(b); break;
        case ROMAN: append_code_point(out, b == 0x5C ? 0xA5 : b == 0x7E ? 0x203E : b); break;
        case KATAKANA:
          if (b >= 0x21 && b <= 0x5F) append_code_point(out, 0xFF61 + (b - 0x21));
          else if (b == 0x0A || b == 0x0D) out += static_cast<char>(b);
          else bad();
          break;
        case LEAD:
          if (b == 0x0A || b == 0x0D) {
            out += static_cast<char>(b);
            break;
          }
          if (b < 0x21 || b > 0x7E || i + 1 >= n || p[i + 1] < 0x21 || p[i + 1] > 0x7E) {
            bad();
            break;
          }
          {
            const unsigned j1 = b, j2 = p[++i];
            unsigned char sj[2] = {static_cast<unsigned char>(((j1 + 1) >> 1) + (j1 <= 0x5E ? 0x70 : 0xB0)),
                                   static_cast<unsigned char>(j2 + ((j1 & 1) ? (j2 < 0x60 ? 0x1F : 0x20) : 0x7E))};
            out += multibyte(sj, 2, enc::SJIS_SINGLE, enc::SJIS_LEAD, &enc::SJIS_PAIRS[0], nullptr);
          }
          break;
      }
    }
    return out;
  }
  // The WHATWG utf-8 decoder: an invalid sequence is U+FFFD per maximal subpart (as V8 and Node), a leading BOM is
  // dropped unless ignoreBOM; fatal throws a TypeError
  String utf8(const unsigned char* p, std::size_t n) const {
    String out;
    out.reserve(n);
    std::size_t i = 0;
    if (!ignoreBOM && n >= 3 && p[0] == 0xEF && p[1] == 0xBB && p[2] == 0xBF) i = 3;
    while (i < n) {
      unsigned char b = p[i];
      if (b < 0x80) {
        out += static_cast<char>(b);
        ++i;
        continue;
      }
      std::size_t need;
      unsigned char lo = 0x80, hi = 0xBF;
      std::uint32_t c;
      if (b >= 0xC2 && b <= 0xDF) {
        need = 1;
        c = b & 0x1F;
      } else if (b >= 0xE0 && b <= 0xEF) {
        need = 2;
        c = b & 0x0F;
        if (b == 0xE0) lo = 0xA0;
        if (b == 0xED) hi = 0x9F;
      } else if (b >= 0xF0 && b <= 0xF4) {
        need = 3;
        c = b & 0x07;
        if (b == 0xF0) lo = 0x90;
        if (b == 0xF4) hi = 0x8F;
      } else {
        if (fatal) throw TypeError("The encoded data was not valid for encoding utf-8");
        append_code_point(out, 0xFFFD);
        ++i;
        continue;
      }
      std::size_t j = i + 1;
      bool ok = true;
      for (std::size_t k = 0; k < need; ++k, ++j) {
        if (j >= n || p[j] < lo || p[j] > hi) {
          ok = false;
          break;
        }
        c = (c << 6) | (p[j] & 0x3F);
        lo = 0x80;
        hi = 0xBF;
      }
      if (!ok) {
        if (fatal) throw TypeError("The encoded data was not valid for encoding utf-8");
        append_code_point(out, 0xFFFD);
        i = j;  // (the bytes consumed so far form the maximal subpart; the offending byte is read again)
        continue;
      }
      out.append(reinterpret_cast<const char*>(p + i), need + 1);
      i = j;
    }
    return out;
  }
  // shift_jis / euc-jp from the tables: a lead byte whose pair Node consumes as one unit, else (euc-jp) a 3-byte
  // 0x8F sequence, else the single byte
  String multibyte(const unsigned char* p, std::size_t n, const std::uint16_t single[256], const std::int16_t lead[256], const std::uint32_t (*pairs)[256],
                   const std::uint32_t* triples) const {
    String out;
    out.reserve(n);
    std::size_t i = 0;
    while (i < n) {
      unsigned char b = p[i];
      if (triples && b == 0x8F && i + 2 < n && p[i + 1] >= 0xA1 && p[i + 1] <= 0xFE && p[i + 2] >= 0xA1 && p[i + 2] <= 0xFE) {
        std::uint32_t c = triples[(p[i + 1] - 0xA1) * 94 + (p[i + 2] - 0xA1)];
        if (c) {
          if (fatal && c == 0xFFFD) throw TypeError("The encoded data was not valid for encoding " + encoding());
          append_code_point(out, c);
          i += 3;
          continue;
        }
      }
      if (lead[b] >= 0 && i + 1 < n) {
        std::uint32_t c = pairs[lead[b]][p[i + 1]];
        if (c) {
          if (fatal && c == 0xFFFD) throw TypeError("The encoded data was not valid for encoding " + encoding());
          append_code_point(out, c);
          i += 2;
          continue;
        }
      }
      if (fatal && single[b] == 0xFFFD) throw TypeError("The encoded data was not valid for encoding " + encoding());
      append_code_point(out, single[b]);
      ++i;
    }
    return out;
  }
};

// ---------------------------------------------------------------------------------------------------------------
// Date: a time value (ms since the epoch, NaN when invalid). UTC only: the local-time methods are not provided
// (rStats.js does not use them).

class Date {
 public:
  double t = NaN;

  // new Date(): the current time, a nondeterministic input (noted like Math.random for the replay)
  Date() : t(Date_now()) {}
  explicit Date(double ms) : t(time_clip(ms)) {}
  template <class T>
  explicit Date(const T& x) : t(time_clip(to_number(x))) {}

  static double time_clip(double x) {
    if (!js::fp::isfinite(x) || std::fabs(x) > 8.64e15) return NaN;
    return std::trunc(x) + 0.0;  // (-0 to +0)
  }
  static double to_int(double x) { return js::fp::isnan(x) ? NaN : std::trunc(x) + 0.0; }
  static constexpr double MS_PER_DAY = 86400000.0;
  // Days since the epoch of year y, month m (0-based, any integer), date d: the spec's MakeDay
  static double make_day(double year, double month, double date) {
    if (!js::fp::isfinite(year) || !js::fp::isfinite(month) || !js::fp::isfinite(date)) return NaN;
    double y = to_int(year), m = to_int(month), dt = to_int(date);
    double ym = y + std::floor(m / 12);
    if (!js::fp::isfinite(ym)) return NaN;
    int mn = static_cast<int>(m - std::floor(m / 12) * 12);
    // days from the epoch to 1 March of the year before (Howard Hinnant's days_from_civil, in doubles)
    double yy = ym - (mn <= 1 ? 1 : 0);
    double era = std::floor(yy / 400);
    double yoe = yy - era * 400;
    int mp = mn >= 2 ? mn - 2 : mn + 10;  // March = 0
    double doy = std::floor((153 * mp + 2) / 5.0) + 0;
    double doe = yoe * 365 + std::floor(yoe / 4) - std::floor(yoe / 100) + doy;
    double days = era * 146097 + doe - 719468;
    return days + dt - 1;
  }
  static double make_time(double h, double mi, double s, double ms) {
    if (!js::fp::isfinite(h) || !js::fp::isfinite(mi) || !js::fp::isfinite(s) || !js::fp::isfinite(ms)) return NaN;
    return to_int(h) * 3600000.0 + to_int(mi) * 60000.0 + to_int(s) * 1000.0 + to_int(ms);
  }
  static double make_date(double day, double time) {
    if (!js::fp::isfinite(day) || !js::fp::isfinite(time)) return NaN;
    return day * MS_PER_DAY + time;
  }
  // Date.UTC(year, month?, date?, hours?, minutes?, seconds?, ms?)
  static double UTC(double year, Opt<double> month = std::nullopt, Opt<double> date = std::nullopt, Opt<double> h = std::nullopt, Opt<double> mi = std::nullopt,
                    Opt<double> s = std::nullopt, Opt<double> ms = std::nullopt) {
    double y = to_int(year);
    if (y >= 0 && y <= 99) y += 1900;
    return time_clip(make_date(make_day(y, month.value_or(0), date.value_or(1)), make_time(h.value_or(0), mi.value_or(0), s.value_or(0), ms.value_or(0))));
  }
  // Date.parse of the ISO format (YYYY-MM-DD, with THH:mm[:ss[.sss]][Z|±HH:mm]); a form without an offset is read as
  // UTC here (JS reads a date-time without an offset as local time); anything else is NaN
  static double parse(const String& s) {
    std::size_t i = 0;
    auto digits = [&](int n, double& out) {
      if (i + n > s.size()) return false;
      double v = 0;
      for (int k = 0; k < n; ++k) {
        char c = s[i + k];
        if (c < '0' || c > '9') return false;
        v = v * 10 + (c - '0');
      }
      i += n;
      out = v;
      return true;
    };
    double y, mo = 1, d = 1, h = 0, mi = 0, sec = 0, ms = 0, sign = 1;
    if (i < s.size() && (s[i] == '+' || s[i] == '-')) {
      sign = s[i] == '-' ? -1 : 1;
      ++i;
      if (!digits(6, y)) return NaN;
    } else if (!digits(4, y)) return NaN;
    y *= sign;
    if (i < s.size() && s[i] == '-') {
      ++i;
      if (!digits(2, mo)) return NaN;
      if (i < s.size() && s[i] == '-') {
        ++i;
        if (!digits(2, d)) return NaN;
      }
    }
    double off = 0;
    if (i < s.size() && (s[i] == 'T' || s[i] == 't' || s[i] == ' ')) {
      ++i;
      if (!digits(2, h) || i >= s.size() || s[i] != ':') return NaN;
      ++i;
      if (!digits(2, mi)) return NaN;
      if (i < s.size() && s[i] == ':') {
        ++i;
        if (!digits(2, sec)) return NaN;
        if (i < s.size() && s[i] == '.') {
          ++i;
          std::size_t start = i;
          double frac = 0, scale = 1;
          while (i < s.size() && s[i] >= '0' && s[i] <= '9') {
            if (i - start < 3) {
              frac = frac * 10 + (s[i] - '0');
              scale *= 10;
            }
            ++i;
          }
          if (i == start) return NaN;
          ms = frac * (1000 / scale);
        }
      }
      if (i < s.size() && (s[i] == 'Z' || s[i] == 'z')) ++i;
      else if (i < s.size() && (s[i] == '+' || s[i] == '-')) {
        double os = s[i] == '-' ? -1 : 1;
        ++i;
        double oh, om = 0;
        if (!digits(2, oh)) return NaN;
        if (i < s.size() && s[i] == ':') ++i;
        if (!digits(2, om)) return NaN;
        off = os * (oh * 60 + om) * 60000.0;
      }
    }
    if (i != s.size()) return NaN;
    if (mo < 1 || mo > 12 || d < 1 || d > 31 || h > 24 || mi > 59 || sec > 59 || (h == 24 && (mi || sec || ms))) return NaN;
    return time_clip(make_date(make_day(y, mo - 1, d), make_time(h, mi, sec, ms)) - off);
  }

  double getTime() const { return t; }
  double valueOf() const { return t; }
  // The civil date of the time value (Howard Hinnant's civil_from_days)
  struct Civil {
    double y;
    int m, d;  // m 1..12
  };
  static double day_of(double t) { return std::floor(t / MS_PER_DAY); }
  static Civil civil(double t) {
    double z = day_of(t) + 719468;
    double era = std::floor(z / 146097);
    double doe = z - era * 146097;
    double yoe = std::floor((doe - std::floor(doe / 1460) + std::floor(doe / 36524) - std::floor(doe / 146096)) / 365);
    double y = yoe + era * 400;
    double doy = doe - (365 * yoe + std::floor(yoe / 4) - std::floor(yoe / 100));
    int mp = static_cast<int>(std::floor((5 * doy + 2) / 153));
    int d = static_cast<int>(doy - std::floor((153 * mp + 2) / 5.0)) + 1;
    int m = mp < 10 ? mp + 3 : mp - 9;
    return {y + (m <= 2 ? 1 : 0), m, d};
  }
  static double time_within_day(double t) {
    double r = std::fmod(t, MS_PER_DAY);
    return r < 0 ? r + MS_PER_DAY : r;
  }
  double getUTCFullYear() const { return js::fp::isnan(t) ? NaN : civil(t).y; }
  double getUTCMonth() const { return js::fp::isnan(t) ? NaN : civil(t).m - 1; }
  double getUTCDate() const { return js::fp::isnan(t) ? NaN : civil(t).d; }
  double getUTCDay() const {
    if (js::fp::isnan(t)) return NaN;
    double w = std::fmod(day_of(t) + 4, 7.0);
    return w < 0 ? w + 7 : w;
  }
  double getUTCHours() const { return js::fp::isnan(t) ? NaN : std::floor(time_within_day(t) / 3600000.0); }
  double getUTCMinutes() const { return js::fp::isnan(t) ? NaN : std::fmod(std::floor(time_within_day(t) / 60000.0), 60.0); }
  double getUTCSeconds() const { return js::fp::isnan(t) ? NaN : std::fmod(std::floor(time_within_day(t) / 1000.0), 60.0); }
  double getUTCMilliseconds() const { return js::fp::isnan(t) ? NaN : std::fmod(time_within_day(t), 1000.0); }
  // setUTCFullYear(year, month?, date?): the time of day is kept (NaN counts as +0)
  double setUTCFullYear(double year, Opt<double> month = std::nullopt, Opt<double> date = std::nullopt) {
    double base = js::fp::isnan(t) ? 0 : t;
    double m = month ? *month : civil(base).m - 1;
    double d = date ? *date : civil(base).d;
    t = time_clip(make_date(make_day(year, m, d), time_within_day(base)));
    return t;
  }
  double setTime(double ms) {
    t = time_clip(ms);
    return t;
  }
  // toISOString: YYYY-MM-DDTHH:mm:ss.sssZ (a 6-digit signed year outside 0..9999)
  String toISOString() const {
    if (js::fp::isnan(t)) throw RangeError("Invalid time value");
    Civil c = civil(t);
    char buf[48];
    auto two = [](double v) { return static_cast<int>(v); };
    if (c.y >= 0 && c.y <= 9999)
      std::snprintf(buf, sizeof buf, "%04d-%02d-%02dT%02d:%02d:%02d.%03dZ", static_cast<int>(c.y), c.m, c.d, two(getUTCHours()), two(getUTCMinutes()),
                    two(getUTCSeconds()), two(getUTCMilliseconds()));
    else
      std::snprintf(buf, sizeof buf, "%c%06d-%02d-%02dT%02d:%02d:%02d.%03dZ", c.y < 0 ? '-' : '+', static_cast<int>(std::fabs(c.y)), c.m, c.d, two(getUTCHours()),
                    two(getUTCMinutes()), two(getUTCSeconds()), two(getUTCMilliseconds()));
    return String(buf);
  }
  String toJSON() const { return js::fp::isnan(t) ? String("null") : toISOString(); }
};
inline String to_string(const Date& d) { return d.toISOString(); }

// console.log(...): to stderr (the replay compares results, and stdout is the harness's)
template <class... A>
void console_log(const A&... a) {
  String line;
  ((line += (line.empty() ? "" : " ") + to_string(a)), ...);
  std::fprintf(stderr, "%s\n", line.c_str());
}
// structuredClone(x): a deep copy, through the dynamic value
template <class T>
T structured_clone(const T& x) {
  return from_value<T>(to_value(x));
}
inline double to_number(const Date& d) { return d.t; }
inline bool truthy(const Date&) { return true; }

}  // namespace js
