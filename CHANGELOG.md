# Changes

## 0.3.0

The functions of rStats.js 1.52.0 (its [changes](https://github.com/numero-uno-jpn/rStats.js/blob/main/CHANGELOG.md) list all
the repairs of the methods).

Errors of 0.2.0 itself, repaired:

- **`lmer` and `glmer` with `subset` and `poly()`, `ns()` or `scale()` in the formula could give wrong coefficients, without an
  error.** If you used them together, please fit again. A fit to data restricted beforehand was not affected.
- `lmer` with a boolean `subset` stopped with an error; row numbers worked.
- `survfit` with a string as `weights` gave the unweighted curve without an error. It now raises a TypeError.

Changes that come from rStats.js:

- New: `r_code`, the R code that computes the same as a call, for a report or to check a result in R.
- `ets`, `arima`, `holt_winters`, `factanal`, `nls`, `struct_ts` and `omega` look for the best of several optima, so that
  some results differ from those of 0.2.0, and from R where R stops at a lower one.
- Repairs of `rma_mv`, `ets` and `glmnet` for data where they stopped or ended at a lower maximum.
- Faster: `glmnet`, `glmer`, `clmm`, `smooth_spline`, `loess`, `arima` and others.

## 0.2.0

The functions of rStats.js 1.50.0 (its
[changes](https://github.com/numero-uno-jpn/rStats.js/blob/v1.50.0/CHANGELOG.md) list all the repairs of the methods).

- New: `lm_weightit`, `glm_weightit` and `coxph_weightit`, the outcome models for the weights of `weightit`; the option
  `cluster` of `survfit`.
- Data far from 0 against their spread, such as timestamps: `t_test`, `oneway_test`, `tukey_hsd`, `prcomp` and other functions
  no longer lose digits. For such data the results are not those of R, which does lose them.
- Repairs of `glm`, `ets`, `loess`, `smooth_spline`, `rq`, `multinom`, `coxph`, `rma` and others, for data where they stopped or
  differed from R.
- Faster on long arrays: `mean`, `variance`, `cor`, `t_test`, `oneway_test` and what uses them.

Errors of 0.1.0 itself, repaired:

- `emmeans` of a gaussian `glm` stopped with a TypeError.
- `metainf` and `metacum` of a `metaprop_glmm` fit stopped with a TypeError.
- `lmer_step` with a missing label in a grouping column: `data_usage` did not count the rows left out.

## 0.1.0

- First version: the functions of rStats.js 1.49.3.
