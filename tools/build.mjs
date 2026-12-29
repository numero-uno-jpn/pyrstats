#!/usr/bin/env node
// Builds the converted port with clang++ (no CMake needed).
//
//   node tools/build.mjs runtime-test   build and run port/runtime/runtime_test.cpp
//   node tools/build.mjs port           compile port/generated (unity build) into build/port.obj
//   node tools/build.mjs replay         build the replay harness build/replay.exe (REPLAY_EXE=path for another file)
//   node tools/build.mjs python         build the Python extension module (run by tools/python/build.mjs)
//   node tools/build.mjs cxx            build the C and C++ library from the same parts (run by tools/cxx/build.mjs)
//
// The machine this was set up on is Windows ARM64 without ARM64 MSVC libraries, so the target is x86_64 (run under
// emulation). Override the compiler with CXX and the target with CXX_TARGET ("" for the host default).
// Floating-point contraction is off: a fused multiply-add would change results that the JS source computes with
// separate roundings.
import { spawn, spawnSync } from 'node:child_process';
import fs from 'node:fs';
import path from 'node:path';
import { fileURLToPath } from 'node:url';

const root = path.resolve(path.dirname(fileURLToPath(import.meta.url)), '..');
const build = path.join(root, 'build');
// (the C++: port/ where it is made, cpp/ in the public repositories pyrstats and rStats.cpp)
const cpp = path.join(root, fs.existsSync(path.join(root, 'port')) ? 'port' : 'cpp');
fs.mkdirSync(build, { recursive: true });

const defaultCxx = process.platform === 'win32' ? 'C:/Program Files/LLVM/bin/clang++.exe' : 'clang++';
const cxx = process.env.CXX || defaultCxx;
const target = process.env.CXX_TARGET ?? (process.platform === 'win32' ? 'x86_64-pc-windows-msvc' : '');
const windows = process.platform === 'win32';
const mac = process.platform === 'darwin';
const exe = windows ? '.exe' : '';
const arch = process.env.CXX_ARCH ?? (target.startsWith('x86_64') || !target && process.arch === 'x64' ? 'x86-64-v2' : target.startsWith('aarch64') || !target && process.arch === 'arm64' ? 'armv8.2-a' : '');
const pgo = process.env.PGO ?? '';
const pgoProfile = path.join(build, 'pgo', 'rstats.profdata');
const pgoUse = pgo !== 'off' && pgo !== 'gen' && fs.existsSync(pgoProfile) ? pgoProfile : '';
// (the C runtime as a DLL on Windows: see below; mimalloc's object must use the same)
const crtFlags = target.includes('windows-msvc') || (!target && process.platform === 'win32') ? ['-fms-runtime-lib=dll'] : [];
// (clang 20 names the static library at the link all the same)
const crtLink = crtFlags.length ? ['-Xlinker', '-nodefaultlib:libcmt'] : [];
// (elsewhere the objects also go into the Python extension, a shared library)
const pic = windows ? [] : ['-fPIC'];
const common = [
  ...(target ? [`--target=${target}`] : []),
  // (a build group: its _unity.cpp / _replay.cpp are found before port/generated's; tools/replay/groups.mjs)
  ...(process.env.REPLAY_GROUP_DIR ? [`-I${path.resolve(process.env.REPLAY_GROUP_DIR)}`] : []),
  '-std=c++20', '-O2', '-ffp-contract=off', '-fno-fast-math',
  // The C runtime as a DLL (ucrtbase.dll): node uses its pow, whose bits Math.pow and ** give. The static runtime's
  // pow (libucrt) differs in the last bit for 8% of the arguments on x64 and half on ARM64, where it also flushes a
  // subnormal result to 0 (100,000 random arguments: 0 differ with the DLL)
  ...crtFlags, ...pic,
  // x86-64-v2 (SSE4.2, no AVX / FMA): floor / ceil / trunc / round are one instruction (roundsd) instead of a call into
  // the CRT's slow general routine. FMA stays out (-ffp-contract=off besides): a fused multiply-add rounds once where
  // the JS rounds twice. CXX_ARCH overrides it ("" for the baseline).
  // ARM64: armv8.2-a (LSE atomics: the reference counts of shared_ptr in one instruction instead of an exclusive
  // load/store loop; ets, nlsConfint 13% faster). Windows 11 on ARM requires ARMv8.1 atomics since 24H2.
  ...(arch ? [`-march=${arch}`] : []),
  // PGO: PGO=gen instruments (tools/replay/pgo.mjs runs the traces and merges the profile); build/pgo/rstats.profdata,
  // when there, is used (PGO=off: not). The profile is clang version specific; a stale one only warns.
  ...(pgo === 'gen' ? ['-fprofile-instr-generate'] : pgoUse ? [`-fprofile-instr-use=${pgoUse}`, '-Wno-profile-instr-out-of-date', '-Wno-profile-instr-unprofiled', '-Wno-profile-instr-missing'] : []),
  '-Wall', '-Wno-unused-variable', '-Wno-unused-but-set-variable', '-Wno-unused-function',
  '-Wno-unused-lambda-capture', '-Wno-parentheses-equality', '-Wno-unused-local-typedef', '-Wno-deprecated-declarations',
  ...(windows ? ['-fno-ms-compatibility', '-Xclang', '-fno-dllexport-inlines'] : []),
  '-ferror-limit=50',
  `-I${path.join(cpp, 'runtime')}`,
  `-I${path.join(cpp, 'generated')}`,
  `-I${cpp}`,
  `-I${path.join(cpp, 'replay')}`,
  `-I${path.join(root, 'third_party')}`,
  // CXXFLAGS_EXTRA="-g -gcodeview" gives the replay's crash stack trace file and line numbers
  ...(process.env.CXXFLAGS_EXTRA ? process.env.CXXFLAGS_EXTRA.split(' ').filter(Boolean) : []),
  ...(process.platform === 'win32' ? ['-ldbghelp'] : []),
];

