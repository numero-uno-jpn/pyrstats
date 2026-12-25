"""Compares pyrstats with R on the data files of examples/data and writes validation/RESULTS.md.

    python validation/validate.py [--check]        (from the root of the repository)

The values of R are those of validation/reference.json, which `Rscript validation/reference.R` makes. --check writes
nothing. Fails when a difference is larger than the limit given for it here.
"""

import json
import math
import sys
from pathlib import Path

import numpy as np
import pandas as pd

import pyrstats as rs

ROOT = Path(__file__).resolve().parents[1]
REFERENCE = json.loads((ROOT / "validation/reference.json").read_text(encoding="utf-8"))
rows = []


def csv(name):
    return pd.read_csv(ROOT / "examples/data" / name)


def flat(*parts):
    """The numbers of the parts one after another; a matrix by its columns, as R does."""
    return np.concatenate([np.asarray(p, dtype=float).ravel(order="F") for p in parts])


def compare(area, id, function, *parts, limit=1e-8, tiny=0.0, note="", undefined=0):
    """The largest relative difference (absolute for values below `tiny`). `undefined`: how many values may be infinite in
    R and NaN here (said in the note)."""
    ref = REFERENCE["results"][id]
    r, ours = np.array([float(v) if v not in ("NA", "NaN") else math.nan for v in ref["values"]]), flat(*parts)
    assert r.shape == ours.shape, f"{id}: {r.shape} values in R, {ours.shape} here"
    assert (np.isinf(r) & np.isnan(ours)).sum() == undefined, f"{id}: infinite in R, NaN here"
    r = np.where(np.isinf(r) & np.isnan(ours), math.nan, r)
    assert (np.isnan(r) == np.isnan(ours)).all(), f"{id}: missing values differ"
    r, ours = r[~np.isnan(r)], ours[~np.isnan(ours)]
    d = np.abs(ours - r) / np.where(np.abs(r) > tiny, np.abs(r), 1.0)
    rows.append((area, function, ref["call"], len(r), d.max(), limit, note))


def columns(summary, *names):
    return [summary.data[n] for n in names]


# --- basic tests and models
A = "Basic tests and models"
p = csv("penguins.csv")
ad, ch = (p.body_mass_g[p.species == s].dropna() for s in ("Adelie", "Chinstrap"))
r = rs.t_test(ad, ch)
compare(A, "t_test", "t_test", r.statistic, r.parameter, r.p_value, r.conf_int)
r = rs.wilcox_test(ad, ch)
compare(A, "wilcox_test", "wilcox_test", r.statistic, r.p_value)
r = rs.kruskal_test(p.body_mass_g, p.species)
compare(A, "kruskal_test", "kruskal_test", r.statistic, r.p_value)
t = rs.lm("body_mass_g ~ species + sex + flipper_length_mm", p).coef_table
compare(A, "lm", "lm", t.estimate, t.std_error, t.t_value, t.p_value)
t = rs.glm_summary(rs.glm("sex ~ body_mass_g + species", p, family="binomial"))
compare(A, "glm", "glm", t.estimate, t.std_error, t.statistic, t.p_value, limit=1e-6)

# --- mixed models
A = "Mixed models"
d = csv("longitudinal.csv")
d["treatment"] = d.treatment.map({1: "active", 0: "control"})
m = rs.lmer("outcome ~ treatment * time + baseline_z + (1 + time | subject_id)", d)
s = rs.lmer_summary(m)
ITERATED = "both minimize numerically"
compare(A, "lmer_fixef", "lmer", m.fixef, limit=1e-5, note=ITERATED)
compare(A, "lmer_se", "lmer_summary", s.std_error, limit=1e-4, note=ITERATED)
compare(A, "lmer_reml", "lmer", m.rem_lcrit)
v = m.var_corr[0]
compare(A, "lmer_varcorr", "lmer", v.sd**2, v.sd[0] * v.sd[1] * v.corr[0, 1], m.sigma, limit=1e-3, note=ITERATED)
compare(A, "lmer_satterthwaite", "lmer_summary", s.df, s.t_value, s.p_value, limit=1e-3, note=ITERATED)
a = rs.lmer_anova(m)
compare(A, "lmer_anova", "lmer_anova", a.f, a.den_df, a.p_value, limit=1e-3, note=ITERATED)
d["high"] = (d.outcome > 13).astype(int)
g = rs.glmer("high ~ treatment + time + baseline_z + (1 | subject_id)", d, family="binomial")
compare(A, "glmer_fixef", "glmer", g.fixef, limit=1e-3, note=ITERATED)
compare(A, "glmer_se", "glmer_summary", rs.glmer_summary(g).std_error, limit=1e-2, note=ITERATED)
compare(A, "glmer_loglik", "glmer", g.log_lik, note="note 2")

