# How pyrstats is made and checked

## Where the code comes from

```
rStats.js (TypeScript)  --converter-->  cpp/generated (C++)  --bindings-->  pyrstats (Python)
```

- [rStats.js](https://github.com/numero-uno-jpn/rStats.js) is a statistics library in TypeScript by the same author. The algorithms
  are written there, from papers, documentation and the published output of R. Its
  [rules](https://github.com/numero-uno-jpn/rStats.js/blob/main/CONTRIBUTING.md) say how it is kept apart from the source code of R and of
  packages under the GPL, and its [notices](../THIRD_PARTY_NOTICES.md) list the permissively licensed code it does use.
- A converter translates it to C++. The converter is not public; what it writes is all here, in [cpp/generated](../cpp/generated),
  and that is what is compiled. `cpp/RSTATS_JS_VERSION` names the version it was made from.
- [cpp/runtime](../cpp/runtime), [cpp/python](../cpp/python) and [cpp/manual](../cpp/manual) are written by hand: JavaScript's
  arithmetic, strings and collections in C++, the conversion of Python's values, and a few functions replaced for speed.
- Much of rStats.js and of this port was written with AI assistants. That is why the checks below matter.

An error in a method is therefore usually repaired in rStats.js and arrives here with the next version.

## What has been checked

| What | Against | Result |
|---|---|---|
| The areas of the examples | R itself, on the same data | [validation/RESULTS.md](../validation/RESULTS.md) |
| All functions, with the calls recorded from the tests of rStats.js 1.52.0, on Windows x64 | the results of rStats.js | 141,872 calls compared, 99.52 % equal (to the last digits). The others: random numbers, inputs of types that Python cannot pass, and calls that depend on an earlier one |
| rStats.js | R 4.6.2, on 848 functions | its [reliability report](https://github.com/numero-uno-jpn/rStats.js/blob/main/docs/reliability.md) |

## What has not been checked

- About 14,600 recorded calls could not be compared, mostly because they pass a JavaScript object that a record cannot hold,
  such as a fit made by another call. Chains of calls (a fit and the functions that go on from it) were tried separately.
- An error that rStats.js and R share would not be seen.
- The validation uses one data set for each area. It does not cover all options.
- There is no experience from many users yet.

If a number looks wrong, please [open an issue](https://github.com/numero-uno-jpn/rStats.py/issues) with the data and the R code.
