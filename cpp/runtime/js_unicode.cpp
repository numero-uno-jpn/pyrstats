// The runtime's calls into simdutf (third_party/simdutf) and the functions libregexp (third_party/quickjs) needs from
// its embedder. A translation unit of its own, linked beside the unity build by tools/build.mjs: simdutf.h is too large
// to include there.
#include <algorithm>
#include <cstddef>
#include <cstdlib>

#include <cstdint>
#include <iterator>
#include <vector>

#include "js_collation_table.hpp"
#include "simdutf/simdutf.h"
// (libunicode.h's declaration: the header itself needs cutils.h's C macros. The UnicodeNormalizationEnum argument is
// an int in the C ABI)
extern "C" int unicode_normalize(std::uint32_t** pdst, const std::uint32_t* src, int src_len, int n_type, void* opaque,
                                 void* (*realloc_func)(void* opaque, void* ptr, std::size_t size));

namespace js::utf {
// String.prototype.normalize on code points (libunicode's, QuickJS's own): form 0 NFC, 1 NFD, 2 NFKC, 3 NFKD
bool normalize(const std::uint32_t* p, std::size_t n, int form, std::vector<std::uint32_t>& out) {
  std::uint32_t* dst = nullptr;
  int len = unicode_normalize(&dst, p, static_cast<int>(n), form, nullptr,
                              [](void*, void* ptr, std::size_t size) -> void* {
                                if (size == 0) {
                                  std::free(ptr);
                                  return nullptr;
                                }
                                return std::realloc(ptr, size);
                              });
  if (len < 0) return false;
  out.assign(dst, dst + len);
  std::free(dst);
  return true;
}
// String.prototype.localeCompare(b, "en") on code points in NFD: ICU's root order at its three levels (letters, marks,
// case and form), with the elements of js_collation_table.hpp. -1, 0 or 1
namespace {
struct Element {
  std::uint32_t primary, secondary, tertiary;
};
void collation_elements(const std::vector<std::uint32_t>& s, std::vector<Element>& out) {
  const auto below = [](const auto& x, std::uint32_t v) { return x.cp < v; };
  for (const std::uint32_t c : s) {
    const auto* e = std::lower_bound(std::begin(collation::ENTRIES), std::end(collation::ENTRIES), c, below);
    if (e != std::end(collation::ENTRIES) && e->cp == c) {
      for (int i = 0; i < e->n; ++i) {
        const std::uint32_t w = collation::ELEMENTS[e->at + i];
        out.push_back({w >> 16, (w >> 8) & 0xFF, w & 0xFF});
      }
      continue;
    }
    const bool core = c >= 0x4E00 && c <= 0x9FFF;
    if (!core && !(c >= 0x3400 && c <= 0x4DBF) && !(c >= 0x20000 && c <= 0x3FFFF)) {
      out.push_back({0x200000 + c, 0, 0});
      continue;
    }
    const auto* h = std::lower_bound(std::begin(collation::HAN), std::end(collation::HAN), c, below);
    const bool moved = h != std::end(collation::HAN) && h->cp == c;
    out.push_back({(core ? 0x10000000u : 0x20000000u) + (moved ? h->after * 1024u + h->k : c * 1024u), 0, 0});
  }
}
}  // namespace
int collate(const std::vector<std::uint32_t>& a, const std::vector<std::uint32_t>& b) {
  std::vector<Element> x, y;
  collation_elements(a, x);
  collation_elements(b, y);
  for (std::size_t i = 0, j = 0;; ++i, ++j) {  // (a mark has no weight at the first level)
    while (i < x.size() && x[i].primary == 0) ++i;
    while (j < y.size() && y[j].primary == 0) ++j;
    const std::uint32_t p = i < x.size() ? x[i].primary : 0, q = j < y.size() ? y[j].primary : 0;
    if (p != q) return p < q ? -1 : 1;
    if (p == 0) break;
  }
  for (const auto level : {&Element::secondary, &Element::tertiary}) {
    for (std::size_t n = 0; n < std::min(x.size(), y.size()); ++n) {
      if (x[n].*level != y[n].*level) return x[n].*level < y[n].*level ? -1 : 1;
    }
    if (x.size() != y.size()) return x.size() < y.size() ? -1 : 1;
  }
  return 0;
}
bool is_ascii(const char* p, std::size_t n) { return simdutf::validate_ascii(p, n); }
std::size_t utf16_length(const char* p, std::size_t n) { return simdutf::utf16_length_from_utf8(p, n); }
std::size_t to_utf16(const char* p, std::size_t n, char16_t* out) { return simdutf::convert_utf8_to_utf16le(p, n, out); }
std::size_t utf8_length(const char16_t* p, std::size_t n) { return simdutf::utf8_length_from_utf16le(p, n); }
std::size_t to_utf8(const char16_t* p, std::size_t n, char* out) { return simdutf::convert_utf16le_to_utf8(p, n, out); }
}  // namespace js::utf

extern "C" {
// (no stack limit and no interruption: the patterns are rStats.js's own)
int lre_check_stack_overflow(void*, std::size_t) { return 0; }
int lre_check_timeout(void*) { return 0; }
void* lre_realloc(void*, void* ptr, std::size_t size) {
  if (size == 0) {
    std::free(ptr);
    return nullptr;
  }
  return std::realloc(ptr, size);
}
}
