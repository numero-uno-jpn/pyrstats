// typed.ts:33 (manual override, rStats.js 1.49.2: PROGRESS.md V-4)
// The rows of a matrix object ({ rows, cols, values }), anything else as it is. The JS reads any argument through the
// type { rows?, cols?, values? }; the C++ looks at the argument's own type first, so that an array is not converted.
template <class T>
T matrixValues(T x) {
  if (!js::is_object(x) || js::is_null_value(x) || js::Array_isArray(x)) return x;
  const js::Value t = js::to_value(x);
  if (js::is_typed_array(t) || js::is_undefined(js::prop(t, "rows")) || js::is_undefined(js::prop(t, "cols"))) return x;
  const js::Value values = js::prop(t, "values");
  if (!js::Array_isArray(values)) return x;
  if (!js::cast<js::Array<js::Value>>(values).every([](const js::Value& r) { return js::Array_isArray(r) || ::rs::internal::typed::isTyped(r); })) return x;
  return js::cast<T>(::rs::internal::typed::plainArrays<js::Value>(values));
}
