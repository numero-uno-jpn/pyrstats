# Examples

Each page shows the code, its real output and the same analysis in R.

- [Mixed models](mixed-models.md): `lmer`, `glmer`, p-values, comparing models
- [Estimated marginal means](emmeans.md): `emmeans`, contrasts, slopes
- [Meta-analysis](meta-analysis.md): `escalc`, `rma`, prediction intervals, funnel plot asymmetry
- [Survival analysis](survival.md): `survfit`, `survdiff`, `coxph`, `cox_zph`
- [Multiple comparisons](multiple-comparisons.md): Tukey, Games-Howell, Dunnett, Dunn

`python examples/run.py` runs all of them and compares the output with what the pages show.

## Data

| File | What | Licence |
|---|---|---|
| `data/longitudinal.csv` | simulated: 120 subjects, up to 5 visits | CC0 1.0 |
| `data/meta.csv` | simulated: 40 trials | CC0 1.0 |
| `data/survival.csv` | simulated: 800 subjects | CC0 1.0 |
| `data/penguins.csv` | body measurements of 344 penguins | CC0 1.0 |

The simulated files were made for the [dataset collection of rStats.js](https://github.com/numero-uno-jpn/rStats.js/tree/main/datasets).
The penguins are from [palmerpenguins](https://github.com/allisonhorst/palmerpenguins): Horst AM, Hill AP, Gorman KB (2020),
[doi:10.5281/zenodo.3960218](https://doi.org/10.5281/zenodo.3960218). Original study: Gorman KB, Williams TD, Fraser WR (2014),
PLoS ONE 9(3): e90081, [doi:10.1371/journal.pone.0090081](https://doi.org/10.1371/journal.pone.0090081).
