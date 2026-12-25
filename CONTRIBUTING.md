# Contributing

## Reporting a wrong number

Please [open an issue](https://github.com/numero-uno-jpn/pyrstats/issues) with a small data set, the call, the result, and what
R gives (the code, the version of R and of the package). Do not include confidential data.

## Where to change what

| | |
|---|---|
| README, `docs` (not `r-functions.md`), `examples`, `validation` | here |
| `src`, `tests`, `cpp`, `third_party`, `tools` | written from the development repository at each version: a change made only here is lost. Please open an issue instead of a pull request |
| How a method computes | [rStats.js](https://github.com/numero-uno-jpn/rStats.js) |

Do not copy code from R or from packages under the GPL into a contribution.

## Building

Needed: Python 3.11 or later with its headers, numpy, clang (20 or later was tried), Node.js 22 or later for the build scripts,
and on Windows the C++ tools of Visual Studio. The first build takes about 20 to 40 minutes, and each compiler process
up to 3 GB of memory.

```sh
python -m pip install numpy pandas pytest setuptools
PYTHON_JOBS=3 node tools/python/build.mjs    # PYTHON names another interpreter, CXX another compiler
python -m pytest
node tools/python/wheel.mjs                  # the wheel, in build/python/dist
```

## Checks

```sh
python -m pytest                       # the package
python validation/validate.py --check  # against the values of R in validation/reference.json
python examples/run.py                 # the pages show what the code prints
Rscript validation/reference.R         # computes the values of R again
```
