"""What the generated functions (_functions.py) are built on: the call into C++ and the conversions done in Python."""

from __future__ import annotations

import functools
import inspect
import os
import warnings
from typing import Any, Mapping, Sequence, Union

import numpy as np

from . import _core
from ._core import Function, Result

ArrayLike = Union[float, Sequence[float], np.ndarray, Any]


class RStatsWarning(UserWarning):
    """A warning that R would give for the same call."""


class _Unset:
    """The default of an option for which None is a value of its own."""

    def __repr__(self) -> str:
        return "<default>"


UNSET = _Unset()


_snake = functools.lru_cache(maxsize=None)(_core.snake)


def call(
    function: str,
    args: tuple,
    options: Mapping[str, Any] | None = None,
    position: int = 0,
    nullable: frozenset = frozenset(),
    required: bool = False,
) -> Any:
    """Calls a C++ function: the options that were given become its last argument, an object of the JS names (left out
    when there are none, unless the function requires it)."""
    if options is not None:
        given = {k: v for k, v in options.items() if v is not UNSET and (v is not None or k in nullable)}
        # (auto_arima's d and D: the C++ side also takes a name in Python's form, so that d alone would be read as D too.
        # An option that was left out is said to be, where its Python form is the name of one that was given)
        for k in options:
            if k not in given and _snake(k) in given:
                given[k] = None
        if given or required:
            args = args[:position] + (None,) * (position - len(args)) + (given,)
    value, messages = _core.call(function, args)
    for source, message in messages:
        # (the caller of the public function: call <- the generated function <- the caller)
        warnings.warn(f"{source}: {message}", RStatsWarning, stacklevel=3)
    return value


def file(source: Any) -> Any:
    """The input of a function that reads a file: a path (its bytes), bytes, or a text, which has a line break."""
    if isinstance(source, str) and "\n" not in source and "\r" not in source:
        source = os.fspath(os.path.expanduser(source))
        with open(source, "rb") as f:
            return f.read()
    if isinstance(source, os.PathLike):
        with open(source, "rb") as f:
            return f.read()
    if hasattr(source, "read"):
        return source.read()
    return source


def _callable(f: Any) -> Any:
    """f, called with the arguments it takes: a JS function may be given more than it names."""
    try:
        parameters = inspect.signature(f).parameters.values()
    except (TypeError, ValueError):  # (a builtin without a signature)
        return f
    if any(p.kind is p.VAR_POSITIONAL for p in parameters):
        return f
    n = sum(p.kind in (p.POSITIONAL_ONLY, p.POSITIONAL_OR_KEYWORD) for p in parameters)
    return lambda *args: f(*args[:n])


def _warn(messages: list) -> None:
    for source, message in messages:
        warnings.warn(f"{source}: {message}", RStatsWarning, stacklevel=2)


class Frame(dict):
    """A data frame that a function returned: a dict of its columns. It also keeps what the functions that go on from it
    need (tmerge on the result of tmerge), which a plain copy, dict(frame), does not."""

    __slots__ = ("_marks",)

    def __init__(self, *args: Any, **kwargs: Any) -> None:
        super().__init__(*args, **kwargs)
        self._marks = None

    def copy(self) -> "Frame":
        other = Frame(self)
        other._marks = self._marks
        return other


def _adapt(obj: Any) -> Any:
    """An object the C++ side does not know, as lists, dicts, numbers and strings (or arrays of numbers)."""
    # pandas and other data frames, without importing them
    if hasattr(obj, "columns") and hasattr(obj, "__getitem__"):
        return {str(c): _column(obj[c]) for c in obj.columns}
    if isinstance(obj, np.generic):
        return _scalar(obj)
    if isinstance(obj, np.ndarray) or hasattr(obj, "to_numpy"):
        return _column(obj)
    if isinstance(obj, Mapping):
        return dict(obj)
    if isinstance(obj, (range, set, frozenset)) or hasattr(obj, "__array__"):
        return list(obj) if not hasattr(obj, "__array__") else _column(np.asarray(obj))
    raise TypeError(f"an argument of type {type(obj).__name__} is not accepted")


