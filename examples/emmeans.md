# Estimated marginal means: `emmeans` and `emtrends`

What a model says about the groups, adjusted for everything else in it, and the comparisons between them.

```python
import pandas as pd
import pyrstats as rs

penguins = pd.read_csv("examples/data/penguins.csv")
fit = rs.lm("body_mass_g ~ species + sex", penguins)
grid = rs.emmeans(fit, "pairwise ~ species")
print(rs.format(grid))
```

```text
emmeans

  species  emmean     SE
   Adelie    3706   26.2
Chinstrap    3733  38.39
   Gentoo    5084  29.03
messages
  - Results are averaged over the levels of: sex
contrasts

          contrast  estimate     SE
Adelie - Chinstrap    -26.92  46.48
   Adelie - Gentoo     -1378   39.1
Chinstrap - Gentoo     -1351  48.13
n = 333 (11 rows left out for missing values: 2 rows in body_mass_g and sex, 9 rows in sex)
messages
  - Results are averaged over the levels of: sex
```

```r
library(emmeans)
fit <- lm(body_mass_g ~ species + sex, penguins)
emmeans(fit, pairwise ~ species)
```

`format` shows the estimates and standard errors. For confidence intervals, tests and p-values use `emm_summary`. Its
`data` are columns, ready for a data frame:

```python
means = pd.DataFrame(rs.emm_summary(grid.emmeans).data)
print(means.round(2).to_string(index=False))
```

```text
  species  emmean    SE    df  lower.CL  upper.CL
   Adelie 3706.16 26.20 329.0   3654.62   3757.71
Chinstrap 3733.09 38.39 329.0   3657.56   3808.62
   Gentoo 5084.02 29.03 329.0   5026.92   5141.12
```

```python
pairs = pd.DataFrame(rs.emm_summary(grid.contrasts, infer=[True, True]).data)
print(pairs.round(4).to_string(index=False))
```

```text
          contrast   estimate      SE    df   lower.CL   upper.CL  t.ratio  p.value
Adelie - Chinstrap   -26.9239 46.4834 329.0  -136.3630    82.5153  -0.5792   0.8313
   Adelie - Gentoo -1377.8580 39.1041 329.0 -1469.9235 -1285.7925 -35.2356   0.0000
Chinstrap - Gentoo -1350.9342 48.1319 329.0 -1464.2544 -1237.6139 -28.0673   0.0000
```

`infer=[True, True]` asks for the confidence intervals and the tests. The p-values and the intervals are adjusted by
Tukey's method, as in R; `adjust="holm"` and others can be given.

## Means at chosen values of a covariate, after a mixed model

```python
d = pd.read_csv("examples/data/longitudinal.csv")
d["treatment"] = d["treatment"].map({0: "control", 1: "active"})
m = rs.lmer("outcome ~ treatment * time + baseline_z + (1 + time | subject_id)", d)

by_time = rs.emmeans(m, "pairwise ~ treatment | time", at={"time": [0, 4]})
print(pd.DataFrame(rs.emm_summary(by_time.contrasts, infer=[True, True]).data).round(4).to_string(index=False))
```

```text
        contrast  time  estimate     SE       df  lower.CL  upper.CL  t.ratio  p.value
active - control   0.0    1.0396 0.3726 116.9405    0.3018    1.7775   2.7905   0.0061
active - control   4.0    2.8436 0.4125 116.6501    2.0266    3.6607   6.8929   0.0000
```

```r
emmeans(m, pairwise ~ treatment | time, at = list(time = c(0, 4)))
```

The degrees of freedom are Kenward-Roger's, the default of emmeans for `lmer`.

## Slopes

```python
slopes = rs.emtrends(m, "pairwise ~ treatment", var="time")
print(pd.DataFrame(rs.emm_summary(slopes.emtrends).data).round(4).to_string(index=False))
```

```text
treatment  time.trend     SE       df  lower.CL  upper.CL
   active      1.2132 0.0623 116.7848    1.0899    1.3365
  control      0.7622 0.0619 114.7963    0.6395    0.8849
```
