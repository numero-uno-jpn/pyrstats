#!/usr/bin/env node
// Builds the Python package from the converted C++ (port/generated, node tools/ts2cpp/convert.mjs --all first).
//
//   node tools/python/build.mjs [--generate-only | --parts] [--only <module or directory/>,...]
//
// Writes the translation units (build/python/_part<n>.cpp: the modules in ES evaluation order, cut into parts that
// compile apart, each with the binding table of its functions; the objects are linked in the same order, so that the
// modules initialize in it), the Python functions
// (python/src/pyrstats/_functions.py and one module per entry of rStats.js) and the extension module
// (python/src/pyrstats/_core.pyd). PYTHON names the interpreter whose headers and libraries are used.
// --parts writes the translation units alone and needs no Python (tools/cxx/build.mjs).
// Windows ARM64 has a folder of its own, build/python/win-arm64, also for its _core.pyd: the files of x64 stay.
import { spawnSync } from 'node:child_process';
import fs from 'node:fs';
import path from 'node:path';
import { fileURLToPath } from 'node:url';
import { functionName, moduleName, pyName } from './names.mjs';

const repo = path.resolve(path.dirname(fileURLToPath(import.meta.url)), '../..');
// (the public repository pyrstats has the C++ in cpp/ and the package at its root)
const dev = fs.existsSync(path.join(repo, 'port'));
const cpp = path.join(repo, dev ? 'port' : 'cpp');
const generated = path.join(cpp, 'generated');
const python = process.env.PYTHON ?? (process.platform === 'win32' ? 'python' : 'python3');
const partsOnly = process.argv.includes('--parts');
const q = partsOnly
  ? { status: 0, stdout: `\n\n${process.env.CXX_TARGET?.startsWith('aarch64') && process.platform === 'win32' ? 'win-arm64' : ''}` }
  : spawnSync(python, ['-c', 'import sys, sysconfig, os; print(sysconfig.get_path("include")); print(os.path.join(sys.base_prefix, "libs")); print(sysconfig.get_platform())'], { encoding: 'utf8' });
if (q.status !== 0) throw new Error(`cannot run ${python}: ${q.stderr ?? q.error}`);
const [includeDir, libs, platform] = q.stdout.split(/\r?\n/).map((s) => s.trim());
const out = path.join(repo, 'build/python', platform === 'win-arm64' ? platform : '');
const pkg = path.join(repo, dev ? 'python' : '', 'src/pyrstats');
const argv = process.argv.slice(2);

const only = argv.includes('--only') ? argv[argv.indexOf('--only') + 1].split(',') : null;
const PARTS = 14; // (of the whole; about 1.3 MB of C++ each)

const read = (f) => JSON.parse(fs.readFileSync(path.join(generated, f), 'utf8'));
const writeIfChanged = (p, text) => {
  if (fs.existsSync(p) && fs.readFileSync(p, 'utf8') === text) return;
  fs.mkdirSync(path.dirname(p), { recursive: true });
  fs.writeFileSync(p, text);
};

const api = read('_python.json');
for (const f of api.functions) f.params = f.params.filter((p) => !p.unused);
const { order, imports } = read('_modules.json');
const inScope = (mod) => !only || only.some((e) => (e.endsWith('/') ? mod.startsWith(e) : mod === e));
const moduleOf = (id) => id.slice(0, id.lastIndexOf('/'));

// ---------------------------------------------------------------------------------------------------------------
// C++: the modules in scope with their value imports, in ES evaluation order, and the bindings of their public functions

const closure = new Set();
const visit = (m) => {
  if (closure.has(m)) return;
  closure.add(m);
  (imports[m] ?? []).forEach(visit);
};
const mods = order.filter((m) => api.bindings[m] && inScope(m));
[...mods, 'internal/warnings'].forEach(visit);
const units = order.filter((m) => closure.has(m));
const include = (m, ext) => `#include "${path.join(generated, m + ext).replaceAll(path.sep, '/')}"`;

// Parts of about the same size. (the data tables compile fast for their size)
const size = (m) => fs.statSync(path.join(generated, `${m}.cpp`)).size / (m === 'format/warningCatalog' ? 5 : 1) + (mods.includes(m) ? Object.keys(api.bindings[m]).length * 4000 : 0);
const total = units.reduce((s, m) => s + size(m), 0);
const partCount = Math.max(1, Math.min(PARTS, Math.round(total / 1.4e6)));
const parts = Array.from({ length: partCount }, () => []);
let done = 0;
for (const m of units) {
  parts[Math.min(partCount - 1, Math.floor(((done + size(m) / 2) / total) * partCount))].push(m);
  done += size(m);
}

