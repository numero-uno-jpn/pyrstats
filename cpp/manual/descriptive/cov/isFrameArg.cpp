// cov.ts:90 (manual override, rStats.js 1.49.2: PROGRESS.md V-4)
// The JS reads the values of any object as columns; the C++ looks at each value itself (a string cast to a column
// became an array of its characters, and { method: "spearman" } a data frame).
bool isFrameArg(const js::Value& y) {
  if (!::rs::descriptive::cov::isFrameX__t(y)) return false;
  const js::Array<js::Value> v = js::cast<js::Array<js::Value>>(js::Object_values(y));
  return v.length() > 0 && v.every([](const js::Value& c) { return js::Array_isArray(c) || js::is_typed_array(c); });
}