def _scalar(x: Any) -> Any:
    if x.dtype.kind in "fiubUS":
        return x.item() if x.dtype.kind != "S" else x.item().decode()
    raise TypeError(f"a value of type {x.dtype} is not accepted")


def _missing(x: Any) -> bool:
    # None, NaN, pandas.NA and pandas.NaT
    if x is None or type(x).__name__ in ("NAType", "NaTType"):
        return True
    return isinstance(x, (float, np.floating)) and x != x


def _column(col: Any) -> Any:
    """A column or an array: an array of numbers as it is, anything else as a list with None for a missing value."""
    if getattr(getattr(col, "dtype", None), "name", "") == "category":
        col = col.astype(object)
    a = col.to_numpy() if hasattr(col, "to_numpy") else np.asarray(col)
    if a.dtype.kind in "fiub" and a.dtype.itemsize <= 8 and a.dtype.kind != "b" and a.dtype != np.float16:
        # (native byte order, contiguous)
        return np.ascontiguousarray(a, dtype=np.float64)
    if a.dtype.kind == "f":
        return a.astype(np.float64)
    if a.dtype.kind in "bU":
        return a.tolist()
    if a.dtype.kind in "OT":
        if a.ndim != 1:
            return [_column(row) for row in a]
        items = [None if _missing(x) else x.item() if isinstance(x, np.generic) else x for x in a.tolist()]
        for x in items:
            if x is not None and not isinstance(x, (bool, int, float, str, Result, list, tuple, dict)):
                raise TypeError(f"an array element of type {type(x).__name__} is not accepted")
        return items
    raise TypeError(f"an array of {a.dtype} is not accepted")


def _to_numpy(buffer: bytearray, shape: tuple) -> np.ndarray:
    return np.frombuffer(buffer, dtype=np.float64).reshape(shape)


def _plain(x: Any) -> Any:
    if isinstance(x, Result):
        return x.to_dict()
    if isinstance(x, list):
        return [_plain(e) for e in x]
    if isinstance(x, dict):
        return {k: _plain(v) for k, v in x.items()}
    return x


def _to_dict(result: Result) -> dict:
    return {_core.snake(k): _plain(result._get(k)) for k in result._fields()}


def _brief(x: Any) -> str:
    if isinstance(x, Result):
        return f"<{x._type_name()}>"
    if isinstance(x, np.ndarray):
        if x.size > 12:
            return f"<array {' x '.join(map(str, x.shape))}>"
        return np.array2string(x, separator=", ", precision=6, max_line_width=10**6).replace("\n", "")
    if isinstance(x, float):
        return f"{x:.7g}"
    if isinstance(x, (list, dict)) and len(x) > 6:
        return f"<{type(x).__name__} of {len(x)}>"
    if isinstance(x, list):
        return "[" + ", ".join(map(_brief, x)) + "]"
    if isinstance(x, dict):
        return "{" + ", ".join(f"{k!r}: {_brief(v)}" for k, v in x.items()) + "}"
    return repr(x)


def _repr(result: Result) -> str:
    from . import _display  # (which needs this module)

    try:
        return _display.result_repr(result)
    except Exception:  # (a repr must not fail: the fields with their values)
        return _repr_fields(result)


def _repr_fields(result: Result) -> str:
    fields = [(_core.snake(k), _brief(result._get(k))) for k in result._fields()]
    width = max((len(k) for k, _ in fields), default=0)
    return "\n".join([result._type_name(), *(f"  {k:<{width}}  {v}" for k, v in fields)])


_core.set_hooks(_adapt, _to_numpy, _repr, _to_dict, _callable, _warn, Frame)
# (the generator behind functions that draw without set_seed: V8's, which the C++ starts from a fixed seed)
_core.seed_math_random(int.from_bytes(os.urandom(8), "little", signed=True))
