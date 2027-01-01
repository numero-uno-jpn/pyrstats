"""The Python layer: conversions, options, errors, results. The numbers themselves are checked against the recorded calls
of rStats.js by tools/python/check.mjs; here only a few, against R (rStats.js's fixtures, made with R 4.6.2)."""

import copy
import gc
import inspect
import json
import math
import os
import subprocess
import sys
import time
import warnings
from fractions import Fraction
from pathlib import Path

import numpy as np
import pytest

import pyrstats as rs

HERE = Path(__file__).resolve().parent
# (in the public repository beside the tests; where the package is made, in rStats.js)
FIXTURES = HERE / "fixtures" if (HERE / "fixtures").exists() else HERE.parents[2] / "rStats.js" / "test" / "fixtures"
X = [5.1, 4.9, 6.2, 5.8, 6.0]
Y = [6.0, 6.4, 7.1, 6.8, 7.7]


def numbers(x):
    """The fixtures write numbers as strings."""
    if isinstance(x, list):
        return [numbers(e) for e in x]
    if isinstance(x, dict):
        return {k: numbers(v) for k, v in x.items()}
    if x == "NA":
        return math.nan
    try:
        return float(x) if isinstance(x, str) else x
    except ValueError:
        return x


def fixture(name):
    p = FIXTURES / f"{name}.json"
    if not p.exists():
        pytest.skip("rStats.js is not beside this repository")
    return json.loads(p.read_text(encoding="utf-8"))["cases"]


# --- against R -------------------------------------------------------------------------------------------------------


def constant(args):
    """Every sample (or the differences of the pairs) without variance."""
    x, y = args["x"], args.get("y")
    samples = [np.subtract(x, y)] if args.get("paired") else [x] if y is None else [x, y]
    return all(np.ptp(s) <= 1e-12 * np.max(np.abs(s)) for s in samples)


def test_t_test_against_r():
    done = refused = far = 0
    for c in fixture("tTest"):
        # (the reference values: computed with more digits, where R's own overflow)
        args, expected = numbers(c["args"]), numbers(c.get("reference") or c["expected"])
        if "statistic" not in (expected or {}) or set(args) - {"x", "y", "alternative", "mu", "paired", "varEqual", "confLevel"}:
            continue
        # (a sample of one value is written as a number)
        args.update({k: [args[k]] for k in ("x", "y") if isinstance(args.get(k), float)})
        options = {"alternative": args.get("alternative"), "mu": args.get("mu"), "paired": args.get("paired"),
                   "var_equal": args.get("varEqual"), "conf_level": args.get("confLevel")}
        try:
            r = rs.t_test(args["x"], args.get("y"), **options)
        except ValueError as e:
            # (rStats.js refuses constant data, where R gives NaN or an infinite statistic: its design rule 1)
            assert "essentially constant" in str(e) and constant(args), args
            refused += 1
            continue
        # (data far from 0 against their spread: R subtracts rounded means, pyrstats does not)
        values = np.concatenate([np.ravel(args[k]) for k in ("x", "y") if args.get(k) is not None]).astype(float)
        values = values[np.isfinite(values)]
        if np.ptp(values) < 1e-4 * np.max(np.abs(values)):
            far += 1
            continue
        assert r.statistic == pytest.approx(expected["statistic"], rel=1e-9, abs=1e-12, nan_ok=True)
        assert r.p_value == pytest.approx(expected["pValue"], rel=1e-9, abs=1e-300, nan_ok=True)
        done += 1
    assert done > 600 and refused < 60 and far < 60


@pytest.mark.filterwarnings("ignore::pyrstats.RStatsWarning")
def test_lm_and_glm_against_r():
    for name, fit in (("lm", rs.lm), ("glm", rs.glm)):
        done = 0
        for c in fixture(name):
            args, expected = numbers(c["args"]), numbers(c["expected"])
            if "coefficients" not in (expected or {}) or set(args) - {"x", "y", "newdata", "family", "link", "intercept", "level"}:
                continue
            if name == "glm" and args["family"] == "binomial" and expected["deviance"] < 1e-8:
                continue  # (separated data: no finite estimate, the coefficients are where the iterations stopped)
            options = {k: args[k] for k in ("family", "link", "intercept") if k in args}
            r = fit(np.array(args["x"], dtype=float), args["y"], **options)
            assert list(r.coefficients) == pytest.approx(expected["coefficients"], rel=1e-6, abs=1e-8, nan_ok=True)
            done += 1
        assert done > 5, name


