# Third-party notices

rStats.js contains code ported (translated into TypeScript) from the projects
listed below. Each ported file names its source at the top.

---

## xsf

- Source: https://github.com/scipy/xsf (commit c6a3afe)
- Used in: `src/special/beta.ts`, `src/special/constants.ts`, `src/special/erf.ts`, `src/special/gamma.ts`, `src/special/igam.ts`, `src/special/igamAsympCoeff.ts`, `src/special/igami.ts`, `src/special/incbet.ts`, `src/special/log1pmx.ts`, `src/special/ndtri.ts`, `src/special/polevl.ts`, `src/special/psigamma.ts`
- License: BSD-3-Clause
- `include/xsf/ndtri_exp.h` (used in `src/special/ndtri.ts`): Copyright Albert Steppi,
  distributed under the same license as SciPy (BSD-3-Clause)

```
BSD 3-Clause License

Copyright (c) 2024, SciPy

Redistribution and use in source and binary forms, with or without
modification, are permitted provided that the following conditions are met:

1. Redistributions of source code must retain the above copyright notice, this
   list of conditions and the following disclaimer.

2. Redistributions in binary form must reproduce the above copyright notice,
   this list of conditions and the following disclaimer in the documentation
   and/or other materials provided with the distribution.

3. Neither the name of the copyright holder nor the names of its
   contributors may be used to endorse or promote products derived from
   this software without specific prior written permission.

THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS"
AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE
DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDER OR CONTRIBUTORS BE LIABLE
FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL
DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR
SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER
CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY,
OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
```

---

## Cephes Math Library (as bundled in xsf)

