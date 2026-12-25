# QuickJS libregexp (third_party/quickjs)

The regular expression engine of QuickJS, by Fabrice Bellard and Charlie Gordon, used by `port/runtime/js_regexp.hpp`
(the RegExp of the converted code). MIT License: `LICENSE`.

- Source: https://github.com/bellard/quickjs at commit `1cbb32a0b5d235b04cfffb55889958b4ea147fed` (fetched 2026-12-14)
- Files, unmodified: `libregexp.c` `libregexp.h` `libregexp-opcode.h` `libunicode.c` `libunicode.h` `libunicode-table.h`
  `cutils.c` `cutils.h` `LICENSE`
- Built by `tools/build.mjs` as C objects; the embedder functions (`lre_realloc`, `lre_check_stack_overflow`,
  `lre_check_timeout`) are in `port/runtime/js_unicode.cpp`