# --- arguments -------------------------------------------------------------------------------------------------------


def same(a, b):
    a, b = a.to_dict(), b.to_dict()
    np.testing.assert_equal(a, b)


@pytest.mark.parametrize("make", [tuple, np.array, lambda v: np.array([v, v]).T[:, 0]])
def test_the_forms_of_a_vector_give_the_same(make):
    same(rs.t_test(X, Y), rs.t_test(make(X), make(Y)))


def test_integers_and_byte_order():
    for dtype in (np.int8, np.int32, np.int64, np.uint16, np.float32, ">f8", ">i4"):
        assert rs.mean(np.array([1, 2, 4], dtype=dtype)) == pytest.approx(7 / 3, rel=1e-15)
    assert rs.mean(range(5)) == 2.0
    assert rs.mean([np.float64(1), np.int64(2)]) == 1.5


def test_missing_numbers_are_nan():
    assert math.isnan(rs.mean([1.0, None, 3.0]))
    assert rs.mean([1.0, None, 3.0], na_rm=True) == 2.0
    assert rs.mean([1.0, math.nan, 3.0], na_rm=True) == 2.0


def test_none_leaves_an_option_out():
    same(rs.t_test(X, Y, mu=None, var_equal=None), rs.t_test(X, Y))


def test_unknown_option():
    with pytest.raises(TypeError, match="varequal"):
        rs.t_test(X, Y, varequal=True)


def test_wrong_types_are_refused():
    with pytest.raises(TypeError):
        rs.t_test(X, Y, var_equal=1)
    with pytest.raises(TypeError):
        rs.t_test(X, Y, mu="1")
    with pytest.raises(TypeError):
        rs.mean(object())
    with pytest.raises(TypeError):
        rs.mean(np.array(["2020-01-01"], dtype="datetime64[D]"))
    deep = []
    for _ in range(1000):
        deep = [deep]
    with pytest.raises((TypeError, ValueError)):
        rs.mean(deep)


def test_errors_of_the_functions():
    with pytest.raises(ValueError, match="enough") as e:
        rs.t_test([1.0])
    assert e.value.js_name in ("RangeError", "Error")


# --- data frames -----------------------------------------------------------------------------------------------------


DATA = {"y": [4.2, 5.1, 6.3, 5.9, 7.7, 8.1, 9.0, 8.4], "x": [1, 2, 3, 4, 5, 6, 7, 8], "g": ["a", "b", "a", "b", "a", "b", "a", "b"]}


def test_formula_with_a_dict_and_pandas():
    pd = pytest.importorskip("pandas")
    a = rs.lm("y ~ x + g", DATA)
    same(a, rs.lm("y ~ x + g", pd.DataFrame(DATA)))
    same(a, rs.lm("y ~ x + g", pd.DataFrame(DATA).astype({"g": "category"})))
    same(a, rs.lm("y ~ x + g", {k: np.array(v) for k, v in DATA.items()}))


def test_missing_values_in_a_data_frame():
    pd = pytest.importorskip("pandas")
    data = {**DATA, "g": ["a", None, *DATA["g"][2:]]}
    a = rs.lm("y ~ x + g", data)
    assert len(a.residuals) == 7
    same(a, rs.lm("y ~ x + g", pd.DataFrame(data)))


# --- results ---------------------------------------------------------------------------------------------------------


def test_fields():
    r = rs.t_test(X, Y)
    assert isinstance(r, rs.Result)
    assert isinstance(r.conf_int, np.ndarray) and r.conf_int.shape == (2,)
    assert r.p_value == r.pValue
    assert "p_value" in dir(r) and "p_value" in repr(r)
    with pytest.raises(AttributeError, match="no_such"):
        r.no_such
    assert not hasattr(r, "no_such")
    d = r.to_dict()
    assert d["p_value"] == r.p_value and isinstance(d["data_usage"], dict)


def test_print_goes_to_stdout(capsys):
    r = rs.lm("y ~ x", DATA)
    rs.print(r)
    out, err = capsys.readouterr()
    assert out.startswith(rs.format(r)) and err == ""
    assert "{" not in out  # (hints in the syntax of JavaScript)


def test_grids_are_shown_with_intervals_and_tests():
    e = rs.emmeans(rs.lm("y ~ g", DATA), "pairwise ~ g")
    assert (e._type_name(), e.contrasts._type_name()) == ("EmmList", "EmmGrid")  # (on every system)
    means, contrasts = rs.format(e).split("contrasts")
    assert "lower CL" in means and "p-value" in contrasts
    assert "p-value" in rs.format(e.contrasts) and "p-value" in repr(e.contrasts)
    assert "| p-value |" in rs.format(e.contrasts, as_="markdown")