- Source: `include/xsf/cephes/*` in xsf
- Used in: the files above that cite `include/xsf/cephes/*`
- License: BSD-3-Clause, distributed with permission from the author
  (see https://lists.debian.org/debian-legal/2004/12/msg00295.html)

```
Distributed under 3-clause BSD license with permission from the author,
see https://lists.debian.org/debian-legal/2004/12/msg00295.html

Cephes Math Library Release 2.8:  June, 2000
Copyright 1984, 1995, 2000 by Stephen L. Moshier

This software is derived from the Cephes Math Library and is
incorporated herein by permission of the author.

All rights reserved.

Redistribution and use in source and binary forms, with or without
modification, are permitted provided that the following conditions are met:
    * Redistributions of source code must retain the above copyright
      notice, this list of conditions and the following disclaimer.
    * Redistributions in binary form must reproduce the above copyright
      notice, this list of conditions and the following disclaimer in the
      documentation and/or other materials provided with the distribution.
    * Neither the name of the <organization> nor the
      names of its contributors may be used to endorse or promote products
      derived from this software without specific prior written permission.

THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS" AND
ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED
WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE
DISCLAIMED. IN NO EVENT SHALL <COPYRIGHT HOLDER> BE LIABLE FOR ANY
DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES
(INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES;
LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND
ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
(INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS
SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.

```

---

## Boost.Math

- Source: https://github.com/boostorg/math (commit 4a6ce78)
  - `include/boost/math/distributions/non_central_chi_squared.hpp`
  - `include/boost/math/distributions/non_central_t.hpp`
- Used in: `src/internal/poissonMixture.ts`, `src/distributions/nt.ts` (consulted as a reference for the
  algorithms — Poisson-mixture summation starting near the mode, and the integral
  P[T <= t] = E[Φ(tS - δ)] for the non-central t; the TypeScript code was written independently)
- License: Boost Software License 1.0
- Also: the rational approximation of digamma on [1, 2] in `src/special/psigamma.ts`, which xsf's
  `include/xsf/cephes/psi.h` takes from Boost ((C) Copyright John Maddock 2006)
- Ported (Boost.Math commit 0a0fb4e): `include/boost/math/special_functions/detail/bessel_ik.hpp`,
  `detail/bessel_jy.hpp`, `detail/bessel_jy_series.hpp`, `detail/bessel_jy_asym.hpp` and the
  dispatch in `bessel.hpp`, in `src/special/besselIK.ts` and `src/special/besselJY.ts`
  (Copyright (c) 2006 Xiaogang Zhang, (c) 2007 John Maddock, (c) 2024 Matt Borland)
- Ported (Boost.Math commit 775c9e0): `beta_small_b_large_a_series` in
  `include/boost/math/special_functions/beta.hpp` (DiDonato and Morris's asymptotic expansion for
  large a and small b: the coefficients p_n and the upward recursion of J_n), in
  `src/special/incbetLargeA.ts` ((C) Copyright John Maddock 2006)

```
Boost Software License - Version 1.0 - August 17th, 2003

Permission is hereby granted, free of charge, to any person or organization
obtaining a copy of the software and accompanying documentation covered by
this license (the "Software") to use, reproduce, display, distribute,
execute, and transmit the Software, and to prepare derivative works of the
Software, and to permit third-parties to whom the Software is furnished to
do so, all subject to the following:

The copyright notices in the Software and this entire statement, including
the above license grant, this restriction and the following disclaimer,
must be included in all copies of the Software, in whole or in part, and
all derivative works of the Software, unless such copies or derivative
works are solely in the form of machine-executable object code generated by
a source language processor.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE, TITLE AND NON-INFRINGEMENT. IN NO EVENT
SHALL THE COPYRIGHT HOLDERS OR ANYONE DISTRIBUTING THE SOFTWARE BE LIABLE
FOR ANY DAMAGES OR OTHER LIABILITY, WHETHER IN CONTRACT, TORT OR OTHERWISE,
ARISING FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER
DEALINGS IN THE SOFTWARE.
```

Boost.Math: Copyright John Maddock 2008, Matt Borland 2024 (and other contributors).

---

## SciPy (scipy.stats, scipy.integrate)

- Source: https://github.com/scipy/scipy (commit a087e61)
  - `scipy/stats/_stats_py.py` (ttest_1samp / ttest_ind / ttest_rel, chisquare, pearsonr)
  - `scipy/stats/contingency.py` (chi2_contingency, expected_freq)
  - `scipy/stats/_wilcoxon.py`, `scipy/stats/_mannwhitneyu.py`
  - `scipy/stats/_mstats_basic.py` (kendalltau, `_kendall_p_exact`)
- Used in: `src/htest/tTest.ts`, `src/htest/chisqTest.ts`, `src/htest/wilcoxTest.ts`, `src/htest/cor.ts`
- License: BSD-3-Clause
- Ported (SciPy commit 5ccd743): `scipy/integrate/__quadpack.c`, SciPy's C translation of QUADPACK
  (`dqagse`, `dqagie` and their rules), in `src/integrate/quadpack.ts` (Copyright (C) 2024 SciPy
  developers, BSD-3-Clause; QUADPACK itself is in the public domain, see below)

```
Copyright (c) 2001-2002 Enthought, Inc. 2003, SciPy Developers.
All rights reserved.

Redistribution and use in source and binary forms, with or without
modification, are permitted provided that the following conditions
are met:

1. Redistributions of source code must retain the above copyright
   notice, this list of conditions and the following disclaimer.

2. Redistributions in binary form must reproduce the above
   copyright notice, this list of conditions and the following
   disclaimer in the documentation and/or other materials provided
   with the distribution.

3. Neither the name of the copyright holder nor the names of its
   contributors may be used to endorse or promote products derived
   from this software without specific prior written permission.

THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS
"AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT
LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR
A PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT
OWNER OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL,
SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT
LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE,
DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY
THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
(INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
```

---

## statsmodels

- Source: https://github.com/statsmodels/statsmodels (commit 5c65604)
  - `statsmodels/stats/multitest.py` (multipletests, method = "hommel")
- Used in: `src/htest/pAdjust.ts`
- License: BSD-3-Clause

```
Copyright (C) 2006, Jonathan E. Taylor
All rights reserved.

Copyright (c) 2006-2008 Scipy Developers.
All rights reserved.

Copyright (c) 2009-2018 statsmodels Developers.
All rights reserved.


Redistribution and use in source and binary forms, with or without
modification, are permitted provided that the following conditions are met:

  a. Redistributions of source code must retain the above copyright notice,
     this list of conditions and the following disclaimer.
  b. Redistributions in binary form must reproduce the above copyright
     notice, this list of conditions and the following disclaimer in the
     documentation and/or other materials provided with the distribution.
  c. Neither the name of statsmodels nor the names of its contributors
     may be used to endorse or promote products derived from this software
     without specific prior written permission.


THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS"
AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE
ARE DISCLAIMED. IN NO EVENT SHALL STATSMODELS OR CONTRIBUTORS BE LIABLE FOR
ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL
DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR
SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER
CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT
LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY
OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH
DAMAGE.
```

---

## LAPACK

- Source: https://github.com/Reference-LAPACK/lapack (tag v3.12.0; tag v3.12.1 where noted)
  - `BLAS/SRC/dtrsm.f`, `SRC/dlange.f`, `SRC/dpotf2.f`, `SRC/dpstf2.f`, `SRC/dpotri.f` (`dtrti2.f`, `dlauu2.f`),
    `SRC/dgeqp3.f` (`dlaqp2.f`, `dlarfg.f`, `dlarf.f`; v3.12.1: `dlaqp2.f` with `dlarf1f.f`), `SRC/dorm2r.f`
    (v3.12.1, with `dlarf1f.f`), `SRC/dgetf2.f`, `SRC/dgetrs.f`,
    `SRC/dgecon.f`, `SRC/dtrcon.f`, `SRC/dlacn2.f`, `SRC/dgebal.f`, `SRC/dgebak.f`, `SRC/dlanv2.f`,
    `SRC/dlaev2.f` (v3.12.0; the 2 x 2 symmetric eigendecomposition)
- Used in: `src/linalg/basic.ts`, `src/linalg/norm.ts`, `src/linalg/chol.ts`, `src/linalg/qr.ts`, `src/linalg/solve.ts`, `src/linalg/svd.ts`, `src/linalg/balance.ts`, `src/linalg/schur.ts`, `src/random/mvrnorm.ts`
- License: modified BSD

```
Copyright (c) 1992-2023 The University of Tennessee and The University
                        of Tennessee Research Foundation.  All rights
                        reserved.
Copyright (c) 2000-2023 The University of California Berkeley. All
                        rights reserved.
Copyright (c) 2006-2023 The University of Colorado Denver.  All rights
                        reserved.

$COPYRIGHT$

Additional copyrights may follow

$HEADER$

Redistribution and use in source and binary forms, with or without
modification, are permitted provided that the following conditions are
met:

- Redistributions of source code must retain the above copyright
  notice, this list of conditions and the following disclaimer.

- Redistributions in binary form must reproduce the above copyright
  notice, this list of conditions and the following disclaimer listed
  in this license in the documentation and/or other materials
  provided with the distribution.

- Neither the name of the copyright holders nor the names of its
  contributors may be used to endorse or promote products derived from
  this software without specific prior written permission.

The copyright holders provide no reassurances that the source code
provided does not infringe any patent, copyright, or any other
intellectual property rights of third parties.  The copyright holders
disclaim any liability to any recipient for claims brought against
recipient by any third party for infringement of that parties
intellectual property rights.

THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS
"AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT
LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR
A PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT
OWNER OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL,
SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT
LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE,
DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY
THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
(INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
```

---

## L-BFGS-B

- Source: L-BFGS-B version 2.1 by Ciyou Zhu, Richard H. Byrd, Peihuang Lu-Chen and Jorge Nocedal, `routines.f`
  (`setulb`/`mainlb` and their subroutines: the generalized Cauchy point, the subspace minimisation and the
  limited-memory BFGS matrices; the MINPACK-2 line search `dcsrch`/`dcstep` of J. J. Moré and D. J. Thuente; and the
  LINPACK/BLAS routines shipped with it). The port was made from the copy on Netlib
  (https://www.netlib.org/opt/lbfgs_bcm.shar); the authors distribute the same version with its license at
  https://users.iems.northwestern.edu/~nocedal/lbfgsb.html (`Software/Lbfgsb.2.1.tar.gz`, SHA-256
  343b566b5b3bd3d762bfafcebf873a1c3285ef49e66711c6853098ab6ec43c62, checked 2026-12-07).
- Used in: `src/optim/lbfgsb.ts` (the method "L-BFGS-B" of `optim`, and the minimisers built on it)
- License: BSD-3-Clause. The authors' page: "This software is released under the "New BSD License" (aka "Modified BSD
  License" or "3-clause license")"; the `License.txt` of their 2.1 distribution is the 3-clause text below, with the
  copyright holder left blank (here: the authors named above).
- Condition for use stated by the authors: publications describing work that uses this software, and commercial
  products using it, quote at least one of: R. H. Byrd, P. Lu and J. Nocedal, "A Limited Memory Algorithm for Bound
  Constrained Optimization", SIAM Journal on Scientific and Statistical Computing 16 (5) (1995) 1190-1208; C. Zhu,
  R. H. Byrd and J. Nocedal, "Algorithm 778: L-BFGS-B, FORTRAN routines for large scale bound constrained
  optimization", ACM Transactions on Mathematical Software 23 (4) (1997) 550-560; J. L. Morales and J. Nocedal,
  "Remark on Algorithm 778: L-BFGS-B, FORTRAN routines for large scale bound constrained optimization", ACM
  Transactions on Mathematical Software (2011).

```
Copyright (c) <year>, <copyright holder>
All rights reserved.

Redistribution and use in source and binary forms, with or without
modification, are permitted provided that the following conditions are met:
    * Redistributions of source code must retain the above copyright
      notice, this list of conditions and the following disclaimer.
    * Redistributions in binary form must reproduce the above copyright
      notice, this list of conditions and the following disclaimer in the
      documentation and/or other materials provided with the distribution.
    * Neither the name of the <organization> nor the
      names of its contributors may be used to endorse or promote products
      derived from this software without specific prior written permission.

THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS" AND
ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED
WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE
DISCLAIMED. IN NO EVENT SHALL <COPYRIGHT HOLDER> BE LIABLE FOR ANY
DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES
(INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES;
LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND
ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
(INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS
SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
```

(The text as in the authors' `License.txt`, its placeholders unfilled; the copyright holders are the authors named
above.)

---

## ReadStat

- Source: https://github.com/WizardMac/ReadStat (commit 0fc1b47a6728ad9f195f535bf9192e0da20e6895; `LICENSE` blob
  2e12343c1183277ae05c304fae47e9e1f234dd12). Adapted in the author's working repository rDataIO.js and brought into
  rStats.js; the upstream files and blobs, and the parts of each that were adapted, are listed in
  `oracle/io/records/THIRD_PARTY_NOTICES.md`:
  - SAS RLE and RDC decompression: `src/sas/readstat_sas_rle.c`, `src/sas/readstat_sas_rdc.c`
  - SAS7BDAT pages, dictionary and rows: `src/sas/readstat_sas7bdat_read.c`, `src/sas/readstat_sas.c`,
    `src/sas/readstat_sas.h`
  - SPSS SAV row decompression and ZSAV block framing: `src/spss/readstat_sav_compress.c`,
    `src/spss/readstat_zsav_read.c`
  - SPSS SAV dictionary and rows: `src/spss/readstat_sav_read.c`, `src/spss/readstat_sav.c`,
    `src/spss/readstat_sav_parse.rl`, `src/spss/readstat_sav.h`, `src/spss/readstat_spss.h`
  - SPSS portable files: `src/spss/readstat_por_read.c`, `src/spss/readstat_por.c` (the character tables),
    `src/spss/readstat_por_parse.rl`, `src/spss/readstat_por.h`
  - Stata .dta formats 104 to 111, which Stata no longer documents (1.37.0, read directly at the same commit, not
    through rDataIO.js): the widths of the names, formats and labels, the storage-type codes, the missing values
    without the extended ones, the expansion fields and the value-label table of 104 and 105, from
    `src/stata/readstat_dta.c` (blob 0f35aaa7970c0c9f3c98822c691b10ba6a5e077d), `src/stata/readstat_dta.h` (blob
    61e2bf8189734b066aac21fc64e84c3091b4c7c7) and `src/stata/readstat_dta_read.c` (blob
    5fdb34891ff56a53e67f37721e4f535a28d81e58). Formats 113 to 121 follow Stata's own documentation (its online help
    `dta`, `dta_113` to `dta_121`).