# --- estimated marginal means
A = "Estimated marginal means"
e = rs.emmeans(m, "pairwise ~ treatment | time", at={"time": [0, 4]})
compare(A, "emmeans", "emmeans", *columns(rs.emm_summary(e.emmeans), "emmean", "SE", "df", "lower.CL", "upper.CL"), limit=1e-3, note=ITERATED)
compare(A, "emmeans_pairs", "emmeans", *columns(rs.emm_summary(e.contrasts, infer=[False, True]), "estimate", "SE", "df", "t.ratio", "p.value"), limit=1e-3, note=ITERATED)
compare(A, "emtrends", "emtrends", *columns(rs.emm_summary(rs.emtrends(m, "~ treatment", var="time")), "time.trend", "SE", "df"), limit=1e-3, note=ITERATED)
w = rs.emmeans(rs.lm("body_mass_g ~ species + sex", p), "pairwise ~ species")
compare(A, "emmeans_tukey", "emmeans", *columns(rs.emm_summary(w.contrasts, infer=[False, True]), "p.value"), tiny=1e-9, limit=1e-8)

# --- meta-analysis
A = "Meta-analysis"
b = csv("meta.csv")
yi, vi = b.log_odds_ratio_cc, b.standard_error_cc**2
for k in ("REML", "DL", "PM"):
    r = rs.rma(yi, vi, method=k)
    note, limit = {"DL": ("", 1e-8), "PM": ("note 3", 1e-8), "REML": (ITERATED, 1e-3)}[k]
    compare(A, f"rma_{k}", "rma", r.beta.rows, r.se, r.pval, r.ci_lb, r.ci_ub, r.tau2, r.i2, r.qe, limit=limit, note=note)
r = rs.rma(yi, vi)
q = rs.predict_rma(r)
compare(A, "rma_predict", "predict_rma", q.pi_lb, q.pi_ub, limit=1e-3, note=ITERATED)
q = rs.regtest(r)
compare(A, "regtest", "regtest", q.zval, q.pval, limit=1e-3, note=ITERATED)
es = rs.escalc("OR", ai=b.events_treatment, n1i=b.n_treatment, ci=b.events_control, n2i=b.n_control)
compare(A, "escalc", "escalc", es.yi, es.vi)

# --- survival
A = "Survival"
s = csv("survival.csv")
m = rs.coxph("Surv(follow_up_time, event) ~ treatment + age_years + biomarker_z", s)
compare(A, "coxph", "coxph", m.coefficients, m.std_error, m.z_value, m.p_value, limit=1e-6)
compare(A, "coxph_loglik", "coxph", m.loglik, m.score)
z = rs.cox_zph(m)
compare(A, "cox_zph", "cox_zph", z.chisq, z.p_value, limit=1e-6)
k = rs.survfit("Surv(follow_up_time, event) ~ treatment", s)
compare(A, "survfit", "survfit", k.surv, k.std_err, note="note 1")
compare(A, "survfit_median", "survfit", k.median)
q = rs.survdiff(s.follow_up_time, s.event, s.treatment)
compare(A, "survdiff", "survdiff", q.chisq, q.p_value)

# --- multiple comparisons
A = "Multiple comparisons"
q = rs.tukey_hsd(p.body_mass_g, p.species)
compare(A, "tukey", "tukey_hsd", q.p_adj, tiny=1e-9)


def lower(x):
    x = np.asarray(x, dtype=float).ravel(order="F")
    return x[~np.isnan(x)]


compare(A, "games_howell", "games_howell_test", lower(rs.games_howell_test(p.body_mass_g, p.species).p_value), tiny=1e-9)
compare(A, "dunnett", "dunnett_test", lower(rs.dunnett_test(p.body_mass_g, p.species).p_value), tiny=1e-9, limit=1e-6, note="note 4")
compare(A, "pairwise_t", "pairwise_t_test", lower(rs.pairwise_t_test(p.body_mass_g, p.species).p_value), tiny=1e-30)

# --- the table
versions = REFERENCE["versions"]
lines = [
    "# Comparison with R",
    "",
    "The same data ([examples/data](../examples/data)) analysed with pyrstats and with R. Made by",
    "[validate.py](validate.py) from the values that [reference.R](reference.R) computed with R; do not edit.",
    "",
    "R " + versions["R"] + " with " + ", ".join(f"{k} {v}" for k, v in versions.items() if k != "R") + ".",
    "",
    "The last number is the largest relative difference among the values compared (for p-values that are practically",
    "zero, the absolute one). Models that both programs fit by numerical minimization stop at slightly different points:",
    "their estimates agree to fewer digits than a formula's.",
]
area = None
for a, function, call, n, diff, limit, note in rows:
    if a != area:
        lines += ["", f"## {a}", "", "| pyrstats | R | Values | Largest difference | |", "|---|---|---:|---:|---|"]
        area = a
    lines.append(f"| `{function}` | {call.replace('|', '&#124;')} | {n} | {f'{diff:.0e}' if diff else '0'} | {note} |")
NOTES = """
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
"""
text = "\n".join(lines) + "\n" + NOTES
bad = [f"{function} ({call}): {diff:.1e}, limit {limit:.0e}" for _, function, call, _, diff, limit, _ in rows if not diff <= limit]
if "--check" not in sys.argv:
    (ROOT / "validation/RESULTS.md").write_text(text, encoding="utf-8", newline="\n")
missing = set(REFERENCE["results"]) - {i for i in REFERENCE["results"] if any(REFERENCE["results"][i]["call"] == r[2] for r in rows)}
print(f"{len(rows)} comparisons of {sum(r[3] for r in rows)} values, {len(bad)} beyond their limit", *bad, *(f"not compared: {i}" for i in missing), sep="\n")
sys.exit(1 if bad or missing else 0)
