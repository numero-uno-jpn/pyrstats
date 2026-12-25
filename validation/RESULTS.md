# Comparison with R

The same data ([examples/data](../examples/data)) analysed with pyrstats and with R. Made by
[validate.py](validate.py) from the values that [reference.R](reference.R) computed with R; do not edit.

R 4.5.2 with lme4 2.0.6, lmerTest 3.2.1, pbkrtest 0.5.5, emmeans 2.0.4, metafor 5.2.1, survival 3.8.3, PMCMRplus 1.9.12, multcomp 1.4.32.

The last number is the largest relative difference among the values compared (for p-values that are practically
zero, the absolute one). Models that both programs fit by numerical minimization stop at slightly different points:
their estimates agree to fewer digits than a formula's.

## Basic tests and models

| pyrstats | R | Values | Largest difference | |
|---|---|---:|---:|---|
| `t_test` | t.test(x, y) | 5 | 5e-15 |  |
| `wilcox_test` | wilcox.test(x, y) | 2 | 0 |  |
| `kruskal_test` | kruskal.test(y ~ g) | 2 | 0 |  |
| `lm` | summary(lm(...))$coefficients | 20 | 3e-13 |  |
| `glm` | summary(glm(..., binomial))$coefficients | 16 | 4e-13 |  |

## Mixed models

| pyrstats | R | Values | Largest difference | |
|---|---|---:|---:|---|
| `lmer` | fixef(lmer(...)) | 5 | 3e-07 | both minimize numerically |
| `lmer_summary` | standard errors | 5 | 8e-07 | both minimize numerically |
| `lmer` | REML criterion | 1 | 1e-13 |  |
| `lmer` | VarCorr: variances and covariance, sigma | 4 | 1e-05 | both minimize numerically |
| `lmer_summary` | lmerTest: df, t, p (Satterthwaite) | 15 | 2e-04 | both minimize numerically |
| `lmer_anova` | anova(): F, denominator df, p (type III) | 12 | 2e-04 | both minimize numerically |
| `glmer` | fixef(glmer(..., binomial)) | 4 | 2e-06 | both minimize numerically |
| `glmer_summary` | standard errors | 4 | 3e-06 | both minimize numerically |
| `glmer` | logLik | 1 | 3e-11 | note 2 |

## Estimated marginal means

| pyrstats | R | Values | Largest difference | |
|---|---|---:|---:|---|
| `emmeans` | emmeans(): mean, SE, df, CI (Kenward-Roger) | 20 | 4e-07 | both minimize numerically |
| `emmeans` | contrasts: estimate, SE, df, t, p | 10 | 1e-05 | both minimize numerically |
| `emtrends` | emtrends(): slope, SE, df | 6 | 8e-07 | both minimize numerically |
| `emmeans` | pairs() of an lm: p (Tukey) | 3 | 5e-13 |  |

## Meta-analysis

| pyrstats | R | Values | Largest difference | |
|---|---|---:|---:|---|
| `rma` | rma(method = "REML"): estimate, SE, p, CI, tau2, I2, Q | 8 | 5e-15 | both minimize numerically |
| `rma` | rma(method = "DL"): estimate, SE, p, CI, tau2, I2, Q | 8 | 1e-14 |  |
| `rma` | rma(method = "PM"): estimate, SE, p, CI, tau2, I2, Q | 8 | 5e-12 | note 3 |
| `predict_rma` | predict(): prediction interval | 2 | 8e-16 | both minimize numerically |
| `regtest` | regtest(): z, p | 2 | 5e-14 | both minimize numerically |
| `escalc` | escalc("OR"): yi, vi | 80 | 3e-13 |  |

## Survival

| pyrstats | R | Values | Largest difference | |
|---|---|---:|---:|---|
| `coxph` | summary(coxph(...)): coef, se, z, p | 12 | 1e-14 |  |
| `coxph` | log-likelihoods, score test | 3 | 0 |  |
| `cox_zph` | cox.zph(): chi-squared, p | 8 | 3e-14 |  |
| `survfit` | survfit(): survival, standard error | 1599 | 2e-15 | note 1 |
| `survfit` | median and its CI | 6 | 0 |  |
| `survdiff` | survdiff(): chi-squared, p | 2 | 2e-13 |  |

## Multiple comparisons

| pyrstats | R | Values | Largest difference | |
|---|---|---:|---:|---|
| `tukey_hsd` | TukeyHSD(): p | 3 | 2e-13 |  |
| `games_howell_test` | PMCMRplus::gamesHowellTest(): p | 3 | 5e-14 |  |
| `dunnett_test` | multcomp::glht(mcp("Dunnett")): p | 2 | 4e-14 | note 4 |
| `pairwise_t_test` | pairwise.t.test(): p (Holm) | 3 | 4e-16 |  |

## Notes

With the default settings of R, four of these would differ more:

1. `survfit`: the component `std.err` of R is the standard error of log(survival); here `std_err` is that of the
   survival, as `summary()` of R prints. The comparison converts it.
2. `glmer`: with its default `tolPwrss = 1e-7`, lme4 reports -234.05201 for these data. The Laplace log-likelihood
   computed from its definition is -234.05160 there. With `tolPwrss = 1e-12`, used here, lme4 gives that too, and so
   does pyrstats.
3. `rma(method = "PM")`: with metafor's default tolerance, tau2 is 0.0153071; with `tol = 1e-12`, used here, it is
   0.0153043, as in pyrstats.
4. `dunnett_test`: compared with multcomp. `PMCMRplus::dunnettTest` gives 0.963 for the first comparison, where multcomp,
   mvtnorm and pyrstats give 0.855.

These are single data sets: agreement here does not show that every option of a function agrees.
See [how pyrstats is made and checked](../docs/how-it-is-made.md) and [differences from R](../docs/differences-from-r.md).
