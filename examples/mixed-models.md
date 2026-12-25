# Mixed models: `lmer` and `glmer`

The data: 120 simulated subjects in two treatment groups, seen up to five times ([data/longitudinal.csv](data/longitudinal.csv)).

```python
import pandas as pd
import pyrstats as rs

d = pd.read_csv("examples/data/longitudinal.csv")
d["treatment"] = d["treatment"].map({0: "control", 1: "active"})
```

## A random intercept and slope for each subject

```python
m = rs.lmer("outcome ~ treatment * time + baseline_z + (1 + time | subject_id)", d)
rs.print(m)
```

```text
Formula: outcome ~ treatment * time + baseline_z + (1 + time | subject_id)
REML criterion at convergence: 1982
 AIC   BIC  log-likelihood  df
2000  2039          -991.1   9
Random effects:
                   name  variance  standard deviation  correlation
subject_id  (Intercept)     3.465               1.862
                   time    0.1088              0.3298      -0.1819
Residual                     1.09               1.044
Fixed effects:
                       estimate  standard error  t value
(Intercept)                11.2          0.2638    42.46
treatmentcontrol          -1.04          0.3726   -2.791
time                      1.213         0.06222     19.5
baseline_z               0.3817          0.1808    2.111
treatmentcontrol:time    -0.451         0.08778   -5.137

observations  539
singular      no
n = 539 (none left out)
Not shown: rows, theta, vcov, ranef, fitted, residuals (full=True shows them)
```

In R:

```r
library(lmerTest)
d$treatment <- factor(ifelse(d$treatment == 1, "active", "control"))
m <- lmer(outcome ~ treatment * time + baseline_z + (1 + time | subject_id), d)
```

The formula is the same text. A column of strings is a factor whose levels are in alphabetical order, so `active` is the
reference here.

## p-values

As lme4, `lmer` itself gives no p-values. `lmer_summary` adds them with Satterthwaite's degrees of freedom, as
`summary()` of lmerTest; `ddf="Kenward-Roger"` is the other choice.

```python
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

```python
rs.print(rs.lmer_anova(m))
```

```text
type  III

            terms  sum of squares  mean square  numerator df  denominator df      F   p-value
1       treatment           8.485        8.485             1           117.2  7.787  0.006143
2            time           551.7        551.7             1             118  506.4  < 0.0001
3      baseline_z           4.856        4.856             1           116.6  4.457    0.0369
4  treatment:time           28.76        28.76             1             118  26.39  < 0.0001
n = 539 (none left out)
```

## Comparing two models

Models that differ in their fixed effects are compared by maximum likelihood (`reml=False`), not REML.

```python
full = rs.lmer("outcome ~ treatment * time + baseline_z + (1 + time | subject_id)", d, reml=False)
less = rs.lmer("outcome ~ treatment + time + baseline_z + (1 + time | subject_id)", d, reml=False)
chisq = 2 * (full.log_lik - less.log_lik)
print(f"chi-squared = {chisq:.3f}, p = {rs.pchisq(chisq, 1, lower_tail=False):.2g}")
print(f"AIC {less.aic:.1f} without the interaction, {full.aic:.1f} with it")
```

```text
chi-squared = 24.290, p = 8.3e-07
AIC 2011.5 without the interaction, 1989.2 with it
```

## Using the numbers

Every result is an object with fields; `m.to_dict()` gives all of them.

```python
table = pd.DataFrame({"estimate": m.fixef, "se": rs.lmer_summary(m).std_error}, index=m.fixef_names)
print(table.round(3))
```

```text
                       estimate     se
(Intercept)              11.199  0.264
treatmentcontrol         -1.040  0.373
time                      1.213  0.062
baseline_z                0.382  0.181
treatmentcontrol:time    -0.451  0.088
```

## A binary outcome: `glmer`

```python
d["high"] = (d["outcome"] > 13).astype(int)
g = rs.glmer("high ~ treatment + time + baseline_z + (1 | subject_id)", d, family="binomial")
rs.print(rs.glmer_summary(g))
```

```text
family                   binomial
link                     logit
AGQ points               1
statistic                z value
observations             539
log-likelihood           -234.1
AIC                      478.1
BIC                      499.6
df                       5
-2 log-likelihood        468.1
residual df              534
residual quantiles       -2.679, -0.2708, -0.04574, 0.2813, 7.844
residual standard error  1

                  estimate  standard error  statistic   p-value
(Intercept)         -2.337          0.5316     -4.396  < 0.0001
treatmentcontrol    -3.216          0.7053      -4.56  < 0.0001
time                 1.578          0.1937      8.143  < 0.0001
baseline_z          0.5774          0.3278      1.761   0.07819
correlation
                  (Intercept)  treatmentcontrol     time  baseline_z
(Intercept)                 1           -0.2269  -0.5966     -0.1284
treatmentcontrol      -0.2269                 1  -0.4378    -0.08003
time                  -0.5966           -0.4378        1      0.1797
baseline_z            -0.1284          -0.08003   0.1797           1
variances and correlations of random effects
     group      columns  standard deviation  correlation
subject_id  (Intercept)               2.847          [1]
groups
     group  levels
subject_id     120
n = 539 (none left out)
```

```r
g <- glmer(high ~ treatment + time + baseline_z + (1 | subject_id), d, family = binomial)
```
