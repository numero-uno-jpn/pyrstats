# Survival analysis: `survfit`, `survdiff`, `coxph`

The data: a simulated cohort of 800 subjects ([data/survival.csv](data/survival.csv)).

```python
import pandas as pd
import pyrstats as rs

s = pd.read_csv("examples/data/survival.csv")
```

## Kaplan-Meier curves

```python
km = rs.survfit("Surv(follow_up_time, event) ~ treatment", s)
rs.print(km)
```

```text
             records  n max  n start  events  restricted mean  se(rmean)  median  0.95LCL  0.95UCL
treatment=0      400    400      400     292             14.3      1.106   8.435    7.292    10.15
treatment=1      400    400      400     251            22.17       1.51   14.27    12.45    16.97
n = 800 (none left out)
Not shown: time, n_risk, n_event, n_censor, surv, std_err, std_error, lower, upper, cumhaz, std_chaz, logse, n, records, n_max, n_id, n_start, events, rmean, se_rmean, median (full=True shows them)
```

```r
library(survival)
km <- survfit(Surv(follow_up_time, event) ~ treatment, s)
```

The curves are in `km.time`, `km.surv`, `km.lower` and `km.upper`, one after another; `km.strata` names the group of each
point. `km.std_err` is the standard error of the survival (the component `std.err` of R is that of its logarithm).

```python
curves = pd.DataFrame({"group": km.strata, "time": km.time, "surv": km.surv, "lower": km.lower, "upper": km.upper})
print(curves[curves.time <= 5].groupby("group").tail(1).round(3).to_string(index=False))
```

```text
      group  time  surv  lower  upper
treatment=0 4.986 0.689  0.643  0.738
treatment=1 4.915 0.774  0.733  0.818
```

## The log-rank test

`survdiff` takes the columns, not a formula.

```python
test = rs.survdiff(s.follow_up_time, s.event, s.treatment)
print(f"chi-squared = {test.chisq:.2f} on {test.df:.0f} df, p = {test.p_value:.2g}")
```

```text
chi-squared = 26.28 on 1 df, p = 3e-07
```

## The Cox model

```python
cox = rs.coxph("Surv(follow_up_time, event) ~ treatment + age_years + biomarker_z", s)
rs.print(cox)
```

```text
Formula: Surv(follow_up_time, event) ~ treatment + age_years + biomarker_z
             coefficients  exp(coef)  se(coef)       z   p-value
treatment         -0.4582     0.6324   0.08729  -5.249  < 0.0001
age_years         0.02478      1.025  0.003292   7.526  < 0.0001
biomarker_z        0.3259      1.385   0.04359   7.476  < 0.0001
Likelihood ratio test = 130.8 on 3 df, p = < 0.0001
Wald test = 130.9 on 3 df, p = < 0.0001
Score (log-rank) test = 131 on 3 df, p = < 0.0001
n = 800, number of events = 543
iterations  3
R-squared
R-squared          0.1508
maximum R-squared  0.9996
n = 800 (none left out)
Not shown: used_robust, term_labels, assign, rows, conf_level (full=True shows them)
```

```python
import numpy as np

hr = pd.DataFrame({"hazard ratio": np.exp(cox.coefficients), "lower": cox.lower, "upper": cox.upper}, index=cox.coef_names)
print(hr.round(3))
```

```text
             hazard ratio  lower  upper
treatment           0.632  0.533  0.750
age_years           1.025  1.018  1.032
biomarker_z         1.385  1.272  1.509
```

## Is the hazard proportional?

```python
zph = rs.cox_zph(cox)
print(pd.DataFrame({"chisq": zph.chisq, "df": zph.df, "p": zph.p_value}, index=zph.row_names).round(4))
```

```text
              chisq   df       p
treatment    0.6887  1.0  0.4066
age_years    0.0388  1.0  0.8438
biomarker_z  1.6668  1.0  0.1967
GLOBAL       2.4914  3.0  0.4768
```