- Used in: `src/io/sas-compression.ts`, `src/io/sas7bdat.ts`, `src/io/spss-compression.ts`, `src/io/spss-sav.ts`,
  `src/io/spss-por.ts` (the readers of SAS and SPSS files), `src/io/stata-dta.ts` (the reader of Stata files). The other files of `src/io/` (XPT, XLSX, the IBM floating
  point, the byte reader, the errors and types) were written from the formats' public specifications, without ported
  code.
- License: MIT

```
Copyright (c) 2013-2016 Evan Miller (except where otherwise noted)

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in
all copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN
THE SOFTWARE.
```

---

## jamovi: jmv-i18n (translations)

- Source: https://github.com/jamovi/jmv-i18n (commit 9a387f744a0745447a6b6175dc45361c11643476, 2026-11-28), the
  translations of jamovi's analyses, made on Weblate (https://hosted.weblate.org/projects/jamovi/jmv-i18n/), whose
  project page gives their license as MIT (the repository has no license file of its own).
- Used for: the words of the dictionaries of `format` and `print` in Chinese (Simplified), Korean, Spanish, German,
  French and Portuguese (Brazil): `src/format/zh.ts`, `src/format/ko.ts`, `src/format/es.ts`, `src/format/de.ts`,
  `src/format/fr.ts`, `src/format/pt.ts` (1.40.0). The dictionaries were machine-translated from rStats.js's English and
  compared with jamovi's translations of the same English terms (`zh_Hans.po`, `ko.po`, `es.po`, `de.po`, `fr.po`,
  `pt_BR.po`); where jamovi uses another word for the same concept, jamovi's word was taken. No code of jamovi is used.
  The comparison and its decisions are recorded in `briefs/format-locales/`.

