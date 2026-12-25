"""Runs the Python blocks of the documents and compares what they print with the ```text block that follows each.

    python examples/run.py [--write] [file.md ...]

--write puts the new output into the documents. Without files: README.md, README.ja.md, examples/*.md and docs/*.md.
The blocks of a document share their names, as in one session. A block marked ```python no-run is only shown.
"""

import contextlib
import io
import os
import re
import sys
import warnings
from pathlib import Path

import pyrstats

ROOT = Path(__file__).resolve().parents[1]
BLOCK = re.compile(r"^```python\n(.*?)^```\n(\n^```text\n(.*?)^```\n)?", re.M | re.S)


def run(path: Path, write: bool) -> bool:
    text = path.read_text(encoding="utf-8")
    names: dict = {"__name__": "__main__"}
    ok = True

    def block(m: re.Match) -> str:
        nonlocal ok
        out = io.StringIO()
        with contextlib.redirect_stdout(out):
            exec(compile(m[1], str(path), "exec"), names)
        printed = "".join(line.rstrip() + "\n" for line in out.getvalue().strip("\n").splitlines())
        if printed != (m[3] or ""):
            ok = False
            if not write:
                print(f"{path.relative_to(ROOT)}: the output differs\n--- in the document\n{m[3] or ''}--- now\n{printed}")
        return f"```python\n{m[1]}```\n" + (f"\n```text\n{printed}```\n" if printed else "")

    new = BLOCK.sub(block, text)
    if write and new != text:
        path.write_text(new, encoding="utf-8", newline="\n")
        print(f"{path.relative_to(ROOT)}: written")
    return ok or write


if __name__ == "__main__":
    sys.stdout.reconfigure(encoding="utf-8")
    os.chdir(ROOT)
    warnings.simplefilter("error")
    # (the warnings R gives too are said in the text)
    warnings.filterwarnings("ignore", category=pyrstats.RStatsWarning)
    given = [Path(a).resolve() for a in sys.argv[1:] if a != "--write"]
    files = given or [p for p in [ROOT / "README.md", ROOT / "README.ja.md", *sorted(ROOT.glob("examples/*.md")), *sorted(ROOT.glob("docs/*.md"))] if p.exists()]
    results = [run(p, "--write" in sys.argv) for p in files]
    print(f"{len(files)} documents, {results.count(False)} with other output")
    sys.exit(0 if all(results) else 1)