// The function templates of the modules: declared in the .hpp, defined in the .cpp, and so needed by the other parts too
const templates = new Map();
for (const m of units) {
  const text = fs.readFileSync(path.join(generated, `${m}.cpp`), 'utf8').replaceAll('\r\n', '\n');
  const found = [...text.matchAll(/^template <class [^\n]*\n(?:[^\n]*\n)*?}\n/gm)].map((x) => x[0]);
  if (found.length) templates.set(m, `${/^namespace [\w:]+ \{$/m.exec(text)[0]}\n${found.join('\n')}}\n`);
}
// (one written by hand is included by its module: port/manual)
const manual = [];
for (const m of units) {
  const text = fs.readFileSync(path.join(generated, `${m}.cpp`), 'utf8').replaceAll('\r\n', '\n');
  for (const [line, file] of text.matchAll(/^#include "(manual\/[^"]+)".*$/gm)) {
    if (!/^template </m.test(fs.readFileSync(path.join(cpp, file), 'utf8'))) continue;
    manual.push({ m, name: path.basename(file, '.cpp'), text: `${/^namespace [\w:]+ \{$/m.exec(text)[0]}\n${line}\n}\n` });
  }
}
const uses = (own, name) => own.some((m) => fs.readFileSync(path.join(generated, `${m}.cpp`), 'utf8').includes(`${name}<`));
const written = new Set(['_python.cpp']);
parts.forEach((own, i) => {
  written.add(`_part${i}.cpp`);
  const table = own.filter((m) => mods.includes(m)).flatMap((m) => Object.values(api.bindings[m]));
  writeIfChanged(
    path.join(out, `_part${i}.cpp`),
    [
      '// Generated by tools/python/build.mjs.', '#include "_types.hpp"', ...units.map((m) => include(m, '.hpp')), '',
      ...[...templates].filter(([m]) => !own.includes(m)).map(([, t]) => t),
      ...manual.filter((x) => !own.includes(x.m) && uses(own, x.name)).map((x) => x.text),
      ...own.map((m) => include(m, '.cpp')), '', '#include "py_convert.hpp"', '',
      'namespace rspy {', `const std::vector<Binding>& bindings_${i}() {`, '  static const std::vector<Binding> v = {', ...table, '  };', '  return v;', '}', '}  // namespace rspy', '',
    ].join('\n'),
  );
});
for (const f of fs.readdirSync(out)) if (/^_(part\d+|unity|python)\.cpp$/.test(f) && !written.has(f)) fs.rmSync(path.join(out, f));
writeIfChanged(
  path.join(out, '_python.cpp'),
  [
    '// Generated by tools/python/build.mjs: the tables of the parts.', 'namespace rspy {', ...parts.map((_, i) => `const std::vector<Binding>& bindings_${i}();`),
    `static std::vector<const std::vector<Binding>*> binding_parts() { return {${parts.map((_, i) => `&bindings_${i}()`).join(', ')}}; }`, '}  // namespace rspy', '',
  ].join('\n'),
);

if (partsOnly) {
  console.log(`${units.length} modules, ${parts.length} parts`);
  process.exit(0);
}

// ---------------------------------------------------------------------------------------------------------------
// Python: one function per public function, with its options as keyword arguments

const seen = new Map();
for (const f of api.functions) if (!f.missing && inScope(moduleOf(f.id)) && !seen.has(f.name)) seen.set(f.name, f);
const functions = [...seen.values()].sort((a, b) => (functionName(a.name) < functionName(b.name) ? -1 : 1));

// (a TS type as an annotation: the simple ones; the rest is described by the documentation)
function annotation(type, optional) {
  const t = type.replaceAll('readonly ', '').replace(/ \| undefined\b/g, '');
  const alts = t.split(' | ');
  const none = optional || alts.includes('null') ? ' | None' : '';
  const rest = alts.filter((a) => a !== 'null' && a !== 'string & {}' && a !== '(string & {})');
  if (rest.length && rest.every((a) => /^"[^"]*"$/.test(a))) return `Literal[${rest.join(', ')}]${none}`;
  if (rest.every((a) => a === 'number')) return `float${none}`;
  if (rest.every((a) => a === 'boolean' || a === 'true' || a === 'false')) return `bool${none}`;
  if (rest.every((a) => a === 'string')) return `str${none}`;
  if (rest.every((a) => ['number', 'number[]', 'Float64Array', 'Sample', 'Float64Array<ArrayBufferLike>'].includes(a))) return `ArrayLike${none}`;
  return 'Any';
}

const allNames = new Map(api.functions.map((f) => [f.name, functionName(f.name)]));
const allOptions = new Map(api.functions.flatMap((f) => f.params.at(-1)?.options?.map((o) => [o.name, pyName(o.name)]) ?? []));
// (the fields of the results)
const allFields = new Set([...fs.readFileSync(path.join(generated, '_types.hpp'), 'utf8').matchAll(/__visit\("([a-z][A-Za-z0-9]*[A-Z][A-Za-z0-9]*)"/g)].map((m) => m[1]));

// The code that the documentation quotes, in Python's form; null for what stays as it is
const LITERALS = { true: 'True', false: 'False', null: 'None', undefined: 'None', Infinity: 'inf' };
const word = (s) => s.replace(/"[^"]*"|(?<![\w.])[A-Za-z_]\w*(?!\w)/g, (w) => LITERALS[w] ?? (/^locale[A-Z]/.test(w) ? allNames.get(w) ?? w : w));
// (at the commas outside brackets and strings)
function split(s) {
  const out = [''];
  let depth = 0;
  for (const [c] of s.matchAll(/"[^"]*"|[^]/g)) {
    if (/^[([{]$/.test(c)) depth++;
    else if (/^[)\]}]$/.test(c)) depth--;
    if (c === ',' && depth === 0) out.push('');
    else out[out.length - 1] += c;
  }
  return out.map((x) => x.trim());
}
const value = (s) => (/^\[[^]*\]$/.test(s) ? `[${split(s.slice(1, -1)).map(value).join(', ')}]` : /^\{[^]*:[^]*\}$/.test(s) ? object(s, new Map(), false) ?? s : word(s));
// ({ mu: 1 }: the options of a function, mu=1; { g: ["b", "a"] }: a value, a dict)
function object(code, options, inCall) {
  const entries = split(code.slice(1, -1)).map((e) => /^([A-Za-z_]\w*|"[^"]*"):\s*([^]+)$/.exec(e));
  if (entries.some((e) => !e || /=>|\.\.\.\w|^\{[^:]*\}$/.test(e[2]))) return null;
  // (a list outside a call: the order of the levels of a variable)
  const known = ([, k, v]) => (inCall || !v.startsWith('[') ? options.get(k) ?? allOptions.get(k) : undefined);
  if (entries.every(known)) return entries.map((e) => `${known(e)}=${value(e[2])}`).join(', ');
  return `{${entries.map(([, k, v]) => `${k.startsWith('"') ? k : `"${k}"`}: ${value(v)}`).join(', ')}}`;
}
function inPython(code, names, before) {
  const options = names.options;
  // (code of R, and of JavaScript itself)
  if (/\b(TRUE|FALSE)\b|^\w+\([^"]*~|\w\.\w+\(|\);/.test(code) || /\bR's\s+$/.test(before) || ['structuredClone', 'postMessage'].includes(code)) return null;
  if (/^[A-Za-z]\w*\(\)$/.test(code) && !/^locale[A-Z]/.test(code)) return null;
  if (/^\[[^]*[{,][^]*\]$/.test(code)) return value(code);
  if (/^\{[^]*\}$/.test(code)) return object(code, options, false);
  let m = /^([A-Za-z]\w*)\(([^]*)\)$/.exec(code);
  if (m && allNames.has(m[1])) {
    const args = split(m[2]).map((a) => (/^\{[^]*\}$/.test(a) ? object(a, options, true) : a === '...' ? a : value(a)));
    return args.includes(null) ? null : `${allNames.get(m[1])}(${args.join(', ')})`;
  }
  m = /^([A-Za-z]\w*): (true|false|null|undefined|Infinity|"[^"]*"|[\d.]+|\[(?:true|false|, )+\])$/.exec(code);
  if (m && (options.has(m[1]) || allOptions.has(m[1]))) return `${options.get(m[1]) ?? allOptions.get(m[1])}=${value(m[2])}`;
  m = /^([A-Za-z]\w*)( (?:[=<>]|<=|>=) [\w."]+)$/.exec(code);
  if (m && (names.has(m[1]) || allOptions.has(m[1]))) return `${names.get(m[1]) ?? allOptions.get(m[1])}${value(m[2])}`;
  if (/^[A-Za-z]\w*$/.test(code)) return LITERALS[code] ?? names.get(code) ?? allNames.get(code) ?? (/[a-z][A-Z]/.test(code) ? allOptions.get(code) : undefined) ?? (allFields.has(code) ? pyName(code) : null);
  return null;
}
// (the documentation is rStats.js's: links and the code it quotes are turned into Python's)
function text(s, names) {
  return s
    .replace(/\{@link\s+([^}|\s]+)(?:[|\s]+([^}]*))?\}/g, (_, n, label) => label || `\`${allNames.get(n) ?? n}\``)
    .replace(/`([^`]+)`/g, (m, code, at, whole) => {
      const ours = inPython(code, names, whole.slice(0, at));
      return ours === null ? m : `\`${ours}\``;
    })
    .replaceAll('`None` or `None`', '`None`')
    .replace(/\b([Dd]efault:?) (true|false|null)\b/g, (_, d, v) => `${d} ${LITERALS[v]}`)
    .replaceAll('\r\n', '\n')
    .trim();
}
const indent = (s, by) => s.split('\n').map((l) => (l.trim() ? by + l : '')).join('\n');
const escape = (s) => s.replaceAll('\\', '\\\\').replaceAll('"""', '\\"\\"\\"').replace(/"$/, '\\"');

// The Python names of a function's parameters and options. Two names that become one, autoArima's d and D, stay as in the JS.
function pythonNames(f) {
  const js = f.params.flatMap((p) => p.options?.map((o) => o.name) ?? [p.name]);
  const clash = new Set(js.filter((n, i) => js.some((m, k) => k !== i && pyName(m) === pyName(n))));
  const names = new Map(js.map((n) => [n, clash.has(n) ? n : pyName(n)]));
  names.options = new Map((f.params.at(-1)?.options ?? []).map((o) => [o.name, names.get(o.name)]));
  return names;
}

// (the contents of a file: Python gives its path)
const isFile = (p) => /\bFileBytes\b/.test(p.type);

function pythonFunction(f) {
  const last = f.params.at(-1);
  const options = last?.options ?? [];
  const positional = last?.options ? f.params.slice(0, -1) : f.params;
  const names = pythonNames(f);
  const js = [...names.keys()];
  const name = (n) => names.get(n);

  // (one that may be left out before one that may not, armaToMA(ar = [], ma = [], lagMax): given, None for the default)
  const omitted = (i) => positional.slice(i).every((p) => p.optional || p.rest);
  const sig = positional.map((p, i) => (p.rest ? `*${name(p.name)}: Any` : `${name(p.name)}: ${annotation(p.type, p.optional)}${p.optional && omitted(i) ? ' = None' : ''}`));
  if (options.length && !positional.some((p) => p.rest) && !last.positionalFirst) sig.push('*');
  // (None leaves an option out, except where the JS takes null for a value of its own)
  options.forEach((o, i) => {
    sig.push(`${name(o.name)}: ${annotation(o.type, !o.required)}${o.required ? '' : o.nullable ? ' = UNSET' : ' = None'}`);
    // (p_adjust(p, "BH"))
    if (last.positionalFirst && i === 0 && options.length > 1) sig.push('*');
  });

  const about = [text(f.doc, names)];
  const describe = (p) => `${name(p.name)}${p.doc ? `\n${indent(text(p.doc, names), '    ')}` : ''}${isFile(p) ? '\n    In Python: a path (a string without a line break is one), bytes, or an open file.' : ''}`;
  if (js.length) about.push(`Parameters\n----------\n${[...positional, ...options].map(describe).join('\n')}`);
  if (f.returns) about.push(`Returns\n-------\n${text(f.returns, names)}`);
  about.push(`rStats.js: ${f.name}`);
  const define = `def ${functionName(f.name)}(${sig.join(', ')}) -> Any:\n${indent(`"""${escape(about.filter(Boolean).join('\n\n'))}\n"""`, '    ')}\n`;

  // (shown by the package itself: _display.py)
  const shown = { format: 'format_result', print: 'print_result' }[f.name];
  if (shown) return `${define}    return ${shown}(${name('x')}, {${options.map((o) => `"${o.name}": ${name(o.name)}`).join(', ')}})\n`;

  const args = positional.map((p) => (p.rest ? `*${name(p.name)}` : isFile(p) ? `file(${name(p.name)})` : name(p.name)));
  const call = [`"${f.id}"`, `(${args.join(', ')}${args.length === 1 ? ',' : ''})`];
  if (options.length) call.push(`{${options.map((o) => `"${o.name}": ${name(o.name)}`).join(', ')}}`, String(positional.length));
  const nullable = options.filter((o) => o.nullable).map((o) => `"${o.name}"`);
  if (nullable.length) call.push(`frozenset({${nullable.join(', ')}})`);
  if (options.length && !last.optional) call.push('required=True');
  return `${define}    return call(${call.join(', ')})\n`;
}

const head = '# Generated by tools/python/build.mjs from the documentation and types of rStats.js. Do not edit.\n';
writeIfChanged(
  path.join(pkg, '_functions.py'),
  `${head}from __future__ import annotations\n\nfrom typing import Any, Literal\n\nfrom ._display import format_result, print_result\nfrom ._runtime import UNSET, ArrayLike, call, file\n\n` +
    `__all__ = [\n${functions.map((f) => `    "${functionName(f.name)}",\n`).join('')}]\n\n\n${functions.map(pythonFunction).join('\n\n')}`,
);
const entries = {};
for (const f of api.functions) if (seen.has(f.name)) (entries[f.entry] ??= new Set()).add(functionName(f.name));
for (const [entry, names] of Object.entries(entries)) {
  if (functions.some((f) => functionName(f.name) === moduleName(entry))) throw new Error(`the module ${moduleName(entry)} has the name of a function: tools/python/names.mjs MODULE_NAMES`);
  const list = [...names].sort();
  writeIfChanged(path.join(pkg, `${moduleName(entry)}.py`), `${head}"""The functions of rStats.js/${entry}."""\n\nfrom ._functions import (\n${list.map((n) => `    ${n},\n`).join('')})\n\n__all__ = [\n${list.map((n) => `    "${n}",\n`).join('')}]\n`);
}
// (for tools/python/replay.py: the Python name of each function and of its options)
writeIfChanged(
  path.join(out, 'names.json'),
  JSON.stringify(Object.fromEntries(functions.map((f) => {
    const options = f.params.at(-1)?.options;
    const names = pythonNames(f);
    return [f.id, { name: functionName(f.name), positional: f.params.length - (options ? 1 : 0), rest: f.params.some((p) => p.rest), file: isFile(f.params[0] ?? { type: '' }), options: options ? Object.fromEntries(options.map((o) => [o.name, names.get(o.name)])) : null, nullable: (options ?? []).filter((o) => o.nullable).map((o) => o.name) }];
  })), null, 1),
);
console.log(`${functions.length} functions, ${units.length} modules, ${parts.length} parts`);
if (argv.includes('--generate-only')) process.exit(0);

// ---------------------------------------------------------------------------------------------------------------
// The extension module

// (Linux and macOS: the compiler's own target. The interpreter of python.org for macOS is of both architectures)
const mac = platform.startsWith('macosx') && process.arch === 'arm64';
const target = mac ? '' : { 'win-amd64': 'x86_64-pc-windows-msvc', 'win-arm64': 'aarch64-pc-windows-msvc', 'linux-x86_64': '', 'linux-aarch64': '' }[platform];
if (target === undefined) throw new Error(`no build for ${platform} yet`);
const core = path.join(platform === 'win-arm64' ? out : pkg, platform.startsWith('win') ? '_core.pyd' : '_core.abi3.so');
const t0 = Date.now();
const r = spawnSync(process.execPath, [path.join(repo, 'tools/build.mjs'), 'python'], {
  stdio: 'inherit',
  env: { ...(mac ? { MACOSX_DEPLOYMENT_TARGET: '14.0' } : {}), ...process.env, CXX_TARGET: target, REPLAY_GROUP_DIR: out, PYTHON_INCLUDE: includeDir, PYTHON_LIBS: libs, PYTHON_OUT: core },
});
if (r.status !== 0) process.exit(r.status ?? 1);
console.log(`${path.basename(core)}: ${(fs.statSync(core).size / 1e6).toFixed(1)} MB, ${platform}, ${Math.round((Date.now() - t0) / 1000)} s`);