def test_repr():
    r = rs.lm("y ~ x", DATA)
    with warnings.catch_warnings():
        warnings.simplefilter("error")
        text = repr(r)
    assert text.startswith(rs.format(r).rstrip()) and "Fields: " in text and "coef_table" in text
    # (inside a function that C++ calls)
    seen = []
    rs.optim([0.0, 0.0], lambda q: (seen.append(repr(r)), (q[0] - 1) ** 2 + q[1] ** 2)[1])
    assert set(seen) == {text}


def test_arrays_are_the_callers_own():
    r = rs.t_test(X, Y)
    first = r.conf_int
    before = first.copy()
    first[0] = 99
    assert (r.conf_int == before).all()


def test_a_result_is_not_copied():
    with pytest.raises(TypeError):
        copy.copy(rs.t_test(X, Y))
    with pytest.raises(TypeError):
        rs.Result()


def test_names_of_columns_are_kept():
    r = rs.lm("yValue ~ xValue", {"yValue": DATA["y"], "xValue": DATA["x"]})
    assert "xValue" in repr(r.to_dict())


def test_a_fit_is_passed_on():
    fit = rs.lm("y ~ x", DATA)
    p = rs.predict(fit, {"x": [9, 10]})
    b = rs.lm(np.array(DATA["x"]), DATA["y"]).coefficients
    assert list(p.fit) == pytest.approx([b[0] + 9 * b[1], b[0] + 10 * b[1]])


def test_lmer_fit_keeps_its_identity():
    # (the C++ refuses a copy of a fit: "not a copy of one")
    rng = np.random.default_rng(1)
    g = np.repeat(np.arange(8), 6)
    x = np.tile(np.arange(6.0), 8)
    data = {"y": 2 + 0.5 * x + rng.normal(0, 1, 8)[g] + rng.normal(0, 0.5, 48), "x": x, "g": [f"s{i}" for i in g]}
    fit = rs.lmer("y ~ x + (1 | g)", data)
    assert rs.lmer_anova(fit) is not None
    with pytest.raises((TypeError, ValueError)):
        rs.lmer_anova(fit.to_dict())


# --- warnings and random numbers -------------------------------------------------------------------------------------


def separated():
    return rs.glm([1.0, 2, 3, 4, 5, 6], [0.0, 0, 0, 1, 1, 1], family="binomial")


def test_warnings():
    with pytest.warns(rs.RStatsWarning) as w:
        r = separated()
    assert len(r.warnings) > 0
    assert w[0].filename == __file__
    with warnings.catch_warnings():
        warnings.simplefilter("error")
        with pytest.raises(rs.RStatsWarning):
            separated()


def test_random_numbers():
    rs.set_seed(42)
    a = rs.rnorm(3)
    rs.set_seed(42)
    assert (rs.rnorm(3) == a).all()
    # R: set.seed(42); rnorm(3)
    assert list(a) == pytest.approx([1.37095845, -0.56469817, 0.36312841], abs=1e-8)


def test_random_numbers_differ_between_processes():
    code = "import pyrstats as rs; print(rs.rnorm(2).tolist())"
    env = {**os.environ, "PYTHONPATH": str(Path(rs.__file__).parents[1])}
    out = {subprocess.run([sys.executable, "-c", code], capture_output=True, text=True, env=env, check=True).stdout for _ in range(2)}
    assert len(out) == 2


# --- the package -----------------------------------------------------------------------------------------------------


def test_names_agree_with_the_generator():
    # (tools/python/names.mjs made the options' names, port/python/py_node.hpp finds fields by them)
    names = next((p for p in (HERE.parents[i] / "build/python" / d / "names.json" for i in (0, 1) for d in ("", "win-arm64")) if p.exists()), None)
    if names is None:
        pytest.skip("not built here")
    for f in json.loads(names.read_text(encoding="utf-8")).values():
        for js, py in (f["options"] or {}).items():
            assert py in (rs._core.snake(js), rs._core.snake(js) + "_", js)


def test_every_function_is_documented_and_bound():
    ids = set(rs._core.function_ids())
    assert {rs._display.FORMAT, rs._display.BLOCKS, rs._display.EMM_SUMMARY} <= ids
    for name in rs._functions.__all__:
        f = getattr(rs, name)
        assert inspect.getdoc(f)
        # (those two go through _display.py)
        assert name in ("format", "print") or any(c in ids for c in f.__code__.co_consts if isinstance(c, str)), name


