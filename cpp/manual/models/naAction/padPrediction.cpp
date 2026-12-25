// naAction.ts:219 (manual override, 2026-12-15: PROGRESS.md の V-1)
// As the generated one, but the value narrowed by Array.isArray stays of type T for padOut: the converter read the
// narrowed `T & any[]` as a union of anonymous structs, and the cast of survregPredict's array to it failed (59 calls).
// The only generic function of rStats.js 1.44.7 that narrows a value of its type parameter.
template <class T>
T padPrediction(const js::Value& fit, const js::Value& newdata, T value) {
  if (((!js::is_undefined(newdata) || js::is_null_value(value)) || !js::is_object(value))) {
    return value;  // naAction.ts:220
  }  // naAction.ts:220
  if ((js::Array_isArray(value) || js::is_typed_array(value))) {
    return ::rs::models::naAction::padOut<T>(fit, value);  // naAction.ts:221
  }  // naAction.ts:221
  return js::cast<T>(::rs::models::naAction::padFields<js::Value>(fit, js::cast<js::Value>(value), js::arg_copy(js::Array<js::String>{js::String("fit"), js::String("seFit")})));  // naAction.ts:222
}
