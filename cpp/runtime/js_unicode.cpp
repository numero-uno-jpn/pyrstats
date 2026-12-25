// The runtime's calls into simdutf (third_party/simdutf) and the functions libregexp (third_party/quickjs) needs from
// its embedder. A translation unit of its own, linked beside the unity build by tools/build.mjs: simdutf.h is too large
// to include there.
#include <cstddef>
#include <cstdlib>

#include <cstdint>
#include <vector>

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