def test_memory_does_not_grow():
    x = np.arange(200_000.0) % 97

    def round_():
        for _ in range(60):
            r = rs.t_test(x, x + 1)
            r.to_dict()
            rs.pnorm(x)
            with pytest.raises(ValueError):
                rs.t_test([1.0])

    def used():
        gc.collect()
        if sys.platform == "linux":
            return int(Path("/proc/self/statm").read_text().split()[1]) * os.sysconf("SC_PAGE_SIZE") // 1024
        out = subprocess.run(["tasklist", "/FI", f"PID eq {os.getpid()}", "/FO", "CSV", "/NH"], capture_output=True).stdout
        return int("".join(c for c in out.decode("ascii", "ignore").strip().split('","')[-1] if c.isdigit()))

    if sys.platform not in ("win32", "linux"):
        pytest.skip("reads the memory with tasklist or /proc")
    round_()
    before = used()
    round_()
    round_()
    # (one array of the loop that leaked would be 1.6 MB a call: 190 MB)
    assert used() - before < 40_000


# --- functions as arguments and results --------------------------------------------------------------------------------


def rosenbrock(p):
    return 100 * (p[1] - p[0] ** 2) ** 2 + (1 - p[0]) ** 2


def test_functions_as_arguments():
    r = rs.optim([-1.2, 1], rosenbrock)
    # R: optim(c(-1.2, 1), fr)
    assert list(r.par) == pytest.approx([1.000260, 1.000506], abs=1e-6)
    assert rs.integrate(math.exp, 0, 1).value == pytest.approx(math.e - 1, rel=1e-12)
    # (numpy's results, a lambda, a function that takes fewer arguments than it is given)
    assert rs.uniroot(lambda x: np.cos(x), 0, 3).root == pytest.approx(math.pi / 2, abs=1e-3)
    assert list(rs.grad(lambda x: np.sum(np.square(x)), [1.0, 2.0])) == pytest.approx([2, 4], rel=1e-8)
    assert rs.ks_test([0.1, 0.4, 0.7], lambda q: rs.punif(q)).p_value == rs.ks_test([0.1, 0.4, 0.7], rs.punif).p_value


def test_an_exception_in_a_function_comes_back():
    class Mine(Exception):
        pass

    def f(x):
        raise Mine("stop here")

    with pytest.raises(Mine, match="stop here") as e:
        rs.integrate(f, 0, 1)
    assert any(t.name == "f" for t in e.traceback)

    def interrupted(x):
        raise KeyboardInterrupt

    with pytest.raises(KeyboardInterrupt):
        rs.optim([1.0, 1.0], interrupted)
    # (nothing is left over for the next call)
    assert rs.mean([1.0, 2.0]) == 1.5


def test_what_a_function_returns_is_checked():
    with pytest.raises(TypeError, match="returned"):
        rs.integrate(lambda x: "one", 0, 1)
    with pytest.raises(TypeError, match="function"):
        rs.integrate(3, 0, 1)


def test_functions_as_results():
    f = rs.ecdf([1.0, 2.0, 3.0, 4.0])
    assert isinstance(f, rs.Function)
    assert f(2.5) == 0.5
    with pytest.raises(TypeError):
        f("x")
    with pytest.raises(TypeError):
        f(1, 2, 3)
    s = rs.splinefun([0.0, 1, 2, 3], [0.0, 1, 4, 9])
    assert list(s([1.0, 2.0])) == pytest.approx([1, 4])
    assert list(s([1.0, 2.0], deriv=1)) == pytest.approx([2, 4])
    assert list(s([1.0, 2.0], {"deriv": 2})) == pytest.approx([2, 2])
    assert list(s([1.0, 2.0], 1)) == pytest.approx([2, 4])
    # (given to C++ again)
    assert rs.integrate(f, 0, 1.5).value == pytest.approx(0.125, abs=1e-4)


def test_warnings_inside_a_function_are_kept():
    def f(x):
        separated()
        return x

    with pytest.warns(rs.RStatsWarning):
        assert rs.integrate(f, 0, 1).value == pytest.approx(0.5)


def test_generic_functions():
    assert sorted(rs.sample(["a", "b", "c"])) == ["a", "b", "c"]
    rs.set_seed(1)
    # R: set.seed(1); sample(1:5)
    assert list(rs.sample([1, 2, 3, 4, 5])) == [1, 4, 3, 5, 2]
    s = rs.split([1.0, 2.0, 3.0], ["a", "b", "a"])
    assert list(s["a"]) == [1, 3]


