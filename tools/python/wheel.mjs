#!/usr/bin/env node
// Makes the wheel of the Python package (after tools/python/build.mjs) and tests it in a new virtual environment.
//
//   node tools/python/wheel.mjs     -> build/python/dist/pyrstats-<version>-cp311-abi3-<platform>.whl
//
// Windows: the C++ standard library's DLL (msvcp140.dll, not part of Windows nor of Python) goes into the wheel under a name of
// its own (delvewheel), from the redistributable files of Visual Studio (VC_REDIST: their folder).
// Linux: the C++ library is linked in; auditwheel finds the oldest glibc the wheel runs with (its manylinux tag).
// macOS: Apple silicon, macOS 14 and later (MACOSX_DEPLOYMENT_TARGET, as in build.mjs); it uses the system's libraries only.
// PYTHON names the interpreter (default: build/python/venv, with setuptools and delvewheel, or auditwheel and patchelf).
import { spawnSync } from 'node:child_process';
import fs from 'node:fs';
import path from 'node:path';
import { fileURLToPath } from 'node:url';

const repo = path.resolve(path.dirname(fileURLToPath(import.meta.url)), '../..');
// (the public repository pyrstats has the package, its licence and the notices at its root)
const dev = fs.existsSync(path.join(repo, 'port'));
const home = path.join(repo, dev ? 'python' : '');
const licences = dev ? path.relative(repo, path.resolve(repo, process.env.TS2CPP_RSTATS_JS ?? '../rStats.js')) : '.';
const windows = process.platform === 'win32';
const mac = process.platform === 'darwin';
const bin = windows ? 'Scripts/python.exe' : 'bin/python';
const python = process.env.PYTHON ?? path.join(repo, 'build/python/venv', bin);
const platform = spawnSync(python, ['-c', 'import sysconfig; print(sysconfig.get_platform())'], { encoding: 'utf8' }).stdout?.trim();
if (!platform) throw new Error(`cannot run ${python}`);
const arm = platform === 'win-arm64';
const work = path.join(repo, 'build/python', arm ? platform : '');
const run = (cmd, args, opts = {}) => {
  const r = spawnSync(cmd, args, { stdio: 'inherit', ...opts });
  if (r.status !== 0) throw new Error(`${path.basename(cmd)} ${args.slice(0, 4).join(' ')}: exit ${r.status ?? r.error}`);
};
const read = (...p) => fs.readFileSync(path.join(repo, ...p), 'utf8').replaceAll('\r\n', '\n').trim();

function redist() {
  if (process.env.VC_REDIST) return process.env.VC_REDIST;
  for (const root of ['C:/Program Files', 'C:/Program Files (x86)']) {
    const found = fs.globSync(`Microsoft Visual Studio/*/*/VC/Redist/MSVC/*/${arm ? 'arm64' : 'x64'}/*.CRT`, { cwd: root }).sort();
    if (found.length) return path.join(root, found.at(-1));
  }
  throw new Error(`no redistributable files of Visual C++ found for ${platform}: set VC_REDIST`);
}

