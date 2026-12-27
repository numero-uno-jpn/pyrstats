# Differences from R

pyrstats has the behaviour of rStats.js, which records every known difference from R, about 1,700 of them, with the reason
and, where R is in error, how that was judged:
[the full list](https://github.com/numero-uno-jpn/rStats.js/blob/main/docs/differences-from-r.md). Names there are those of JavaScript.

The ones met first:

| | R | pyrstats |
|---|---|---|
| p-values that R finds by random integration (`dunnett_test`, multcomp's Dunnett contrasts) | differ a little from run to run | the same each time |
| Two-sided `dunnett_test` | PMCMRplus gives larger p-values than multcomp | as multcomp |
| `survfit`: standard error | the component `std.err` is that of log(survival) | `std_err` is that of the survival, as `summary()` prints in R |
| Iterative fits (`lmer`, `glmer`, `rma`) | stop at the tolerance of the package | may stop closer to the optimum: the last digits differ |
| Input without a meaning (a negative standard deviation, a group without data) | often `NaN` or a warning | often an error |
| Data far from 0 against their spread (timestamps): `t_test`, `oneway_test`, `tukey_hsd`, `prcomp` and others | lose digits: about 1e-6 of the statistic for values a billion times their spread | as for the same data near 0 |
| Missing values | `NA` in the result, or rows left out silently | rows left out are reported in the result |

Specific to Python:

| | |
|---|---|
| Factors | a column of strings; `levels` of a function gives another order |
| Reference level | the first level in alphabetical order, as `factor()` in R |
| Lists with `None` | `None` is a missing value |
| Numbers | results are floats, also counts and degrees of freedom |
| Column names | `emm_summary(...).data` keeps those of R (`lower.CL`, `p.value`); fields of a result are in Python's form |