def test_missing_labels():
    x, g = [1.0, 2.5, 2.0, 4.0, 5.5, 4.5, 9.0], ["a", "a", "a", "b", "b", "b", None]
    a = rs.kruskal_test(x, g)
    assert a.p_value == rs.kruskal_test(x[:6], g[:6]).p_value
    assert a.p_value == rs.kruskal_test(x, [*g[:6], math.nan]).p_value
    assert a.p_value == rs.kruskal_test(x, [1, 1, 1, 2, 2, 2, None]).p_value


def test_a_data_frame_with_columns_a_function_cannot_use():
    a = rs.loess("y ~ x", {"x": DATA["x"], "y": DATA["y"]})
    assert list(a.fitted) == list(rs.loess("y ~ x", DATA).fitted)


def test_a_record_that_is_not_a_data_frame_drops_nothing():
    with pytest.raises(TypeError):
        rs.boxplot_data({"a": [1.0, 2.0, 3.0], "b": ["x", "y", "z"]})


def test_a_result_that_goes_on():
    # (tmerge: the second call and tmerge_counts need what the first one kept with its result)
    base = {"id": [1, 2], "fu": [20, 20], "st": [1, 0]}
    one = rs.tmerge(base, base, id="id", ops={"death": {"type": "event", "time": "fu", "value": "st"}})
    assert list(one) == ["id", "fu", "st", "tstart", "tstop", "death"]
    two = rs.tmerge(one, {"id": [1, 1, 2], "day": [3, 6, 4], "v": [1, 2, 10]}, id="id", ops={"v": {"type": "tdc", "time": "day", "value": "v"}})
    assert list(two["tstop"]) == [3, 6, 20, 4, 20]
    assert set(rs.tmerge_counts(two).keys()) == {"death", "v"}
    with pytest.raises(TypeError):
        rs.tmerge_counts(dict(two))


def test_p_adjust():
    p = [0.01, 0.02, 0.03]
    # R: p.adjust(p, "BH"); p.adjust(p)
    assert list(rs.p_adjust(p, "BH")) == list(rs.p_adjust(p, method="BH")) == pytest.approx([0.03, 0.03, 0.03])
    assert list(rs.p_adjust(p)) == pytest.approx([0.03, 0.04, 0.04])


def test_options_that_differ_in_case_alone():
    # (d alone was read as the seasonal D too)
    y = [5.1, 6.3, 4.8, 7.2, 6.1, 7.4, 5.9, 8.1, 7.0, 8.6, 6.8, 9.3, 8.1, 9.5, 7.9, 10.2, 9.0, 10.8, 8.8, 11.4]
    for given in ({"d": 1}, {"D": 1}, {"d": 1, "D": 0}, {"d": 0, "D": 1}):
        arma = rs.auto_arima(y, frequency=4, **given).arma
        for k, i in (("d", 5), ("D", 6)):
            if k in given:
                assert arma[i] == given[k]
    assert rs.auto_arima(y, frequency=4, d=1, max_seasonal_d=0).arma[6] == 0


def test_r_code():
    # the names of the function and of its options, as in Python and as in rStats.js
    for name, option in (("glm", "na_action"), ("glm", "naAction")):
        code = rs.r_code(name, ["y ~ age", rs.ref("data"), {"family": "poisson", option: "exclude"}])
        assert code.call == "glm(y ~ age, data = data, family = poisson(), na.action = na.exclude)"
    for name in ("glm_predict", "glmPredict"):
        assert rs.r_code(name, [rs.ref("fit"), {"type": "response"}]).call == 'predict(fit, type = "response", se.fit = TRUE)'
    code = rs.r_code("glm", ["y ~ age", rs.ref("data"), {"no_such": 1}])
    assert code.call is None and "no_such" in code.unsupported[0].message
    assert rs.r_code("no_such", []).unsupported[0].code == "function"
    # (the values themselves)
    assert rs.r_code("pbinom", [[1, 2, 3], 5, 0.5]).call == "pbinom(c(1, 2, 3), 5, 0.5)"


def test_empty_fields_are_none():
    # (a field that the type of the result has, without a value; an unknown name is an AttributeError)
    code = rs.r_code("sobel_test", [])
    assert code.call is None and "call" not in code.to_dict()
    with pytest.raises(AttributeError, match="no_such"):
        code.no_such


