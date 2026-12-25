// levels.ts:139 (manual override, rStats.js 1.49.2: PROGRESS.md V-4)
// See fittedLevels.
bool emptyIsMissingIn(const js::Value& levels) {
  if (js::is_undefined(levels)) return false;
  if (!js::Array_isArray(levels)) return true;
  const js::Dict<js::Value>* props = js::array_props_if(levels.as<js::Array<js::Value>>());
  return !(props && props->has("@@symbol:rstats.js:fittedLevels"));
}