function run(cmd, args, opts = {}) {
  const r = spawnSync(cmd, args, { stdio: 'inherit', ...opts });
  if (r.error) throw r.error;
  return r.status ?? 1;
}

// An object compiled once per target and shared by the builds (written under a temporary name and renamed, as groups
// build in parallel); compiled again when its source is newer. null when the compilation failed.
const objTag = `${target || 'host'}${crtFlags.length ? '-md' : ''}`;
function sharedObj(name, src, args) {
  const obj = path.join(build, `${name}-${objTag}.obj`);
  if (!fs.existsSync(obj) || fs.statSync(obj).mtimeMs < fs.statSync(src).mtimeMs) {
    const tmp = `${obj}.${process.pid}.tmp`;
    if (run(cxx, [...(target ? [`--target=${target}`] : []), '-O2', '-DNDEBUG', '-w', ...crtFlags, ...pic, ...(arch ? [`-march=${arch}`] : []), ...args, '-c', src, '-o', tmp]) !== 0) return null;
    fs.renameSync(tmp, obj);
  }
  return obj;
}
// The runtime's other translation units: QuickJS's libregexp (js_regexp.hpp) and simdutf (js_core.hpp's UTF-16
// helpers), with js_unicode.cpp that calls simdutf and gives libregexp its embedder functions
function runtimeObjs() {
  const q = path.join(root, 'third_party', 'quickjs');
  const objs = [
    ...['libregexp', 'libunicode', 'cutils'].map((f) => sharedObj(`quickjs-${f}`, path.join(q, `${f}.c`), ['-x', 'c', '-std=c11', ...(windows ? [] : ['-D_GNU_SOURCE'])])),
    sharedObj('simdutf', path.join(root, 'third_party', 'simdutf', 'simdutf.cpp'), ['-x', 'c++', '-std=c++17']),
    sharedObj('js_unicode', path.join(cpp, 'runtime', 'js_unicode.cpp'), ['-x', 'c++', '-std=c++20', `-I${path.join(root, 'third_party')}`]),
  ];
  return objs.includes(null) ? null : objs;
}