```
MIT License

Copyright (c) the jamovi project and the translators of jmv-i18n

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all
copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
SOFTWARE.
```

---

## Public-domain sources (listed for attribution)

The following algorithms come from public-domain software. No license terms apply;
they are listed so that readers can find the originals.

- LINPACK (Dongarra, Bunch, Moler, Stewart 1979): `dqrdc` (Householder QR, used with the
  column-pivoting rule of R observed from its output) and `dtrco` (condition estimate) —
  `src/linalg/qr.ts`, `src/linalg/kappa.ts`
- EISPACK / JAMA (NIST and The MathWorks): `svd` (Golub–Reinsch), `tred2`, `tql2`, `orthes`, `hqr2` —
  `src/linalg/svd.ts`, `src/linalg/eigen.ts`
- FMM (Forsythe, Malcolm, Moler, "Computer Methods for Mathematical Computations", 1977; netlib
  https://netlib.org/fmm/spline.f): `spline` (cubic spline coefficients with end third derivatives from
  divided differences), the "fmm" method — `src/numerics/interp.ts`
- netlib go (https://netlib.org/go/zeroin.f; Brent, "Algorithms for Minimization without Derivatives",
  1973, chapter 4): `zeroin` (Brent's root finder by bisection, secant and inverse quadratic
  interpolation), the zero finder of `uniroot` — `src/numerics/integrate.ts`
