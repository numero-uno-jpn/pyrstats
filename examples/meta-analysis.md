# Meta-analysis: `escalc` and `rma`

The data: 40 simulated trials with the number of events in two groups ([data/meta.csv](data/meta.csv)).

```python
import pandas as pd
import pyrstats as rs

trials = pd.read_csv("examples/data/meta.csv")
es = rs.escalc("OR", ai=trials.events_treatment, n1i=trials.n_treatment, ci=trials.events_control, n2i=trials.n_control)
res = rs.rma(es.yi, es.vi)
rs.print(res)
```

```text
	Random-effects model (k = 40; tau² estimator: REML)

tau²  0.0224 (SE = 0.01296)
tau   0.1497
I²    39.42%
H²    1.651
Test for heterogeneity: Q(df = 39) = 62.09, p = 0.01079
Model results:
         estimate  standard error  z value   p-value  CI lower  CI upper
intrcpt    0.1999         0.03842    5.204  < 0.0001    0.1246    0.2752
n = 40 studies (none left out)
Not shown: yi, vi, mods, intercept, covariance, tau2_null (full=True shows them)
```

```r
library(metafor)
es <- escalc("OR", ai = events_treatment, n1i = n_treatment, ci = events_control, n2i = n_control, data = trials)
res <- rma(yi, vi, data = es)
```

`es.yi` are log odds ratios. `method` chooses the estimator of the between-study variance: `"REML"` (the default), `"DL"`,
`"PM"`, `"ML"`, `"EE"` for the equal-effects model and more. `test="knha"` gives the Knapp-Hartung adjustment.

```python
for method in ("REML", "DL", "PM", "EE"):
    r = rs.rma(es.yi, es.vi, method=method)
    print(f"{method:5} {r.beta.rows[0, 0]:.4f} [{r.ci_lb:.4f}, {r.ci_ub:.4f}]  tau2 = {r.tau2:.4f}")
```

```text
REML  0.1999 [0.1246, 0.2752]  tau2 = 0.0224
DL    0.2001 [0.1262, 0.2740]  tau2 = 0.0204
PM    0.2004 [0.1301, 0.2708]  tau2 = 0.0155
EE    0.2033 [0.1459, 0.2607]  tau2 = 0.0000
```

## The pooled odds ratio and the prediction interval

```python
import numpy as np

p = rs.predict_rma(res)
print(f"odds ratio {np.exp(p.pred):.3f}, 95% CI {np.exp(p.ci_lb):.3f} to {np.exp(p.ci_ub):.3f}")
print(f"95% prediction interval {np.exp(p.pi_lb):.3f} to {np.exp(p.pi_ub):.3f}")
```

```text
odds ratio 1.221, 95% CI 1.133 to 1.317
95% prediction interval 0.902 to 1.653
```

## Funnel plot asymmetry

```python
rs.print(rs.regtest(res))
```

```text
model      rma
predictor  sei
z value    -0.174
p-value    0.8618
dfs        NaN
estimate   0.2301
CI lower   -0.1183
CI upper   0.5785
n = 40 studies (none left out)
```
