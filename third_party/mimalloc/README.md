# mimalloc

Microsoft mimalloc v2.1.7 (MIT, see LICENSE): `include/` and `src/` of https://github.com/microsoft/mimalloc/archive/refs/tags/v2.1.7.tar.gz, unmodified.

Used by the replay harness (`tools/build.mjs replay`): `src/static.c` is compiled once into `build/mimalloc-<target>.obj` and
`port/replay/replay_main.cpp` includes `mimalloc-new-delete.h`, so that every `new` / `delete` of the converted code (the
`make_shared` of `js::Array` / `js::Obj`, the nodes of `js::Set` / `js::Map`) goes to mimalloc. The converted code
allocates a short-lived object wherever the JS does, which V8 serves from its young generation; the default Windows heap
made that 5 to 6 times as costly (`REPLAY_MIMALLOC=0` builds without it, for comparison).
