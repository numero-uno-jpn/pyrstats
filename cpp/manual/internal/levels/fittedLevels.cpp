// levels.ts:128 (manual override, rStats.js 1.49.2: PROGRESS.md V-4)
// The JS keeps the marked lists in a WeakSet. A C++ array given as a dynamic value is another object, but shares the
// named properties of the array, so the mark is a hidden property (read by emptyIsMissingIn).
js::Array<js::String> fittedLevels(const js::Array<js::String>& levels) {
  js::Array<js::String> out = levels.slice();
  js::array_props(out).ref("@@symbol:rstats.js:fittedLevels") = js::Value(true);
  return out;
}