// mimalloc (third_party/mimalloc) for every new / delete of the converted code: it allocates a short-lived object
// wherever the JS does, and the default Windows heap made that 5 to 6 times as costly. REPLAY_MIMALLOC=0 leaves it out
// (for comparison). The object is compiled once per target and shared by the builds (written under a temporary name and
// renamed, as groups build in parallel). { status, flags }: the flags of the including unit and of the link
function mimalloc() {
  // (not on macOS: the C++ library is the system's there, and memory it allocated would be freed by mimalloc)
  if (process.env.REPLAY_MIMALLOC === '0' || mac) return { status: 0, flags: [] };
  let status = 0;
  const miDir = path.join(root, 'third_party', 'mimalloc');
  const obj = path.join(build, `mimalloc-cxx-${target || 'host'}${crtFlags.length ? '-md' : ''}.obj`);
  const src = path.join(miDir, 'src', 'static.c');
  if (!fs.existsSync(obj) || fs.statSync(obj).mtimeMs < fs.statSync(src).mtimeMs) {
    const tmp = `${obj}.${process.pid}.tmp`;
    // (compiled as C++: a failed `new` then throws std::bad_alloc, as the default allocator's does, where the C
    // build calls abort(); `seq(undefined, 1e15)` must be an exception, not the end of the process)
    status = run(cxx, [...(target ? [`--target=${target}`] : []), '-x', 'c++', '-std=c++17', '-O2', '-DNDEBUG', '-w', ...crtFlags, ...pic, `-I${path.join(miDir, 'include')}`, '-c', src, '-o', tmp]);
    if (status === 0) fs.renameSync(tmp, obj);
  }
  return { status, flags: ['-DRSTATS_MIMALLOC', `-I${path.join(miDir, 'include')}`, obj, ...(process.platform === 'win32' ? ['-ladvapi32'] : [])] };
}

