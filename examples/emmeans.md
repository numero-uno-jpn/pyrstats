# Estimated marginal means: `emmeans` and `emtrends`

What a model says about the groups, adjusted for everything else in it, and the comparisons between them.

```python
import pandas as pd
import pyrstats as rs

penguins = pd.read_csv("examples/data/penguins.csv")
fit = rs.lm("body_mass_g ~ species + sex", penguins)
grid = rs.emmeans(fit, "pairwise ~ species")
rs.print(grid)
```

```text
emmeans

  species  emmean     SE   df  lower CL  upper CL
   Adelie    3706   26.2  329      3655      3758
Chinstrap    3733  38.39  329      3658      3809
   Gentoo    5084  29.03  329      5027      5141
messages
  - Results are averaged over the levels of: sex
  - Confidence level used: 0.95
contrasts

          contrast  estimate     SE   df  t ratio   p-value
Adelie - Chinstrap    -26.92  46.48  329  -0.5792    0.8313
   Adelie - Gentoo     -1378   39.1  329   -35.24  < 0.0001
Chinstrap - Gentoo     -1351  48.13  329   -28.07  < 0.0001
n = 333 (11 rows left out for missing values: 2 rows in body_mass_g and sex, 9 rows in sex)
messages
  - Results are averaged over the levels of: sex
  - P value adjustment: tukey method for comparing a family of 3 estimates
```

```r
library(emmeans)
fit <- lm(body_mass_g ~ species + sex, penguins)
emmeans(fit, pairwise ~ species)
```

As in R, the means have confidence intervals and the contrasts have tests, adjusted by Tukey's method.

## As a data frame

The `data` of `emm_summary` are columns. `infer=[True, True]` asks for both the confidence intervals and the tests;
`adjust="holm"` and other adjustments can be given.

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

## Means at chosen values of a covariate, after a mixed model

```python
d = pd.read_csv("examples/data/longitudinal.csv")
d["treatment"] = d["treatment"].map({0: "control", 1: "active"})
m = rs.lmer("outcome ~ treatment * time + baseline_z + (1 + time | subject_id)", d)

by_time = rs.emmeans(m, "pairwise ~ treatment | time", at={"time": [0, 4]})
rs.print(by_time)
```

```text
emmeans

treatment  time  emmean      SE     df  lower CL  upper CL
   active     0    11.2  0.2637  117.4     10.68     11.72
  control     0   10.16  0.2631  116.5     9.641     10.68
   active     4   16.05  0.2922  117.4     15.48     16.63
  control     4   13.21  0.2912  115.8     12.63     13.79
messages
  - Degrees-of-freedom method: kenward-roger
  - Confidence level used: 0.95
contrasts

        contrast  time  estimate      SE     df  t ratio   p-value
active - control     0      1.04  0.3726  116.9     2.79  0.006147
active - control     4     2.844  0.4125  116.7    6.893  < 0.0001
n = 539 (none left out)
messages
  - Degrees-of-freedom method: kenward-roger
```

```r
emmeans(m, pairwise ~ treatment | time, at = list(time = c(0, 4)))
```

The degrees of freedom are Kenward-Roger's, the default of emmeans for `lmer`.

## Slopes

```python
slopes = rs.emtrends(m, "pairwise ~ treatment", var="time")
rs.print(slopes)
```

```text
emtrends

treatment  time.trend       SE     df  lower CL  upper CL
   active       1.213  0.06225  116.8      1.09     1.336
  control      0.7622  0.06195  114.8    0.6395    0.8849
messages
  - Degrees-of-freedom method: kenward-roger
  - Confidence level used: 0.95
contrasts

        contrast  estimate       SE     df  t ratio   p-value
active - control     0.451  0.08782  115.8    5.135  < 0.0001
n = 539 (none left out)
messages
  - Degrees-of-freedom method: kenward-roger
```
