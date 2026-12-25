# simdutf (third_party/simdutf)

Fast UTF-8 / UTF-16 validation, conversion and length counting, by the simdutf authors (the library Node.js uses). Dual licensed Apache-2.0 / MIT: `LICENSE-APACHE`, `LICENSE-MIT`.

- Source: the single-header release of v9.5.1 (`singleheader.zip` of https://github.com/simdutf/simdutf/releases/tag/v9.5.1,
  fetched 2026-12-14)
- Files, unmodified: `simdutf.h` `simdutf.cpp`, and the two license files from the v9.5.1 tag
- Used through `port/runtime/js_unicode.cpp` (js_core.hpp's UTF-16 helpers and js_regexp.hpp's subject strings);
  `tools/build.mjs` compiles `simdutf.cpp` as an object of its own
