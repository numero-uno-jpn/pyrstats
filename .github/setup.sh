# The compiler (and, with "python", build/python/venv, which the later steps find in PYTHON) of the job's system.
set -euo pipefail
case "$(uname -s)" in
Darwin)
  # (the newest Xcode of the image)
  xcode=$(ls -d /Applications/Xcode_*.app | sort -V | tail -1)
  echo "DEVELOPER_DIR=$xcode/Contents/Developer" >> "$GITHUB_ENV"
  export DEVELOPER_DIR=$xcode/Contents/Developer
  python=python3
  clang++ --version | sed -n 1p
  sysctl hw.ncpu hw.memsize
  ;;
Linux)
  if command -v apt-get >/dev/null; then
    export DEBIAN_FRONTEND=noninteractive
    apt-get update -qq
    apt-get install -y -qq clang git ca-certificates libstdc++-14-dev python3-dev python3-venv >/dev/null
    python=python3
  else
    dnf install -y -q clang >/dev/null
    # (the C++ library of the image's GCC, not the old one of the system)
    dir=$(dirname "$(gcc -print-libgcc-file-name)")
    printf '#!/bin/sh\nexec /usr/bin/clang++ --gcc-install-dir=%s "$@"\n' "$dir" > /usr/local/bin/rs-clang++
    chmod +x /usr/local/bin/rs-clang++
    echo "CXX=rs-clang++" >> "$GITHUB_ENV"
    python=/opt/python/cp311-cp311/bin/python
  fi
  clang++ --version | sed -n 1p
  ldd --version | sed -n 1p
  nproc; free -g
  ;;
*)
  # Windows: LLVM is in the image where tools/build.mjs looks for it
  python=python
  "C:/Program Files/LLVM/bin/clang++.exe" --version | sed -n 1p
  ;;
esac
if [ "${1:-}" = python ]; then
  $python -m venv build/python/venv
  case "$(uname -s)" in
    Darwin) py=$PWD/build/python/venv/bin/python; more= ;;
    Linux) py=$PWD/build/python/venv/bin/python; more='auditwheel patchelf' ;;
    *) py=$(cygpath -m "$PWD/build/python/venv/Scripts/python.exe"); more=delvewheel ;;
  esac
  "$py" -m pip install -q --disable-pip-version-check numpy pandas pytest 'setuptools>=77' wheel $more
  echo "PYTHON=$py" >> "$GITHUB_ENV"
fi
