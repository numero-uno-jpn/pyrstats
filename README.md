# pyrstats

English | [日本語](README.ja.md)

**The statistics of R in Python, without R**: mixed models (`lmer`, `glmer`), estimated marginal means (`emmeans`),
meta-analysis (`rma`), survival analysis (`coxph`, `survfit`), multiple comparisons and some 900 other functions, with the
formulas and the numbers of R.

> **Status: in preparation, version 0.1.** Not on PyPI yet, so `pip install pyrstats` does not work: [build it](CONTRIBUTING.md#building)
> for now. Names and arguments may still change.

```python
import pandas as pd
import pyrstats as rs

d = pd.read_csv("examples/data/longitudinal.csv")
d["treatment"] = d["treatment"].map({0: "control", 1: "active"})

m = rs.lmer("outcome ~ treatment * time + baseline_z + (1 + time | subject_id)", d)
rs.print(rs.lmer_summary(m))
```

```text
denominator df  Satterthwaite

                       estimate  standard error     df  t value   p-value
(Intercept)                11.2          0.2638  117.7    42.46  < 0.0001
treatmentcontrol          -1.04          0.3726  117.2   -2.791  0.006143
time                      1.213         0.06222    119     19.5  < 0.0001
baseline_z               0.3817          0.1808  116.6    2.111    0.0369
treatmentcontrol:time    -0.451         0.08778    118   -5.137  < 0.0001
n = 539 (none left out)
```

Compare the groups at the start and at the last visit, adjusted for the rest of the model:

```python
emm = rs.emmeans(m, "pairwise ~ treatment | time", at={"time": [0, 4]})
rs.print(emm.contrasts)
```

```text
        contrast  time  estimate      SE     df  t ratio   p-value
active - control     0      1.04  0.3726  116.9     2.79  0.006147
active - control     4     2.844  0.4125  116.7    6.893  < 0.0001
n = 539 (none left out)
messages
  - Degrees-of-freedom method: kenward-roger
```

## Examples

| | R | pyrstats |
|---|---|---|
| [Mixed models](examples/mixed-models.md) | lme4, lmerTest | `lmer`, `glmer`, `lmer_summary`, `lmer_anova` |
| [Estimated marginal means](examples/emmeans.md) | emmeans | `emmeans`, `emtrends`, `emm_summary` |
| [Meta-analysis](examples/meta-analysis.md) | metafor | `escalc`, `rma`, `predict_rma`, `regtest` |
| [Survival analysis](examples/survival.md) | survival | `survfit`, `survdiff`, `coxph`, `cox_zph` |
| [Multiple comparisons](examples/multiple-comparisons.md) | stats, PMCMRplus, multcomp | `tukey_hsd`, `games_howell_test`, `dunnett_test` |

All functions by their names in R: [R functions in pyrstats](docs/r-functions.md).

## Are the numbers right?

- [validation/RESULTS.md](validation/RESULTS.md) compares pyrstats with R on the same data: 34 results of the areas above, with the
  scripts to repeat it.
- Where the answers differ from R's, it is meant to be on purpose: [differences from R](docs/differences-from-r.md).
- [How it is made and checked](docs/how-it-is-made.md) says where the code comes from and what has not been checked.

## What to know

- **Data**: pandas data frames, dicts of columns, numpy arrays and lists. A column of strings is a factor with its levels in
  alphabetical order.
- **Missing values**: `None`, `NaN` and pandas' `NA`. Rows left out are reported in the result.
- **Results** are objects with fields: `r.p_value`, `r.to_dict()` for everything. Shown at the prompt or in a notebook,
  or with `rs.print(r)`, they are tables to read; `rs.format(r)` gives the text.
- **Warnings** of R come through `warnings` as `pyrstats.RStatsWarning`.
- **Names** are R's or rStats.js's in Python's form: `t.test` is `t_test`, `cox.zph` is `cox_zph`. Use
  `import pyrstats as rs`, not `from pyrstats import *`: `rs.sum` and `rs.format` are not Python's.
- **Threads**: calls run one at a time.
- `help(rs.lmer)` shows the arguments. The descriptions come from rStats.js: some still name its types, and error
  messages use its names (`varEqual` for `var_equal`).

## Requirements

Python 3.11 or later and numpy. Built and tested on Windows (x64, ARM64), Linux (x86_64, ARM64; glibc 2.28 or later) and
macOS on Apple silicon. Not supported: macOS on Intel, Alpine Linux (musl).

## Licence

[MIT](LICENSE). The bundled code of others has its own notices: [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md) and the
licences in [third_party](third_party). pyrstats is not part of the R project and is not endorsed by it.