def test_nls_where_the_symbolic_derivative_is_not_finite():
    # (x^b at x = 0: 0 * log(0))
    fit = rs.nls("y ~ a*x^b", {"x": [0, 1, 2, 3, 4, 5, 6], "y": [0.1, 2.1, 5.8, 10.2, 16.1, 22.1, 29.6]}, start={"a": 1, "b": 1.5})
    assert fit.coefficients["a"] == pytest.approx(1.9796100602618123, rel=1e-12)
    assert fit.coefficients["b"] == pytest.approx(1.5066401787174972, rel=1e-12)


def test_r_code_knows_every_function():
    from pyrstats import _functions

    # (the names that differ from the rule too: car_anova is Anova, ss_logis SSlogis)
    names = [n for n in _functions.__all__ if callable(getattr(rs, n))]
    assert len(names) > 900
    unknown = [n for n in names if any(u.code == "function" for u in rs.r_code(n, []).unsupported)]
    assert unknown == []
    code = rs.r_code("t_test", [[1, 2, 3], [2, 4, 7], {"var_equal": True}])
    assert code.call == "t.test(c(1, 2, 3), c(2, 4, 7), var.equal = TRUE)"
    # (the labels in the order of rStats.js, by code point)
    code = rs.r_code("kruskal_test", [[1, 2, 3, 4], ["b", "a", "B", "a"]])
    assert code.call == 'kruskal.test(c(1, 2, 3, 4), factor(c("b", "a", "B", "a"), levels = c("B", "a", "b")))'
    data = {"y": ["No", "Yes", "No", "Yes"], "x": [1, 2, 3, 5], "id": [1, 1, 2, 2]}
    code = rs.r_code("geeglm", ["y ~ x", data, {"id": "id", "family": "binomial", "levels": {"y": ["No", "Yes"]}}])
    assert 'y = match(y, c("No", "Yes")) - 1)' in code.call and code.packages == ["geepack"]
    assert rs.r_code("sobel_test", []).unsupported[0].code == "not-in-r"
    # (an argument left out)
    assert rs.r_code("cohens_d", [[1, 2, 4], None, {"mu": 5}]).call == "effectsize::cohens_d(c(1, 2, 4), mu = 5)"


def test_no_module_hides_a_function():
    import importlib
    import pkgutil

    for m in pkgutil.iter_modules(rs.__path__):
        if not m.name.startswith("_"):
            importlib.import_module(f"pyrstats.{m.name}")
            assert m.name not in rs.__all__


# --- files -------------------------------------------------------------------------------------------------------------


def test_files(tmp_path):
    p = tmp_path / "d.csv"
    p.write_text("x,y\n1,2\n3,4\n", encoding="utf-8")
    texts = [str(p), p, p.read_bytes(), "x,y\n1,2\n3,4\n"]
    for source in texts:
        r = rs.read_csv(source)
        assert "x" in repr(r.to_dict() if isinstance(r, rs.Result) else r)
    with open(p, "rb") as f:
        rs.read_csv(f)
    with pytest.raises(FileNotFoundError):
        rs.read_csv("no_such_file.csv")


def test_mixed_models_of_the_same_data_are_compared():
    # (each fit has its own copy of the data in C++: the contents are compared, not the object)
    n = 60
    x = [((7 * i) % 11) / 11 for i in range(n)]
    y = [(i % 5) + 0.3 * x[i] + ((13 * i) % 7) / 7 for i in range(n)]
    b = [float((11 * i) % 17 + 6 * x[i] > 10) for i in range(n)]
    data = {"y": y, "b": b, "x": x, "z": [((5 * i) % 13) / 13 for i in range(n)], "g": [f"g{i % 6}" for i in range(n)]}
    small, full = rs.lmer("y ~ x + (1 | g)", data), rs.lmer("y ~ x + z + (1 | g)", data)
    assert len(rs.lmer_anova([small, full]).p_value) == 2
    gsmall, gfull = (rs.glmer(f, data, family="binomial") for f in ("b ~ x + (1 | g)", "b ~ x + z + (1 | g)"))
    assert len(rs.glmer_anova([gsmall, gfull]).p_value) == 2
    other = rs.lmer("y ~ x + z + (1 | g)", {**data, "y": [v + 1 for v in y]})
    with pytest.raises(ValueError, match="same data object"):
        rs.lmer_anova([small, other])


