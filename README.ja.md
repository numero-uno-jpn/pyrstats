# pyrstats

[English](README.md) | 日本語

**R の統計手法を、R なしで Python から使えます。** 混合モデル (`lmer`、`glmer`)、推定周辺平均 (`emmeans`)、メタ分析 (`rma`)、
生存時間解析 (`coxph`、`survfit`)、多重比較など約 900 の関数があり、式の書き方も数値も R に合わせています。

> **準備中 (版 0.1) です。** まだ PyPI にないので、`pip install pyrstats` は使えません。今は[ビルド](CONTRIBUTING.md#building)が必要です。
> 名前や引数は変わることがあります。

```python
import pandas as pd
import pyrstats as rs

d = pd.read_csv("examples/data/longitudinal.csv")
d["treatment"] = d["treatment"].map({0: "control", 1: "active"})

m = rs.lmer("outcome ~ treatment * time + baseline_z + (1 + time | subject_id)", d)
print(rs.format(rs.lmer_summary(m)))
```

```text
denominator df  Satterthwaite

                       estimate  standard error     df  t value   p-value
(Intercept)                11.2          0.2638  117.7    42.46  < 0.0001
treatmentcontrol          -1.04          0.3726  117.2   -2.791  0.006143
time                      1.213         0.06222    119     19.5  < 0.0001
baseline_z               0.3817          0.1808  116.6    2.111    0.0369
treatmentcontrol:time    -0.451         0.08778    118   -5.137  < 0.0001
n = 539 (none left out)
```

最初と最後の時点で、ほかの変数を調整して群を比べます。

```python
emm = rs.emmeans(m, "pairwise ~ treatment | time", at={"time": [0, 4]})
print(pd.DataFrame(rs.emm_summary(emm.contrasts, infer=[True, True]).data).round(3).to_string(index=False))
```

```text
        contrast  time  estimate    SE      df  lower.CL  upper.CL  t.ratio  p.value
active - control   0.0     1.040 0.373 116.941     0.302     1.777    2.790    0.006
active - control   4.0     2.844 0.413 116.650     2.027     3.661    6.893    0.000
```

## 使用例 (英語)

| | R | pyrstats |
|---|---|---|
| [混合モデル](examples/mixed-models.md) | lme4、lmerTest | `lmer`、`glmer`、`lmer_summary`、`lmer_anova` |
| [推定周辺平均](examples/emmeans.md) | emmeans | `emmeans`、`emtrends`、`emm_summary` |
| [メタ分析](examples/meta-analysis.md) | metafor | `escalc`、`rma`、`predict_rma`、`regtest` |
| [生存時間解析](examples/survival.md) | survival | `survfit`、`survdiff`、`coxph`、`cox_zph` |
| [多重比較](examples/multiple-comparisons.md) | stats、PMCMRplus、multcomp | `tukey_hsd`、`games_howell_test`、`dunnett_test` |

R の関数名から探すには、[R の関数との対応表](docs/r-functions.md)を見てください。

## 数値は正しいか

- [validation/RESULTS.md](validation/RESULTS.md) に、上の分野の 34 項目を同じデータで R と比べた結果があります。スクリプトで再現できます。
- R と答えが違う所は、意図したもののはずです: [R との違い](docs/differences-from-r.md)
- コードの出所と、まだ確かめていないことは、[作り方と確かめ方](docs/how-it-is-made.md)にあります。

## 使う前に

- **データ**: pandas のデータフレーム、列の dict、numpy の配列、リストを渡せます。文字列の列は因子になり、水準はアルファベット順です。
- **欠測**: `None`、`NaN`、pandas の `NA` です。除いた行は結果に書かれます。
- **結果**は項目を持つオブジェクトです。`r.p_value` のように取り出し、`r.to_dict()` で全体を、`print(rs.format(r))` で表を得ます。日本語で
  表示するには `rs.format(r, locale=rs.locale_ja())` とします。
- **警告**は `warnings` に `pyrstats.RStatsWarning` として出ます。
- **名前**は、R や rStats.js の名前を Python の形にしたものです (`t.test` は `t_test`)。`from pyrstats import *` ではなく
  `import pyrstats as rs` を使ってください。`rs.sum` や `rs.format` は Python のものとは別です。
- **スレッド**: 呼び出しは 1 つずつ実行されます。
- `help(rs.lmer)` で引数を見られます。説明には JavaScript の書き方が残っています (`{ varEqual: true }` は `var_equal=True`)。

## 動く環境

Python 3.11 以降と numpy が必要です。Windows (x64、ARM64)、Linux (x86_64、ARM64。glibc 2.28 以降)、Apple シリコンの macOS で
ビルドとテストをしました。Intel の macOS と Alpine Linux (musl) には対応していません。

## ライセンス

[MIT](LICENSE) です。同梱している他者のコードの表示は、[THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md) と [third_party](third_party) に
あります。pyrstats は R プロジェクトの一部ではなく、その承認を受けたものでもありません。
