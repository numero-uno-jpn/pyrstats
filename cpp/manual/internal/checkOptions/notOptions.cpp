// checkOptions.ts:94 (manual override, rStats.js 1.49.2: PROGRESS.md V-4)
// The error for a number, string or boolean in the place of an options object. The converter leaves the call out where
// the parameter's type has none of them (emit.mjs isCallCheck); here it stays for the parameters that can hold one.
// Without the part for callbacks (xs.map(mean)): `next` is the arguments beyond the C++ parameters, which a C++ call
// does not have.
template <class T>
T notOptions(T value, const js::Value& next, const js::String& fnName, const js::Array<js::String>& examples, const js::Opt<js::String>& argument) {
  const js::String kind = js::typeof_(value);
  const int at = kind == "number" ? 0 : kind == "string" ? 1 : kind == "boolean" ? 2 : -1;
  if (at < 0) return value;
  const js::String shown = at == 1 ? js::JSON_stringify(js::to_value(value)).value_or("") : js::to_string(value);
  const js::String callback = at == 0 ? js::concat(js::String(". In a callback write (x) => "), fnName, js::String("(x)")) : js::String("");
  if (argument) throw js::TypeError(js::concat(fnName, js::String(": "), *argument, js::String(" must be an array or an object, not the "), kind, js::String(" "), shown, callback));
  const js::String key = js::get(examples, static_cast<double>(at));
  const js::String example = key == "" ? js::String("") : js::concat(js::String(", such as { "), js::s_includes(key, js::String(":")) ? key : js::concat(key, js::String(": "), shown), js::String(" }"));
  throw js::TypeError(js::concat(fnName, js::String(": the options must be an object"), example, js::String(", not the "), kind, js::String(" "), shown, callback));
}