def test_mixed_models_of_data_with_a_missing_value():
    # (the fits hold the data: a missing value equals itself where they are compared)
    n = 40
    x = [((7 * i) % 11) / 11 for i in range(n)]
    y = [(i % 5) + 0.3 * x[i] + ((13 * i) % 7) / 7 for i in range(n)]
    y[3] = float("nan")
    data = {"y": y, "x": x, "z": [((5 * i) % 13) / 13 for i in range(n)], "g": [f"g{i % 5}" for i in range(n)]}
    full, small = rs.lmer("y ~ x + z + (1 | g)", data), rs.lmer("y ~ x + (1 | g)", data)
    assert len(rs.lmer_anova([small, full]).p_value) == 2
    step = rs.lmer_step(full, reduce_random=False)
    assert (step.model.data_usage.n_input, step.model.data_usage.n_used) == (n, n - 1)


@pytest.mark.parametrize("family", ["gaussian", {"family": "gaussian", "link": "log"}, "Gamma"])
def test_marginal_means_of_a_glm(family):
    # (a gaussian fit computes on a scaled response, which emmeans did not find: a TypeError)
    d = {"y": [5.4, 6.1, 2.3, 1.1, 3.7, 2.8, 3.1, 5.0, 3.3, 1.3], "x": [-0.8, -0.4, -0.3, -1.2, 1.3, 0.2, 1.4, -0.6, -0.8, 0.8], "h": list("qppqpppqqp")}
    fit = rs.glm("y ~ x + h", d, family=family)
    grid = rs.emmeans(fit, ["h"])
    if family == "gaussian":
        assert rs.emm_summary(grid).data["emmean"] == pytest.approx(rs.emm_summary(rs.emmeans(rs.lm("y ~ x + h", d), ["h"])).data["emmean"], rel=1e-12)


def test_a_missing_label_is_the_same_missing_label():
    # (None among the labels was unequal to itself: lmer_step refitted the rows used and lost the count of those left out)
    n = 40
    x = [((7 * i) % 11) / 11 for i in range(n)]
    y = [(i % 5) + 0.3 * x[i] + ((13 * i) % 7) / 7 for i in range(n)]
    data = {"y": y, "x": x, "g": [None if i == 7 else f"g{i % 5}" for i in range(n)]}
    usage = rs.lmer_step(rs.lmer("y ~ x + (1 | g)", data)).model.data_usage
    assert (usage.n_input, usage.n_used) == (n, n - 1)


def test_models_with_the_weights_of_weightit():
    # (the result of one function among the options of another; the values are rStats.js's)
    age = [52, 61, 45, 70, 58, 49, 66, 73, 55, 62, 47, 68, 59, 51, 64, 71, 56, 48, 67, 60, 53, 65, 50, 69]
    treat = [0, 1, 0, 1, 1, 0, 0, 1, 0, 1, 0, 1, 0, 1, 1, 1, 0, 0, 1, 0, 1, 0, 0, 1]
    y = [7.1, 6.2, 8.0, 5.1, 6.6, 7.9, 6.3, 4.8, 7.4, 6.1, 8.2, 5.6, 6.9, 7.7, 5.9, 5.0, 7.0, 7.6, 5.8, 6.8, 7.2, 6.4, 7.8, 5.3]
    months = [14, 9, 20, 5, 11, 18, 8, 4, 15, 10, 21, 6, 13, 17, 7, 3, 16, 19, 2, 12, 22, 1, 23, 24]
    died = [0 if i % 4 == 3 else 1 for i in range(24)]
    w = rs.weightit(treat, {"age": age}, estimand="ATE")
    fit = rs.lm_weightit(treat, y, weightit=w)
    assert fit.coefficients == pytest.approx([6.990223258571753, -0.5338009415778866], rel=1e-10)
    assert fit.se == pytest.approx([0.13869212548874596, 0.15872461360846896], rel=1e-10)
    assert rs.lm_weightit(treat, y, weightit=w, vcov="HC0").se[1] == pytest.approx(0.4037118271826121, rel=1e-10)
    ratio = rs.glm_weightit(treat, [int(v > 6.5) for v in y], weightit=w, family="quasipoisson")
    assert (ratio.coefficients[1], ratio.se[1]) == pytest.approx((-0.23598948830983094, 0.1762983806699147), rel=1e-10)
    cox = rs.coxph_weightit(months, died, treat, weightit=w)
    assert (cox.coefficients[0], cox.se[0]) == pytest.approx((-0.42914255280239, 0.38254322113561035), rel=1e-10)
    with pytest.raises(ValueError):
        rs.lm_weightit(treat, y, weightit=rs.trim_weights(w, at=0.9))