const what = process.argv[2] ?? 'port';
const extra = process.argv.slice(3);
let status = 0;
if (what === 'runtime-test') {
  const out = path.join(build, `runtime_test${exe}`);
  const objs = runtimeObjs();
  status = objs ? run(cxx, [...common, ...extra, path.join(cpp, 'runtime/runtime_test.cpp'), ...objs, ...crtLink, '-o', out]) : 1;
  if (status === 0) status = run(out, []);
} else if (what === 'port') {
  status = run(cxx, [...common, ...extra, '-c', path.join(cpp, 'generated/_unity.cpp'), '-o', path.join(build, 'port.obj')]);
} else if (what === 'replay') {
  const out = process.env.REPLAY_EXE ? path.resolve(process.env.REPLAY_EXE) : path.join(build, `replay${exe}`);
  const mi = mimalloc();
  status = mi.status;
  const objs = status === 0 ? runtimeObjs() : null;
  if (status === 0) status = objs ? run(cxx, [...common, ...extra, ...mi.flags, path.join(cpp, 'replay/replay_main.cpp'), ...objs, ...crtLink, '-o', out]) : 1;
} else if (what === 'python' || what === 'cxx') {
  // The parts of the converted code with their bindings (tools/python/build.mjs), the calls into them, and the module
  // with Python.h (port/python/py_node.hpp). PYTHON_JOBS units compile at a time (default 3: a part takes 2 to 3 GB)
  const mi = mimalloc();
  const objs = mi.status === 0 ? runtimeObjs() : null;
  const dir = path.resolve(process.env.REPLAY_GROUP_DIR);
  const py = path.join(cpp, 'python');
  const defs = mi.flags.filter((f) => /^-[DI]/.test(f));
  // (a unit is compiled again when its command or a file it includes changed: the converted code takes minutes)
  const failed = [];
  const compile = async (src, args) => {
    const obj = path.join(dir, `${path.basename(src, '.cpp')}.obj`);
    const [deps, made] = [`${obj}.d`, `${obj}.args`];
    const command = [...common.filter((f) => !f.startsWith('-l')), ...extra, ...args, '-c', src, '-o', obj];
    const text = JSON.stringify([cxx, ...command]);
    const read = (f) => (fs.existsSync(f) ? fs.readFileSync(f, 'utf8') : '');
    if (fs.existsSync(obj) && read(made) === text && read(deps)) {
      const files = read(deps).replace(/\\\r?\n/g, ' ').replace(/^.*?\.obj:\s/, '').split(/(?<!\\)\s+/).filter(Boolean).map((f) => f.replaceAll('\\ ', ' '));
      const time = fs.statSync(obj).mtimeMs;
      if ([...files, ...(pgoUse ? [pgoUse] : [])].every((f) => fs.existsSync(f) && fs.statSync(f).mtimeMs <= time)) return obj;
    }
    fs.rmSync(made, { force: true });
    const t0 = Date.now();
    const code = await new Promise((resolve) => {
      const child = spawn(cxx, [...command, '-MMD', '-MF', deps], { stdio: 'inherit' });
      child.on('exit', (c) => resolve(c ?? 1));
      child.on('error', () => resolve(1));
    });
    console.log(`${path.basename(src)}: ${code === 0 ? 'compiled' : 'FAILED'} in ${Math.round((Date.now() - t0) / 1000)} s`);
    if (code === 0) fs.writeFileSync(made, text);
    else failed.push(src);
    return obj;
  };
  status = objs ? 0 : 1;
  const number = (f) => Number(/\d+/.exec(f)[0]);
  const parts = fs.readdirSync(dir).filter((f) => /^_part\d+\.cpp$/.test(f)).sort((a, b) => number(a) - number(b));
  // (cxx: the C interface in the place of the module; CXX_LIB_DIR has its table of names)
  const forC = what === 'cxx';
  // (at the root of the public rStats.cpp)
  const own = fs.existsSync(path.join(root, 'cxx')) ? path.join(root, 'cxx') : root;
  const sources = [
    ...(forC
      ? [[path.join(own, 'src/c_api.cpp'), [`-I${py}`, `-I${path.join(own, 'include')}`]], [path.join(process.env.CXX_LIB_DIR, '_names.cpp'), []]]
      : [[path.join(py, 'py_module.cpp'), [`-I${process.env.PYTHON_INCLUDE}`, ...(windows ? ['-fms-compatibility'] : [])]]]),
    [path.join(py, 'py_bindings.cpp'), [`-I${py}`, ...defs]],
    ...parts.map((f) => [path.join(dir, f), [`-I${py}`]]),
  ];
  // (linked in this order, in which the parts' module-level constants are initialized)
  const units = Array(sources.length);
  let next = 0;
  if (status === 0) {
    await Promise.all(Array.from({ length: Number(process.env.PYTHON_JOBS ?? 3) }, async () => {
      while (next < sources.length) {
        const i = next++;
        units[i] = await compile(...sources[i]);
      }
    }));
  }
  if (failed.length) status = 1;
  const libs = mi.flags.filter((f) => !/^-[DI]/.test(f));
  // Linux: the C++ library is linked in and only the module's entry is visible. Otherwise mimalloc's new / delete would
  // be offered to the other extensions of the process, and memory from libstdc++.so could be freed by the wrong one.
  // (Python's own symbols come from the interpreter)
  // macOS: the system's C++ library; only the entry is visible
  const out = process.env.CXX_LIB_OUT;
  const link = forC
    ? mac
      ? ['-dynamiclib', '-Wl,-x', '-Wl,-exported_symbol,_cpprstats_*', `-Wl,-install_name,@rpath/${path.basename(out)}`, ...units, ...objs, ...libs]
      : windows
      ? [`--target=${target}`, '-shared', ...crtFlags, ...crtLink, ...units, ...objs, ...libs, '-Xlinker', `-implib:${process.env.CXX_IMPLIB}`]
      : ['-shared', '-s', '-static-libstdc++', '-static-libgcc', `-Wl,--version-script=${path.join(own, 'src/exports.map')}`, `-Wl,-soname,${path.basename(out)}`, ...units, ...objs, ...libs, '-lm', '-lpthread', '-ldl']
    : mac
    ? ['-bundle', '-undefined', 'dynamic_lookup', '-Wl,-x', '-Wl,-exported_symbol,_PyInit__core', ...units, ...objs, ...libs]
    : windows
    ? [`--target=${target}`, '-shared', ...crtFlags, ...crtLink, ...units, ...objs, ...libs, `-L${process.env.PYTHON_LIBS}`, '-lpython3']
    : ['-shared', '-s', '-static-libstdc++', '-static-libgcc', `-Wl,--version-script=${path.join(py, 'exports.map')}`, ...units, ...objs, ...libs, '-lm', '-lpthread', '-ldl'];
  status ||= run(cxx, [...link, '-o', forC ? out : process.env.PYTHON_OUT]);
} else {
  console.error(`unknown target ${what}`);
  status = 2;
}
process.exit(status);
