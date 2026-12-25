"""How results are shown: rs.format, rs.print and the repr of a result."""

from __future__ import annotations

import builtins
import textwrap
from typing import Any, Mapping

from . import _core, _runtime
from ._core import Result

FORMAT = "format/index/format"
BLOCKS = "format/index/toBlocks"
EMM_SUMMARY = "models/emmeans/emmSummary"


def _quiet(function: str, args: tuple, options: Any = None, position: int = 0) -> Any:
    return _core.call(function, args)[0]


def _is_grid(x: Any) -> bool:
    return isinstance(x, Result) and x._type_name() == "EmmGrid"


def _with_tests(x: Any, call: Any) -> Any:
    """A grid of emmeans as its summary, which R prints: means with their intervals, contrasts with their tests. The
    format of a grid itself has the estimates and standard errors alone."""
    try:
        if _is_grid(x):
            return call(EMM_SUMMARY, (x,))
        if isinstance(x, Result) and x._type_name() in ("EmmList", "EmtrendsList"):
            parts = {k: x._get(k) for k in x._fields()}
            return {k: call(EMM_SUMMARY, (v,)) if _is_grid(v) else v for k, v in parts.items()}
    except ValueError:  # (no summary: the grid as it is)
        pass
    return x


def format_result(x: Any, options: Mapping[str, Any]) -> str:
    return _runtime.call(FORMAT, (_with_tests(x, _runtime.call),), options, 1)


def _hints(x: Any, options: Mapping[str, Any]) -> list[str]:
    """What the text leaves out and how to see it, with the names of Python."""
    out = []
    for block in _runtime.call(BLOCKS, (x,), options, 1):
        fields = block._fields()
        if "developer" not in fields or block._get("developer") is not True or not isinstance(block._get("text"), str):
            continue
        text = block._get("text")
        if text.startswith("Not shown: ") and isinstance(x, Result):
            names, _, _ = text.removeprefix("Not shown: ").rpartition(" (")
            text = f"Not shown: {', '.join(map(_core.snake, names.split(', ')))} (full=True shows them)"
        out.append(text.replace("format(x, { full: true }) shows", "full=True shows"))
    return out


def print_result(x: Any, options: Mapping[str, Any]) -> None:
    x = _with_tests(x, _runtime.call)
    try:
        text = _runtime.call(FORMAT, (x,), options, 1)
    except (TypeError, ValueError) as e:
        if e.args and str(e).startswith("format: "):
            e.args = (f"print: {str(e).removeprefix('format: ')}", *e.args[1:])
        raise
    builtins.print("\n".join([text, *_hints(x, options)]))


def result_repr(result: Result) -> str:
    """The text of the result, then the names of its fields. Gives no warning, and no error."""
    text = _core.call(FORMAT, (_with_tests(result, _quiet),))[0]
    names = ", ".join(_core.snake(k) for k in result._fields())
    fields = textwrap.fill(f"Fields: {names}", 110, subsequent_indent="  ", break_long_words=False, break_on_hyphens=False)
    return f"{text.rstrip()}\n{fields}"