def test_data_far_from_zero():
    # (the means were rounded before they were subtracted: at a billion times the spread F was off by about 1e-6)
    a, b, c = [1.0, 2.5, 3.0, 4.5], [2.0, 3.5, 5.0, 5.5], [4.0, 4.5, 6.0, 8.5]
    far = [[v + 2.0**30 for v in g] for g in (a, b, c)]
    assert rs.t_test(far[0], far[1]).statistic == pytest.approx(rs.t_test(a, b).statistic, rel=1e-13)
    assert rs.oneway_test(far).statistic == pytest.approx(rs.oneway_test([a, b, c]).statistic, rel=1e-13)


@pytest.mark.parametrize("n", [63, 64, 65, 1000])
def test_long_vectors_have_exact_sums(n):
    # (from 64 values on, other loops than for short vectors)
    x = np.sin(np.arange(n)) * 10.0 ** (np.arange(n) % 7)
    exact = [Fraction(float(v)) for v in x]
    m = sum(exact) / n
    assert rs.mean(x) == float(m)
    assert rs.variance(x) == float(sum((v - m) ** 2 for v in exact) / (n - 1))


@pytest.mark.parametrize("cell", ["12.345", "\u6771\u4eac"])
def test_reading_a_table_takes_time_in_proportion_to_its_rows(cell):
    # (each character was looked for from the start of the text: ten times the rows took 80 times as long)
    def seconds(rows):
        text = "a,b\n" + f"{cell},{cell}\n" * rows
        best = math.inf
        for _ in range(3):
            start = time.perf_counter()
            assert len(rs.read_csv(text).data["a"]) == rows
            best = min(best, time.perf_counter() - start)
        return best

    assert seconds(10000) < 30 * seconds(1000)


@pytest.mark.parametrize("pooled", ["common", "random"])
def test_leave_one_out_of_a_glmm(pooled):
    """Each step of metainf and metacum is the GLMM of its studies."""
    event, n = [1, 5, 30, 2, 18], [20, 40, 50, 60, 25]
    fit = rs.metaprop_glmm(event, n)
    left_out, added = rs.metainf(fit, pooled=pooled), rs.metacum(fit, pooled=pooled)
    for i in range(5):
        step = rs.metaprop_glmm(event[:i] + event[i + 1:], n[:i] + n[i + 1:])
        assert left_out.te[i] == getattr(step, f"te_{pooled}")
        assert left_out.tau2[i] == step.tau2
    for i in range(1, 5):
        assert added.te[i] == getattr(rs.metaprop_glmm(event[:i + 1], n[:i + 1]), f"te_{pooled}")


def test_blank_among_numbers_is_missing():
    """An empty string in a column of numbers was read as 0 (0.3.0)"""
    def curve(w):
        return rs.survfit("Surv(t, d) ~ 1", {"t": [1, 2, 3, 4, 5, 6], "d": [1, 1, 1, 0, 1, 1], "w": w}, weights="w")

    none, blank = curve([1, 2, None, 2, 1, 2]), curve([1, 2, "", 2, 1, 2])
    assert list(blank.n) == list(none.n) == [5]
    assert list(blank.time) == list(none.time) == [1, 2, 4, 5, 6]
    assert list(blank.surv) == list(none.surv)

    x1 = [((i * 7) % 13) / 3 + (i % 3) * 2 for i in range(40)]
    x2 = [((i * 5) % 11) / 2 - (i % 3) for i in range(40)]
    fit = rs.lda("g ~ x1 + x2", {"x1": x1, "x2": x2, "g": ["abc"[i % 3] for i in range(40)]})
    for gap in (None, ""):
        p = str(rs.lda_predict(fit, newdata={"x1": [1.0, 2.0], "x2": [1.0, gap]}).posterior)
        assert p.count("NaN") == 3


def test_clmm_random_slope_alone_in_other_units():
    """The standard deviation of (0 + t | s) was wrong when t was in large or small units (0.3.0)"""
    t = [i % 10 for i in range(60)]
    s = [f"s{i // 10}" for i in range(60)]
    y = [str(1 + min(2, int((v * 0.3 + (i // 10) * 0.4 + ((i * 7) % 5) * 0.5) // 1.6))) for i, v in enumerate(t)]

    def sd(k):
        fit = rs.clmm("y ~ t + (0 + t | s)", {"y": y, "t": [k * v for v in t], "s": s})
        return fit.stDev[0] * k

    assert sd(1) > 0.01
    for k in (1000, 0.001):
        assert abs(sd(k) / sd(1) - 1) < 1e-3
