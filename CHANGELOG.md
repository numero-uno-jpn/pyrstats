# Changes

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
