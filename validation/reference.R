# The reference values of validate.py, computed with R on the same data files.
#
#   Rscript validation/reference.R        (from the root of the repository; writes validation/reference.json)
#
# Packages: lme4, lmerTest, pbkrtest, emmeans, metafor, survival, PMCMRplus, multcomp, jsonlite

suppressPackageStartupMessages({
  library(lme4); library(lmerTest); library(emmeans); library(metafor); library(survival); library(PMCMRplus)
  library(multcomp)
})
options(contrasts = c("contr.treatment", "contr.poly"))
out <- list()
add <- function(id, call, values) out[[id]] <<- list(call = call, values = I(sprintf("%.17g", as.numeric(values))))
csv <- function(f) read.csv(file.path("examples/data", f), stringsAsFactors = TRUE)

# --- basic tests and models
p <- csv("penguins.csv")
ad <- p$body_mass_g[p$species == "Adelie"]; ch <- p$body_mass_g[p$species == "Chinstrap"]
r <- t.test(ad, ch); add("t_test", "t.test(x, y)", c(r$statistic, r$parameter, r$p.value, r$conf.int))
r <- suppressWarnings(wilcox.test(ad, ch)); add("wilcox_test", "wilcox.test(x, y)", c(r$statistic, r$p.value))
r <- kruskal.test(body_mass_g ~ species, p); add("kruskal_test", "kruskal.test(y ~ g)", c(r$statistic, r$p.value))
m <- lm(body_mass_g ~ species + sex + flipper_length_mm, p)
add("lm", "summary(lm(...))$coefficients", summary(m)$coefficients)
g <- glm(sex ~ body_mass_g + species, binomial, p)
add("glm", "summary(glm(..., binomial))$coefficients", summary(g)$coefficients)

# --- mixed models
d <- csv("longitudinal.csv")
d$treatment <- factor(ifelse(d$treatment == 1, "active", "control"))
m <- lmer(outcome ~ treatment * time + baseline_z + (1 + time | subject_id), d)
s <- summary(m)$coefficients
add("lmer_fixef", "fixef(lmer(...))", fixef(m))
add("lmer_se", "standard errors", s[, "Std. Error"])
add("lmer_reml", "REML criterion", REMLcrit(m))
add("lmer_varcorr", "VarCorr: variances and covariance, sigma", c(as.data.frame(VarCorr(m))$vcov[1:3], sigma(m)))
add("lmer_satterthwaite", "lmerTest: df, t, p (Satterthwaite)", s[, c("df", "t value", "Pr(>|t|)")])
a <- anova(m)
add("lmer_anova", "anova(): F, denominator df, p (type III)", c(a$`F value`, a$DenDF, a$`Pr(>F)`))
d$high <- as.integer(d$outcome > 13)
gm <- glmer(high ~ treatment + time + baseline_z + (1 | subject_id), d, family = binomial,
            control = glmerControl(tolPwrss = 1e-12))  # (validation/RESULTS.md, note 2)
add("glmer_fixef", "fixef(glmer(..., binomial))", fixef(gm))
add("glmer_se", "standard errors", summary(gm)$coefficients[, "Std. Error"])
add("glmer_loglik", "logLik", logLik(gm))

# --- estimated marginal means
e <- emmeans(m, pairwise ~ treatment | time, at = list(time = c(0, 4)))
means <- as.data.frame(e$emmeans); con <- as.data.frame(e$contrasts)
add("emmeans", "emmeans(): mean, SE, df, CI (Kenward-Roger)", as.matrix(means[, c("emmean", "SE", "df", "lower.CL", "upper.CL")]))
add("emmeans_pairs", "contrasts: estimate, SE, df, t, p", as.matrix(con[, c("estimate", "SE", "df", "t.ratio", "p.value")]))
tr <- as.data.frame(emtrends(m, ~ treatment, var = "time"))
add("emtrends", "emtrends(): slope, SE, df", as.matrix(tr[, c("time.trend", "SE", "df")]))
l <- lm(body_mass_g ~ species + sex, p)
con <- as.data.frame(pairs(emmeans(l, ~ species)))
add("emmeans_tukey", "pairs() of an lm: p (Tukey)", con$p.value)

# --- meta-analysis
b <- csv("meta.csv")
for (k in c("REML", "DL", "PM")) {
  # (validation/RESULTS.md, note 3)
  r <- rma(log_odds_ratio_cc, sei = standard_error_cc, data = b, method = k, control = if (k == "PM") list(tol = 1e-12) else list())
  add(paste0("rma_", k), sprintf("rma(method = \"%s\"): estimate, SE, p, CI, tau2, I2, Q", k), c(r$beta, r$se, r$pval, r$ci.lb, r$ci.ub, r$tau2, r$I2, r$QE))
}
r <- rma(log_odds_ratio_cc, sei = standard_error_cc, data = b)
q <- predict(r); add("rma_predict", "predict(): prediction interval", c(q$pi.lb, q$pi.ub))
q <- regtest(r); add("regtest", "regtest(): z, p", c(q$zval, q$pval))
es <- escalc("OR", ai = events_treatment, n1i = n_treatment, ci = events_control, n2i = n_control, data = b)
add("escalc", "escalc(\"OR\"): yi, vi", c(es$yi, es$vi))

# --- survival
s <- csv("survival.csv")
m <- coxph(Surv(follow_up_time, event) ~ treatment + age_years + biomarker_z, s)
add("coxph", "summary(coxph(...)): coef, se, z, p", summary(m)$coefficients[, c(1, 3, 4, 5)])
add("coxph_loglik", "log-likelihoods, score test", c(m$loglik, m$score))
z <- cox.zph(m)$table; add("cox_zph", "cox.zph(): chi-squared, p", z[, c("chisq", "p")])
k <- survfit(Surv(follow_up_time, event) ~ treatment, s)
add("survfit", "survfit(): survival, standard error", c(k$surv, k$surv * k$std.err))  # (std.err: of log(surv))
add("survfit_median", "median and its CI", summary(k)$table[, c("median", "0.95LCL", "0.95UCL")])
q <- survdiff(Surv(follow_up_time, event) ~ treatment, s); add("survdiff", "survdiff(): chi-squared, p", c(q$chisq, q$pvalue))

# --- multiple comparisons
ok <- p[!is.na(p$body_mass_g), ]
low <- function(m) m[!is.na(m)]
q <- TukeyHSD(aov(body_mass_g ~ species, ok))$species
add("tukey", "TukeyHSD(): p", q[, "p adj"])
add("games_howell", "PMCMRplus::gamesHowellTest(): p", low(gamesHowellTest(body_mass_g ~ species, ok)$p.value))
set.seed(1)
q <- summary(glht(aov(body_mass_g ~ species, ok), mcp(species = "Dunnett")), test = adjusted(abseps = 1e-9, maxpts = 1e6))
add("dunnett", "multcomp::glht(mcp(\"Dunnett\")): p", q$test$pvalues)
add("pairwise_t", "pairwise.t.test(): p (Holm)", low(pairwise.t.test(ok$body_mass_g, ok$species)$p.value))

v <- function(n) as.character(packageVersion(n))
versions <- c(R = paste(R.version$major, R.version$minor, sep = "."), sapply(c("lme4", "lmerTest", "pbkrtest", "emmeans", "metafor", "survival", "PMCMRplus", "multcomp"), v))
jsonlite::write_json(list(versions = as.list(versions), results = out), "validation/reference.json", auto_unbox = TRUE, pretty = TRUE)
cat(length(out), "results\n")
