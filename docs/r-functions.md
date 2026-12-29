# R functions in pyrstats

The function of pyrstats for each function of R, by subject. `help(rs.t_test)` shows the arguments.
Generated from the [index of rStats.js](https://github.com/numero-uno-jpn/rStats.js/blob/main/docs/r-functions.md); do not edit.
Functions of other packages than R's own are written `package::function()`.

## Causal inference

| R | pyrstats | Description |
| --- | --- | --- |
| `cobalt::bal.tab()` | `bal_tab` | Covariate balance of two groups before and after matching or weighting: standardised mean differences and variance ratios. |
| `WeightIt::coxph_weightit()` | `coxph_weightit` | A Cox proportional hazards model weighted by the weights of `weightit`, with a variance that takes into account that the weights were estimated. |
| `tableone::ExtractSmd()` | `table_one_smd` | Standardised mean difference of one variable between two groups. |
| `cobalt::get.w()` | `match_weights` | The weight of each unit after matching: every pair adds its weight `1 / M` to both of its units; unmatched units weigh 0. |
| `WeightIt::glm_weightit()` | `glm_weightit` | A generalised linear model of the outcome weighted by the weights of `weightit`, with a variance that takes into account that the weights were estimated. |
| `interactions::johnson_neyman()` | `johnson_neyman` | The Johnson-Neyman interval: the moderator values at which the predictor's slope stops being significant. |
| `WeightIt::lm_weightit()` | `lm_weightit` | A linear model of the outcome weighted by the weights of `weightit`, with a variance that takes into account that the weights were estimated. |
| `Matching::Match()` | `match` | Nearest-neighbour matching on a scalar score, without replacement and with random tie-breaking. |
| `mediation::mediate()` | `mediate` | Causal mediation analysis for linear and binomial mediator and outcome models. |
| `interactions::sim_slopes()` | `sim_slopes` | Simple slopes of a predictor at values of a moderator, with the Johnson-Neyman interval. |
| `WeightIt::summary.weightit()` | `weight_summary` | Summary of balancing weights by group: range, largest weights, coefficient of variation, scaled MAD, negative entropy, zeros and Kish's effective sample size. |
| `WeightIt::trim()` | `trim_weights` | Trims extreme weights: those above a quantile, and with `lower` those below the opposite one, are set to it. |
| `WeightIt::weightit()` | `weightit` | Balancing weights for a binary treatment. |
| (not in R) | `mediation_monte_carlo` | The Monte Carlo method on the coefficients for a mediation with continuous mediator and outcome, as ReactiveStat computes it: a is drawn by `rnorm(nmc, a, sa)`, then (b, c') of the outcome model by `mvrnorm` with their 2 x 2 covariance; the intervals are type-7 quantiles. |
| (not in R) | `moderated_mediation` | Moderated mediation with the index of moderated mediation, as ReactiveStat computes it: the indirect, direct and total effects at a low and a high value of a moderator W that enters both models. |
| (not in R) | `sobel_test` | The Sobel test of the indirect effect a b, as ReactiveStat computes it. |

## Estimated marginal means and contrasts

| R | pyrstats | Description |
| --- | --- | --- |
| `emmeans::confint.emmGrid()` | `emm_confint` | The intervals of a grid. |
| `emmeans::contrast()` | `contrast` | Contrasts of estimated marginal means, as R's `contrast(emm, method)`: "pairwise", "revpairwise", "trt.vs.ctrl", "consec", "poly", "eff", "del.eff", "mean_chg", "identity", or named coefficient vectors. |
| `emmeans::emmeans()` | `emmeans` | Estimated marginal means: the predictions of the reference grid averaged over the variables not in `specs`, as R's `emmeans(fit, specs, by = by, weights = weights)`. |
| `metafor::emmprep()` | `emmprep` | Prepares an `rma`, `rma_mv` or `rma_glmm` fit with a formula of moderators for `emmeans`. |
| `emmeans::emtrends()` | `emtrends` | Estimated marginal means of linear trends: the slopes of the linear predictor with respect to a numeric variable, by difference quotients of the reference-grid predictions, averaged as `emmeans`, as R's `emtrends(fit, specs, var)`. |
| `emmeans::joint_tests()` | `joint_tests` | Joint tests of the terms of a model: for each term, the joint test of its contrasts among the estimated marginal means of the reference grid, as R's `joint_tests(fit)`. |
| `emmeans::pairs.emmGrid()` | `pairs` | Pairwise comparisons of estimated marginal means. |
| `emmeans::ref_grid()` | `ref_grid` | The reference grid of a fitted model: every combination of the levels of its factors with its covariates reduced, as R's `ref_grid(fit)`. |
| `emmeans::regrid()` | `regrid` | A grid re-expressed on a new scale, as R's `regrid(emm, transform)`: the estimates are back-transformed and become the new linear scale, their covariance by the delta method, so that later means and contrasts are of the back-transformed values. |
| `emmeans::summary.emmGrid()` | `emm_summary` | The summary of a grid: one row per row of the grid with the estimate, its standard error, df, confidence interval and/or test, as R's `summary(emm, infer, level, adjust, type, null, side)`. |
| `emmeans::test.emmGrid()` | `emm_test` | Tests of a grid's rows, or with `joint: true` the joint Wald test of each `by` group, as R's `test(emm, joint = TRUE)`. |
| `pbkrtest::vcovAdj()`, `pbkrtest::get_Lb_ddf()` | `kenward_roger` | The Kenward-Roger approximation of an lmer fit: the adjusted covariance of the fixed effects, the covariance of the variance parameters (`W`) and the denominator df of a hypothesis L β = 0 (`ddf(L)`), which emmeans uses for lmer fits by default. |

## Readable text of results

| R | pyrstats | Description |
| --- | --- | --- |
| (not in R) | `format` | A result as readable text: a test as R prints it, a fitted model with its coefficient table, any other object field by field. |
| (not in R) | `locale_en` | The English words of `format` and `print`: for a renderer of one's own with `to_blocks` and `resolve_text`, or as the start of a locale of one's own. |
| (not in R) | `locale_ja` | The Japanese words of `format` and `print`: pass `{ locale: localeJa() }`. |
| (not in R) | `print` | Writes `format`'s text to the console, then the hints for the programmer in English, which are not part of the text. |
| (not in R) | `report` | Turn a supported statistical result into an APA-style sentence. |
| (not in R) | `resolve_text` | A text of `to_blocks`' blocks in the words of a locale, as `format` writes it: a label, a term, a message with its parameters, a join or an explanation looked up in the locale, and a word the locale lacks taken from English. |
| (not in R) | `to_blocks` | The blocks of a result, for a renderer of your own. |
| (not in R) | `translate_warning` | Translates a complete warning from the built-in catalogue; unknown text is returned unchanged. |

## Reading data files

| R | pyrstats | Description |
| --- | --- | --- |
| `haven::as_factor()` | `as_factor` | Turns labelled columns into factors, as haven's `as_factor` does: the column of strings and its levels. |
| `readxl::excel_sheets()` | `excel_sheets` | The names of the sheets of an Excel workbook, in order, as readxl's `excel_sheets` gives them. |
| `haven::read_dta()` | `read_dta` | Reads a Stata data file, as haven's `read_dta` does: the data, the variable labels, the value labels, the display formats; dates (%td) as days since 1970-01-01, date-times as seconds since 1970 UTC. |
| `readxl::read_excel()` | `read_xlsx` | Reads a sheet of an Excel workbook, as readxl's `read_excel` does: the names from the first row, the type of each column guessed from its first `guess_max` cells, and each cell coerced to its column's type with readxl's warning when it does not fit. |
| `haven::read_por()` | `read_por` | Reads an SPSS portable file, as haven's `read_por` does; the rest as `read_sav`. |
| `haven::read_sas()` | `read_sas` | Reads a SAS data set, as haven's `read_sas` does: the data, the variable labels, the formats, and dates as days since 1970-01-01, date-times as seconds since 1970 UTC and times as seconds. |
| `haven::read_sav()` | `read_sav` | Reads an SPSS data file, as haven's `read_sav` does: the data, variable labels, value labels, user-defined missing values and formats; dates as days since 1970-01-01, date-times as seconds since 1970 UTC, times as seconds. |
| `haven::read_xpt()` | `read_xpt` | Reads a SAS transport file, as haven's `read_xpt` does: the first member's data, labels and formats, with dates, date-times and times converted as in `read_sas`. |
| `read.csv()` | `read_csv` | Reads comma-separated values, as R's `read.csv` does. |
| `read.csv2()` | `read_csv2` | Reads semicolon-separated values with a decimal comma, as R's `read.csv2` does. |
| `read.delim()` | `read_delim` | Reads tab-separated values, as R's `read.delim` does. |
| `read.delim2()` | `read_delim2` | Reads tab-separated values with a decimal comma, as R's `read.delim2` does. |
| `read.table()` | `read_table` | Reads a table of delimited text, as R's `read.table` does. |

## The words of format

| R | pyrstats | Description |
| --- | --- | --- |
| (not in R) | `locale_de` | The German words of `format` and `print`: pass `{ locale: localeDe() }`. |
| (not in R) | `locale_es` | The Spanish words of `format` and `print`: pass `{ locale: localeEs() }`. |
| (not in R) | `locale_fr` | The French words of `format` and `print`: pass `{ locale: localeFr() }`. |
| (not in R) | `locale_ko` | The Korean words of `format` and `print`: pass `{ locale: localeKo() }`. |
| (not in R) | `locale_pt` | The Portuguese words of `format` and `print`: pass `{ locale: localePt() }`. |
| (not in R) | `locale_zh` | The Chinese words of `format` and `print`: pass `{ locale: localeZh() }`. |

## Multivariate analysis

| R | pyrstats | Description |
| --- | --- | --- |
| `as.dist()` | `as_dist` | Convert a square matrix using only its lower triangle. |
| `ca::ca()` | `ca` | Computes simple correspondence analysis of a contingency table. |
| `ca::cacoord()` | `ca_coord` | Computes row and column coordinates for a correspondence-analysis map. |
| `stats::cancor()` | `cancor` | Canonical correlation analysis. |
| `Ckmeans.1d.dp::Ckmeans.1d.dp()` | `ckmeans` | Optimal one-dimensional k-means: the split of the values into k clusters of consecutive values that minimises the within-cluster sum of squares, by dynamic programming; with a range of k, the k of the largest Bayesian information criterion. |
| `classInt::classIntervals()` | `class_intervals` | Class intervals of a numeric variable, as for a choropleth map: the breaks of n classes by one of classInt's 14 styles. |
| `cmdscale()` | `cmdscale` | Classical multidimensional scaling of a dissimilarity structure. |
| `cov.wt()` | `cov_wt` | Weighted covariance matrix of the rows of `x`. |
| `cov2cor()` | `cov2cor` | The correlation matrix of a covariance matrix. |
| `cutree()` | `cutree` | Cuts a hierarchical clustering tree into groups, by number of groups or by height. |
| `dist()` | `dist` | Compute pairwise dissimilarities in lower-triangle column order. |
| `hclust()` | `hclust` | Hierarchical agglomerative clustering of a dissimilarity structure by one of eight linkage methods. |
| `MASS::isoMDS()` | `iso_mds` | Kruskal's non-metric multidimensional scaling. |
| `kmeans()` | `kmeans` | K-means clustering by the Hartigan-Wong, Lloyd, Forgy or MacQueen algorithm. |
| `MASS::lda()` | `lda` | Linear discriminant analysis. |
| `mahalanobis()` | `mahalanobis` | Squared Mahalanobis distances' cov^-1 of the rows of `x`. |
| `stats::manova()` | `manova` | Fit a multivariate analysis of variance model with sequential terms. |
| `ca::mjca()` | `mjca` | Computes multiple correspondence analysis for categorical columns. |
| `e1071::naiveBayes()` | `naive_bayes` | A naive Bayes classifier: class priors from the class counts, a normal density within each class for each numeric predictor and the proportions of the levels within each class for each categorical one. |
| `predict.lda()` | `lda_predict` | Plug-in prediction for a fitted `lda` model. |
| `e1071::predict.naiveBayes()` | `naive_bayes_predict` | The classes of new rows from a `naive_bayes` classifier. |
| `predict.princomp()` | `princomp_predict` | The scores of new rows on the components of a `princomp` fit. |
| `princomp()` | `princomp` | Principal components analysis by the eigenvectors of the covariance or correlation matrix. |
| `promax()` | `promax` | Promax rotation of a loadings matrix after a normalised varimax. |
| `MASS::sammon()` | `sammon` | Maps dissimilarities into a lower-dimensional configuration by minimizing Sammon stress. |
| `cluster::silhouette()` | `silhouette` | Silhouette widths of a clustering: for each observation, how much closer it is to its own cluster than to the nearest other one, with the summary of `summary.silhouette`. |
| `summary.ca()` | `ca_summary` | Summarizes eigenvalues and row and column contributions from correspondence analysis. |
| `summary.manova()` | `manova_summary` | Summary tables for all four MANOVA statistics, with optional sequential intercept row. |
| `summary.princomp()` | `princomp_summary` | The importance of the components of a `princomp` fit: their standard deviations, proportions of the variance and cumulative proportions. |
| `varimax()` | `varimax` | Varimax rotation of a loadings matrix. |

## Plot data

| R | pyrstats | Description |
| --- | --- | --- |
| `emmeans::emmip()` | `emmip_data` | Plot data for an interaction plot of estimated marginal means, as R's `emmip(fit, trace ~ x \| by, plotit = FALSE)`: one row per combination with `yvar`, `SE`, `df`, the variables' values, `tvar` and `xvar`, and with `cis: true` the limits `LCL` and `UCL`. |
| `emmeans::plot.emmGrid()` | `emm_plot_data` | Plot data for estimated marginal means with their confidence intervals, as R's `plot(emm, plotit = FALSE)`: one row per mean with the variables, `the.emmean`, `SE`, `df`, `lower.CL`, `upper.CL` and `pri.fac`. |
| (not in R) | `acf_plot_data` | Plot data for an autocorrelation plot from `acf`: the bars and the band +- qnorm((1 + ci) / 2) / sqrt(n.used) of R's `plot.acf`. |
| (not in R) | `baujat_plot_data` | Plot data for a Baujat plot of an `rma_mh`, `rma_peto` or `rma` fit: each study's contribution to Q,^2 / v_i, against its influence on the pooled estimate,^2 / var(estimate without it). |
| (not in R) | `biplot_data` | Plot data for a biplot of principal components, as R's `biplot.prcomp`: the observations' scores and the variables' loadings, with lambda the components' singular values sdev * sqrt(n). |
| (not in R) | `bland_altman_plot_data` | Plot data for a Bland-Altman plot from `bland_altman`: the points of the pairs, the mean difference and the limits of agreement, and the confidence intervals of all three. |
| (not in R) | `boxplot_data` | Plot data for box plots of one or more groups, from `boxplot_stats` (as R's `boxplot()`): a sample, or an object of named samples. |
| (not in R) | `coef_plot_data` | Plot data for a coefficient plot of a linear model: each coefficient with its confidence interval. |
| (not in R) | `coxph_forest_data` | Plot data for a forest plot of the hazard ratios of a Cox model from a formula, as survminer's `ggforest`: one row per coefficient with its hazard ratio, confidence limits and p-value, and for a factor a row for its reference level, with the number of rows of each level. |
| (not in R) | `cuminc_plot_data` | Plot data for cumulative incidence curves of competing risks from `cuminc`: one step function per group and cause, with the pointwise standard error. |
| (not in R) | `cusum_plot_data` | Plot data for a CUSUM chart from `cusum`: the upper and lower cumulative sums of each group in standard errors, with the decision boundaries ±h and the points beyond them. |
| (not in R) | `dendrogram_data` | Plot data for the dendrogram of a hierarchical clustering: the leaves at x = 1, ..., n in the clustering's order, each merge at its height and centred over the two clusters it joins, as R's `plot.hclust`. |
| (not in R) | `density_plot_data` | Plot data for a kernel density curve from `density`, with a rug of the data. |
| (not in R) | `ecdf_plot_data` | Plot data for the empirical distribution function of a sample (as R's `plot(ecdf(x))`): the steps at the distinct values, each with the fraction of values at or below it. |
| (not in R) | `ewma_plot_data` | Plot data for an EWMA chart from `ewma`: the group statistics, the exponentially weighted moving average with its control limits at each point, the center, and the smoothed values outside their limits. |
| (not in R) | `forecast_plot_data` | Plot data for a forecast fan, as forecast's `plot.forecast`: the observed series, the point forecasts and their prediction intervals, from a forecast of rStats.js. |
| (not in R) | `forest_plot_data` | Plot data for a forest plot of a meta-analysis from `metagen` or of an intercept-only `rma` fit: one row per study (from the top. |
| (not in R) | `funnel_plot_data` | Plot data for a funnel plot from a `MetaResult` or an `rma` fit: the studies' estimates against their standard errors, the reference line and the pseudo confidence region reference +- z se for se from 0 to the largest standard error. |
| (not in R) | `hist_plot_data` | Plot data for a histogram: the bars of `hist`. |
| (not in R) | `labbe_plot_data` | Plot data for a L'Abbé plot of an `rma_mh` or `rma_peto` fit: the arm-level outcomes of the two groups against each other, with the cells corrected as for the fit's study estimates, group 2 on the x axis. |
| (not in R) | `lm_diagnostics_data` | Plot data for the four default diagnostic plots of a linear model (`lm`), as R's `plot.lm` (`which = c(1, 2, 3, 5)`), for the rows of non-zero weight. |
| (not in R) | `netgraph_data` | Plot data for the network graph of a network meta-analysis from `netmeta`: the treatments on a circle and one edge per pair of treatments compared directly, with the number of studies that compare them. |
| (not in R) | `ordinal_prob_data` | Plot data for the probabilities of an ordinal model's categories along one variable: a covariate or a factor, the other variables held at `at`. clm fits get confidence bands; clmm fits the population probabilities and polr fits the probabilities, without bands. |
| (not in R) | `prediction_band_data` | Plot data for the fitted line of a linear model with its confidence band and prediction band, from `predict`, over the given new predictor values. |
| (not in R) | `qcc_plot_data` | Plot data for a Shewhart control chart from `qcc`: the group statistics of the calibration data and of the new data, the center line and the control limits at each group, and the points beyond the limits and those of violating runs. |
| (not in R) | `qq_plot_data` | Plot data for a normal Q-Q plot: the points of `qqnorm` and the line of `qqline` through the quartiles, drawn across the range of the theoretical quantiles. |
| (not in R) | `roc_plot_data` | Plot data for an ROC curve from `roc`: the curve with false positive rate and sensitivity, ordered for drawing as a line from (0, 0) to (1, 1), the chance diagonal, and the point of the largest Youden index. |
| (not in R) | `surv_plot_data` | Plot data for Kaplan-Meier survival curves from `survfit` or `survfit_coxph`: the steps with their confidence band, the censoring marks and a risk table. |
| (not in R) | `surv_table_data` | The tables under a survival plot (survminer's risk table, cumulative events and cumulative censored, read off the fit as R's `summary(fit, times, extend = TRUE)`): per stratum and time, the number at risk at the time, the events and censored in the interval since the time before and their running totals, the share of the stratum's start at risk, and the survival, its limits and the cumulative hazard at the time. |

## The R code of a call

| R | pyrstats | Description |
| --- | --- | --- |
| (not in R) | `r_code` | The R code of a call of rStats.js: the code that computes the same in R. |
| (not in R) | `ref` | An R expression to write in place of an argument, or of the value of an option, of `r_code`: the name of a data frame (`ref("data")`), a column (`ref("data$age")`) or an earlier result (`ref("fit")`). |

## Regression models

| R | pyrstats | Description |
| --- | --- | --- |
| `alias()` | `alias` | The aliasing of a linear model: the coefficients that are exact linear combinations of others and, optionally, the correlations of the estimates. |
| `ordinal::anova.clm()` | `clm_anova` | Analysis of deviance for cumulative link models: with one fit, the Type I, II or III table of Wald χ² tests of the location terms; with several fits, likelihood-ratio tests sorted by the number of parameters. |
| `MASS::anova.loglm()` | `loglm_anova` | Likelihood-ratio tests between nested `loglm` fits and of the last against the saturated model. |
| `nnet::anova.multinom()` | `multinom_anova` | Likelihood-ratio tests of nested multinomial logistic regressions. |
| `MASS::anova.negbin()` | `glm_nb_anova` | Likelihood ratio tests between nested negative binomial fits, each with its own estimate of theta. |
| `anova.nls()` | `nls_anova` | Analysis of variance for nested nonlinear least-squares fits. |
| `anova.polr()` | `polr_anova` | Equivalent to R's `anova.polr()`. |
| `anova.rq()` | `rq_anova` | Test equality of slopes across quantiles in a multiple-tau fit. |
| `anova()` | `gee_anova` | Compare GEE terms or nested models using Wald tests. |
| `betareg::betareg()` | `betareg` | Beta regression for rates and proportions in (0, 1): the mean linked to a linear predictor, the precision phi constant (`y ~ x`) or linked to its own regressors (`y ~ x \| z`), fitted by maximum likelihood, or bias-corrected or bias-reduced. |
| `BradleyTerry2::BTabilities()` | `bt_abilities` | The abilities of the players of a Bradley-Terry model. |
| `BradleyTerry2::BTm()` | `btm` | A Bradley-Terry model for paired comparisons: the probability that player1 beats player2 is `link^-1(lambda_1 - lambda_2)`. |
| `ordinal::clm()` | `clm` | Fit a cumulative link model: the proportional odds model and its extensions with the links logit, probit, cloglog, loglog and cauchit, structured thresholds, nominal effects and scale effects. |
| `coef.glmnet()` | `glmnet_coef` | Extract coefficients at selected penalty values. |
| `ordinal::confint.clm()` | `clm_confint` | Confidence intervals of a cumulative link model: profile likelihood or Wald. |
| `nnet::confint.multinom()` | `multinom_confint` | Wald confidence intervals of the coefficients of a multinomial logistic regression. |
| `confint.nls()` | `nls_confint` | Wald or profile confidence intervals for nonlinear parameters. |
| `confint.polr()` | `polr_confint` | Equivalent to R's `confint.polr()`. |
| `confint()` | `betareg_confint` | Wald confidence intervals of all coefficients of a `betareg` fit. |
| `stats4::confint()` | `mle_confint` | Profile-likelihood confidence intervals of the free parameters of an mle fit. |
| `ordinal::convergence()` | `clm_convergence` | The convergence diagnostics of a cumulative link model: its estimates, standard errors, the gradient at the optimum, the error of each estimate predicted by one more Newton step, the eigenvalues of the Hessian and the fit's convergence message. |
| `BradleyTerry2::countsToBinomial()` | `counts_to_binomial` | The wins of each pair of players from a table of wins. |
| `cv.glmnet()` | `cv_glmnet` | Cross-validate a penalized generalized linear model. |
| `dummy.coef()` | `dummy_coef` | The coefficients of a linear model expanded to all levels of each term: for a factor term the value of each cell, for a covariate its coefficient, for a term of several numeric columns all its coefficients. |
| `geepack::geeglm()` | `geeglm` | Fit a marginal generalized estimating equation model. |
| `getInitial()` | `get_initial` | The starting values of a self-starting nls model: the least-squares estimates of its parameters. |
| `MASS::glm.nb()` | `glm_nb` | Fit a negative binomial regression, the shape theta estimated by maximum likelihood, from a formula and a data frame. |
| `glmnet::glmnet()` | `glmnet` | Fit a penalized generalized linear model path. |
| `line()` | `line` | Tukey's resistant line through the medians of the outer thirds, refined iter times. |
| `loglin()` | `loglin` | Fits a hierarchical log-linear model to a contingency table by iterative proportional fitting, given the margins to fit (the maximal terms, e.g. |
| `MASS::loglm()` | `loglm` | Log-linear model given by a formula: a front end to `loglin`. |
| `stats4::mle()` | `mle` | Maximum likelihood estimation by minimising a minus log-likelihood with optim. |
| `model.tables()` | `model_tables` | Tables of effects or means of the factor terms of an aov fit. |
| `nnet::multinom()` | `multinom` | Multinomial logistic regression: baseline-category logits for a response with two or more levels, the first level the reference. |
| `MASS::negative.binomial()` | `negative_binomial` | The family of a negative binomial `glm` with a known shape. |
| `nls()` | `nls` | Nonlinear least-squares regression. |
| `ordinal::nominal_test()` | `clm_nominal_test` | Likelihood-ratio tests of the proportional odds assumption: each term of the location formula moved to the nominal part, one at a time. |
| `MASS::polr()` | `polr` | Fit a cumulative-link ordinal regression. |
| `betareg::predict.betareg()` | `betareg_predict` | Predictions of a `betareg` fit: means, linear predictors, precisions, variances, or the density, distribution function or quantiles of the fitted beta distributions. |
| `ordinal::predict.clm()` | `clm_predict` | Predict from a cumulative link model: category probabilities, classes, cumulative probabilities or linear predictors, with standard errors and confidence intervals. |
| `predict.geeglm()` | `gee_predict` | Predict marginal means on the link or response scale. |
| `predict.glmnet()` | `glmnet_predict` | Predict from a penalized generalized linear model. |
| `nnet::predict.multinom()` | `multinom_predict` | Predictions of a multinomial logistic regression: probabilities of the levels, or the most probable level. |
| `predict.nls()` | `nls_predict` | Predictions from a nonlinear least-squares fit. |
| `predict.polr()` | `polr_predict` | Predict ordinal categories or their probabilities for new observations. |
| `quantreg::predict.rq()` | `rq_predict` | Predict conditional quantiles for new observations. |
| `predict.rq()` | `rq_predict_interval` | Confidence intervals for conditional quantile predictions using nid or direct quantile refits. |
| `stats4::profile()` | `mle_profile` | The likelihood profiles of the free parameters of an mle fit, on R's grid. |
| `proj()` | `proj` | The projections of the response onto the terms of a linear model or aov fit: the columns add up to the response and their sums of squares are the sequential sums of squares. |
| `MASS::psi.bisquare()` | `psi_bisquare` | Tukey's bisquare psi function. |
| `MASS::psi.hampel()` | `psi_hampel` | Hampel's three-part psi function. |
| `MASS::psi.huber()` | `psi_huber` | Huber's psi function. |
| `geepack::QIC()` | `gee_qic` | Calculate quasi-likelihood information criteria for a GEE fit. |
| `qvcalc::qvcalc()` | `qvcalc` | Quasi variances. |
| `replications()` | `replications` | The number of replications of each factor term of a formula in the data. |
| `betareg::residuals.betareg()` | `betareg_residuals` | Residuals of a `betareg` fit. |
| `MASS::residuals.loglm()` | `loglm_residuals` | Residuals of a `loglm` fit, one per cell. |
| `MASS::rlm()` | `rlm` | Robust M regression. |
| `quantreg::rq()` | `rq` | Fit a linear conditional quantile model. |
| `ordinal::scale_test()` | `clm_scale_test` | Likelihood-ratio tests of scale effects: each term of the location formula added to the scale part, one at a time. |
| `se.contrast()` | `se_contrast` | The standard error of a contrast of the observations, sigma sqrt(w' H w) with H the hat matrix: given as groups of rows, or as columns of weights on the rows. |
| `simulate.lm()` | `simulate_glm` | Simulated responses from a generalized linear model fit, also of `glm_nb`'s. |
| `simulate.lm()` | `simulate_lm` | Simulated responses from a linear model fit: the fitted values plus normal errors with the residual variance. |
| `ordinal::slice.clm()` | `clm_slice` | Slices of the log-likelihood of a cumulative link model: for each coefficient, the log-likelihood on a grid within `lambda_` conditional standard errors of the estimate, the others held at their estimates, with the quadratic approximation. |
| `SSasymp()` | `ss_asymp` | The asymptotic regression model Asym + exp(-exp(lrc) input) with its gradient. |
| `SSasympOff()` | `ss_asymp_off` | The asymptotic regression model with an offset, Asym (1 - exp(-exp(lrc))), with its gradient. |
| `SSasympOrig()` | `ss_asymp_orig` | The asymptotic regression model through the origin, Asym (1 - exp(-exp(lrc) input)), with its gradient. |
| `SSbiexp()` | `ss_biexp` | The biexponential model A1 exp(-exp(lrc1) input) + A2 exp(-exp(lrc2) input) with its gradient. |
| `SSfol()` | `ss_fol` | The first-order compartment model Dose exp(lKe + lKa - lCl) (exp(-exp(lKe) input) - exp(-exp(lKa) input)) / (exp(lKa) - exp(lKe)) with its gradient with respect to lKe, lKa and lCl. |
| `SSfpl()` | `ss_fpl` | The four-parameter logistic model A + (B - A) / (1 + exp((xmid - input) / scal)) with its gradient. |
| `SSgompertz()` | `ss_gompertz` | The Gompertz model Asym exp(-b2 b3^input) with its gradient. |
| `SSlogis()` | `ss_logis` | The logistic model Asym / (1 + exp((xmid - input) / scal)) with its gradient. |
| `SSmicmen()` | `ss_micmen` | The Michaelis-Menten model Vm input / with its gradient. |
| `SSweibull()` | `ss_weibull` | The Weibull growth model Asym - Drop exp(-exp(lrc) input^pwr) with its gradient. |
| `betareg::summary.betareg()` | `betareg_summary` | Summary of a `betareg` fit. |
| `ordinal::summary.clm()` | `clm_summary` | Summary of a cumulative link model: estimates, standard errors, Wald z statistics and p-values (R's `coef(summary(fit))`). |
| `summary.geeglm()` | `gee_summary` | Summarize the coefficient estimates of a GEE fit. |
| `nnet::summary.multinom()` | `multinom_summary` | Summary of a multinomial logistic regression. |
| `summary.nls()` | `nls_summary` | Summary of a nonlinear least-squares fit. |
| `summary.polr()` | `polr_summary` | Summary table of the slope and cut-point estimates. |
| `summary.rlm()` | `rlm_summary` | Coefficient table of a robust fit. |
| `summary.rq()` | `rq_summary` | Coefficient summary with Hall–Sheather bandwidth and the nid sandwich covariance. |
| `AER::summary.tobit()` | `tobit_summary` | Summary of a `tobit` fit: the Wald table with the scale and the Wald test of the regression. |
| `stats4::summary()` | `mle_summary` | The coefficient table of an mle fit: estimates and standard errors of the free parameters, and -2 logLik. |
| `MASS::theta.md()` | `theta_md` | The estimate of theta that makes the deviance equal to the residual degrees of freedom. |
| `MASS::theta.ml()` | `theta_ml` | The maximum likelihood estimate of the shape theta of a negative binomial for given means, with its standard error. |
| `MASS::theta.mm()` | `theta_mm` | The moment estimate of theta: the value at which the Pearson statistic, the sum of w (y - mu)^2 / V with the variance V = mu + mu^2 / theta, equals the residual degrees of freedom. |
| `AER::tobit()` | `tobit` | Tobit regression: a linear model for a response censored at a left and/or right limit, fitted by maximum likelihood with `survreg` on the response clipped to [left, right]. |
| `ordinal::vcov.clm()` | `clm_vcov` | Covariance of the estimated coefficients. |
| `nnet::vcov.multinom()` | `multinom_vcov` | Variance matrix of the coefficients of a multinomial logistic regression. |
| `vcov.nls()` | `nls_vcov` | Covariance matrix of a nonlinear least-squares fit. |
| `vcov.polr()` | `polr_vcov` | Covariance matrix of the slopes and cut-points. |
| `vcov.rlm()` | `rlm_vcov` | Covariance matrix of robust-regression coefficients. |
| `vcov()` | `gee_vcov` | Return robust or model-based coefficient covariance. |
| `qvcalc::worstErrors()` | `worst_errors` | The worst relative errors of the quasi standard errors over all contrasts. |

## Smoothing

| R | pyrstats | Description |
| --- | --- | --- |
| `anova.loess()` | `anova_loess` | Compares nested loess fits of the same data. |
| `splines::backSpline()` | `back_spline` | The inverse of a monotone interpolation spline, as a spline in polynomial form on the fitted values. |
| `splines::bs()` | `bs` | The B-spline basis of a piecewise polynomial of the given degree. |
| `splines::interpSpline()` | `interp_spline` | The natural cubic interpolation spline through (x, y). |
| `isoreg()` | `isoreg` | Isotonic least-squares regression by the pool-adjacent-violators algorithm. |
| `ksmooth()` | `ksmooth` | Nadaraya-Watson kernel regression at a grid of points. |
| `loess.smooth()` | `loess_smooth` | The loess curve at evenly spaced points over the range of x. |
| `loess()` | `loess` | Local polynomial regression. |
| `lowess()` | `lowess` | The lowess smoother. |
| `.nknots.smspl()` | `nknots_smspl` | The number of inner knots smooth.spline uses for n unique x values. |
| `splines::ns()` | `ns` | The basis of a natural cubic spline. |
| `splines::periodicSpline()` | `periodic_spline` | The periodic interpolation spline through (x, y) with the given period. |
| `splines::polySpline()` | `poly_spline` | The polynomial form of a spline. |
| `ppr()` | `ppr` | Projection pursuit regression of one response: y = yb + ys sum_m beta_m f_m(alpha_m' x). |
| `predict.loess()` | `predict_loess` | Predictions of a loess fit at new points. |
| `predict.ppr()` | `ppr_predict` | Predictions of a ppr fit at new rows of the predictors: each ridge function interpolated linearly between the fitted cases and held constant beyond them. |
| `predict.smooth.spline()` | `predict_smooth_spline` | Values of a smoothing spline at new x. |
| `predict()` | `predict_basis` | The basis evaluated at new x with the knots of a fitted one. |
| `predict()` | `predict_spline` | Evaluates a spline object at x. |
| `runmed()` | `runmed` | Running medians of odd span k, with Tukey's end rules. |
| `smooth.spline()` | `smooth_spline` | A cubic smoothing spline. |
| `smooth()` | `tukey_smooth` | Tukey's running-median smoothers, with twicing. |
| `smoothEnds()` | `smooth_ends` | Smooths the ends of a running-median smooth by medians of decreasing odd windows and Tukey's end-point rule. |
| `splines::splineDesign()` | `spline_design` | The design matrix of the B-splines of order ord on the knots at x, or of their derivatives. |
| `splines::splineKnots()` | `spline_knots` | The knots of a spline object. |
| `splines::splineOrder()` | `spline_order` | The order of a spline object. |
| `supsmu()` | `supsmu` | Friedman's super smoother. |

## Time series analysis

| R | pyrstats | Description |
| --- | --- | --- |
| `forecast::accuracy()` | `accuracy` | Accuracy measures (forecast's `accuracy()`). |
| `stats::acf()` | `acf` | Computes autocorrelation, autocovariance or partial autocorrelation of a univariate series. |
| `acf2AR()` | `acf2_ar` | The autoregressive coefficients of orders 1..n-1 fitted by the Yule-Walker equations to an autocorrelation sequence acf[0..n-1]: row p holds the AR(p) coefficients; the diagonal is the partial autocorrelation. |
| `tseries::adf.test()` | `adf_test` | The augmented Dickey-Fuller test (tseries' `adf.test()`). |
| `ar()` | `ar` | Fits an autoregressive model with the order chosen by AIC (stats' `ar()`). |
| `arima.sim()` | `arima_sim` | Simulates an ARIMA process, drawing as R does, so the values equal R's for the same seed. |
| `arima()` | `arima` | Fits an ARIMA model by exact maximum likelihood or conditional sum of squares. |
| `forecast::Arima()` | `forecast_arima` | Fits an ARIMA model as forecast's `Arima()`: stats' arima on the Box-Cox transformed series, with a drift, and forecast's innovations variance, AICc and BIC. |
| `arima0()` | `arima0` | stats' `arima0()`: an ARIMA model by maximum likelihood of the differenced series, with R's fast recursions once the prediction variance is within `delta` of its limit. |
| `forecast::arimaorder()` | `arimaorder` | The (p, d, q) or of an ARIMA fit (forecast's `arimaorder()`). |
| `ARMAacf()` | `arma_acf` | The theoretical autocorrelations or partial autocorrelations of a stationary ARMA process x_t = sum ar_i x_{t-i} + e_t + sum ma_j e_{t-j}. |
| `ARMAtoMA()` | `arma_to_ma` | The weights psi_1..psi_lagMax of the MA(infinity) representation of an ARMA process. |
| `forecast::auto.arima()` | `auto_arima` | Chooses and fits an ARIMA model by forecast's `auto.arima()` rules: d by `ndiffs`, D by `nsdiffs`, then the stepwise search on the AICc. |
| `bandwidth.kernel()` | `bandwidth_kernel` | The bandwidth of a smoothing kernel, sqrt(sum (1/12 + i^2) k[i]). |
| `forecast::bizdays()` | `bizdays` | Trading days in each month or quarter (forecast's `bizdays()`): weekdays minus the holidays of the financial centre. |
| `Box.test()` | `box_test` | Box-Pierce or Ljung-Box test of white noise (stats' `Box.test()`): r_k the autocorrelations, Q = n sum r_k^2 or n (n + 2) sum r_k^2 / (n - k), chi-squared on lag - fitdf degrees of freedom. |
| `forecast::BoxCox.lambda()` | `box_cox_lambda` | Chooses the Box-Cox lambda of a time series by Guerrero's method or the profile log-likelihood. |
| `forecast::BoxCox()` | `box_cox` | The Box-Cox transformation: log(x) for lambda = 0, (sign(x) \|x\|^lambda - 1) / lambda otherwise. |
| `stats::ccf()` | `ccf` | Computes cross-correlation or cross-covariance of two equal-length series. |
| `forecast::checkresiduals()` | `checkresiduals` | The Ljung-Box test of a model's residuals (forecast's `checkresiduals()`, without the plots): lag = min(2m, n/5) for seasonal data or min(10, n/5), at least df + 3, df = the number of ARMA coefficients. |
| `convolve()` | `convolve` | R's convolve: with the default conj, the correlation r[k] = sum_j x[(j + k) mod n] y[j], of the zero-padded sequences, or its middle part. |
| `cpgram()` | `cpgram` | The cumulative periodogram of a series and the 95% Kolmogorov-Smirnov band of a white noise, as R's `cpgram()` draws them. |
| `forecast::croston()` | `croston` | Croston's method for intermittent demand (forecast's `croston()`). |
| `forecast::CV()` | `cv_lm` | Cross-validation and information criteria of a linear model (forecast's `cv()`). |
| `decompose()` | `decompose` | Classical seasonal decomposition by moving averages (stats' `decompose()`). |
| `df.kernel()` | `df_kernel` | The equivalent degrees of freedom of a smoothing kernel, 2 / sum k[i]^2. |
| `diffinv()` | `diffinv` | The inverse of differencing (stats' `diffinv()`): the cumulative sums at the given lag, repeated `differences` times, starting from `xi`. |
| `forecast::dm.test()` | `dm_test` | The Diebold-Mariano test with the Harvey-Leybourne-Newbold correction (forecast's `dm.test()`): d = \|e1\|^power - \|e2\|^power, its variance from the autocovariances up to h - 1, t(n - 1). |
| `forecast::easter()` | `easter` | The Easter holidays in each month or quarter (forecast's `easter()`): the share of Good Friday .. |
| `forecast::ets()` | `ets` | Exponential smoothing state space model (forecast's `ets()`): one model, or the smallest information criterion among the allowed models for the letters given as "Z". |
| `fft()` | `fft` | The discrete Fourier transform y[h] = sum_k z[k] exp(-2 pi i k h / n) of a real or complex vector of any length. |
| `filter()` | `ts_filter` | Linear filtering of a series (stats' `filter()`): convolution, y_i = sum_j f_j x_{i + o - (j - 1)} with o = 0 for `sides: 1` and floor(p / 2) for `sides: 2`, or recursive, y_i = x_i + sum_j f_j y_{i - j} with `init`. |
| `forecast::findfrequency()` | `findfrequency` | The dominant period of a series (forecast's `findfrequency()`): 1 unless the maximum of the AR spectrum of the detrended series exceeds 10; then round(1 / f) at the maximum, or, when the maximum is at the lowest frequency, at the largest value after the spectrum first rises. |
| `forecast::forecast()` | `forecast` | Forecasts from a series or a fitted model (forecast's `forecast()`): - a series: ets, or stlf when the period is 13 or more and the series is longer than two periods, and `meanf` for a series of at most three values (as R's); - an `ets` fit, a `forecast_arima` / `auto_arima` fit, a stats `arima` fit, an `stlm` fit, a `holt_winters` fit or an `ar` fit. |
| `forecast::forecast()` | `forecast_ets` | Point forecasts and prediction intervals from an `ets` fit (forecast's `forecast.ets()`): the analytic variances of classes 1 and 2, the exact moments of class 3, and simulation otherwise (npaths paths with rStats.js's R-compatible generator, seeded by `seed`: the same draws as R after `set.seed(seed)`, and the intervals the type 8 quantiles of the paths, as forecast). |
| `forecast::forecast()` | `forecast_from_arima` | Point forecasts and prediction intervals from a `forecast_arima` or stats `arima` fit. |
| `forecast::forecast()` | `forecast_stlm` | Forecasts from an `stlm` fit (forecast's `forecast.stlm()`): the model's forecasts of the seasonally adjusted series plus the last cycle of the seasonal component, back-transformed with the fit's lambda. |
| `forecast::fourier()` | `fourier` | Fourier terms (forecast's `fourier()`). |
| `forecast::holt()` | `holt` | Holt's linear trend method (forecast's `holt()`): ets AAN; `initial: "simple"` starts at l = y_1, b = y_2 - y_1. |
| `HoltWinters()` | `holt_winters` | Holt-Winters filtering (stats' `HoltWinters()`): exponential smoothing with optional trend and seasonal components, the start values from decompose() of the first start.periods periods, the parameters minimising the SSE. |
| `forecast::hw()` | `hw` | Holt-Winters seasonal method (forecast's `hw()`): ets AAA or MAM (damped. |
| `forecast::InvBoxCox()` | `inv_box_cox` | The inverse Box-Cox transformation, with forecast's bias adjustment when `biasadj` is true. |
| `tseries::jarque.bera.test()` | `jarque_bera_test` | The Jarque-Bera test for normality (tseries' `jarque.bera.test()`): n (S^2/6 + (K - 3)^2/24) with the moments over n, chi-squared with 2 df. |
| `KalmanForecast()` | `kalman_forecast` | Forecasts nAhead observations from the model's current state. |
| `KalmanLike()` | `kalman_like` | The likelihood of a series under a state-space model by the Kalman filter. |
| `KalmanRun()` | `kalman_run` | Runs the Kalman filter: the likelihood, the standardised innovations and the filtered states. |
| `KalmanSmooth()` | `kalman_smooth` | The fixed-interval smoothed states and their variances. |
| `kernapply()` | `kernapply` | Smooths a series with a kernel: r[i] = sum_j k[j] x[i + j], or convolves two kernels. |
| `kernel()` | `kernel` | A smoothing kernel: by name or by its coefficients k[0..m]. |
| `tseries::kpss.test()` | `kpss_test` | The KPSS test (tseries' `kpss.test()`): the null "Level" or "Trend", truncation lag trunc(4 (n/100)^0.25) or trunc(12 (n/100)^0.25); p interpolated in the KPSS table. |
| `forecast::ma()` | `ma` | Moving-average smoother (forecast's `ma()`): order k, centred for even k when `centre`. |
| `makeARIMA()` | `make_arima` | The state-space form of an ARIMA model: r = max(p, q + 1) ARMA states and d differencing states; Pn is the stationary covariance of the ARMA part and kappa on the differencing states. |
| `forecast::meanf()` | `meanf` | Forecasts by the mean (forecast's `meanf()`): intervals mean +- qt(level, n - 1) sd(y) sqrt(1 + 1/n). |
| `forecast::monthdays()` | `monthdays` | Days in each month or quarter (forecast's `monthdays()`). |
| `forecast::mstl()` | `mstl` | forecast's `mstl()` for one seasonal period: stl(x, s.window = 11); for a non-seasonal series the trend is supsmu(1:n, x). |
| `mvfft()` | `mvfft` | The transform of each column. |
| `imputeTS::na_kalman()` | `na_kalman` | Fills the missing values of a time series by Kalman smoothing on a structural model fitted by maximum likelihood: each missing value becomes the smoothed level, plus the smoothed season for "BSM". |
| `forecast::na.interp()` | `na_interp` | Interpolation of missing values (forecast's `na.interp()`): linear for non-seasonal series, the ends constant; for seasonal series the seasonal component of a robust mstl of a first filling (lm on Fourier terms K = min(5, floor(m/2)) and a polynomial of degree min(6, max(1, floor(n/10))); a term the observed values do not determine counts 0, as R's prediction from a rank-deficient fit), the seasonally adjusted series interpolated linearly; when that leaves [min - r/2, max + r/2] of the observed values the linear interpolation instead. |
| `forecast::naive()` | `naive` | Naive forecasts (forecast's `naive()`). |
| `forecast::ndiffs()` | `ndiffs` | The number of first differences needed for stationarity by a unit root test. |
| `nextn()` | `nextn` | The smallest integer not less than n that is a product of powers of the factors. |
| `forecast::nsdiffs()` | `nsdiffs` | The number of seasonal differences: 1 when the seasonal strength of mstl, max(0, 1 - var(remainder) / var(seasonal + remainder)), exceeds 0.64, or by the OCSB test. |
| `forecast::ocsb.test()` | `ocsb_test` | The Osborn-Chui-Smith-Birchenhall test for a seasonal unit root: with w = Delta_m Delta_1 y and L lags, the AR(L) coefficients a of w by least squares, then the regression of w_t on w_{t-1..L} and the two auxiliary series filtered by a, (1 - a(B)) Delta_m y_{t-1} and (1 - a(B)) Delta_1 y_{t-m}, without a constant; the statistic is the t value of the second. |
| `stats::pacf()` | `pacf` | Computes partial autocorrelation of a univariate series with the Durbin–Levinson recursion. |
| `tseries::po.test()` | `po_test` | The Phillips-Ouliaris cointegration test (tseries' `po.test()`): x has 2 to 6 columns as rows of observations; u = the residuals of the first column on the others, Z = (n - 1)(rho - 1) - / (2 sum u_{t-1}^2 / (n - 1)^2) from u_t on u_{t-1}; lag trunc((n - 1)/100) or trunc((n - 1)/30); p from Table Ib / Ia. |
| `tseries::pp.test()` | `pp_test` | The Phillips-Perron test (tseries' `pp.test()`): y_t on 1, t, y_{t-1}; Phillips and Perron's closed forms with det(X'X), type "Z(alpha)" or "Z(t_alpha)", truncation lag trunc(4 (n/100)^0.25) or trunc(12 (n/100)^0.25); p from Fuller's n(rho - 1) or tau_tau table at n - 1; "explosive" gives 1 - p. |
| `predict.Arima()` | `predict_arima` | Forecasts from an `arima` fit by the Kalman filter. |
| `predict()` | `predict_ar` | Predictions from an `ar` fit: the AR recursion about the mean, se = sqrt(var.pred cumsum(psi^2)). |
| `predict()` | `predict_holt_winters` | Predictions from a `holt_winters` fit with intervals (stats' `predict.HoltWinters()`): additive and non-seasonal models var(residuals), psi_j = alpha + gamma [j mod f = 0]; multiplicative models var(residuals) sum_{j=0}^{h-1}^2 with psi_0 = 1 and cyclic seasonal indices (R reads the seasonal factors at fixed positions of its coefficient vector instead. |
| `forecast::remainder()` | `remainder` | The remainder component of an `mstl` decomposition (forecast's `remainder()`). |
| `tseries::runs.test()` | `runs_test` | The Wald-Wolfowitz runs test (tseries' `runs.test()`) of a two-valued sequence: z = / sd with mean 1 + 2 n1 n2 / n and variance 2 n1 n2 (2 n1 n2 - n) / (n^2 (n - 1)), normal p for "two.sided", "less" or "greater". |
| `forecast::rwf()` | `rwf` | Random walk forecasts (forecast's `rwf()`), with a drift (y_n - y_1)/(n - 1) when `drift`. sigma = sqrt(mean(res^2)) without a drift, sd(res) with one; se_h = sigma sqrt(h) or sigma sqrt(h (1 + h/(n - 1))). |
| `forecast::seasadj()` | `seasadj` | The seasonally adjusted series of an mstl / stl decomposition. |
| `forecast::seasonal()` | `seasonal_component` | The seasonal component of an `mstl` decomposition (forecast's `seasonal()`; zeros without one). |
| `forecast::seasonaldummy()` | `seasonaldummy` | Seasonal dummies (forecast's `seasonaldummy()`): m - 1 columns, the last period omitted; `start` the cycle position (1-based; 0 is the last period of the cycle before, as R's start c(1, 0)) of the first row. |
| `forecast::ses()` | `ses` | Simple exponential smoothing (forecast's `ses()`): ets(y, "ANN"), or with `initial: "simple"` the level started at y_1 and alpha minimising the one-step SSE. |
| `forecast::snaive()` | `snaive` | Seasonal naive forecasts (forecast's `snaive()`): y_{n - m + ...}, se_h = sigma sqrt(floor((h - 1)/m) + 1). |
| `spec.ar()` | `spec_ar` | The spectral density of an autoregression fitted to x: var.pred / \|1 - sum a_k e^{-2 pi i f k}\|^2 / frequency at nFreq frequencies from 0 to frequency / 2. |
| `spec.pgram()` | `spec_pgram` | The periodogram of one series or of several, with coherency and phase. |
| `spec.taper()` | `spec_taper` | The split cosine bell taper: the first and last floor(n p) values multiplied by 0.5 (1 - cos(pi (2i - 1) / (2m))), i = 1..m. |
| `spectrum()` | `spectrum` | The spectral density by the periodogram or by an autoregressive fit. |
| `stl()` | `stl` | Seasonal-trend decomposition by loess. |
| `forecast::stlf()` | `stlf` | STL + ETS forecasts (forecast's `stlf()`): mstl(y), forecast(ets(seasonally adjusted, "ZZN")), plus the last cycle of the seasonal component repeated. |
| `forecast::stlm()` | `stlm` | STL decomposition with a model of the seasonally adjusted series (forecast's `stlm()`): mstl of the series, then `ets(adjusted, etsModel)` or, with `method: "arima"`, `auto.arima(adjusted, seasonal = FALSE)` (log 93. |
| `StructTS()` | `struct_ts` | Fits a basic structural model by maximum likelihood. |
| `supsmu()` | `supsmu` | Friedman's super smoother. |
| `tseries::terasvirta.test()` | `terasvirta_test` | Teraesvirta's neural network test for neglected nonlinearity (tseries' `terasvirta.test()`): y_t on 1 and its lags, then also on the second and third order products of the lags; Chisq = n log(SSR0 / SSR1) or F on, the residual degrees of freedom of the larger regression. |
| `forecast::thetaf()` | `thetaf` | The theta method (forecast's `thetaf()`): a seasonality test \|r_m\| > qnorm(0.95) sqrt((1 + 2 sum_{i<m} r_i^2)/n), a multiplicative decompose when seasonal (additive, with a warning, where a value is 0 or below. |
| `forecast::trendcycle()` | `trendcycle` | The trend-cycle component of an `mstl` decomposition (forecast's `trendcycle()`). |
| `forecast::tsclean()` | `tsclean` | The series with missing values interpolated and outliers replaced (forecast's `tsclean()`). |
| `forecast::tsCV()` | `ts_cv` | Time series cross-validation (forecast's `ts_cv()`): for each origin t the forecast errors of y_{t+1..t+h} from the fit to y_1..y_t, stored in row t. |
| `tsdiag()` | `tsdiag` | The three panels of R's diagnostic plot of a time series fit, as numbers: the standardised residuals, their autocorrelations with the white-noise band, and the Ljung-Box p-values at lags 1..gofLag. |
| `forecast::tslm()` | `tslm` | Linear regression on a trend (1..n) and seasonal dummies (forecast's `tslm(y ~ trend + season)`), the first season the baseline. |
| `forecast::tsoutliers()` | `tsoutliers` | Outliers and their replacements (forecast's `tsoutliers()`): the remainder of seasadj(robust mstl) minus supsmu where the strength of seasonality of the robust mstl is at least 0.6, points outside [Q1 - 3 IQR, Q3 + 3 IQR], replaced by na.interp with them removed; `iterate` passes, the union of the flags. |
| `tsSmooth()` | `ts_smooth` | The smoothed states of a structural model fit: level,,, from all observations. |
| `tseries::white.test()` | `white_test` | White's neural network test for neglected nonlinearity (tseries' `white.test()`): q logistic hidden units with weights runif((lag + 1) q, -range/2, range/2), their principal components 2..qstar + 1, then the statistic as `terasvirta_test`. |
| (not in R) | `easter_sunday` | Easter Sunday of year Y as [month, day]. |
| (not in R) | `kernel_coefficients` | The kernel's coefficients on -m..m. |
| (not in R) | `kernel_value` | The kernel's coefficient k[i]. |
| (not in R) | `kpss_p_value` | The KPSS table's p-value, linear in the statistic between the 10%, 5%, 2.5%, 1% points, clamped to [0.01, 0.10]. |
| (not in R) | `kpss_statistic` | The KPSS statistic with a given truncation lag. |
| (not in R) | `min_root_modulus` | The roots' smallest modulus of 1 + c_1 z + ... + c_k z^k. |
| (not in R) | `ocsb_critical` | The 5% critical value of the OCSB test for period m. |

## Special functions

| R | pyrstats | Description |
| --- | --- | --- |
| `besselI()` | `bessel_i` | Modified Bessel function of the first kind. |
| `besselJ()` | `bessel_j` | Bessel function of the first kind. |
| `besselK()` | `bessel_k` | Modified Bessel function of the second kind. |
| `besselY()` | `bessel_y` | Bessel function of the second kind. |
| `beta()` | `beta` | Beta function B(a, b). |
| `choose()` | `choose` | Binomial coefficient. |
| `digamma()` | `digamma` | Digamma function, the derivative of `lgamma`. |
| `pracma::erfcinv()` | `erfcinv` | Inverse of the complementary error function: the x with erfc(x) = z, for 0 <= z <= 2. |
| `pracma::erfinv()` | `erfinv` | Inverse of the error function: the x with erf(x) = y, for -1 <= y <= 1. |
| `factorial()` | `factorial` | Factorial. |
| `gamma()` | `gamma` | Gamma function. |
| `pracma::gammainc()` | `gammainc` | The non-regularized incomplete gamma functions gamma(a, x) and Gamma(a, x) and their logs. |
| `lbeta()` | `lbeta` | Natural logarithm of the absolute value of the beta function, log\|B(a, b)\|. |
| `lchoose()` | `lchoose` | Logarithm of the absolute value of the binomial coefficient. |
| `lfactorial()` | `lfactorial` | Logarithm of the factorial. |
| `lgamma()` | `lgamma` | Natural logarithm of the absolute value of the gamma function, log\|Gamma(x)\|. |
| `psigamma()` | `psigamma` | Polygamma function, the derivative of order `deriv` of `digamma`. |
| `trigamma()` | `trigamma` | Trigamma function, the second derivative of `lgamma`. |
| (not in R) | `erf` | Error function, erf(x) = 2 / sqrt(pi) * integral from 0 to x of exp(-t^2) dt. |
| (not in R) | `erfc` | Complementary error function, erfc(x) = 1 - erf(x), accurate in the upper tail. |
| (not in R) | `lgamma1p` | lgamma(1 + x) = log\|Gamma(1 + x)\|, accurate near x = 0 and x = 1, where it is near 0. |
| (not in R) | `log1mexp` | log(1 - exp(-x)) for x >= 0, accurate for both small and large x; note the sign of the argument. |
| (not in R) | `log1pexp` | log(1 + exp(x)), without overflow for large x and accurate for very negative x. |
| (not in R) | `log1pmx` | log(1 + x) - x, accurate for small \|x\| (where log1p(x) - x would cancel). |
| (not in R) | `perm` | Number of ordered selections of k items from n: n! / (n - k)!, defined for real n >= 0 as Gamma(n + 1) / Gamma(n - k + 1). |

## Probability distributions and random numbers

| R | pyrstats | Description |
| --- | --- | --- |
| `dbeta()` | `dbeta` | Density of the beta distribution. |
| `dbinom()` | `dbinom` | Probability mass function of the binomial distribution. |
| `dcauchy()` | `dcauchy` | Density of the Cauchy distribution. |
| `dchisq()` | `dchisq` | Density of the chi-squared distribution. |
| `dexp()` | `dexp` | Density of the exponential distribution. |
| `df()` | `df` | Density of the F distribution. |
| `dgamma()` | `dgamma` | Density of the gamma distribution. |
| `dgeom()` | `dgeom` | Probability mass function of the geometric distribution. |
| `dhyper()` | `dhyper` | Probability mass function of the hypergeometric distribution. |
| `extraDistr::dinvgamma()` | `dinvgamma` | Density of the inverse gamma distribution. |
| `extraDistr::dkumar()` | `dkumar` | Density of the Kumaraswamy distribution. |
| `extraDistr::dlaplace()` | `dlaplace` | Density of the Laplace distribution. |
| `dlnorm()` | `dlnorm` | Density of the log-normal distribution. |
| `dlogis()` | `dlogis` | Density of the logistic distribution. |
| `dmultinom()` | `dmultinom` | Probability function of the multinomial distribution. |
| `dnbinom()` | `dnbinom` | Probability mass function of the negative binomial distribution. |
| `dnorm()` | `dnorm` | Density of the normal distribution. |
| `extraDistr::dpareto()` | `dpareto` | Density of the Pareto distribution. |
| `dpois()` | `dpois` | Probability mass function of the Poisson distribution. |
| `dsignrank()` | `dsignrank` | Probability mass function of the distribution of the Wilcoxon signed rank statistic. |
| `dt()` | `dt` | Density of the t distribution. |
| `extraDistr::dtriang()` | `dtriang` | Density of the triangular distribution. |
| `dunif()` | `dunif` | Density of the uniform distribution. |
| `dweibull()` | `dweibull` | Density of the Weibull distribution. |
| `dwilcox()` | `dwilcox` | Probability mass function of the distribution of the Wilcoxon rank sum statistic. |
| `MASS::mvrnorm()` | `mvrnorm` | Random vectors from the multivariate normal distribution. |
| `parallel::nextRNGStream()` | `next_rng_stream` | The start of the next stream of L'Ecuyer-CMRG: the state advanced by 2^127 steps. |
| `parallel::nextRNGSubStream()` | `next_rng_sub_stream` | The start of the next substream of L'Ecuyer-CMRG: the state advanced by 2^76 steps. |
| `pbeta()` | `pbeta` | Distribution function of the beta distribution. |
| `pbinom()` | `pbinom` | Distribution function of the binomial distribution. |
| `pbirthday()` | `pbirthday` | The probability that among n people, `coincident` or more fall in the same of `classes` equally likely classes. |
| `pcauchy()` | `pcauchy` | Distribution function of the Cauchy distribution. |
| `pchisq()` | `pchisq` | Distribution function of the chi-squared distribution. |
| `pexp()` | `pexp` | Distribution function of the exponential distribution. |
| `pf()` | `pf` | Distribution function of the F distribution. |
| `pgamma()` | `pgamma` | Distribution function of the gamma distribution. |
| `pgeom()` | `pgeom` | Distribution function of the geometric distribution. |
| `phyper()` | `phyper` | Distribution function of the hypergeometric distribution. |
| `extraDistr::pinvgamma()` | `pinvgamma` | Distribution function of the inverse gamma distribution. |
| `extraDistr::pkumar()` | `pkumar` | Distribution function of the Kumaraswamy distribution. |
| `extraDistr::plaplace()` | `plaplace` | Distribution function of the Laplace distribution. |
| `plnorm()` | `plnorm` | Distribution function of the log-normal distribution. |
| `plogis()` | `plogis` | Distribution function of the logistic distribution. |
| `mvtnorm::pmvnorm()` | `pbvnorm` | Probability that a standard bivariate normal pair (X, Y) with correlation `rho` lies in the rectangle `lower ≤ (X, Y) ≤ upper`. |
| `mvtnorm::pmvnorm()` | `pmvnorm` | The multivariate normal probability of a rectangle, P(lower ≤ X ≤ upper) for X ~ N(0, Σ), as mvtnorm's `pmvnorm(lower, upper, corr = corr)` or `sigma = sigma`. |
| `mvtnorm::pmvt()` | `pmvt` | The multivariate t probability of a rectangle, P(lower ≤ T ≤ upper) for T with `df` degrees of freedom and correlation `corr`, as mvtnorm's `pmvt(lower, upper, df = df, corr = corr)`. |
| `pnbinom()` | `pnbinom` | Distribution function of the negative binomial distribution. |
| `pnorm()` | `pnorm` | Distribution function of the normal distribution. |
| `extraDistr::ppareto()` | `ppareto` | Distribution function of the Pareto distribution. |
| `ppois()` | `ppois` | Distribution function of the Poisson distribution. |
| `psignrank()` | `psignrank` | Distribution function of the distribution of the Wilcoxon signed rank statistic. |
| `psmirnov()` | `psmirnov` | The distribution function of the two-sample Smirnov statistic for samples of sizes m and n. |
| `pt()` | `pt` | Distribution function of the t distribution. |
| `extraDistr::ptriang()` | `ptriang` | Distribution function of the triangular distribution. |
| `ptukey()` | `ptukey` | Distribution function of the studentized range distribution. |
| `punif()` | `punif` | Distribution function of the uniform distribution. |
| `pweibull()` | `pweibull` | Distribution function of the Weibull distribution. |
| `pwilcox()` | `pwilcox` | Distribution function of the distribution of the Wilcoxon rank sum statistic. |
| `qbeta()` | `qbeta` | Quantile function of the beta distribution. |
| `qbinom()` | `qbinom` | Quantile function of the binomial distribution. |
| `qbirthday()` | `qbirthday` | The smallest number of people for a probability of at least `prob` that `coincident` or more share one of `classes` equally likely classes. |
| `qcauchy()` | `qcauchy` | Quantile function of the Cauchy distribution. |
| `qchisq()` | `qchisq` | Quantile function of the chi-squared distribution. |
| `qexp()` | `qexp` | Quantile function of the exponential distribution. |
| `qf()` | `qf` | Quantile function of the F distribution. |
| `qgamma()` | `qgamma` | Quantile function of the gamma distribution. |
| `qgeom()` | `qgeom` | Quantile function of the geometric distribution. |
| `qhyper()` | `qhyper` | Quantile function of the hypergeometric distribution. |
| `extraDistr::qinvgamma()` | `qinvgamma` | Quantile function of the inverse gamma distribution. |
| `extraDistr::qkumar()` | `qkumar` | Quantile function of the Kumaraswamy distribution. |
| `extraDistr::qlaplace()` | `qlaplace` | Quantile function of the Laplace distribution. |
| `qlnorm()` | `qlnorm` | Quantile function of the log-normal distribution. |
| `qlogis()` | `qlogis` | Quantile function of the logistic distribution. |
| `mvtnorm::qmvnorm()` | `qmvnorm` | The equicoordinate quantile of the multivariate normal, as mvtnorm's `qmvnorm(p, tail, corr)`. |
| `mvtnorm::qmvt()` | `qmvt` | The equicoordinate quantile of the multivariate t: the c with P(−c ≤ T ≤ c) = p, as mvtnorm's `qmvt(p, tail, df, corr)` (df 0 or Infinity: the normal; a negative df. |
| `qnbinom()` | `qnbinom` | Quantile function of the negative binomial distribution. |
| `qnorm()` | `qnorm` | Quantile function of the normal distribution. |
| `extraDistr::qpareto()` | `qpareto` | Quantile function of the Pareto distribution. |
| `qpois()` | `qpois` | Quantile function of the Poisson distribution. |
| `qsignrank()` | `qsignrank` | Quantile function of the distribution of the Wilcoxon signed rank statistic. |
| `qsmirnov()` | `qsmirnov` | The quantile function of the exact two-sample Smirnov statistic, the inverse of `psmirnov`'s lower tail as R defines it: the smallest value q of the support with P(D < q) >= p. |
| `qt()` | `qt` | Quantile function of the t distribution. |
| `extraDistr::qtriang()` | `qtriang` | Quantile function of the triangular distribution. |
| `qtukey()` | `qtukey` | Quantile function of the studentized range distribution. |
| `qunif()` | `qunif` | Quantile function of the uniform distribution. |
| `qweibull()` | `qweibull` | Quantile function of the Weibull distribution. |
| `qwilcox()` | `qwilcox` | Quantile function of the distribution of the Wilcoxon rank sum statistic. |
| `r2dtable()` | `r2dtable` | Random two-way tables with given row and column totals. |
| `.Random.seed` | `get_random_seed` | Returns a copy of the current generator state, as reading R's `.Random.seed` does. |
| `.Random.seed` | `set_random_seed` | Restores a generator state, including its kinds, as assigning R's `.Random.seed` does. |
| `rbeta()` | `rbeta` | Random numbers from the beta distribution. |
| `rbinom()` | `rbinom` | Random numbers from the binomial distribution. |
| `rcauchy()` | `rcauchy` | Random numbers from the Cauchy distribution. |
| `rchisq()` | `rchisq` | Random numbers from the chi-squared distribution. |
| `rexp()` | `rexp` | Random numbers from the exponential distribution. |
| `rf()` | `rf` | Random numbers from the F distribution. |
| `rgamma()` | `rgamma` | Random numbers from the gamma distribution. |
| `rgeom()` | `rgeom` | Random numbers from the geometric distribution. |
| `rhyper()` | `rhyper` | Random numbers from the hypergeometric distribution. |
| `extraDistr::rinvgamma()` | `rinvgamma` | Random numbers from the inverse gamma distribution. |
| `extraDistr::rkumar()` | `rkumar` | Random numbers from the Kumaraswamy distribution. |
| `extraDistr::rlaplace()` | `rlaplace` | Random numbers from the Laplace distribution. |
| `rlnorm()` | `rlnorm` | Random numbers from the log-normal distribution. |
| `rlogis()` | `rlogis` | Random numbers from the logistic distribution. |
| `rmultinom()` | `rmultinom` | Random vectors from the multinomial distribution. |
| `rnbinom()` | `rnbinom` | Random numbers from the negative binomial distribution. |
| `MASS::rnegbin()` | `rnegbin` | Random numbers from the negative binomial distribution with mean `mu` and variance `mu + mu^2 / theta`, made as in MASS: a Poisson variate with mean `mu G / theta`, `G` a gamma variate of shape `theta`. |
| `RNGkind()` | `rng_kind` | Reads or changes the kinds of random number generation. |
| `rnorm()` | `rnorm` | Random numbers from the normal distribution. |
| `extraDistr::rpareto()` | `rpareto` | Random numbers from the Pareto distribution. |
| `rpois()` | `rpois` | Random numbers from the Poisson distribution. |
| `rsignrank()` | `rsignrank` | Random numbers from the distribution of the Wilcoxon signed rank statistic. |
| `rsmirnov()` | `rsmirnov` | Random values of the two-sample Smirnov statistic under the null hypothesis. |
| `rt()` | `rt` | Random numbers from Student's t distribution. |
| `extraDistr::rtriang()` | `rtriang` | Random numbers from the triangular distribution. |
| `runif()` | `runif` | Random numbers from the uniform distribution. |
| `rweibull()` | `rweibull` | Random numbers from the Weibull distribution. |
| `rwilcox()` | `rwilcox` | Random numbers from the distribution of the Wilcoxon rank sum statistic. |
| `rWishart()` | `r_wishart` | Random matrices from the Wishart distribution W_p(Sigma, df), the distribution of X'X for df rows X_i ~ N_p(0, Sigma). |
| `sample.int()` | `sample_int` | Random sample of integers from `0..n-1`. |
| `sample()` | `sample` | Random sample of the elements of an array. |
| `set.seed()` | `set_seed` | Seeds the random number generator. |
| (not in R) | `darcsine` | Density of the arcsine distribution on (a, b), f(x) = 1 / (pi sqrt((x - a)(b - x))). |
| (not in R) | `dist_summary` | Mean, variance, standard deviation, median, mode, skewness and excess kurtosis of a distribution, given by the name of its d/p/q/r functions and their parameters. |
| (not in R) | `parcsine` | Distribution function of the arcsine distribution on (a, b). |
| (not in R) | `qarcsine` | Quantile function of the arcsine distribution on (a, b). |
| (not in R) | `rarcsine` | Random numbers from the arcsine distribution on (a, b), by inversion. |

## Hypothesis tests and models

| R | pyrstats | Description |
| --- | --- | --- |
| `nortest::ad.test()` | `ad_test` | Anderson-Darling test for normality. |
| `add1()` | `add1` | The models with one term added, for lm and glm. |
| `psych::alpha()` | `cronbach_alpha` | Cronbach's alpha of a set of items, standardized alpha, Guttman's lambda 6 and the mean inter-item correlation, and alpha with each item dropped. |
| `anova()` | `anova` | Analysis of variance of linear models fitted from a formula. |
| `car::Anova()` | `car_anova` | Type II or type III tests of the terms of a linear model. |
| `anova()` | `glm_anova` | Analysis of deviance, for one `glm` fit or for several fits of the same data (`anova(fit1, fit2, ...)`). |
| `ansari.test()` | `ansari_test` | Ansari-Bradley test that two samples differ in scale. |
| `afex::aov_ez()` | `aov_ez` | Repeated-measures, between-subjects and mixed analysis of variance from long data. |
| `aov()` | `aov` | Analysis of variance. |
| `pROC::auc()` | `auc` | The area under a ROC curve, or the partial area between two specificities or sensitivities. |
| `bartlett.test()` | `bartlett_test` | Bartlett's test that the variances of several normal samples are equal. |
| `meta::baujat()` | `baujat` | The coordinates of Baujat's plot (meta's `baujat()`): x = each study's contribution to Q, w^2; y = its influence on the common estimate,^2 / seTE.common without it^2. |
| `binom.test()` | `binom_test` | Exact test of a simple null hypothesis about the probability of success in Bernoulli trials. |
| `DescTools::BinomCI()` | `binom_ci` | Confidence interval for a binomial proportion x/n. |
| `DescTools::BinomDiffCI()` | `binom_diff_ci` | Confidence interval for the difference p1 - p2 of two independent proportions x1/n1 and x2/n2. |
| `DescTools::BinomRatioCI()` | `binom_ratio_ci` | Confidence interval for the ratio p1/p2 of two independent proportions x1/n1 and x2/n2. |
| `BlandAltmanLeh::bland.altman.stats()` | `bland_altman` | Bland-Altman analysis of two methods of measurement: the mean difference, the limits of agreement and their confidence intervals. |
| `TOSTER::boot_t_TOST()` | `boot_ttost` | Two one-sided tests of equivalence, or minimal-effect tests, by the bootstrap of the t statistic, for one sample, two samples or paired samples, with bootstrap intervals of the raw effect and of the standardised mean difference. |
| `lawstat::brunner.munzel.test()` | `brunner_munzel_test` | Brunner-Munzel test that two samples have the relative effect P(X < Y) + P(X = Y)/2 = 1/2, without assuming equal variances or shapes. |
| `chisq.test()` | `chisq_test` | Pearson's chi-squared test. |
| `pROC::ci.auc()` | `ci_auc` | Confidence interval of the area under a ROC curve, by DeLong's method or the bootstrap. |
| `pROC::ci.coords()` | `ci_coords` | Bootstrap confidence intervals of the coordinates of a ROC curve at given thresholds, or at the best threshold of each replicate. |
| `pROC::ci.se()` | `ci_se` | Bootstrap confidence intervals of the sensitivity of a ROC curve at given specificities. |
| `pROC::ci.sp()` | `ci_sp` | Bootstrap confidence intervals of the specificity of a ROC curve at given sensitivities. |
| `pROC::ci.thresholds()` | `ci_thresholds` | Bootstrap confidence intervals of the specificity and the sensitivity of a ROC curve at given thresholds. |
| `survival::clogit()` | `clogit` | Conditional logistic regression for matched sets. |
| `DescTools::CochranQTest()` | `cochran_q_test` | Cochran's Q test for binary responses in an unreplicated complete block design. |
| `lmtest::coefci()` | `coefci` | Confidence intervals of the coefficients of an `lm` or `glm` fit with a given covariance matrix. |
| `lmtest::coeftest()` | `coeftest` | Tests of the coefficients of an `lm` or `glm` fit with a given covariance matrix. |
| `pwr::cohen.ES()` | `cohen_es` | Cohen's conventional effect sizes. |
| `effectsize::cohens_d()` | `cohens_d` | Cohen's d: the standardized difference of means of two samples, of paired samples, or of one sample against `mu`, with a confidence interval from the noncentral t distribution. |
| `timeROC::compare()` | `time_roc_compare` | Compares the time-dependent AUCs of two markers measured on the same subjects at each time, by the z statistic of the difference with the standard error from the difference of the iid representations; with `adjusted`, also the p-values adjusted for the several times, P(max_t \|Z_t\| >= \|z_t\|) for Z normal with the correlation of the statistics. |
| `survival::concordance()` | `concordance` | The concordance of a survival time and a score, and of a Cox fit with its linear predictor. |
| `timeROC::confint.ipcwsurvivalROC()` | `time_roc_confint` | Pointwise confidence intervals of the time-dependent AUC and a simultaneous confidence band over the times, from the iid representation: the band's multiplier is the `level` quantile of the maximum over the times of the standardized multiplier-bootstrap process. |
| `metafor::confint.rma.mv()` | `confint_rma_mv` | Profile-likelihood confidence intervals of the variance and correlation components of an `rma_mv` fit: the values where the profiled log-likelihood is qchisq(level, 1) / 2 below its maximum, or the bound of the parameter space. |
| `metafor::confint.rma()` | `confint_rma` | Computes heterogeneity confidence intervals. |
| `confint()` | `confint` | Confidence intervals for the coefficients of a linear model, for an `lm` fit. |
| `confint()` | `free1way_confint` | Confidence intervals for the coefficients of a `free1way` fit by inverting a test, on the shift scale or mapped to PI/AUC or OVL. |
| `confint()` | `glm_confint` | Profile likelihood confidence intervals for the coefficients of a generalized linear model, for a `glm` fit. |
| `cooks.distance()` | `glm_cooks_distance` | Cook's distances, for the rows of non-zero prior weight, for a `glm` fit. |
| `cooks.distance()` | `lm_cooks_distance` | Cook's distances of a linear model, one per row of non-zero weight. |
| `pROC::coords()` | `coords` | Coordinates of a ROC curve: sensitivity, specificity, the counts, predictive values, likelihood ratios and the criteria of the best threshold, at every point of the curve, at the best threshold(s) or at given thresholds. |
| `cor.test()` | `cor_test` | Test for correlation between paired samples. |
| `pROC::cov()` | `cov_roc` | The covariance of the areas under two paired ROC curves. |
| `covratio()` | `glm_covratio` | COVRATIO of a generalized linear model, 1 / ((1 - h) ((d - 1 + t^2) / d)^p) with t the weighted working residual over sigma(i) sqrt(1 - h) (sigma(i) 1 for binomial and poisson). |
| `covratio()` | `lm_covratio` | The ratio of the determinants of the coefficients' covariance matrices without and with each row, one per row of non-zero weight. |
| `TrialSize::Cox.Equality()` | `cox_equality` | Sample size of the test of equality in a Cox proportional-hazards model, H0: b = 0: n = (z_{1−α/2} + z_{1−β})² / (b² p1 (1 − p1) d), unrounded, b the log hazard ratio, p1 the proportion of patients in group 1, d the probability of observing an event. |
| `TrialSize::Cox.Equivalence()` | `cox_equivalence` | Sample size of the test of equivalence in a Cox proportional-hazards model, H0: \|b\| ≥ delta: n = (z_{1−α} + z_{1−β/2})² / ((δ − \|b\|)² p1 (1 − p1) d), unrounded, δ = `delta`. |
| `TrialSize::Cox.NIS()` | `cox_nis` | Sample size of the test of non-inferiority or superiority in a Cox proportional-hazards model, H0: b ≤ delta: n = (z_{1−α} + z_{1−β})² / ((b − δ)² p1 (1 − p1) d), δ = `delta`, unrounded. |
| `survival::cox.zph()` | `cox_zph` | Tests the proportional-hazards assumption using the score test of Grambsch and Therneau (1994). |
| `survival::coxph()` | `coxph` | Cox proportional hazards regression. |
| `cmprsk::crr()` | `crr` | Fine-Gray proportional subdistribution hazards regression. |
| `cmprsk::cuminc()` | `cuminc` | Cumulative incidence functions and Gray's tests for competing risks. |
| `metafor::cumul()` | `cumul_rma_mh` | Cumulative meta-analysis of an rma.mh or rma.peto fit. |
| `nortest::cvm.test()` | `cvm_test` | Cramer-von Mises test for normality. |
| `netmeta::decomp.design()` | `decomp_design` | Q decomposed by design (netmeta's `decomp.design()`): the Q of each design = that of the network fitted to its studies alone, df(arms - 1); within = their sum, between = total - within. |
| `dfbeta()` | `glm_dfbeta` | The approximate change of each coefficient when each row is left out, for a `glm` fit. |
| `dfbeta()` | `lm_dfbeta` | The change of each coefficient when each row is left out. |
| `dfbetas()` | `glm_dfbetas` | dfbeta in units of the standard errors, for a `glm` fit. |
| `dfbetas()` | `lm_dfbetas` | The change of each coefficient when each row is left out, in units of its standard error from the fit without that row. |
| `dffits()` | `glm_dffits` | DFFITS of a generalized linear model, from the weighted working residuals. |
| `dffits()` | `lm_dffits` | The change of each fitted value when its row is left out, in units of its standard error, one per row of non-zero weight. |
| `netmeta::discomb()` | `discomb` | The additive component network meta-analysis (netmeta's `netcomb()` / `discomb()`, Ruecker et al. 2020; the network may be disconnected): treatments are "+"-joined components; the components' effects by weighted least squares on X = B C, Q.additive the weighted residual sum of squares on sum(arms - 1) - rank(X) df, tau2 by the DL generalisation with the additive hat matrix and the correlation of a multi-arm study's contrasts. |
| `drop1()` | `drop1` | The models with one term dropped, for lm and glm. |
| `PMCMRplus::dscfAllPairsTest()` | `dscf_all_pairs_test` | Dwass-Steel-Critchlow-Fligner all-pairs test of pairwise Mann-Whitney statistics. |
| `dunn.test::dunn.test()` | `dunn_test` | Dunn's test of all pairs of mean ranks. |
| `PMCMRplus::dunnettTest()` | `dunnett_test` | Dunnett's many-to-one test of means against the control, with the pooled variance. |
| `epiR::epi.ssequb()` | `epi_ssequb` | Equivalence/equality sample size or power for two proportions. |
| `epiR::epi.ssequc()` | `epi_ssequc` | Equivalence/equality sample size or power for two means. |
| `epiR::epi.ssninfb()` | `epi_ssninfb` | Non-inferiority sample size or power for two proportions. |
| `epiR::epi.ssninfc()` | `epi_ssninfc` | Non-inferiority sample size or power for two means. |
| `epiR::epi.sssimpleestb()` | `epi_sssimpleestb` | Sample size to estimate a proportion by simple random sampling with an imperfect test: n = z² P_a (1 − P_a) / (ε² (se + sp − 1)²), P_a = Py se + (1 − Py)(1 − sp) the apparent prevalence, z = z_{(1+confLevel)/2}, ε the absolute error; with N, n / (1 + n / N); rounded up unless `nfractional`. |
| `epiR::epi.sssimpleestc()` | `epi_sssimpleestc` | Sample size to estimate a mean by simple random sampling: n = z² σ² / ε² without N, and n = z² N σ² / (z² σ² + (N − 1) ε²) with N (not the correction n / (1 + n / N) that the help shows, which is the one of `epi_sssimpleestb`); z = z_{(1+confLevel)/2}, ε the absolute error; rounded up unless `nfractional`. |
| `epiR::epi.sssupb()` | `epi_sssupb` | Superiority sample size or power for two proportions. |
| `epiR::epi.sssupc()` | `epi_sssupc` | Superiority sample size or power for two means. |
| `epiR::epi.tests()` | `diagnostic_tests` | Sensitivity, specificity, predictive values, likelihood ratios, accuracy, the diagnostic odds ratio, the true and apparent prevalence, Youden's index and the number needed to diagnose of a binary test, each with a confidence interval, from its 2 × 2 table. |
| `effectsize::epsilon_squared()` | `epsilon_squared` | Epsilon squared of the terms of an analysis-of-variance table, also of repeated-measures designs. |
| `pwr::ES.h()` | `es_h` | Effect size h of two proportions. |
| `pwr::ES.w1()` | `es_w1` | Effect size w of a goodness-of-fit test, `sqrt(sum((p1 - p0)^2 / p0))`. |
| `pwr::ES.w2()` | `es_w2` | Effect size w of a test of association, for a matrix of cell probabilities: with the row sums r and column sums c, `p0 = r c'` and `sqrt(sum((p - p0)^2 / p0))`. |
| `metafor::escalc()` | `escalc` | Computes study-level effect sizes and sampling variances. |
| `effectsize::eta_squared()` | `eta_squared` | Eta squared of the terms of an analysis-of-variance table, with confidence intervals from the noncentral F distribution. |
| `Exact::exact.test()` | `boschloo_test` | Boschloo's exact unconditional test for a 2 x 2 table whose rows are two independent binomial samples. |
| `extractAIC()` | `extract_aic` | The criterion of a fit for model selection. |
| `factanal()` | `factanal` | Maximum-likelihood factor analysis of a data matrix or, with `options.covmat`, of a covariance matrix. |
| `fisher.test()` | `fisher_test` | Fisher's exact test for count data. |
| `fligner.test()` | `fligner_test` | Fligner-Killeen test of homogeneity of variances. |
| `PMCMRplus::frdAllPairsConoverTest()` | `frd_all_pairs_conover_test` | Conover's all-pairs comparison of rank sums after a Friedman test. |
| `PMCMRplus::frdAllPairsNemenyiTest()` | `frd_all_pairs_nemenyi_test` | Nemenyi's all-pairs comparison of mean ranks after a Friedman test. |
| `PMCMRplus::frdManyOneNemenyiTest()` | `frd_many_one_nemenyi_test` | Nemenyi's many-to-one comparison of mean ranks against the control after a Friedman test. |
| `free1way()` | `free1way` | The semiparametric one-way layout: are the groups' distributions shifted on the latent scale of the link? A fit of F_k(y) = G(theta(y) - delta_k) by empirical likelihood, with Wald, likelihood ratio, Rao score and permutation tests and intervals. |
| `friedman.test()` | `friedman_test` | Friedman rank sum test for an unreplicated complete block design. |
| `PMCMRplus::gamesHowellTest()` | `games_howell_test` | Games-Howell all-pairs test of means with Welch's standard errors and degrees of freedom. |
| `multcomp::glht()` | `glht_dunnett` | Dunnett's many-to-one comparisons of a one-way ANOVA with simultaneous p-values. |
| `glm()` | `glm` | Fit a generalized linear model by iteratively reweighted least squares, from a formula and a data frame. |
| `DescTools::GoodmanKruskalGamma()` | `goodman_kruskal_gamma` | Goodman and Kruskal's gamma of a table of two ordered classifications, with its asymptotic standard error and a Wald confidence interval. |
| `outliers::grubbs.test()` | `grubbs_test` | Grubbs' test for one outlier. |
| `clinfun::gsdesign.binomial()` | `gsdesign_binomial` | Group sequential design for comparing two proportions, as `gsdesign_normal` with the variance of the difference of the proportions. |
| `clinfun::gsdesign.normal()` | `gsdesign_normal` | Group sequential design for comparing two means: the efficacy boundaries of the looks at the information fractions `ifrac`, and the total sample size. |
| `clinfun::gsdesign.survival()` | `gsdesign_survival` | Group sequential design for comparing two survival curves by the log-rank test, as `gsdesign_normal` with Schoenfeld's number of events (1 + r)² θ²/(r log(HR)²). |
| `DescTools::GTest()` | `g_test` | Log-likelihood ratio (G) test of independence in a contingency table, or of goodness of fit of counts to given probabilities. |
| `hatvalues()` | `glm_hatvalues` | Diagonal of the hat matrix of the last weighted least squares step, for the rows of non-zero prior weight, for a `glm` fit. |
| `hatvalues()` | `lm_hatvalues` | The leverages of a linear model, one per row of non-zero weight. |
| `effectsize::hedges_g()` | `hedges_g` | Hedges' g. |
| `irr::icc()` | `icc` | Intraclass correlation coefficient with its F test and confidence interval. |
| `psych::ICC()` | `psych_icc` | The six intraclass correlations of Shrout and Fleiss (1979), with their F tests and confidence intervals. |
| `influence.measures()` | `glm_influence_measures` | The influence diagnostics of a generalized linear model in one table, with R's flags. |
| `influence.measures()` | `lm_influence_measures` | The influence diagnostics of a linear model in one table: dfbetas, DFFITS, COVRATIO, Cook's distances and the leverages, with R's flags of the influential values. |
| `DescTools::JonckheereTerpstraTest()` | `jonckheere_test` | Jonckheere-Terpstra test of equal distributions against ordered alternatives. |
| `irr::kappa2()` | `kappa2` | Cohen's kappa for two raters, unweighted or weighted, with the z test of kappa = 0. |
| `irr::kappam.fleiss()` | `kappam_fleiss` | Fleiss' kappa for several raters, with the z test of kappa = 0 for Fleiss' kappa. |
| `irr::kendall()` | `kendall_w` | Kendall's coefficient of concordance W of the rankings of n subjects by m raters, with its chi-squared test. |
| `kruskal.test()` | `kruskal_test` | Kruskal-Wallis rank sum test. |
| `ks.test()` | `ks_test` | Kolmogorov-Smirnov test. |
| `PMCMRplus::kwAllPairsConoverTest()` | `kw_all_pairs_conover_test` | Conover's all-pairs comparison of mean ranks after a Kruskal-Wallis test. |
| `PMCMRplus::kwAllPairsDunnTest()` | `kw_all_pairs_dunn_test` | Dunn's all-pairs test of mean ranks with adjusted p-values. |
| `PMCMRplus::kwAllPairsNemenyiTest()` | `kw_all_pairs_nemenyi_test` | Nemenyi's all-pairs comparison of mean ranks after a Kruskal-Wallis test. |
| `PMCMRplus::kwManyOneConoverTest()` | `kw_many_one_conover_test` | Conover's many-to-one comparison of mean ranks against the control. |
| `PMCMRplus::kwManyOneDunnTest()` | `kw_many_one_dunn_test` | Dunn's many-to-one test of mean ranks against the control. |
| `coin::lbl_test()` | `lbl_test` | Asymptotic linear-by-linear association test of a table of two ordered classifications. |
| `metafor::leave1out()` | `leave1out_rma_mh` | Leave-one-out analysis of an rma.mh or rma.peto fit. |
| `car::leveneTest()` | `levene_test` | Levene's test for homogeneity of variance across groups. |
| `nortest::lillie.test()` | `lillie_test` | Lilliefors test for normality. |
| `lm.influence()`, `influence()` | `glm_influence` | The basic quantities of the influence diagnostics of a generalized linear model: the leverages, the change of the coefficients when each row is left out, the residual standard error without each row and the weighted working residuals, one entry per row of non-zero prior weight. |
| `lm.influence()`, `influence()` | `lm_influence` | The basic quantities of the influence diagnostics of a linear model: the leverages, the change of the coefficients when each row is left out, the residual standard error without each row and the weighted residuals, one entry per row of non-zero weight. |
| `lm()` | `lm` | Fit a linear model from a formula. |
| `TOSTER::log_TOST()` | `log_tost` | Two one-sided t tests of equivalence, or minimal-effect tests, for the ratio of the means of two samples or of paired samples, on the log scale. |
| `mantelhaen.test()` | `mantelhaen_test` | Cochran-Mantel-Haenszel chi-squared test of conditional independence in a set of contingency tables, one per stratum. |
| `PMCMRplus::manyOneUTest()` | `many_one_u_test` | Steel's many-to-one rank test in its normal approximation: the Mann-Whitney statistic of each group against the control, each pair ranked on its own, standardised with the tie-corrected variance. |
| `mauchly.test()` | `mauchly_test` | Mauchly's test of sphericity of the measurements of each subject, on the contrasts spanned by `m` and orthogonal to `x`. |
| `TrialSize::McNemar.Test()` | `mcnemar_sample_size` | Sample size of McNemar's test by Connor's (1987) approximation: n = [z_{1−α/2} (ψ + 1) + z_{1−β} √((ψ + 1)² − (ψ − 1)² π)]² / ((ψ − 1)² π), unrounded, with ψ = p01/p10 and π = p01 + p10 the discordant proportions. |
| `mcnemar.test()` | `mcnemar_test` | McNemar's chi-squared test for symmetry of rows and columns in a square table of counts. |
| `mcr::mcreg()` | `mcreg` | Method comparison regression of y on x: least squares, Deming, weighted Deming, Passing-Bablok, equivariant Passing-Bablok or Theil-Sen regression with analytical, jackknife or bootstrap intervals. |
| `meta::metabias()` | `metabias` | Tests for funnel plot asymmetry (meta's `metabias()`): "Egger", "Begg", "Thompson" (Thompson-Sharp: the REML meta-regression on seTE, its z with t(k - 2) p), "Harbord" (binary: lm(Z/sqrt(V) ~ sqrt(V)) with Z = O - E and V the hypergeometric variance; for a metabin fit with sm "RR" the score of the log risk ratio, Z = (a n2 - c n1) / F and V = N E / (4 F), as meta) and "Peters" (binary: lm(TE ~ 1/N) with weights 1/(1/(a + c) + 1/(b + d))). |
| `meta::metabin()` | `metabin` | Meta-analysis of binary outcomes (meta's `metabin()`): events e1 / e2 of totals n1 / n2. |
| `meta::metacont()` | `metacont` | Meta-analysis of continuous outcomes (meta's `metacont()`): sm "MD", "SMD" (Hedges' g with the exact J; variance 1/n1 + 1/n2 + (1 - (N - 4) / ((N - 2) J^2)) g^2, log 69) or "ROM". |
| `meta::metacor()` | `metacor` | Meta-analysis of correlations (meta's `metacor()`): sm "ZCOR" (Fisher's z, variance 1/(n - 3), default) or "COR" (variance (1 - r^2)^2 / (n - 1)). |
| `meta::metacum()` | `metacum` | Cumulative meta-analysis (meta's `metacum()`): the pooled estimate of the first 1, 2, ... studies; `pooled` "common" or "random". |
| `meta::metagen()` | `metagen` | Generic inverse-variance meta-analysis (meta's `metagen()`): study estimates TE with standard errors seTE; the common effect, the random effect with tau2 by `method_tau` and a classic or Hartung-Knapp interval, the prediction interval (t on k - 1), Q, tau2's interval, H and I2 with Higgins and Thompson's intervals. |
| `meta::metainc()` | `metainc` | Meta-analysis of incidence rates (meta's `metainc()`): events e1 / e2 in person-times t1 / t2; sm "IRR" or "IRD"; method "MH" or "Inverse". |
| `meta::metainf()` | `metainf` | Leave-one-out meta-analysis (meta's `metainf()`): the pooled estimate without each study in turn; `pooled` "common" or "random". |
| `meta::metamean()` | `metamean` | Meta-analysis of single means (meta's `metamean()`): sm "MRAW" or "MLN". |
| `meta::metaprop()` | `metaprop` | Meta-analysis of single proportions by the inverse variance (meta's `metaprop(method = "Inverse")`): sm "PLOGIT" (default; (x + 0.5)/(n + 1) for 0 or n events), "PFT", "PAS", "PRAW" or "PLN" (log((x + 0.5)/(n + 0.5)) for 0; for n events the variance 1/x - 1/(n + 0.5)). |
| `meta::metaprop()` | `metaprop_glmm` | Meta-analysis of single proportions by a random intercept logistic model (meta's `metaprop()` default, method "GLMM"; log 75-76): glmer(x/n ~ 1 +, binomial, weights n, nAGQ = 7) for the random effect and tau2, glm(x/n ~ 1) for the common effect; Q = [Wald, LRT]: the Wald test of equal study effects in glm(x/n ~ study) and the common glm's deviance; H and I2 from the Wald Q. |
| `meta::metarate()` | `metarate` | Meta-analysis of single incidence rates (meta's `metarate()`): sm "IRLN", "IR", "IRS" or "IRFT"; 0.5 added to zero counts for IR and IRLN. |
| `meta::metareg()` | `metareg` | Meta-regression (meta's `metareg()`): rma(TE, seTE^2, mods, method = the meta-analysis's tau2 method) on the studies with finite values. |
| `model.matrix()` | `model_matrix` | The model matrix of a formula on a data frame, with the attributes of R's `terms()`. |
| `mood.test()` | `mood_test` | Mood's two-sample test of scale. |
| `pROC::multiclass.roc()` | `multiclass_roc` | The multi-class area under the ROC curve of Hand and Till (2001). |
| `naresid()` | `na_resid` | Pads a per-row output of a fit with missing values at the input rows that the fit left out, when the fit was made with `na_action: "exclude"`; otherwise returns the values as they are. |
| `netmeta::netcomb()` | `netcomb` | `discomb` for a fitted network (netmeta's `netcomb()`). |
| `netmeta::netconnection()` | `netconnection` | The connected components of a network (netmeta's `netconnection()`): the number of subnets, the numbers of studies k, treatments n and comparisons, and the distance matrix. |
| `netmeta::netleague()` | `netleague` | The league table (netmeta's `netleague()`): the diagonal the treatments, the lower triangle [i][j] the network estimate of the column treatment against the row treatment (TE[j][i]) with its interval, the upper triangle the direct estimates; "est" by default, the estimate with `digits` decimals and the bounds as netmeta prints them: rounded to `digits` and formatted as R's format() does a vector, one for the lower bounds and one for the upper bounds of the network estimates and of the direct ones: common decimals with trailing zeros dropped, a common width, scientific notation where it is narrower (1e+08). |
| `netmeta::netmeasures()` | `netmeasures` | Network measures (netmeta's `netmeasures()`): the direct evidence proportion of each comparison, v_network / v_direct, for the random-effects model or the common-effect model. netmeta's mean path length and minimal parallelism are not provided. |
| `netmeta::netmeta()` | `netmeta` | Frequentist network meta-analysis (netmeta's `netmeta()`): contrasts TE with standard errors seTE from studies studlab; the common effects by weighted least squares on the network graph, Q on sum(arms - 1) - (n - 1) df, tau2 by the DL generalisation of Jackson, White and Riley (2012), the random effects with seTE^2 + tau2, the direct estimates, the prediction interval (t on df.Q), and Q split into heterogeneity and inconsistency. |
| `netmeta::netposet()` | `netposet` | The partial order of treatments over several outcomes (netmeta's `netposet()`). |
| `netmeta::netrank()` | `netrank` | P-scores (netmeta's `netrank()`, Ruecker and Schwarzer 2015): for each treatment the mean over the others of the probability that it is better, pnorm((TE_j - TE_i) / se_ij) when small values are desirable or pnorm((TE_i - TE_j) / se_ij) when undesirable. |
| `netmeta::netsplit()` | `netsplit` | Direct and indirect evidence for each comparison (netmeta's `netsplit()`, back-calculation): the direct estimate, the indirect one from the network estimate and the direct one, their difference, and the direct evidence proportion v_network / v_direct. |
| `powerSurvEpi::numDEpi.default()`, `powerSurvEpi::numDEpi()` | `num_d_epi` | Schoenfeld/Latouche required event count. |
| `epitools::oddsratio()` | `odds_ratio` | Odds ratio of a 2 x 2 table with its confidence interval and three p-values of independence. |
| `effectsize::omega_squared()` | `omega_squared` | Omega squared of the terms of an analysis-of-variance table, also of repeated-measures designs. |
| `psych::omega()` | `omega` | McDonald's omega from a Schmid-Leiman transformation of an oblique minres factor solution. |
| `oneway.test()` | `oneway_test` | Test that several normal samples have equal means, without or with the assumption of equal variances. |
| `p.adjust()` | `p_adjust` | Adjusts p-values for multiple comparisons. |
| `PMCMRplus::pageTest()` | `page_test` | Page's ordered aligned rank-sum test. |
| `pairwise.prop.test()` | `pairwise_prop_test` | Pairwise two-group tests of equal proportions, with adjusted p-values. |
| `pairwise.t.test()` | `pairwise_t_test` | Pairwise t tests between groups, with adjusted p-values. |
| `pairwise.wilcox.test()` | `pairwise_wilcox_test` | Pairwise Wilcoxon rank sum tests between groups, with adjusted p-values. |
| `netmeta::pairwise()` | `pairwise` | Contrasts from arm-level data (netmeta's `pairwise()`): every pair of arms of each study, the studies in the order of their sorted labels. |
| `psych::partial.r()` | `partial_r` | Partial correlation of columns `i` and `j` of `x` given all its other columns. |
| `nortest::pearson.test()` | `pearson_test` | Pearson chi-square test for normality, with classes of equal probability under the fitted normal distribution. |
| `outliers::pgrubbs()` | `pgrubbs` | Cumulative distribution of the type-10 Grubbs statistic. |
| `clinfun::ph2simon()` | `ph2simon` | Enumerates Simon's two-stage Phase II designs. |
| `clinfun::ph2single()` | `ph2single` | Exact single-stage phase II designs: the first `nsoln` pairs (n, r), by n and then r, whose exact binomial errors are within the limits, P(X > r \| n, pu) ≤ ep1 and P(X ≤ r \| n, pa) ≤ ep2. |
| `timeROC::plotAUCcurve()` | `time_roc_auc_curve` | The values that R's `plotAUCcurve` draws: the AUC over the times with the pointwise confidence interval and the simultaneous band of `time_roc_confint`. |
| `poisson.test()` | `poisson_test` | Exact test of a Poisson rate, or comparison of two Poisson rates. |
| `polycor::polychor()` | `polychor` | Polychoric correlation of two ordinal variables. |
| `polycor::polyserial()` | `polyserial` | Polyserial correlation of a numeric variable and an ordinal one. |
| `power.anova.test()` | `power_anova_test` | Power of the F test of a balanced one-way analysis of variance, or one of the other quantities for a given power. |
| `power.free1way.test()` | `power_free1way_test` | The power of the Wald test of free1way's shifts, or the control group's size or the shift for a given power. |
| `power.prop.test()` | `power_prop_test` | Power of the test of two proportions, or the sample size, a probability or the significance level for a given power. |
| `pROC::power.roc.test()` | `power_roc_test` | Power and sample size of tests of the area under ROC curves. |
| `powerSurvEpi::power.stratify()` | `power_stratify` | Power of the stratified log-rank test with a binary predictor and exponential survival: n =² / μ², μ = log(HR) √(Σ_s g_s P_s (1 − P_s) V_s), V_s = P_s [1 − (e^{−λ1s (T − 1)} − e^{−λ1s T}) / λ1s] + (1 − P_s) [1 − (e^{−λ0s (T − 1)} − e^{−λ0s T}) / λ0s], λ1s = HR λ0s; the power is the formula solved for it, Φ(√(n μ²) − z_{1−α}). |
| `power.t.test()` | `power_t_test` | Power of a one- or two-sample t test, or the sample size, difference, standard deviation or significance level for a given power. |
| `powerSurvEpi::powerCT.default()`, `powerSurvEpi::powerCT()` | `power_ct` | Freedman clinical-trial power. |
| `powerSurvEpi::powerEpi.default()`, `powerSurvEpi::powerEpi()` | `power_epi` | Schoenfeld/Latouche Cox-model power. |
| `powerSurvEpi::powerEpiInt.default0()`, `powerSurvEpi::powerEpiInt.default1()`, `powerSurvEpi::powerEpiInt2()` | `power_epi_int` | Power of the test of the interaction of two binary covariates in a Cox model: Φ(−z_{1−α/2} + √(n [log θ]² ψ / F)), F = G / (p (1 − p) (1 − ρ²)) or Σ 1 / p_ij, with G = [(1 − q)(1 − p0) p0 + q (1 − p1) p1]² / ((1 − q) q (1 − p0) p0 (1 − p1) p1) and ρ = (p1 − p0) √(q (1 − q) / (p (1 − p))) from cell counts. |
| `exact2x2::powerPaired2x2()` | `power_paired2x2` | Exact power of McNemar's test for paired binary outcomes. |
| `cmprsk::predict.crr()` | `predict_crr` | Predict cumulative incidence from a Fine-Gray fit. |
| `metafor::predict.rma()` | `predict_rma` | Predicts the mean effect and its prediction interval at moderator values. |
| `metafor::predict.rma()` | `predict_rma_mv` | Predicted values of an `rma_mv` fit with confidence and prediction intervals. |
| `predict.survreg()` | `survreg_predict` | Predictions from a parametric survival regression fit. |
| `predict()` | `glm_predict` | Predictions of a generalized linear model with their standard errors, for a `glm` fit. |
| `predict()` | `predict` | Predictions of a linear model at new values of the predictors, with standard errors and optionally intervals, for an `lm` fit. |
| `metafor::profile.rma.mv()` | `profile_rma_mv` | The profile of the log-likelihood of an `rma_mv` fit over one variance or correlation component. |
| `prop.test()` | `prop_test` | Test of equal or given proportions. |
| `prop.trend.test()` | `prop_trend_test` | Chi-squared test for trend in proportions. |
| `pwr::pwr.2p.test()` | `pwr2p_test` | Power of the test of two proportions with equal sample sizes, or the effect size, sample size or significance level for a given power. |
| `pwr::pwr.2p2n.test()` | `pwr2p2n_test` | Power of the test of two proportions with unequal sample sizes, or the effect size, a sample size or the significance level for a given power. |
| `pwr::pwr.anova.test()` | `pwr_anova_test` | Power of the F test of a balanced one-way analysis of variance, or the number of groups, sample size, effect size or significance level for a given power. |
| `pwr::pwr.chisq.test()` | `pwr_chisq_test` | Power of a chi-squared test, or the effect size, number of observations or significance level for a given power. |
| `pwr::pwr.f2.test()` | `pwr_f2_test` | Power of the F test of a general linear model, or the degrees of freedom, effect size or significance level for a given power. |
| `pwr::pwr.norm.test()` | `pwr_norm_test` | Power of the test of a mean of a normal distribution with known variance, or the effect size, sample size or significance level for a given power. |
| `pwr::pwr.p.test()` | `pwr_p_test` | Power of the test of one proportion, or the effect size, sample size or significance level for a given power. |
| `pwr::pwr.r.test()` | `pwr_r_test` | Power of the test of a correlation, or the sample size, correlation or significance level for a given power. |
| `pwr::pwr.t.test()` | `pwr_t_test` | Power of a t test of means, or the sample size, effect size or significance level for a given power. |
| `pwr::pwr.t2n.test()` | `pwr_t2n_test` | Power of a two-sample t test with unequal sample sizes, or a sample size, the effect size or the significance level for a given power. |
| `outliers::qgrubbs()` | `qgrubbs` | Quantile of the type-10 Grubbs statistic. |
| `quade.test()` | `quade_test` | Quade test for an unreplicated complete block design. |
| `metafor::ranktest()` | `ranktest` | The rank correlation test of funnel plot asymmetry of Begg and Mazumdar. |
| `metafor::regtest()` | `regtest` | Tests for funnel-plot asymmetry using a regression model. |
| `residuals.coxph()` | `coxph_residuals` | The score, dfbeta or dfbetas residuals of a Cox fit. |
| `residuals.survreg()` | `survreg_residuals` | Residuals from a parametric survival regression fit. |
| `residuals()` | `glm_residuals` | Residuals of a generalized linear model, one per row, for a `glm` fit. |
| `rfree1way()` | `rfree1way` | Samples from a semiparametric one-way layout: in each block the control group's outcomes are uniform on (0, 1), or classes with the probabilities `prob`, and group k's are G(Q(U) + delta_k) for a uniform U. |
| `metafor::rma.glmm()` | `rma_glmm` | Meta-analysis by generalized linear mixed models: the binomial-normal and Poisson-normal models for 2x2 tables, event counts and proportions, with fixed or random study effects or conditional on the margins. |
| `metafor::rma.mh()` | `rma_mh` | Equal-effects meta-analysis by the Mantel-Haenszel method, for odds ratios, risk ratios and risk differences from 2x2 tables, and for incidence rate ratios and differences from event counts and person-times. |
| `metafor::rma.mv()` | `rma_mv` | Multilevel and multivariate meta-analysis. |
| `metafor::rma.peto()` | `rma_peto` | Equal-effects meta-analysis of odds ratios by Peto's method. |
| `metafor::rma.uni()` | `rma` | Fits an equal-effects or random-effects meta-analysis, including meta-regression. |
| `survRM2::rmst2()` | `rmst2` | Restricted mean survival time, restricted mean time lost, and their between-arm contrasts. |
| `metafor::robust()` | `robust_rma` | Cluster-robust tests and confidence intervals of the coefficients of an `rma` or `rma_mv` fit. |
| `pROC::roc.test()` | `roc_test` | Tests the difference of the areas under two ROC curves, by DeLong's method or the bootstrap, or the difference of the curves by Venkatraman's permutation test. |
| `pROC::roc()` | `roc` | The ROC curve of a numeric predictor of a binary response. |
| `rstandard()` | `glm_rstandard` | Standardized Pearson or deviance residuals, for the rows of non-zero prior weight, for a `glm` fit. |
| `rstandard()` | `lm_rstandard` | The standardized residuals of a linear model, one per row of non-zero weight. |
| `rstudent()` | `glm_rstudent` | The studentized residuals of a generalized linear model: the Pearson residuals over sigma(i) sqrt(1 - h) (sigma(i) from the fit's weighted working residuals without the row; 1 for binomial and poisson), one per row of non-zero prior weight. |
| `rstudent()` | `lm_rstudent` | The externally studentized residuals of a linear model, one per row of non-zero weight. |
| `DescTools::ScheffeTest()` | `scheffe_post_hoc` | Scheffé's simultaneous intervals and p-values for all pairwise differences or for given contrasts of the group means of a one-way layout. |
| `PMCMRplus::scheffeTest()` | `scheffe_test` | Scheffé's all-pairs test for a one-way layout with normal errors and equal variances. |
| `timeROC::SeSpPPVNPV()` | `se_sp_ppv_npv` | Time-dependent sensitivity, specificity and predictive values of the rule "marker > cutpoint", with the weights of `time_roc`. |
| `nortest::sf.test()` | `sf_test` | Shapiro-Francia test for normality. |
| `shapiro.test()` | `shapiro_test` | Shapiro-Wilk test of normality. |
| `PMCMRplus::shirleyWilliamsTest()` | `shirley_williams_test` | Shirley's nonparametric version of Williams's trend test, with the re-ranking for each dose recommended by Williams (1986). |
| `pROC::smooth()` | `smooth_roc` | A smoothed ROC curve: binormal or by kernel densities. |
| `powerSurvEpi::ssize.stratify()` | `ssize_stratify` | Sample size of the stratified log-rank test with a binary predictor and exponential survival: ⌈(z_{1−α} + z_{power})² / μ²⌉. |
| `powerSurvEpi::ssizeCT.default()`, `powerSurvEpi::ssizeCT()` | `ssize_ct` | Freedman clinical-trial sample size. |
| `powerSurvEpi::ssizeEpi.default()`, `powerSurvEpi::ssizeEpi()` | `ssize_epi` | Schoenfeld/Latouche total sample size. |
| `powerSurvEpi::ssizeEpiInt.default0()`, `powerSurvEpi::ssizeEpiInt.default1()`, `powerSurvEpi::ssizeEpiInt2()` | `ssize_epi_int` | Total number of subjects for the test of the interaction of two binary covariates in a Cox model: ⌈(z_{1−α/2} + z_{power})² F /⌉, F as in `power_epi_int`. |
| `step()` | `step` | Stepwise selection of the terms of a linear or generalized linear model by AIC. |
| `MASS::stepAIC()` | `step_aic` | Stepwise selection by AIC. |
| `DescTools::StuartMaxwellTest()` | `stuart_maxwell_test` | Stuart-Maxwell test of marginal homogeneity of a square table. |
| `summary()` | `aov_summary` | The table of an analysis of variance fitted by `aov`. |
| `summary()` | `free1way_summary` | The coefficient table of a `free1way` fit and, with `test`, one of the four tests of delta = mu. |
| `summary()` | `glm_summary` | Summary of a generalized linear model: the dispersion, the coefficient table and the covariance of the estimates, for a `glm` fit. |
| `survival::survdiff()` | `survdiff` | Test of the difference between survival curves: the G-rho family of Harrington and Fleming, the log-rank test for `rho = 0`. |
| `survival::survfit.coxph()` | `survfit_coxph` | Predicted survival curves of a Cox model for covariate profiles. |
| `survival::survfit()` | `survfit` | Kaplan-Meier or exponential cumulative-hazard estimate with pointwise confidence intervals, medians and restricted means. |
| `survivalROC::survivalROC()` | `survival_roc` | Time-dependent ROC curve at a prediction time by Heagerty, Lumley and Pepe's estimators. |
| `survival::survreg()` | `survreg` | Fit a parametric survival regression model. |
| `survival::survSplit()` | `surv_split` | Split each row of survival data at the given times. |
| `survey::svyglm()` | `svyglm` | A generalised linear model for weighted data with design-based standard errors. |
| `TOSTER::t_TOST()` | `t_tost` | Two one-sided t tests of equivalence, or minimal-effect tests, for one sample, two samples or paired samples, with the standardised mean difference and its interval. |
| `t.test()` | `t_test` | Student's t-test. |
| `PMCMRplus::tamhaneT2Test()` | `tamhane_t2_test` | Tamhane's T2 or T2' all-pairs test of means. |
| `cmprsk::timepoints()` | `timepoints` | Evaluate cumulative-incidence curves at requested times. |
| `timeROC::timeROC()` | `time_roc` | Time-dependent ROC curves and AUC for censored event times, with a single event or competing risks: the cumulative/dynamic definition (cases T < t with the cause, controls T > t, and for competing risks definition (ii) also the subjects with another event before t), inverse probability of censoring weights from the Kaplan-Meier of the censoring, a Cox model or Aalen's additive model with the marker and `other_markers`; ties in the marker count 1/2. |
| `survival::tmerge()` | `tmerge` | Build (tstart, tstop] data with time-dependent covariates and events. |
| `equivalence::tost()` | `tost` | Two one-sided t tests of equivalence of two means. |
| `meta::trimfill()` | `trimfill` | Duval and Tweedie's trim-and-fill (meta's `trimfill()`): the L0 estimator on the common-effect model, iterated; the k0 mirrored studies 2 theta - TE added on the other side, then the meta-analysis of the augmented data. |
| `TOSTER::tsum_TOST()` | `tsum_tost` | `t_tost` from summary statistics: means, standard deviations, sample sizes and, for paired samples, the correlation of the pairs. |
| `TukeyHSD()` | `tukey_hsd` | Tukey's honest significant differences between the group means of a one-way ANOVA. |
| `PMCMRplus::tukeyTest()` | `tukey_test` | Tukey's all-pairs test of means. |
| `TrialSize::TwoSampleMean.Equality()` | `two_sample_mean_equality` | Sample size of the test of equality of two means: n = (z_{1−α/2} + z_{1−β})² σ² (1 + k) / margin², unrounded, with `margin` the true difference μ2 − μ1. |
| `TrialSize::TwoSampleMean.Equivalence()` | `two_sample_mean_equivalence` | Sample size of the test of equivalence of two means, H0: \|margin\| ≥ delta: n = (z_{1−α} + z_{1−β/2})² σ² (1 + k) / (δ − \|ε\|)², unrounded, with ε = `margin` the true difference μ2 − μ1 and δ = `delta` the equivalence limit. |
| `TrialSize::TwoSampleMean.NIS()` | `two_sample_mean_nis` | Sample size of the test of non-inferiority or superiority of two means, H0: margin ≤ delta: n = (z_{1−α} + z_{1−β})² σ² (1 + k) / (ε − δ)², unrounded, with ε = `margin` the true difference μ2 − μ1 and δ = `delta` the non-inferiority or superiority margin. |
| `TrialSize::TwoSampleProportion.Equality()` | `two_sample_proportion_equality` | Sample size of the test of equality of two proportions: n = (z_{1−α/2} + z_{1−β})² (p1 (1 − p1) + k p2 (1 − p2)) / (p1 − p2)², unrounded. |
| `TrialSize::TwoSampleProportion.Equivalence()` | `two_sample_proportion_equivalence` | Sample size of the test of equivalence of two proportions, H0: \|p1 − p2\| ≥ margin: n = (z_{1−α} + z_{1−β/2})² (p1 (1 − p1) + k p2 (1 − p2)) / (\|δ\| − m)², unrounded, with the true difference δ = `delta` and the margin m = `margin`. |
| `TrialSize::TwoSampleProportion.NIS()` | `two_sample_proportion_nis` | Sample size of the test of non-inferiority or superiority of two proportions, H0: p1 − p2 ≤ margin: n = (z_{1−α} + z_{1−β})² (p1 (1 − p1) + k p2 (1 − p2)) / (δ − m)², unrounded, with the true difference δ = `delta` and the margin m = `margin`. |
| `TrialSize::TwoSampleSurvival.Equality()` | `two_sample_survival_equality` | Sample size of the test of equality of two hazard rates under exponential survival with an accrual period: n = (z_{1−α/2} + z_{1−β})² (σ²(λ1)/k + σ²(λ2)) / (λ2 − λ1)², unrounded, with σ²(λ) = λ² [1 + γ e^(−λT) (1 − e^((λ−γ)T0)) / ((1 − e^(−γT0)) (λ − γ))]^(−1), T = ttotal, T0 = taccrual. |
| `TrialSize::TwoSampleSurvival.Equivalence()` | `two_sample_survival_equivalence` | Sample size of the test of equivalence of two hazard rates under exponential survival with an accrual period, H0: \|λ1 − λ2\| ≥ margin: n = (z_{1−α} + z_{1−β/2})² (σ²(λ1)/k + σ²(λ2)) / (m − \|λ1 − λ2\|)², unrounded, m = `margin`, σ² as in `two_sample_survival_equality`. |
| `TrialSize::TwoSampleSurvival.NIS()` | `two_sample_survival_nis` | Sample size of the test of non-inferiority or superiority of two hazard rates under exponential survival with an accrual period, H0: λ2 − λ1 ≤ margin: n = (z_{1−α} + z_{1−β})² (σ²(λ1)/k + σ²(λ2)) / (λ2 − λ1 − m)², unrounded, m = `margin`, σ² as in `two_sample_survival_equality`. |
| `var.test()` | `var_test` | F test that the variances of two normal samples have a given ratio. |
| `pROC::var()` | `var_roc` | The variance of the area under a ROC curve. |
| `metafor::vcalc()` | `vcalc` | The variance-covariance matrix of the sampling errors of dependent estimates from their variances and the structure of the dependence: clusters and subgroups, observations and types of constructs, time points, and contrasts sharing a condition, or from the clusters' correlation matrices. |
| `sandwich::vcovCL()` | `vcov_cl` | Clustered covariance matrix of the coefficients of an `lm` or `glm` fit. |
| `sandwich::vcovHC()` | `vcov_hc` | Heteroskedasticity-consistent covariance matrix of the coefficients of an `lm` or `glm` fit. |
| `TOSTER::wilcox_TOST()` | `wilcox_tost` | Two one-sided Wilcoxon-Mann-Whitney tests of equivalence, or minimal-effect tests, of a location shift or a centre of symmetry, with the Hodges-Lehmann estimate and a rank-based standardised effect size. |
| `wilcox.test()` | `wilcox_test` | Wilcoxon signed rank and rank sum tests. |
| `PMCMRplus::williamsTest()` | `williams_test` | Williams's step-down trend test of increasing dose levels against a zero-dose control, for normal data with a common variance. |
| `WebPower::wp.correlation()` | `wp_correlation` | Power of the test of a correlation by Fisher's z transformation with finite-sample terms, or the sample size, correlation or significance level for a given power. |
| `WebPower::wp.rmanova()` | `wp_rmanova` | Power of the F tests of a repeated-measures analysis of variance, or the sample size or effect size for a given power. |
| `BSDA::z.test()` | `z_test` | z test for the mean of one sample, or the difference of the means of two, with known standard deviations. |
| (not in R) | `binom_diff_equivalence_test` | Test of equivalence of two independent proportions x1/n1 and x2/n2 within a margin. |
| (not in R) | `bland_altman_regression` | Regression-based limits of agreement: the bias and the standard deviation of the differences as linear functions of the magnitude. |
| (not in R) | `bland_altman_repeated` | Limits of agreement from repeated measurements per subject. |
| (not in R) | `genq_interval` | The generalised Q interval for tau2 with study weights a. |
| (not in R) | `heterogeneity_intervals` | H and I2 with Higgins and Thompson's (2002) intervals. |
| (not in R) | `meta_subgroup` | Subgroup analysis. |
| (not in R) | `p_weighted_chisq` | P(sum_j lambda_j chi2_1 <= q) for lambda_j >= 0. |
| (not in R) | `selection_design` | The randomized phase II selection design: k arms of n patients each, k − 1 with response rate p and the best with p + D; the arm with the most responses is selected, ties broken at random. |
| (not in R) | `ssize_paired2x2` | The smallest number of pairs for which the exact McNemar test reaches a given power. |
| (not in R) | `time_roc_auc_diff` | The values behind R's `plotAUCcurveDiff`: the difference of two time-dependent AUCs over the times with the pointwise confidence interval from the difference of the iid representations. |
| (not in R) | `tmerge_counts` | The counts of the match types of each operation of the calls that made a `tmerge` result (R's `attr(x, "tcount")`, kept here apart from the data frame): early, late, gap, within, boundary, leading, trailing, tied, missid. |

## Linear algebra

| R | pyrstats | Description |
| --- | --- | --- |
| `-` | `subtract` | Element-wise difference with R's recycling. |
| `*` | `multiply` | Element-wise product with R's recycling. |
| `%*%` | `mat_mul` | Matrix product. |
| `/` | `divide` | Element-wise quotient with R's recycling. |
| `+` | `add` | Element-wise sum with R's recycling. |
| `backsolve()` | `backsolve` | Solves the triangular system `r y = x` with a vector right-hand side. |
| `cbind()` | `cbind` | Combine vectors and matrices as columns. |
| `chol()` | `chol` | Cholesky decomposition. |
| `chol2inv()` | `chol2inv` | Inverse of a matrix from its Cholesky factor: computes `(t(R) R)^-1`. |
| `crossprod()` | `crossprod` | Matrix cross-product `t(x) %*% y`, or `t(x) %*% x` when `y` is omitted. |
| `det()` | `det` | Determinant of a square matrix. |
| `determinant()` | `determinant` | Determinant as modulus and sign. |
| `diag()` | `diag` | Matrix diagonals, diagonal matrices and identity matrices. |
| `eigen()` | `eigen` | Eigenvalues and eigenvectors of a square matrix. |
| `expm::expm()` | `expm` | Matrix exponential. |
| `forwardsolve()` | `forwardsolve` | Solves the triangular system `l y = x` with a vector right-hand side. |
| `MASS::ginv()` | `ginv` | Moore-Penrose generalized inverse. |
| `kappa()` | `kappa` | Condition number of a matrix, estimated or exact. |
| `kronecker()` | `kronecker` | Kronecker product. |
| `Matrix::lu()` | `lu` | LU decomposition with partial pivoting, `x = P L U`. |
| `matrix()` | `matrix` | Build a matrix from data, recycled to fill it. |
| `norm()` | `norm` | Matrix norm. |
| `outer()` | `outer` | Outer product of two vectors: the matrix of `fun(x[i], y[j])`. |
| `prcomp()` | `prcomp` | Principal components of the columns of `x`. |
| `qr.coef()` | `qr_coef` | Least-squares coefficients for a vector response. |
| `qr.fitted()` | `qr_fitted` | Least-squares fitted values for a vector response: the projection of `y` onto the space spanned by the first `k` pivoted columns. |
| `qr.Q()` | `qr_q` | Recovers the orthogonal matrix `Q` from a QR decomposition. |
| `qr.qty()` | `qr_qty` | Computes `t(Q) %*% y` for a vector `y`. |
| `qr.qy()` | `qr_qy` | Computes `Q %*% y` for a vector `y`. |
| `qr.R()` | `qr_r` | Recovers the upper triangular matrix `r` from a QR decomposition. |
| `qr.resid()` | `qr_resid` | Least-squares residuals for a vector response. |
| `qr.solve()` | `qr_solve` | Solves `a x = b` in the least-squares sense using a QR decomposition. |
| `qr.X()` | `qr_x` | Reconstructs the original matrix from a QR decomposition, with columns back in their original order. |
| `qr()` | `qr` | QR decomposition. |
| `rbind()` | `rbind` | Combine vectors and matrices as rows. |
| `rcond()` | `rcond` | Estimate of the reciprocal condition number of a matrix. |
| `Matrix::Schur()` | `schur` | Real Schur decomposition of a square matrix. |
| `seq()` | `seq` | Regular sequences. |
| `solve()` | `solve` | Inverse of a square matrix. |
| `svd()` | `svd` | Singular value decomposition. |
| `t()` | `t` | Transpose. |
| `tcrossprod()` | `tcrossprod` | Matrix cross-product `x %*% t(y)`, or `x %*% t(x)` when `y` is omitted. |

## Descriptive statistics

| R | pyrstats | Description |
| --- | --- | --- |
| `addmargins()` | `addmargins` | The table with margins added: a level `"Sum"` on each given dimension holding the sums over it, one dimension after another. |
| `aggregate()` | `aggregate` | The function applied to the values of each group, as a data frame. |
| `boxplot.stats()` | `boxplot_stats` | The statistics a box plot draws. |
| `bw.nrd()` | `bw_nrd` | Scott's variation of the normal-reference bandwidth: 1.06 times the smaller of the standard deviation and the interquartile range divided by 1.34, times n^(-1/5). |
| `bw.nrd0()` | `bw_nrd0` | Silverman's rule-of-thumb bandwidth for a Gaussian kernel: 0.9 times the smaller of the standard deviation and the interquartile range divided by 1.34, times n^(-1/5). |
| `DescTools::CoefVar()` | `cv` | Coefficient of variation sd / mean. |
| `complete.cases()` | `complete_cases` | Which rows have no missing value. |
| `cor()` | `cor` | Correlation of two vectors, or correlation matrix of the columns of a matrix. |
| `cov()` | `cov` | Covariance of two vectors, or covariance matrix of the columns of a matrix. |
| `cummax()` | `cummax` | Running maxima. |
| `cummin()` | `cummin` | Running minima. |
| `cumprod()` | `cumprod` | Running products. |
| `cumsum()` | `cumsum` | Running sums. |
| `qcc::cusum()` | `cusum` | A cusum chart: the tabular cumulative sums of the standardized group means or individual values above and below the target. |
| `cut()` | `cut` | Interval numbers of the values, or NaN outside the breaks. |
| `density()` | `density` | Kernel density estimate at equally spaced points. |
| `diff()` | `diff` | Lagged and iterated differences. |
| `ecdf()` | `ecdf` | Empirical distribution function of `x`: a function returning the fraction of values at or below its argument. |
| `qcc::ewma()` | `ewma` | An EWMA chart: the exponentially weighted moving average of the group means or individual values, started at the center. |
| `qcc::ewmaSmooth()` | `ewma_smooth` | EWMA smoothing of y in the order of x. |
| `findInterval()` | `find_interval` | For each value, the number of break points at or below it. |
| `fivenum()` | `fivenum` | Tukey's five-number summary. |
| `ftable()` | `ftable` | A flat table: a contingency table of any dimension written as a matrix, some dimensions in the rows and the others in the columns. |
| `DescTools::Gmean()` | `geometric_mean` | Geometric mean exp(mean(log x)). |
| `hist()` | `hist` | Histogram counts. |
| `IQR()` | `iqr` | Interquartile range, the difference of the 0.75 and 0.25 quantiles. |
| `e1071::kurtosis()` | `kurtosis` | Sample excess kurtosis. |
| `lowess()` | `lowess` | The lowess smoother. |
| `mad()` | `mad` | Median absolute deviation, scaled. |
| `margin.table()`, `marginSums()` | `margin_table` | The sums of a table over the dimensions not given; with no margin, the total as a table of no dimension. |
| `mean()` | `mean` | Arithmetic mean, optionally trimmed. |
| `DescTools::MeanAD()` | `mean_ad` | Mean absolute deviation from the centre. |
| `median()` | `median` | Median of the values. |
| `medpolish()` | `medpolish` | Tukey's median polish of a two-way table: x[i][j] = overall + row[i] + col[j] + residual. |
| `merge()` | `merge` | Join two data frames on key columns. |
| `DescTools::Mode()` | `modes` | The most frequent values and their frequency. |
| `qcc::mqcc()` | `mqcc` | A multivariate control chart of Hotelling's T2. |
| `na.omit()` | `na_omit` | The values that are not missing. |
| `qcc::oc.curves()` | `oc_curves` | Operating characteristic curves of a chart: the probability that a group's statistic stays within the limits after a shift of the process. |
| `qcc::pareto.chart()` | `pareto_chart` | The table of a Pareto chart without the plot: frequencies in decreasing order with the cumulative frequencies and percentages. |
| `tidyr::pivot_longer()` | `pivot_longer` | Reshapes a data frame from wide to long: the selected columns become rows. |
| `tidyr::pivot_wider()` | `pivot_wider` | Reshapes a data frame from long to wide: the values of `names_from` become columns, filled from `values_from`. |
| `car::powerTransform()` | `power_transform` | The maximum likelihood estimate of the parameter of a Box-Cox or Yeo-Johnson transformation of one sample towards normality, with its standard error, Wald interval and likelihood ratio tests of lambda = 0 and 1. |
| `ppoints()` | `ppoints` | The probability points (i - a) / (n + 1 - 2a), i = 1, ..., n, for Q-Q plots. |
| `pretty()` | `pretty` | About n + 1 equally spaced "round" values covering the range of `x`. |
| `qcc::process.capability()` | `process_capability` | Process capability indices of an xbar or xbar.one chart. |
| `prod()` | `prod` | Product of the values. |
| `prop.table()`, `proportions()` | `prop_table` | The table divided by its total, or by the sums over the dimensions not given. |
| `qcc::qcc.groups()` | `qcc_groups` | Groups data by a sample indicator into one row per sample, for `qcc`. |
| `qcc::qcc.overdispersion.test()` | `qcc_overdispersion_test` | The overdispersion test for binomial or Poisson counts. |
| `qcc::qcc()` | `qcc` | A Shewhart control chart without the plot: the charted statistics, the center, the process standard deviation, the control limits and the points out of control. |
| `qqline()` | `qqline` | The line of a Q-Q plot through two quantiles of the data and of the reference distribution. |
| `qqnorm()` | `qqnorm` | The coordinates of a normal quantile-quantile plot: for each value, the normal quantile of its plotting position. |
| `quantile()` | `quantile` | Sample quantiles. |
| `range()` | `range` | `[min, max]` of the values. |
| `rank()` | `rank` | Sample ranks. |
| `scale()` | `scale` | Centre and scale the columns of a matrix. |
| `sd()` | `sd` | Sample standard deviation. |
| `qcc::shewhart.rules()` | `shewhart_rules` | The points out of control of charted statistics: those beyond the limits and those in long runs on one side of the center. |
| `e1071::skewness()` | `skewness` | Sample skewness. |
| `split()` | `split` | The values of `x` divided into groups. |
| `subset()` | `subset` | The rows of a data frame that meet a condition, and optionally some of its columns. |
| `sum()` | `sum` | Sum of the values. |
| `table()` | `table` | Frequency table of the distinct values. |
| `tabulate()` | `tabulate` | Counts of the integers 1..nbins in `bin`. |
| `tapply()` | `tapply` | The function applied to the values of each group. |
| `unique()` | `unique` | Distinct values in order of first appearance. |
| `var()` | `variance` | Sample variance. |
| `weighted.mean()` | `weighted_mean` | Weighted mean `sum(x w) / sum(w)`. |
| `xtabs()` | `xtabs` | Contingency table of the rows of a data frame by the variables of a formula. |
| `car::yjPower()` | `yj_power` | The Yeo-Johnson transformation: for x >= 0 the Box-Cox transformation of x + 1, ((x + 1)^lambda - 1) / lambda (log(x + 1) at lambda = 0); for x < 0 minus that of 1 - x with 2 - lambda, -((1 - x)^(2 - lambda) - 1) / (-log(1 - x) at lambda = 2). |
| (not in R) | `from_rows` | A data frame from an array of row objects, the usual shape of JSON and of parsed CSV. |
| (not in R) | `median_chart` | The median chart of subgroups of equal size 2 to 10, with the JIS factors A4, D3, D4: medians charted around the mean median with limits `+- A4 Rbar`, ranges around Rbar with limits `D3 Rbar`, `D4 Rbar`. |
| (not in R) | `to_rows` | The rows of a data frame as an array of objects, the inverse of `from_rows`. |

## Numerical methods

| R | pyrstats | Description |
| --- | --- | --- |
| `approx()` | `approx` | Linear or constant interpolation. |
| `pracma::barylag()` | `barylag` | Lagrange interpolation in barycentric form through the points (xi, yi). |
| `constrOptim()` | `constr_optim` | Minimises a function subject to linear inequality constraints ui theta - ci >= 0, by an adaptive logarithmic barrier around optim. |
| `numDeriv::grad()` | `grad` | Gradient of a scalar function of a vector. |
| `numDeriv::hessian()` | `hessian` | Hessian matrix of a scalar function of a vector, by Richardson extrapolation. |
| `integrate()` | `integrate` | Integral of a function of one variable over a finite or infinite range. |
| `numDeriv::jacobian()` | `jacobian` | Jacobian of a vector function of a vector: row i holds the derivatives of the i-th value. |
| `nlm()` | `nlm` | Minimises a function by a quasi-Newton method with a line search. |
| `nlminb()` | `nlminb` | Minimises a function subject to bounds on its parameters. |
| `deSolve::ode()` | `ode` | Solve the initial value problem y' = func(t, y, parms), y(times[0]) = y, with one fixed step per interval of `times`. |
| `optim()` | `optim` | General-purpose minimisation of `fn` from the starting point `par`. |
| `optimHess()` | `optim_hess` | Numerically differentiated Hessian of fn at par, from central differences of the gradient. |
| `optimize()` | `optimize` | Minimum of a function of one variable on an interval, by Brent's golden-section and parabolic search. |
| `polyroot()` | `polyroot` | The roots of the polynomial z[0] + z[1] x + ... + z[n] x^n. |
| `spline()` | `spline` | Cubic spline interpolation at given or equally spaced points. |
| `splinefun()` | `splinefun` | The cubic spline through the points, as a function of `x` and the order of derivative. |
| `splinefunH()` | `splinefun_h` | The cubic Hermite spline with values `y` and slopes `m` at the points `x`, as a function of `x` and the order of derivative; linear outside the data. |
| `uniroot()` | `uniroot` | A root of a function of one variable in an interval, by Brent's zeroin. |
| (not in R) | `hermite_interp` | The polynomial of degree 2n - 1 through n points with given values and derivatives, evaluated at `x`. |

## Mixed models

| R | pyrstats | Description |
| --- | --- | --- |
| `ordinal::anova.clmm()` | `clmm_anova` | Likelihood-ratio tests of nested cumulative link models, sorted by the number of parameters. |
| `coxme::anova.coxme()` | `coxme_anova` | Analysis of deviance of coxme fits. |
| `lme4::anova()` | `glmer_anova` | The ANOVA table of the fixed-effects terms of a generalized linear mixed model fitted by `glmer`, or, given an array of fits, the likelihood-ratio comparison of the models. |
| `lmerTest::anova()` | `lmer_anova` | The ANOVA table of a linear mixed model fitted by `lmer`, with Satterthwaite's denominator degrees of freedom (lmerTest's `anova()`), or, given an array of fits, the likelihood-ratio comparison of the models (lme4's `anova()` of several fits). |
| `lme4::bootMer()` | `boot_mer_glmer` | The parametric bootstrap of a generalized linear mixed-model fit. |
| `lme4::bootMer()` | `boot_mer_lmer` | The parametric bootstrap of a linear mixed-model fit. |
| `ordinal::clmm()` | `clmm` | Fit a cumulative link mixed model: a cumulative link model with random effects `(lhs \| group)`, by the Laplace approximation or Gauss-Hermite quadrature. |
| `lme4::confint.merMod()` | `confint_glmer` | Confidence intervals for a generalized linear mixed-model fit. |
| `lme4::confint.merMod()` | `confint_lmer` | Confidence intervals for a linear mixed-model fit. |
| `lmerTest::contest()` | `lmer_contest` | Tests of contrasts L β = rhs of the fixed effects of a linear mixed model fitted by `lmer`, with Satterthwaite's degrees of freedom, or with `ddf: "Kenward-Roger"` Kenward and Roger's. |
| `coxme::coxme()` | `coxme` | Fit a Cox model with Gaussian random effects. |
| `lme4::glmer()` | `glmer` | Fit a generalized linear mixed model by the Laplace approximation, by adaptive Gauss-Hermite quadrature or with the fixed effects from the penalised IRLS. |
| `lme4::lmer()` | `lmer` | Fit a linear mixed model by REML or maximum likelihood. |
| `lmerTest::ls_means()` | `ls_means` | The least-squares means of the factor terms of the fixed part of a linear mixed model fitted by `lmer`, with their t-tests and confidence intervals: lmerTest's `ls_means()`. |
| `coxme::predict.coxme()` | `coxme_predict` | Predictions of a coxme fit: the linear predictors Xβ + Zb of the rows used or their exponentials. |
| `lme4::predict()` | `glmer_predict` | Predictions of a generalized linear mixed model fitted by `glmer`, at the rows of the fit or at new data, with all, some or none of the random-effects terms, on the link or the response scale, optionally with their standard errors. |
| `lme4::predict()` | `lmer_predict` | Predictions of a linear mixed model fitted by `lmer`, at the rows of the fit or at new data, with all, some or none of the random-effects terms, optionally with their standard errors. |
| `lmerTest::ranova()` | `ranova` | The likelihood-ratio tests of the random-effects terms of a linear mixed model fitted by `lmer`: lmerTest's `ranova()`. |
| `lme4::simulate.merMod()` | `simulate_glmer` | Simulations from a generalized linear mixed-model fit. |
| `lme4::simulate.merMod()` | `simulate_lmer` | Simulations from a linear mixed-model fit. |
| `lmerTest::step()` | `lmer_step` | Backward elimination of the random-effects terms and then of the fixed-effects terms of a linear mixed model fitted by `lmer`: lmerTest's `step()`. |
| `ordinal::summary.clmm()` | `clmm_summary` | Summary of a cumulative link mixed model: the thresholds and location coefficients with standard errors, Wald z and p-values, and the variance components. |
| `lme4::summary()` | `glmer_summary` | The summary of a generalized linear mixed model fitted by `glmer`: the coefficient table with p-values, the correlation of the fixed effects, the quantiles of the scaled residuals, the information criteria, the variance components and the numbers of groups. |
| `lmerTest::summary()` | `lmer_summary` | The coefficient table of a linear mixed model fitted by `lmer`, with Satterthwaite's degrees of freedom and the p-values of the t-tests: the `summary()` of a fit by lmerTest. |
| `ordinal::vcov.clmm()` | `clmm_vcov` | Covariance of the estimates. |
| (not in R) | `clmm_predict` | Predict from a cumulative link mixed model: the probabilities at the random effects 0 or at their conditional modes. |
