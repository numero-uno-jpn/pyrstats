// Struct fields by a key known only at run time (result[key]), through the js_fields reflection of the generated
// structs: field_get<R>(obj, key) reads the field as R, field_set(obj, key, value) writes it.
#pragma once

#include "js_value.hpp"

namespace js {

// The field named `key` of a struct object, as R (undefined when there is no such field; a key that is not a field
// but is in js_extra_keys is undefined too)
template <class R, class X>
R field_get(const X& x, const String& key, std::source_location loc) {
  using T = bare_t<X>;
  if constexpr (std::is_same_v<T, Poison>) throw Unsupported("poison value indexed");
  else if constexpr (is_optional_v<T>) {
    if (!x) throw TypeError("Cannot read properties of undefined (reading '" + key + "') at " + loc_str(loc));
    return field_get<R>(*x, key, loc);
  } else if constexpr (is_variant_v<T>) return std::visit([&](const auto& a) { return field_get<R>(a, key, loc); }, x);
  else if constexpr (is_dict_v<T>) return cast<R>(x.get(key), loc);
  else if constexpr (std::is_same_v<T, Value>) return cast<R>(prop(x, key, loc), loc);
  else if constexpr (is_obj_v<T>) {
    if (!x) throw TypeError("Cannot read properties of null (reading '" + key + "') at " + loc_str(loc));
    if constexpr (is_struct_v<typename T::element_type>) {
      Opt<R> out;
      x->js_fields([&](const char* k, const auto& m) {
        if (!out && key == k) out = cast<R>(m, loc);
      });
      if (out) return *out;
      if constexpr (has_extra<typename T::element_type>::value) {
        if (x->js_extra.has(key)) return cast<R>(x->js_extra.get(key), loc);
      }
      return cast<R>(undefined);
    } else throw Unsupported("field of a non-struct object");
  } else {
    return cast<R>(prop(to_value(x), key, loc), loc);
  }
}

// obj[key] = value on a struct object: the field named key (a key that is not a field is remembered in
// js_extra_keys, so that Object.keys and the `in` operator see it)
template <class X, class V>
void field_set(const X& x, const String& key, const V& value) {
  using T = bare_t<X>;
  if constexpr (std::is_same_v<T, Poison>) throw Unsupported("poison value indexed");
  else if constexpr (is_optional_v<T>) {
    if (!x) throw TypeError("Cannot set properties of undefined (setting '" + key + "')");
    field_set(*x, key, value);
  } else if constexpr (is_variant_v<T>) std::visit([&](const auto& a) { field_set(a, key, value); }, x);
  else if constexpr (is_dict_v<T>) {
    if (hidden_key(key)) dict_props(x).ref(key) = to_value(value);  // (attachState on a data frame: not a column)
    else x.ref(key) = cast<typename T::value_type>(value);
  }
  else if constexpr (std::is_same_v<T, Value>) prop_ref(x, key) = to_value(value);
  else if constexpr (is_array_v<T>) {
    // arr[key] = v with a key that is not an index: a named property of the array
    std::size_t k = index_of_number(to_number(key));
    if (k != npos) ref(x, static_cast<double>(k)) = cast<typename T::value_type>(value);
    else array_props(x).ref(key) = to_value(value);
  } else if constexpr (is_obj_v<T>) {
    if (!x) throw TypeError("Cannot set properties of null (setting '" + key + "')");
    if constexpr (is_struct_v<typename T::element_type>) {
      bool found = false;
      x->js_fields([&](const char* k, auto& m) {
        if (!found && key == k) {
          m = cast<bare_t<decltype(m)>>(value);
          found = true;
        }
      });
      if (!found) {
        if (std::find(x->js_extra_keys.begin(), x->js_extra_keys.end(), key) == x->js_extra_keys.end()) x->js_extra_keys.push_back(key);
        if constexpr (has_extra<typename T::element_type>::value) x->js_extra.ref(key) = to_value(value);
      }
    } else throw Unsupported("field of a non-struct object");
  } else {
    throw Unsupported("property assignment on this type");
  }
}

// { ...x } of a value of a template parameter type (emit.mjs, padFields): a new object with x's own fields, of x's type
template <class X>
X spread_copy(const X& x) {
  if constexpr (is_obj_v<X>) {
    if constexpr (is_struct_v<typename X::element_type>) {
      if (!x) return make<typename X::element_type>();  // ({ ...null } is {})
      auto o = make<typename X::element_type>();
      assign_fields<true>(o, x);
      return o;
    } else return x;
  } else if constexpr (std::is_same_v<X, Value>) {
    if (!x.template is<Dict<Value>>()) return x;
    Dict<Value> d;
    const auto& src = x.template as<Dict<Value>>();
    for (const auto& k : src.keys()) d.ref(k) = src.get(k);
    return Value(d);
  } else return x;
}

}  // namespace js
