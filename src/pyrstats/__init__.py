"""R's statistics in Python: the functions of rStats.js, converted to C++, with the same numbers.

>>> import pyrstats as rs
>>> r = rs.t_test([5.1, 4.9, 6.2, 5.8], [6.0, 6.4, 7.1, 6.8], var_equal=True)
>>> r.p_value  # doctest: +SKIP
"""

from . import _functions
from ._functions import *  # noqa: F403
from ._runtime import Function, Result, RStatsWarning

__version__ = "0.1.0"
__all__ = ["Function", "Result", "RStatsWarning", *_functions.__all__]