// A copy of the package with the licences
const stage = path.join(work, 'wheel');
fs.rmSync(stage, { recursive: true, force: true });
for (const f of ['pyproject.toml', 'setup.py', 'README.md']) fs.cpSync(path.join(home, f), path.join(stage, f));
// (PyPI shows the README without the files beside it: its links to them become links to the repository, and the data of its
// example are read from there)
if (!dev) {
  const page = path.join(stage, 'README.md');
  fs.writeFileSync(page, fs.readFileSync(page, 'utf8').replace(/\]\((?!https?:|#|mailto:)([^)\s]+)\)/g, '](https://github.com/numero-uno-jpn/rStats.py/blob/main/$1)')
    .replaceAll('read_csv("examples/data/', 'read_csv("https://raw.githubusercontent.com/numero-uno-jpn/rStats.py/main/examples/data/'));
}
fs.cpSync(path.join(home, 'src'), path.join(stage, 'src'), { recursive: true, filter: (f) => !/__pycache__|\.lib$|\.exp$|egg-info/.test(f) && !f.endsWith(windows ? '.so' : '.pyd') });
if (arm) fs.copyFileSync(path.join(work, '_core.pyd'), path.join(stage, 'src/pyrstats/_core.pyd'));
fs.copyFileSync(path.join(repo, licences, 'LICENSE'), path.join(stage, 'LICENSE'));
const library = (name, use, ...files) => `## ${name}\n\n${use}\n\n${files.map((f) => `\`\`\`\n${read('third_party', f)}\n\`\`\``).join('\n\n')}\n`;
fs.writeFileSync(path.join(stage, 'THIRD_PARTY_NOTICES.md'), [
  read(licences, 'THIRD_PARTY_NOTICES.md'), '\n---\n\n# Libraries in the compiled extension\n',
  library('QuickJS (libregexp, libunicode, cutils)', 'Regular expressions.', 'quickjs/LICENSE'),
  library('simdutf', 'UTF-8 and UTF-16, used under the MIT license.', 'simdutf/LICENSE-MIT'),
  library('mimalloc', 'The memory allocator.', 'mimalloc/LICENSE'),
  windows
    ? '## Microsoft Visual C++ runtime\n\n`msvcp140-*.dll` in `pyrstats.libs` is distributed unmodified except for its name, as the redistributable code of Microsoft Visual Studio.\n'
    : mac ? '' : '## GNU C++ library (libstdc++, libgcc)\n\nLinked in, under the GNU General Public License version 3 with the GCC Runtime Library Exception 3.1.\n',
].join('\n'));

const raw = path.join(work, 'dist-raw');
const dist = path.join(work, 'dist');
for (const d of [raw, dist]) fs.rmSync(d, { recursive: true, force: true });
// (macOS: the platform of the wheel's name, which would be the interpreter's: universal2 for python.org's)
const macTarget = process.env.MACOSX_DEPLOYMENT_TARGET ?? '14.0';
const macEnv = mac ? { MACOSX_DEPLOYMENT_TARGET: macTarget, _PYTHON_HOST_PLATFORM: `macosx-${macTarget}-arm64`, ARCHFLAGS: '-arch arm64' } : {};
run(python, ['-m', 'pip', 'wheel', '--quiet', '--no-deps', '--no-build-isolation', '-w', raw, stage], { env: { ...process.env, ...macEnv } });
const made = path.join(raw, fs.readdirSync(raw)[0]);
if (windows) run(python, ['-m', 'delvewheel', 'repair', '--add-path', redist(), '-w', dist, made]);
else if (mac) fs.cpSync(raw, dist, { recursive: true });
// (auditwheel runs patchelf, which pip puts beside the interpreter)
else run(python, ['-m', 'auditwheel', 'repair', '-w', dist, made], { env: { ...process.env, PATH: `${path.dirname(python)}:${process.env.PATH}` } });
const wheel = path.join(dist, fs.readdirSync(dist)[0]);

// A new environment with the wheel alone, away from the sources
const fresh = path.join(work, 'venv-wheel');
fs.rmSync(fresh, { recursive: true, force: true });
run(python, ['-m', 'venv', fresh]);
const py = path.join(fresh, bin);
run(py, ['-m', 'pip', 'install', '--quiet', '--disable-pip-version-check', wheel, 'pytest', 'pandas']);
run(py, ['-m', 'pytest', '-q', '-p', 'no:cacheprovider', '-c', windows ? 'NUL' : '/dev/null', '--rootdir', path.join(home, 'tests'), path.join(home, 'tests')], { cwd: fresh });
console.log(`${path.relative(repo, wheel)}: ${(fs.statSync(wheel).size / 1e6).toFixed(1)} MB`);
