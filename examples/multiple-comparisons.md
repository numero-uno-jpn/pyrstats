# Multiple comparisons

The data: body mass of three species of penguins ([data/penguins.csv](data/penguins.csv)). Two rows have no body mass; they are
left out and reported.

```python
import pandas as pd
import pyrstats as rs

p = pd.read_csv("examples/data/penguins.csv")
```

| Question | Function | R |
|---|---|---|
| All pairs, equal variances | `tukey_hsd`, `tukey_test` | `TukeyHSD()` |
| All pairs, unequal variances | `games_howell_test` | `PMCMRplus::gamesHowellTest()` |
| Each group against the first | `dunnett_test` | `multcomp::glht(mcp("Dunnett"))` |
| All pairs, p-values adjusted one by one | `pairwise_t_test` | `pairwise.t.test()` |
| All pairs, by ranks | `kw_all_pairs_dunn_test` | `PMCMRplus::kwAllPairsDunnTest()` |
| All pairs, adjusted for covariates | `emmeans` | [emmeans](emmeans.md) |

## Tukey

```python
t = rs.tukey_hsd(p.body_mass_g, p.species)
print(pd.DataFrame({"diff": t.diff, "lower": t.lwr, "upper": t.upr, "p": t.p_adj}, index=t.names).round(4))
```

```text
                      diff      lower      upper       p
Chinstrap-Adelie    32.426  -126.5002   191.3522  0.8807
Gentoo-Adelie     1375.354  1243.1786  1507.5294  0.0000
Gentoo-Chinstrap  1342.928  1178.4810  1507.3750  0.0000
```

## Games-Howell

```python
print(rs.format(rs.games_howell_test(p.body_mass_g, p.species)))
```

```text
method              Games-Howell test
p-value adjustment  none
statistic
           Adelie  Chinstrap
Chinstrap   0.768        NaN
Gentoo      33.07      29.17
p-value
             Adelie  Chinstrap
Chinstrap    0.8502          -
Gentoo     < 0.0001   < 0.0001
n = 342 (2 rows left out for missing values: x)
```

## Dunnett

The first level is the control: `levels` gives the order.

```python
print(rs.format(rs.dunnett_test(p.body_mass_g, p.species, levels={"g": ["Gentoo", "Adelie", "Chinstrap"]})))
```

```text
method              Dunnett's-test for multiple
                         comparisons with one control
p-value adjustment  single-step
statistic
           Gentoo
Adelie      -24.5
Chinstrap  -19.22
p-value
             Gentoo
Adelie     < 0.0001
Chinstrap  < 0.0001
n = 342 (2 rows left out for missing values: x)
```

## By ranks

This warns, as in R, that the statistic is corrected for ties.

```python
print(rs.format(rs.kw_all_pairs_dunn_test(p.body_mass_g, p.species, p_adjust_method="holm")))
```

```text
method              Dunn's all-pairs test
p-value adjustment  holm
statistic
           Adelie  Chinstrap
Chinstrap  0.3974        NaN
Gentoo      13.83      10.73
p-value
             Adelie  Chinstrap
Chinstrap    0.6911          -
Gentoo     < 0.0001   < 0.0001
n = 342 (2 rows left out for missing values: x)
warnings
  - Ties are present. z-quantiles were corrected for ties.
```