- netlib fmm (https://netlib.org/fmm/fmin.f; Brent, "Algorithms for Minimization without Derivatives",
  1973, chapter 5): `fmin` (Brent's localmin, golden-section search with parabolic interpolation),
  the minimiser of `optimize` — `src/optim/localmin.ts`
- QUADPACK (Piessens, de Doncker-Kapenga, Überhuber, Kahaner 1983): `dqagse` and `dqagie` (adaptive
  Gauss–Kronrod quadrature with extrapolation), behind `integrate` — `src/integrate/quadpack.ts`,
  ported from SciPy's C translation (see SciPy above); and the nodes and weights of its 7-15 Gauss–Kronrod rule,
  used for the integrals of the noncentral distributions — `src/internal/noncentral.ts`

---

## Published methods (implemented from the papers, no code copied)

Listed for attribution; no license terms apply to the methods themselves.

- P. L'Ecuyer, "Good parameters and implementations for combined multiple recursive random number
  generators", Operations Research 47 (1999) 159–164: the MRG32k3a generator and its constants (R's
  `RNGkind("L'Ecuyer-CMRG")`) — `src/random/lecuyer.ts`
- P. L'Ecuyer, R. Simard, E. J. Chen and W. D. Kelton, "An object-oriented random-number package with
  many long streams and substreams", Operations Research 50 (2002) 1073–1075: the jump-ahead matrices for
  streams (2^127 steps) and substreams (2^76 steps) — `src/random/streams.ts`
- E. Brunner and U. Munzel, "The nonparametric Behrens-Fisher problem: asymptotic theory and a small-sample
  approximation", Biometrical Journal 42 (2000) 17–25: the Brunner-Munzel test (lawstat's
  `brunner.munzel.test`) — `src/htest/brunnerMunzelTest.ts`
- P. McCullagh and J. A. Nelder, "Generalized Linear Models", 2nd ed. (Chapman and Hall, 1989): the
  variance functions and deviances of the families (table 2.1), iteratively reweighted least squares
  (section 2.5), the likelihood ratio and score statistics of the intervals and analysis of deviance, with
  R's behaviour taken from oracle/glm-behaviour.md and R's help pages (no R code was read or used) —
  `src/models/glmFamily.ts`, `src/models/glm.ts`, `src/models/glmConfint.ts`, `src/models/glmAnova.ts`

- N. M. Temme, "Incomplete Laplace integrals: uniform asymptotic expansion with application to the
  incomplete beta function", SIAM J. Math. Anal. 18 (1987) 1638–1663, and Temme, "Special Functions: An
  Introduction to the Classical Functions of Mathematical Physics" (Wiley, 1996), §11.3.3: the uniform
  asymptotic expansion of the incomplete beta function for large a and b, with coefficients generated at run
  time — `src/special/incbetTemme.ts`
- A. R. DiDonato and A. H. Morris, "Algorithm 708: Significant digit computation of the incomplete beta
  function ratios", ACM Trans. Math. Software 18 (1992) 360–373, eq. 9 to 9.6 (the formulas only; the
  TOMS 708 code is not used): the asymptotic expansion of the incomplete beta function for large a and
  small b, with the complementary tail from the same expansion summed downwards — `src/special/incbetLargeA.ts`
