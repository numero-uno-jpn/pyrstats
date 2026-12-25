// frameLengths.ts:6 (manual override, rStats.js 1.49.2: PROGRESS.md V-4)
// The JS reads any column through the type { length?: unknown }; the C++ reads the length of the dynamic value.
void checkColumnLengths(const js::Dict<js::Value>& data, const js::Array<js::String>& names, js::Opt<double> length) {
  for (const js::String& name : js::arg_copy(names)) {
    if (!js::has_in(data, name)) continue;
    const js::Value column = js::get(data, name);
    if (!js::is_object(column) || js::is_null_value(column)) continue;
    const js::Value n = js::prop(column, "length");
    if (!js::is_number(n)) continue;
    if (!length) length = js::cast<double>(n);
    if (js::cast<double>(n) != *length) throw js::RangeError(js::concat(js::String("variable lengths differ (found for '"), name, js::String("')")));
  }
}
