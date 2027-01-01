// The dynamic value (unknown / any), struct reflection, js::cast (the bridge between the static C++ types of a
// value as declared and as narrowed by TypeScript), strict equality, element access, typeof, Array.from, spread,
// String methods and the short-circuit operators with values.
#pragma once
#include <cstring>

#include "js_collections.hpp"

namespace js {

// ---------------------------------------------------------------------------------------------------------------
// Value: a JS value of a type unknown at compile time

// A function (or another value without a dynamic form) kept in a Value as it is, type-erased: `attachState(fit, k, m)`
// keeps a struct with function fields (emmeans' model) through a Value, and `stateOf` gets the functions back.
// Two Opaques are the same value when they hold the same object (functions compare by identity in JS too).
struct Opaque {
  js::Rc<void> p;
  const std::type_info* type = nullptr;
  bool operator==(const Opaque& o) const { return p == o.p; }
  bool operator!=(const Opaque& o) const { return p != o.p; }
};
class Value {
 public:
  // (Uint8Array: the bytes of a file given to io/ as `unknown`; other typed arrays become Float64Array)
  using Var = std::variant<Undefined, Null, bool, double, String, Array<Value>, Dict<Value>, Float64Array, Uint8Array, Opaque>;
  Var v;
  Value() : v(Undefined{}) {}
  Value(Undefined) : v(Undefined{}) {}
  Value(Null) : v(Null{}) {}
  Value(bool b) : v(b) {}
  Value(double d) : v(d) {}
  Value(int d) : v(static_cast<double>(d)) {}
  Value(String s) : v(std::move(s)) {}
  Value(const char* s) : v(String(s)) {}
  Value(Array<Value> a) : v(std::move(a)) {}
  Value(Dict<Value> d) : v(std::move(d)) {}
  Value(Float64Array a) : v(std::move(a)) {}
  Value(Uint8Array a) : v(std::move(a)) {}
  Value(Opaque o) : v(std::move(o)) {}
  template <class T>
  bool is() const {
    return std::holds_alternative<T>(v);
  }
  template <class T>
  const T& as() const {
    return std::get<T>(v);
  }
};

// Generated structs carry `static constexpr bool js_struct = true` and js_fields(visitor), which calls
// visitor(name, member) for every field in declaration order.
template <class T, class = void>
struct is_struct : std::false_type {};
template <class T>
struct is_struct<T, std::void_t<decltype(T::js_struct)>> : std::true_type {};
template <class T>
inline constexpr bool is_struct_v = is_struct<bare_t<T>>::value;
// (a struct with hidden (non-enumerable) keys, and one with methods to bind when it is copied into a struct of
// function fields)
template <class S, class = void>
struct has_extra : std::false_type {};
template <class S>
struct has_extra<S, std::void_t<decltype(S::js_extra)>> : std::true_type {};
template <class S, class = void>
struct has_hidden : std::false_type {};
template <class S>
struct has_hidden<S, std::void_t<decltype(S::js_hidden)>> : std::true_type {};
template <class S, class = void>
struct has_methods : std::false_type {};
template <class S>
struct has_methods<S, std::void_t<decltype(std::declval<S&>().js_methods([](const char*, const auto&) {}))>> : std::true_type {};
// (a struct that remembers the object it was structurally copied from: see cast<Obj<S>>)
template <class S, class = void>
struct has_origin : std::false_type {};
template <class S>
struct has_origin<S, std::void_t<decltype(S::js_origin), decltype(S::js_origin_type), decltype(S::js_origin_value)>> : std::true_type {};
// For options_known (below) through a view: by the origin's type, whether every key of an origin object is in a key
// list (`listed(keys, key)`). A cast registers the struct type it makes a view of; another origin is not in the table
using KeyListed = bool (*)(const void* keys, std::string_view key);
using OriginKeysKnown = bool (*)(const Rc<void>& origin, KeyListed listed, const void* keys);
inline std::unordered_map<const std::type_info*, OriginKeysKnown>& origin_keys_table() {
  static std::unordered_map<const std::type_info*, OriginKeysKnown> t;
  return t;
}
template <class S>
bool origin_keys_known(const Rc<void>& origin, KeyListed listed, const void* keys);
template <class S>
void register_origin_keys() {
  static const bool once = (origin_keys_table()[&typeid(S)] = &origin_keys_known<S>, true);
  (void)once;
}
// The methods of a class instance a view was copied from, given to visit(name, std::function): for a cast of the view to
// a third type with methods the view's type lacks (rng's `gen as unknown as KindGenerator`)
struct MethodSink {
  virtual void method(const char* name, const std::type_info& type, const void* fn) = 0;
  virtual ~MethodSink() = default;
};
using OriginMethods = void (*)(const Rc<void>& origin, MethodSink& sink);
inline std::unordered_map<const std::type_info*, OriginMethods>& origin_methods_table() {
  static std::unordered_map<const std::type_info*, OriginMethods> t;
  return t;
}
template <class S>
void register_origin_methods() {
  if constexpr (has_methods<S>::value) {
    static const bool once = (origin_methods_table()[&typeid(S)] = [](const Rc<void>& p, MethodSink& sink) {
      js::static_pointer_cast<S>(p)->js_methods([&](const char* name, const auto& fn) { sink.method(name, typeid(fn), &fn); });
    }, true);
    (void)once;
  }
}
// the function fields of o that are empty, from the origin's methods of the same name and signature
template <class S>
void fill_origin_methods(S& o) {
  if (!o.js_origin_type) return;
  auto it = origin_methods_table().find(o.js_origin_type);
  if (it == origin_methods_table().end()) return;
  struct Sink : MethodSink {
    S& o;
    explicit Sink(S& s) : o(s) {}
    void method(const char* name, const std::type_info& type, const void* fn) override {
      o.js_fields([&](const char* k, auto& m) {
        using M = bare_t<decltype(m)>;
        if constexpr (is_function_v<M>) {
          if (!m && std::strcmp(k, name) == 0 && type == typeid(M)) m = *static_cast<const M*>(fn);
        }
      });
    }
  } sink(o);
  it->second(o.js_origin, sink);
}

template <class T>
Value to_value(const T& x, std::source_location loc = std::source_location::current());
template <class T>
T from_value(const Value& v, std::source_location loc = std::source_location::current());
inline String loc_str(const std::source_location& loc);
inline double to_number(const String& s);
inline String s_trim(const String& s);
template <class R, class X>
R field_get(const X& x, const String& key, std::source_location loc = std::source_location::current());
template <class X, class V>
void field_set(const X& x, const String& key, const V& value);

template <class T>
Value to_value(const T& x, std::source_location loc) {
  using X = bare_t<T>;
  if constexpr (std::is_same_v<X, Value>) return x;
  else if constexpr (std::is_same_v<X, bool>) return Value(x);
  else if constexpr (std::is_same_v<X, double>) return is_null_nan(x) ? Value(Null{}) : Value(x);
  else if constexpr (std::is_arithmetic_v<X>) return Value(static_cast<double>(x));
  else if constexpr (std::is_same_v<X, String> || std::is_same_v<X, Undefined> || std::is_same_v<X, Null> ||
                     std::is_same_v<X, Float64Array> || std::is_same_v<X, Uint8Array>)
    return Value(x);
  else if constexpr (is_typed_array_v<X>) return Value(Float64Array(x));
  else if constexpr (is_optional_v<X>) return x ? to_value(*x, loc) : Value();
  else if constexpr (is_variant_v<X>) return std::visit([&](const auto& a) { return to_value(a, loc); }, x);
  else if constexpr (is_array_v<X>) {
    if constexpr (std::is_same_v<X, Array<Value>>) return Value(x);
    else {
      Array<Value> out;
      out.vec().reserve(x.vec().size());
      // (an empty optional element is null: in JS an array holds null for a missing value, undefined only in a hole)
      for (const auto& e : x.vec()) {
        if constexpr (is_optional_v<typename X::value_type>) out.vec().push_back(e ? to_value(*e, loc) : Value(Null{}));
        else out.vec().push_back(to_value(e, loc));
      }
      // (the named properties are shared, so that a property set through the dynamic value is on the array)
      if (!x.p_->props) x.p_->props = js::make_rc<Dict<Value>>();
      out.p_->props = x.p_->props;
      return Value(out);
    }
  } else if constexpr (is_std_array_v<X>) {
    Array<Value> out;
    for (const auto& e : x) out.vec().push_back(to_value(e, loc));
    return Value(out);
  } else if constexpr (is_tuple_v<X>) {
    Array<Value> out;
    std::apply([&](const auto&... e) { (out.vec().push_back(to_value(e, loc)), ...); }, x);
    return Value(out);
  } else if constexpr (std::is_same_v<X, std::vector<bool>::reference> || std::is_same_v<X, std::vector<bool>::const_reference>) {
    return Value(static_cast<bool>(x));
  } else if constexpr (is_function_v<X>) {
    if (!x) return Value();
    return Value(Opaque{js::make_rc<X>(x), &typeid(X)});
  } else if constexpr (is_map_v<X> || is_set_v<X>) {
    // (as itself: from_value gives it back to the same type; a Map field of a struct cast to another struct type)
    return Value(Opaque{js::make_rc<X>(x), &typeid(X)});
  } else if constexpr (is_dict_v<X>) {
    Dict<Value> d;
    for (const auto& k : x.keys()) d.ref(k) = to_value(x.get(k), loc);
    // (the hidden properties are shared, so that attachState through the dynamic value is on the record)
    if (!x.p_->props) x.p_->props = js::make_rc<Dict<Value>>();
    d.p_->props = x.p_->props;
    return Value(d);
  } else if constexpr (is_obj_v<X>) {
    if (!x) return Value(Null{});
    using S = typename X::element_type;
    if constexpr (is_struct_v<S>) {
      Dict<Value> d;
      if constexpr (has_origin<S>::value) {
        if (x->js_origin_type && x->js_origin_value) {
          Value o = x->js_origin_value(x->js_origin);
          if (o.is<Dict<Value>>()) d = o.as<Dict<Value>>();
        }
      }
      x->js_fields([&](const char* k, const auto& m) {
        if (is_undefined(m)) return;
        if constexpr (has_hidden<S>::value) {
          if (std::find(x->js_hidden.begin(), x->js_hidden.end(), k) != x->js_hidden.end()) return;
        }
        if (k[0] == '@' && is_symbol_key(k)) {
          if (!d.p_->props) d.p_->props = js::make_rc<Dict<Value>>();
          static_cast<Dict<Value>*>(d.p_->props.get())->ref(k) = to_value(m, loc);
          return;
        }
        d.ref(k) = to_value(m, loc);
      });
      for (const auto& k : x->js_extra_keys) {
        if constexpr (has_extra<S>::value) {
          // (a Symbol's key: a hidden property of the record, as attachState puts it (stateOf reads it there))
          if (is_symbol_key(k) && x->js_extra.has(k)) {
            if (!d.p_->props) d.p_->props = js::make_rc<Dict<Value>>();
            static_cast<Dict<Value>*>(d.p_->props.get())->ref(k) = x->js_extra.get(k);
            continue;
          }
        }
        if (d.has(k) || is_symbol_key(k)) continue;
        if constexpr (has_extra<S>::value) {
          d.ref(k) = x->js_extra.has(k) ? x->js_extra.get(k) : Value();
        } else d.ref(k) = Value();
      }
      return Value(d);
    } else {
      throw Unsupported(String("to_value of a non-struct object [") + typeid(X).name() + "] at " + loc_str(loc));
    }
  } else if constexpr (std::is_same_v<X, Caught> || std::is_base_of_v<Error, X>) {
    if (x.obj && x.obj_value) return x.obj_value(x.obj);
    Dict<Value> d;
    d.ref("name") = Value(x.name);
    d.ref("message") = Value(x.message);
    return Value(d);
  } else {
    throw Unsupported(String("to_value of this type [") + typeid(X).name() + "] at " + loc_str(loc));
  }
}

// ---------------------------------------------------------------------------------------------------------------
// cast<To>(x): the same JS value seen through another static type

// "file.cpp:123" of a cast's call site (the generated code carries the TS line in a comment there)
inline String loc_str(const std::source_location& loc) {
  String f = loc.file_name();
  auto k = f.find_last_of("/\\");
  if (k != String::npos) f = f.substr(k + 1);
  return f + ":" + std::to_string(loc.line());
}
template <class To, class From = void>
[[noreturn]] To bad_cast(const char* what, const std::source_location& loc = std::source_location::current()) {
  // (the type names help to find which conversion the converter should have handled)
  throw TypeError(String("ts2cpp cast: ") + what + " [" + typeid(From).name() + " -> " + typeid(To).name() + "] at " + loc_str(loc));
}
inline const char* value_kind(const Value& v) {
  return std::visit([](const auto& a) { return typeid(a).name(); }, v.v);
}
template <class To>
[[noreturn]] To value_error(const char* what, const Value& v, const std::source_location& loc) {
  throw TypeError(String("ts2cpp from_value: ") + what + " [" + value_kind(v) + " -> " + typeid(To).name() + "] at " + loc_str(loc));
}

// (Spread: as `{ ...src }` and Object.assign do, without the properties that are not enumerable. A conversion of a struct
// into another one carries them: it is the same object in JS)
template <bool Spread = false, class D, class S>
void assign_fields(const Obj<D>& dst, const S& src, std::source_location loc = std::source_location::current());

// The object a record used as a key stands for. A record converted to a dynamic value (each time a WeakMap of the data of
// a fit is asked) is a new store that shares the hidden properties of the original, and is the same object in JS: these
// are the identity, made here when there are none yet (wholeData.ts: the bases of poly() / ns() with a subset)
inline const void* dict_key(const Dict<Value>& d) {
  if (!d.p_->props) d.p_->props = js::make_rc<Dict<Value>>();
  return d.p_->props.get();
}
inline bool same_dict_key(const Value& a, const Value& b) {
  return a.is<Dict<Value>>() && b.is<Dict<Value>>() && dict_key(a.as<Dict<Value>>()) == dict_key(b.as<Dict<Value>>());
}
// SameValueZero of dynamic values as Map keys
inline std::size_t hash_value(const Value& v) {
  return std::visit([](const auto& a) -> std::size_t {
    using A = bare_t<decltype(a)>;
    if constexpr (std::is_same_v<A, Dict<Value>>) return std::hash<const void*>()(dict_key(a));
    else return KeyHash()(a);
  }, v.v) ^ v.v.index();
}
inline bool is_nan_value(const Value& v) { return v.is<double>() && js::fp::isnan(v.as<double>()); }

template <class T>
Value Iter<T>::next() const {
  Dict<Value> d;
  if (*i_ < a_.size()) {
    d.ref("value") = to_value(a_.get(static_cast<double>(*i_)));
    d.ref("done") = Value(false);
    ++*i_;
  } else {
    d.ref("value") = Value();
    d.ref("done") = Value(true);
  }
  return Value(d);
}

// The sequence types (an array, a tuple as std::array or std::tuple) convert into one another element by element
template <class T>
inline constexpr bool is_sequence_v = is_array_v<T> || is_std_array_v<T> || is_tuple_v<T>;
template <class T>
inline constexpr bool is_iterable_v = is_sequence_v<T> || is_typed_array_v<T> || is_map_v<T> || is_set_v<T> || is_iter_v<T> || std::is_same_v<bare_t<T>, String>;

template <class F>
inline constexpr bool is_callable_v = is_function_v<F> || callable_params<bare_t<F>>::known;
template <class A, class F, class = void>
struct obj_castable : std::false_type {};
template <class A, class F>
struct obj_castable<A, F, std::enable_if_t<is_obj_v<A> && is_obj_v<F>>>
    : std::bool_constant<is_struct_v<typename A::element_type> && is_struct_v<typename F::element_type>> {};
template <class A, class F, class = void>
struct dict_castable : std::false_type {};
template <class A, class F>
struct dict_castable<A, F, std::enable_if_t<is_obj_v<A> && is_dict_v<F>>> : std::bool_constant<is_struct_v<typename A::element_type>> {};
// A record from a struct object (its fields as entries)
template <class A, class F, class = void>
struct struct_to_dict : std::false_type {};
template <class A, class F>
struct struct_to_dict<A, F, std::enable_if_t<is_dict_v<A> && is_obj_v<F>>> : std::bool_constant<is_struct_v<typename F::element_type>> {};
template <class A, class F>
struct castable;
// A sequence from another: an array by its element type (a number[][] is not a number[]), a tuple by its length
template <class A, class F, class = void>
struct seq_castable : std::bool_constant<is_sequence_v<A> && is_iterable_v<F>> {};
template <class EA, class EF>
struct seq_castable<Array<EA>, Array<EF>> : castable<EA, EF> {};
template <class EA>
struct seq_castable<Array<EA>, Array<Undefined>> : std::true_type {};  // (`[]` typed by its use: empty, or holes)
template <class EA, class S>
struct seq_castable<Array<EA>, TypedArray<S>> : castable<EA, double> {};
template <class EA>
struct seq_castable<Array<EA>, String> : castable<EA, String> {};
template <class A, class F>
struct castable : std::bool_constant<std::is_same_v<A, F> || (std::is_constructible_v<A, const F&> && !(std::is_same_v<A, bool> && is_obj_v<F>)) || seq_castable<A, F>::value ||
                                     std::is_same_v<A, Value> || std::is_same_v<F, Value> || obj_castable<A, F>::value ||
                                     dict_castable<A, F>::value || struct_to_dict<A, F>::value || (is_dict_v<A> && is_dict_v<F>) ||
                                     (is_function_v<A> && is_callable_v<F>)> {};
template <class A, class... T>
struct castable<A, std::variant<T...>>
    : std::bool_constant<std::is_same_v<A, std::variant<T...>> || std::is_constructible_v<A, const std::variant<T...>&> ||
                         std::is_same_v<A, Value> || (castable<A, T>::value || ...)> {};
template <class A, class B>
struct castable<std::optional<A>, std::optional<B>> : std::bool_constant<std::is_same_v<A, B> || castable<A, B>::value> {};
template <class A, class F>
inline constexpr bool castable_v = castable<A, F>::value;

// A std::function of one signature seen as one of another (TS: `() => boolean` where `(x: number) => boolean` is
// expected): the extra arguments are dropped, missing ones are undefined, and the result is cast
template <class T, class = void>
struct fn_sig {
  // a lambda or another object with one call operator
  using args = typename callable_params<T>::tuple;
  static constexpr std::size_t arity = callable_params<T>::arity;
  template <class Tup>
  struct ret_of;
  template <class... A>
  struct ret_of<std::tuple<A...>> {
    using type = std::invoke_result_t<T&, A...>;  // (T& : the converter's lambdas are mutable)
  };
  using ret = typename ret_of<args>::type;
};
template <class R, class... A>
struct fn_sig<std::function<R(A...)>> {
  using ret = R;
  using args = std::tuple<A...>;
  static constexpr std::size_t arity = sizeof...(A);
};

// Whether F gives nothing where the function type To gives a value (`write: (_args, draft) => { draft.refuse(...); }` as
// a function of `string | undefined`). Asked before is_constructible<To, F>: for an optional result that question itself
// does not compile with libc++, which forms a reference to void in the constructor of std::optional.
template <class To, class F>
constexpr bool gives_nothing_for_value() {
  if constexpr (is_function_v<To> && is_callable_v<F>) return std::is_void_v<typename fn_sig<F>::ret> && !std::is_void_v<typename fn_sig<To>::ret>;
  else return false;
}

// The rest parameter of a lambda given for a type that names the arguments (splinefun returns `(xq, ...args: unknown[])`
// as `(x, options?) => number[]`): the arguments from there on, without the ones left out at the end
template <std::size_t I, class Tup>
Array<Value> rest_from(const Tup& t) {
  std::vector<Value> v;
  auto add = [&](const auto& a) {
    using A = bare_t<decltype(a)>;
    if constexpr (is_obj_v<A>) v.push_back(a ? to_value(a) : Value());
    else v.push_back(to_value(a));
  };
  [&]<std::size_t... K>(std::index_sequence<K...>) { (add(std::get<I + K>(t)), ...); }(std::make_index_sequence<std::tuple_size_v<Tup> - I>{});
  while (!v.empty() && v.back().template is<Undefined>()) v.pop_back();
  return Array<Value>(std::move(v));
}
template <class P, std::size_t I, class Tup>
P arg_or_undefined(const Tup& t) {
  if constexpr (I < std::tuple_size_v<Tup>) {
    using A = bare_t<std::tuple_element_t<I, Tup>>;
    if constexpr (std::is_same_v<bare_t<P>, Array<Value>> && is_obj_v<A>) return rest_from<I>(t);
    else return cast<P>(std::get<I>(t));
  }
  else return cast<P>(undefined);
}
// Whether a function of type FS, given for the type S of one array parameter, is one of several arguments: S is then a
// rest parameter `(...v: E[]) => R`. A first parameter that is a number, string or boolean cannot be the array itself.
template <class T>
struct is_scalar_param : std::bool_constant<std::is_same_v<T, double> || std::is_same_v<T, bool> || std::is_same_v<T, String>> {};
template <class T>
struct is_scalar_param<std::optional<T>> : is_scalar_param<T> {};
template <class S, class FS>
constexpr bool spreads_arguments() {
  if constexpr (std::tuple_size_v<typename S::args> == 1 && FS::arity >= 1) {
    using A = bare_t<std::tuple_element_t<0, typename S::args>>;
    using P = bare_t<std::tuple_element_t<0, typename FS::args>>;
    if constexpr (!is_array_v<A>) return false;
    else return is_scalar_param<P>::value || (std::is_same_v<A, Array<Value>> && FS::arity >= 2 && !std::is_same_v<P, Array<Value>>);
  } else return false;
}
template <class To, class F, std::size_t... I>
To function_adapt(const F& f, std::index_sequence<I...>) {
  using S = fn_sig<To>;
  using FS = fn_sig<F>;
  // (a type of any arguments, `(...args: unknown[]) => R`, for a function of several: its arguments are the elements of
  // the array the call gives; recycleDpq calls every d, p and q function so)
  if constexpr (spreads_arguments<S, FS>()) {
    using A = bare_t<std::tuple_element_t<0, typename S::args>>;
    {
      return To([g = f](const A& a) mutable -> typename S::ret {
        if constexpr (is_function_v<F>) {
          if (!g) throw TypeError("undefined is not a function");
        }
        const auto& v = a.vec();
        auto at = [&]<class P>(std::type_identity<P>, std::size_t i) -> P { return i < v.size() ? cast<P>(v[i]) : cast<P>(undefined); };
        if constexpr (std::is_void_v<typename FS::ret>) {
          g(at(std::type_identity<bare_t<std::tuple_element_t<I, typename FS::args>>>{}, I)...);
          if constexpr (!std::is_void_v<typename S::ret>) return cast<typename S::ret>(undefined);
        } else if constexpr (std::is_void_v<typename S::ret>) {
          g(at(std::type_identity<bare_t<std::tuple_element_t<I, typename FS::args>>>{}, I)...);
        } else {
          return cast<typename S::ret>(g(at(std::type_identity<bare_t<std::tuple_element_t<I, typename FS::args>>>{}, I)...));
        }
      });
    }
  }
  return To([g = f](auto&&... a) mutable -> typename S::ret {  // (an init-capture: a plain [f] would be const)
    auto t = std::forward_as_tuple(a...);
    (void)t;
    if constexpr (is_function_v<F>) {
      if (!g) throw TypeError("undefined is not a function");
    }
    if constexpr (std::is_void_v<typename S::ret>) {
      g(arg_or_undefined<std::tuple_element_t<I, typename FS::args>, I>(t)...);
    } else if constexpr (std::is_void_v<typename FS::ret>) {
      g(arg_or_undefined<std::tuple_element_t<I, typename FS::args>, I>(t)...);
      return cast<typename S::ret>(undefined);
    } else {
      return cast<typename S::ret>(g(arg_or_undefined<std::tuple_element_t<I, typename FS::args>, I>(t)...));
    }
  });
}

// A struct made by a structural cast remembers the object it was copied from, so that casting back (a generic
// `f<T extends {...}>(x: T): T` returns its argument) gives that object again, with all of its fields

// The i-th element of a tuple as a value of type E (i is a runtime index; undefined past the end)
template <class E, class... T>
E tuple_element_at(const std::tuple<T...>& t, std::size_t i) {
  // (past the end: a hole, as element_as gives; cast<E>(undefined) threw for a string before any element was read,
  // when Object.entries of a Dict<String> became tuples rather than js::Value)
  E out = hole<E>();
  std::size_t k = 0;
  std::apply([&](const auto&... e) { ((k++ == i ? (out = cast<E>(e), 0) : 0), ...); }, t);
  return out;
}
// Element i of any sequence, as a value of type E (undefined past the end)
template <class E, class F>
E element_as(const F& f, std::size_t i) {
  if constexpr (is_array_v<F>) return i < f.vec().size() ? cast<E>(f.get(static_cast<double>(i))) : cast<E>(undefined);
  else if constexpr (is_std_array_v<F>) return i < f.size() ? cast<E>(f[i]) : cast<E>(undefined);
  else if constexpr (is_tuple_v<F>) return tuple_element_at<E>(f, i);
  else if constexpr (is_typed_array_v<F>) return static_cast<double>(i) < f.length() ? cast<E>(f.get(static_cast<double>(i))) : cast<E>(undefined);
  else {
    auto v = elements_of<Value>(f);
    return i < v.size() ? cast<E>(v[i]) : cast<E>(undefined);
  }
}
template <class To, class F, std::size_t... I>
To tuple_from_elements(const F& f, std::index_sequence<I...>) {
  return To(element_as<std::tuple_element_t<I, To>>(f, I)...);
}

// Whether struct D has a field for every (defined) field of the object f: the alternative of a union of struct
// types that an object literal belongs to
// Whether a dynamic value can become a value of type T (by kind only: a number is not a string, an object is not an
// array; the finer checks happen in from_value)
template <class T, class V, std::size_t... I>
bool variant_any_fits(const V& v, std::index_sequence<I...>);
template <class T>
bool value_fits(const Value& v) {
  using X = bare_t<T>;
  if constexpr (std::is_same_v<X, Value>) return true;
  else if constexpr (std::is_same_v<X, Undefined>) return v.is<Undefined>();
  else if constexpr (std::is_same_v<X, Null>) return v.is<Null>();
  else if constexpr (is_optional_v<X>) return v.is<Undefined>() || v.is<Null>() || value_fits<typename X::value_type>(v);
  else if constexpr (std::is_same_v<X, bool>) return v.is<bool>();
  else if constexpr (std::is_same_v<X, double>) return v.is<double>() || v.is<bool>() || v.is<Null>();
  else if constexpr (std::is_same_v<X, String>) return v.is<String>();
  else if constexpr (is_array_v<X>) {
    using E = typename X::value_type;
    if (v.is<Array<Value>>()) {
      for (const auto& e : v.as<Array<Value>>().vec())
        if (!e.is<Undefined>()) return value_fits<E>(e);
      return true;
    }
    if (v.is<Float64Array>() || v.is<Uint8Array>()) return value_fits<E>(Value(0.0));
    return false;
  } else if constexpr (is_std_array_v<X> || is_tuple_v<X> || is_typed_array_v<X>) return v.is<Array<Value>>() || v.is<Float64Array>() || v.is<Uint8Array>();
  else if constexpr (is_dict_v<X> || is_obj_v<X>) return v.is<Dict<Value>>() || v.is<Null>();
  else if constexpr (is_map_v<X> || is_set_v<X>) return v.is<Opaque>() || v.is<Dict<Value>>() || v.is<Null>();
  else if constexpr (is_function_v<X>) return v.is<Opaque>() || v.is<Dict<Value>>() || v.is<Undefined>();
  else if constexpr (is_variant_v<X>) return variant_any_fits<X>(v, std::make_index_sequence<std::variant_size_v<X>>{});
  else return true;
}
template <class T, class V, std::size_t... I>
bool variant_any_fits(const V& v, std::index_sequence<I...>) {
  return (value_fits<std::variant_alternative_t<I, T>>(v) || ...);
}

// Whether an object must have a field of type DV to be of a struct type. A field whose type is undefined itself says that
// the object has no value there (`c ? centered(x) : { columns, means: undefined }`, glmnet without an intercept): counted
// as a required one it ruled out its own alternative, and the object became the other one with an empty array for means
template <class DV>
inline constexpr bool required_field_v = !is_optional_v<DV> && !std::is_same_v<DV, Value> && !std::is_same_v<DV, Undefined> && !is_function_v<DV>;

// Whether struct D has a field for every (defined) key of the record d that takes its value, and d a key for every
// required field of D
template <class D>
bool dict_covers(const Dict<Value>& d) {
  D probe{};
  bool ok = true;
  for (const auto& k : d.keys()) {
    if (is_undefined(d.get(k))) continue;
    bool found = false;
    probe.js_fields([&](const char* dk, auto& dv) {
      if (found || k != dk) return;
      found = true;
      if (!value_fits<bare_t<decltype(dv)>>(d.get(k))) ok = false;
    });
    if (!found || !ok) return false;
  }
  probe.js_fields([&](const char* dk, auto& dv) {
    using DV = bare_t<decltype(dv)>;
    if (!ok) return;
    if constexpr (required_field_v<DV>) {
      if (!d.has(dk) || is_undefined(d.get(dk))) ok = false;
    }
  });
  return ok;
}

// (the kind of a scalar field, through an optional: 1 boolean, 2 number, 3 string; 0 another type)
template <class T>
struct scalar_kind_ {
  static constexpr int value = std::is_same_v<T, bool> ? 1 : std::is_same_v<T, double> ? 2 : std::is_same_v<T, String> ? 3 : 0;
};
template <class T>
struct scalar_kind_<std::optional<T>> : scalar_kind_<T> {};
template <class T>
inline constexpr int scalar_kind_v = scalar_kind_<T>::value;

template <class D, class FS>
bool fields_covered(const Obj<FS>& f) {
  if (!f) return true;
  if constexpr (has_origin<FS>::value) {
    // (a structural copy: the object it was copied from has all the fields)
    if (f->js_origin_type && *f->js_origin_type != typeid(FS) && f->js_origin_value) {
      Value v = f->js_origin_value(f->js_origin);
      if (v.is<Dict<Value>>()) return dict_covers<D>(v.as<Dict<Value>>());
    }
  }
  D probe{};
  bool ok = true;
  f->js_fields([&](const char* sk, const auto& sv) {
    if (!ok || is_undefined(sv)) return;
    bool found = false;
    probe.js_fields([&](const char* dk, auto& dv) {
      if (found || std::strcmp(sk, dk) != 0) return;
      found = true;
      if constexpr (!castable_v<bare_t<decltype(dv)>, bare_t<decltype(sv)>>) ok = false;
      else if constexpr (scalar_kind_v<bare_t<decltype(dv)>> && scalar_kind_v<bare_t<decltype(sv)>> &&
                         scalar_kind_v<bare_t<decltype(dv)>> != scalar_kind_v<bare_t<decltype(sv)>>) ok = false;
    });
    if (!found) ok = false;
  });
  if (!ok) return false;
  probe.js_fields([&](const char* dk, auto& dv) {
    using DV = bare_t<decltype(dv)>;
    if (!ok) return;
    if constexpr (required_field_v<DV>) {
      bool found = false;
      f->js_fields([&](const char* sk, const auto& sv) {
        if (!found && std::strcmp(sk, dk) == 0 && !is_undefined(sv)) found = true;
      });
      if (!found) ok = false;
    }
  });
  return ok;
}

// How well the struct type D takes the object: minus 1000 for each required field of D the object lacks, plus one for
// each field of the object D has (by name)
template <class D, class FS>
int fields_shared(const Obj<FS>& f) {
  if (!f) return 0;
  D probe{};
  int n = 0;
  f->js_fields([&](const char* sk, const auto& sv) {
    if (is_undefined(sv)) return;
    bool found = false;
    probe.js_fields([&](const char* dk, auto&) {
      if (!found && std::strcmp(sk, dk) == 0) found = true;
    });
    if (found) n++;
  });
  probe.js_fields([&](const char* dk, auto& dv) {
    using DV = bare_t<decltype(dv)>;
    if constexpr (required_field_v<DV>) {
      bool found = false;
      f->js_fields([&](const char* sk, const auto& sv) {
        if (!found && std::strcmp(sk, dk) == 0 && !is_undefined(sv)) found = true;
      });
      if (!found) n -= 1000;
    }
  });
  return n;
}
// The same of a record: a struct object that came through a dynamic value (reported(fn, { model, ... }) of an
// AutoArimaResult as `EtsResult | ForecastArimaResult`: its key trace is in neither, and ForecastArimaResult has the
// rest, where EtsResult lacks spec and par)
template <class D>
int dict_shared(const Dict<Value>& d) {
  D probe{};
  int n = 0;
  for (const auto& k : d.keys()) {
    if (is_undefined(d.get(k))) continue;
    bool found = false;
    probe.js_fields([&](const char* dk, auto&) {
      if (!found && k == dk) found = true;
    });
    if (found) n++;
  }
  probe.js_fields([&](const char* dk, auto& dv) {
    using DV = bare_t<decltype(dv)>;
    if constexpr (required_field_v<DV>) {
      if (!d.has(dk) || is_undefined(d.get(dk))) n -= 1000;
    }
  });
  return n;
}

// The alternative of To whose struct type is the one the view f was copied from (-1 when none)
template <class F, class = void>
struct obj_has_origin : std::false_type {};
template <class F>
struct obj_has_origin<F, std::enable_if_t<is_obj_v<F> && has_origin<typename F::element_type>::value>> : std::true_type {};
template <class A>
bool alternative_is(const std::type_info& t) {
  if constexpr (is_obj_v<A>) return t == typeid(typename A::element_type);
  else return false;
}
template <class To, class From, std::size_t... I>
int origin_alternative(const From& f, std::index_sequence<I...>) {
  int found = -1;
  if constexpr (obj_has_origin<From>::value) {
    if (f && f->js_origin_type) {
      ((alternative_is<std::variant_alternative_t<I, To>>(*f->js_origin_type) ? (found = static_cast<int>(I), 0) : 0), ...);
    }
  }
  return found;
}
template <class To, std::size_t I, class From>
void variant_shared(const From& f, int& best, int& bestShared) {
  if constexpr (I < std::variant_size_v<To>) {
    using A = std::variant_alternative_t<I, To>;
    if constexpr (castable_v<A, From> && obj_castable<A, From>::value) {
      int n = fields_shared<typename A::element_type>(f);
      if (n > bestShared) {
        bestShared = n;
        best = static_cast<int>(I);
      }
    } else if constexpr (castable_v<A, From> && dict_castable<A, From>::value) {
      Value dv = to_value(f);
      if (dv.template is<Dict<Value>>()) {
        int n = dict_shared<typename A::element_type>(dv.template as<Dict<Value>>());
        if (n > bestShared) {
          bestShared = n;
          best = static_cast<int>(I);
        }
      }
    }
    variant_shared<To, I + 1>(f, best, bestShared);
  }
}
template <class To, std::size_t I, class From>
To variant_at(const From& f, const std::source_location& loc, int k) {
  if constexpr (I >= std::variant_size_v<To>) throw TypeError("variant_at: no alternative");
  else {
    using A = std::variant_alternative_t<I, To>;
    if constexpr (castable_v<A, From>) {
      if (static_cast<int>(I) == k) return To(std::in_place_index<I>, cast<A>(f, loc));
    }
    return variant_at<To, I + 1>(f, loc, k);
  }
}
// An array of a union with js::Value (Array<Opt<variant<Value, bool, double>>>), not Array<Value> itself
template <class T>
struct union_with_value : std::false_type {};
template <class... A>
struct union_with_value<std::variant<A...>> : std::bool_constant<(std::is_same_v<A, Value> || ...)> {};
template <class T>
struct union_with_value<std::optional<T>> : union_with_value<T> {};
template <class F>
struct holds_value_elems : std::false_type {};
template <class E>
struct holds_value_elems<Array<E>> : union_with_value<E> {};
// Whether "" is a missing number among these values, as isNumeric of missing.ts has it: a value that is no text beside
// it, and no other string or object. An array of nothing but "" may be of labels
inline bool blank_is_missing(const Array<Value>& a) {
  bool blank = false, other = false;
  for (const Value& e : a.vec()) {
    if (e.is<String>()) {
      if (e.as<String>().size() != 0) return false;
      blank = true;
    } else if (e.is<double>() || e.is<bool>() || e.is<Null>() || e.is<Undefined>()) other = true;
    else return false;
  }
  return blank && other;
}

// Whether the values are strings where the array type A has numbers: "1" and "10" convert, but the labels of a factor
// given as number[] | string[] are to stay strings (balTab)
template <class A>
bool strings_as_numbers(const Array<Value>& f) {
  using E = typename A::value_type;
  for (const Value& e : f.vec()) {
    if constexpr (std::is_same_v<E, double> || std::is_same_v<E, std::optional<double>>) {
      if (e.is<String>()) return true;
    } else if constexpr (is_array_v<E>) {
      if (e.is<Array<Value>>() && strings_as_numbers<E>(e.as<Array<Value>>())) return true;
    }
  }
  return false;
}

// Whether the values are booleans (missing ones among them) where the array type A has numbers and the union To has an
// array of booleans as well: true converts to 1, but a (boolean | null)[] | number[] of booleans is to stay one (the
// rows of lmer's subset, which were read as the row indices 1 and 0)
template <class E>
inline constexpr bool is_bool_elem_v = std::is_same_v<E, bool> || std::is_same_v<E, std::optional<bool>>;
template <class A>
struct is_bool_array : std::false_type {};
template <class E>
struct is_bool_array<Array<E>> : std::bool_constant<is_bool_elem_v<E>> {};
template <class To>
struct has_bool_array : std::false_type {};
template <class... T>
struct has_bool_array<std::variant<T...>> : std::bool_constant<(is_bool_array<T>::value || ...)> {};
template <class To, class A>
bool booleans_as_numbers(const Array<Value>& f) {
  using E = typename A::value_type;
  if constexpr (has_bool_array<To>::value && (std::is_same_v<E, double> || std::is_same_v<E, std::optional<double>>)) {
    bool some = false;
    for (const Value& e : f.vec()) {
      if (e.is<bool>()) some = true;
      else if (!e.is<Null>() && !e.is<Undefined>()) return false;
    }
    return some;
  }
  return false;
}

template <class To, std::size_t I, class From>
To variant_pick(const From& f, const std::source_location& loc, const TypeError* first = nullptr, bool strict = true) {
  if constexpr (I == 0) {
    // a view of an object whose type is one of the alternatives: that one (the object itself comes back)
    if (strict) {
      int k = origin_alternative<To>(f, std::make_index_sequence<std::variant_size_v<To>>{});
      if (k >= 0) {
        To out;
        [&]<std::size_t... K>(std::index_sequence<K...>) {
          ((static_cast<int>(K) == k ? (out = To(std::in_place_index<K>, cast<std::variant_alternative_t<K, To>>(f, loc)), 0) : 0), ...);
        }(std::make_index_sequence<std::variant_size_v<To>>{});
        return out;
      }
    }
  }
  if constexpr (I >= std::variant_size_v<To>) {
    // (no alternative took every field: the struct alternative that has the most of the object's fields (an object of
    // a subtype), else the first one the value converts to at all)
    if (strict) {
      int best = -1, bestShared = std::numeric_limits<int>::min();
      variant_shared<To, 0>(f, best, bestShared);
      if (best >= 0) {
        try {
          return variant_at<To, 0>(f, loc, best);
        } catch (const TypeError&) {
        }
      }
      return variant_pick<To, 0>(f, loc, nullptr, false);
    }
    // (an array whose element type fits no alternative though its values do: padWith's (T | number | null)[] of
    // numbers into number[] | number[][], survregPredict; tried again as an array of dynamic values)
    if constexpr (is_array_v<From> && !std::is_same_v<bare_t<From>, Array<Value>>) return cast<To>(cast<Array<Value>>(f, loc), loc);
    else {
      if (first) throw *first;
      return bad_cast<To, From>("no variant alternative for the value", loc);
    }
  } else {
    using A = std::variant_alternative_t<I, To>;
    if constexpr (castable_v<A, From>) {
      if constexpr (is_array_v<A> && std::is_same_v<bare_t<From>, Array<Value>>) {
        if (strict && (strings_as_numbers<A>(f) || booleans_as_numbers<To, A>(f))) return variant_pick<To, I + 1>(f, loc, first, strict);
      }
      // (an array is no typed array, whose constructor makes 0 of "": the weights of survfit, (number[] | Float64Array))
      if constexpr (is_typed_array_v<A> && std::is_same_v<bare_t<From>, Array<Value>>) {
        if (strict && blank_is_missing(f)) return variant_pick<To, I + 1>(f, loc, first, strict);
      }
      if constexpr (obj_castable<A, From>::value) {
        if (strict && !fields_covered<typename A::element_type>(f)) return variant_pick<To, I + 1>(f, loc, first, strict);
      }
      if constexpr (dict_castable<A, From>::value) {
        if (strict) {
          Value dv = to_value(f);
          if (dv.template is<Dict<Value>>() && !dict_covers<typename A::element_type>(dv.template as<Dict<Value>>())) {
            return variant_pick<To, I + 1>(f, loc, first, strict);
          }
        }
      }
      try {
        return To(std::in_place_index<I>, cast<A>(f, loc));
      } catch (const TypeError& e) {
        // (an alternative that looked possible by type but not by value: the next one)
        return variant_pick<To, I + 1>(f, loc, first ? first : &e, strict);
      }
    } else return variant_pick<To, I + 1>(f, loc, first, strict);
  }
}

template <class T>
Error thrown(const T& x);

// The struct of a function with properties (js_call holds the function)
template <class T, class = void>
struct callable_obj : std::false_type {};
template <class S>
struct callable_obj<Obj<S>, std::void_t<typename S::js_callable>> : std::true_type {};
template <class T>
inline constexpr bool is_callable_obj_v = callable_obj<T>::value;

template <class To, class From>
To cast(const From& f, std::source_location loc) {
  using F = bare_t<From>;
  if constexpr (std::is_same_v<To, F>) {
    return f;
  } else if constexpr (std::is_same_v<To, Value>) {
    return to_value(f, loc);
  } else if constexpr (std::is_same_v<F, Value>) {
    return from_value<To>(f, loc);
  } else if constexpr (is_optional_v<To>) {
    using U = typename To::value_type;
    // (a null goes into an optional that can hold js::Null as that null, into another one as the empty optional)
    if constexpr (std::is_same_v<F, Null> && variant_has_null_v<U>) return To(U(Null{}));
    else if constexpr (std::is_same_v<F, Undefined> || std::is_same_v<F, Null>) return std::nullopt;
    else if constexpr (is_optional_v<F>) {
      if (!f) return std::nullopt;
      // (through the variant / Null cases: an Opt<variant<double, Null>> holding null is not the number 0)
      return cast<To>(*f, loc);
    } else if constexpr (is_variant_v<F>) {
      if constexpr (variant_has_null_v<U>) {
        if (is_undefined(f)) return std::nullopt;
        if (is_null(f)) return To(U(Null{}));  // (a null carried as NaN, null_nan, among them)
      } else if (is_nullish(f)) return std::nullopt;
      return To(cast<U>(f));
    } else {
      // (an object that is none, `const [start] = xs` of an empty array: undefined)
      if constexpr (is_obj_v<F>) {
        if (!f) return std::nullopt;
      }
      if constexpr (std::is_same_v<F, double>) {
        if (is_null_nan(f)) {
          if constexpr (variant_has_null_v<U>) return To(U(Null{}));
          else return std::nullopt;
        }
      }
      return To(cast<U>(f));
    }
  } else if constexpr (is_optional_v<F>) {
    if (!f) return cast<To>(undefined, loc);
    return cast<To>(*f, loc);
  } else if constexpr (std::is_same_v<F, Undefined> || std::is_same_v<F, Null>) {
    if constexpr (std::is_same_v<To, double>) return std::is_same_v<F, Undefined> ? NaN : 0.0;  // ToNumber
    else if constexpr (std::is_same_v<To, bool>) return false;
    else if constexpr (is_obj_v<To>) return nullptr;
    else if constexpr (is_variant_v<To> && variant_has<F, To>::value) return To(f);
    // (a variant of numbers and others without null, a data frame cell after `col[i]!`: the null carried as NaN)
    else if constexpr (is_variant_v<To> && variant_has<double, To>::value) return To(null_nan());
    else if constexpr (is_function_v<To>) return To();
    // (js::Undefined is also the type of null | undefined, as from_value has it: `[n, r, power].filter(isUnknown)` of
    // webPower, (null | undefined)[], holds the nulls)
    else if constexpr (std::is_same_v<To, Undefined>) return undefined;
    else return bad_cast<To, F>("undefined or null where a value is required", loc);
  } else if constexpr (is_variant_v<F>) {
    // (an array where `x as Options` says the options of a union: an object without any of them, regtest(fit, vi))
    if constexpr (is_obj_v<To> && variant_has<To, F>::value) {
      if constexpr (is_struct_v<typename To::element_type>) {
        if (std::visit([](const auto& a) { return is_array_v<bare_t<decltype(a)>>; }, f)) return make<typename To::element_type>();
      }
    }
    return std::visit([&](const auto& a) -> To { return cast<To>(a, loc); }, f);
  } else if constexpr (is_variant_v<To>) {
    if constexpr (variant_has<F, To>::value) return To(f);
    // (elements that may be dynamic values: the alternative is chosen by the values, not by the element type, which
    // an array of strings took for clmPredict's padded numbers)
    else if constexpr (holds_value_elems<F>::value) return cast<To>(cast<Array<Value>>(f, loc), loc);
    else return variant_pick<To, 0>(f, loc);
  } else if constexpr (std::is_same_v<F, Poison>) {
    throw Unsupported("poison value used");
  } else if constexpr (is_array_v<To> && is_iterable_v<F>) {
    // An array seen as an array of a wider element type (number[] as (number | undefined)[]), or a tuple, a typed
    // array, a Map or a Set as an array: a copy, which loses the aliasing of the original
    using E = typename To::value_type;
    To out(elements_of<E>(f, loc));
    // (its named properties go with it: the mark of fittedLevels, which is a WeakSet of the arrays in JS)
    if constexpr (is_array_v<F>) out.p_->props = f.p_->props;
    return out;
  } else if constexpr (is_std_array_v<To> && is_iterable_v<F>) {
    To out{};
    using E = typename To::value_type;
    for (std::size_t i = 0; i < out.size(); ++i) out[i] = element_as<E>(f, i);
    return out;
  } else if constexpr (is_tuple_v<To> && is_iterable_v<F>) {
    return tuple_from_elements<To>(f, std::make_index_sequence<std::tuple_size_v<To>>{});
  } else if constexpr (is_obj_v<To> && is_obj_v<F>) {
    // TS object types are structural: an object of another struct type is copied field by field (by name)
    using S = typename To::element_type;
    using FS = typename F::element_type;
    if constexpr (std::is_constructible_v<To, const F&>) return To(f);
    else if constexpr (is_struct_v<S> && is_struct_v<FS>) {
      if (!f) return nullptr;
      // (an object held as its base struct that is one of S (types.mjs: an interface extending another): itself)
      if constexpr (std::is_base_of_v<FS, S> && requires { S::js_is_kind(0); }) {
        if (S::js_is_kind(f->js_kind)) return js::static_pointer_cast<S>(f);
      }
      if constexpr (has_origin<S>::value && has_origin<FS>::value) {
        if (f->js_origin_type) {
          // back to the object this one was copied from (with the keys the view gained since)
          if (*f->js_origin_type == typeid(S)) {
            To origin = js::static_pointer_cast<S>(f->js_origin);
            if constexpr (has_extra<FS>::value) {
              if (origin && f->js_extra.keys().size() > 0) assign_fields(origin, static_cast<const Dict<Value>&>(f->js_extra), loc);
            }
            return origin;
          }
          // to a third type: from the origin's fields (all of them) through a dynamic value, then the view's
          try {
            To o = from_value<To>(f->js_origin_value(f->js_origin), loc);
            assign_fields(o, f, loc);
            if constexpr (is_callable_obj_v<To> && is_callable_obj_v<F>) o->js_call = cast<typename S::js_callable>(f->js_call, loc);
            o->js_origin = f->js_origin;
            o->js_origin_type = f->js_origin_type;
            o->js_origin_value = f->js_origin_value;
            fill_origin_methods(*o);
            return o;
          } catch (const Unsupported&) {
            // (a field without a dynamic value: the plain copy below)
          }
        }
      }
      auto o = make<S>();
      assign_fields(o, f, loc);
      if constexpr (is_callable_obj_v<To> && is_callable_obj_v<F>) o->js_call = cast<typename S::js_callable>(f->js_call, loc);
      if constexpr (has_origin<S>::value && has_origin<FS>::value) {
        if (f->js_origin_type) {
          o->js_origin = f->js_origin;
          o->js_origin_type = f->js_origin_type;
          o->js_origin_value = f->js_origin_value;
        } else {
          o->js_origin = f;
          o->js_origin_type = &typeid(FS);
          o->js_origin_value = [](const js::Rc<void>& p) { return to_value(js::static_pointer_cast<FS>(p)); };
          register_origin_keys<FS>();
          register_origin_methods<FS>();
        }
      }
      return o;
    } else return bad_cast<To, F>("object of another type", loc);
  } else if constexpr (std::is_same_v<To, Caught> && std::is_base_of_v<Error, F>) {
    To c;
    c.take(f);
    c.ptr = std::make_exception_ptr(f);
    return c;
  } else if constexpr (std::is_same_v<To, Caught> && is_obj_v<F> && requires { F::element_type::js_error_bases; }) {
    // (an instance of a program class extending Error as a thrown value: `throw c ? new MinimisationFailure(...) :
    // new Error(...)`, the union of the branches being the caught type)
    const Error e = thrown(f);
    To c;
    c.take(e);
    c.ptr = std::make_exception_ptr(e);
    return c;
  } else if constexpr (is_obj_v<To> && std::is_same_v<F, Caught>) {
    // (e as C) after `e instanceof C`: the instance the error was thrown with
    using S = typename To::element_type;
    if (f.obj && f.obj_type && *f.obj_type == typeid(S)) return js::static_pointer_cast<S>(f.obj);
    if (f.obj && f.obj_value) return from_value<To>(f.obj_value(f.obj), loc);
    return bad_cast<To, F>("a caught error that is not an instance of this class", loc);
  } else if constexpr (is_obj_v<To> && is_dict_v<F>) {
    return from_value<To>(to_value(f), loc);
  } else if constexpr (is_dict_v<To> && is_dict_v<F>) {
    To out;
    using E = typename To::value_type;
    for (const auto& k : f.keys()) out.ref(k) = cast<E>(f.get(k), loc);
    if (!f.p_->props) f.p_->props = js::make_rc<Dict<Value>>();
    out.p_->props = f.p_->props;  // (the hidden properties, as to_value shares them)
    return out;
  } else if constexpr (is_dict_v<To> && is_obj_v<F>) {
    // a struct object as a record: its enumerable fields (and extra keys), by name
    if (!f) return To();
    return from_value<To>(to_value(f, loc), loc);
  } else if constexpr (std::is_same_v<To, double> && std::is_same_v<F, bool>) {
    return f ? 1.0 : 0.0;
  } else if constexpr (std::is_same_v<To, String> && std::is_arithmetic_v<F>) {
    return to_string(static_cast<double>(f));
  } else if constexpr (is_callable_obj_v<To> && is_callable_v<F>) {
    // (a function as one with properties, types.mjs `callable`: `profile` returned as a Profile)
    auto o = make<typename To::element_type>();
    o->js_call = cast<typename To::element_type::js_callable>(f, loc);
    return o;
  } else if constexpr (gives_nothing_for_value<To, F>()) {
    return function_adapt<To>(f, std::make_index_sequence<fn_sig<F>::arity>{});
  } else if constexpr (std::is_constructible_v<To, const F&>) {
    return To(f);
  } else if constexpr (is_function_v<To> && is_callable_v<F>) {
    return function_adapt<To>(f, std::make_index_sequence<fn_sig<F>::arity>{});
  } else {
    return bad_cast<To, F>("incompatible types", loc);
  }
}

template <class T>
T from_value(const Value& v, std::source_location loc) {
  if constexpr (std::is_same_v<T, Value>) return v;
  else if constexpr (is_optional_v<T>) {
    // (a null into an optional that can hold js::Null is that null, as cast puts it: `sigLevel: null` (compute it)
    // through a spread rebuilt from a record came back undefined, powerRocTest)
    if constexpr (variant_has_null_v<typename T::value_type>) {
      if (v.is<Null>()) return T(typename T::value_type(Null{}));
    }
    if (v.is<Undefined>() || v.is<Null>()) return std::nullopt;
    return from_value<typename T::value_type>(v, loc);
  } else if constexpr (is_function_v<T>) {
    if (v.is<Opaque>()) {
      const Opaque& o = v.as<Opaque>();
      if (o.type && *o.type == typeid(T)) return *js::static_pointer_cast<T>(o.p);
      return value_error<T>("a function of another signature", v, loc);
    }
    if (v.is<Undefined>() || v.is<Null>()) return T();
    if (v.is<Dict<Value>>() && v.as<Dict<Value>>().has("@@function")) return T();  // (a function restored from JSON: unknown)
    return value_error<T>("not a function", v, loc);
  } else if constexpr (is_map_v<T> || is_set_v<T>) {
    if (v.is<Opaque>()) {
      const Opaque& o = v.as<Opaque>();
      if (o.type && *o.type == typeid(T)) return *js::static_pointer_cast<T>(o.p);
      return value_error<T>("a Map or Set of another type", v, loc);
    }
    if (v.is<Undefined>() || v.is<Null>()) return T();
    return value_error<T>("not a Map or Set", v, loc);
  } else if constexpr (std::is_same_v<T, double>) {
    if (v.is<double>()) return v.as<double>();
    if (v.is<bool>()) return v.as<bool>() ? 1.0 : 0.0;
    if (v.is<Undefined>()) return NaN;
    if (v.is<Null>()) return 0.0;
    if (v.is<String>()) {
      double d = to_number(v.as<String>());
      if (!js::fp::isnan(d) || s_trim(v.as<String>()) == "NaN") return d;
    }
    return value_error<T>("not a number", v, loc);
  } else if constexpr (std::is_same_v<T, bool>) {
    if (v.is<bool>()) return v.as<bool>();
    return value_error<T>("not a boolean", v, loc);
  } else if constexpr (std::is_same_v<T, String>) {
    if (v.is<String>()) return v.as<String>();
    return value_error<T>("not a string", v, loc);
  } else if constexpr (std::is_same_v<T, Float64Array>) {
    if (v.is<Float64Array>()) return v.as<Float64Array>();
    return value_error<T>("not a Float64Array", v, loc);
  } else if constexpr (std::is_same_v<T, Uint8Array>) {
    if (v.is<Uint8Array>()) return v.as<Uint8Array>();
    if (v.is<Float64Array>()) return T(v.as<Float64Array>());
    if (v.is<Array<Value>>()) return T(from_value<Array<double>>(v, loc));
    return value_error<T>("not a Uint8Array", v, loc);
  } else if constexpr (std::is_same_v<T, Undefined>) {
    // (null too: a type of null and undefined only is js::Undefined)
    if (!v.is<Undefined>() && !v.is<Null>()) return value_error<T>("not undefined", v, loc);
    return undefined;
  } else if constexpr (std::is_same_v<T, Null>) {
    if (!v.is<Null>()) return value_error<T>("not null", v, loc);
    return nullptr;
  } else if constexpr (is_array_v<T>) {
    if (v.is<Float64Array>()) return cast<T>(v.as<Float64Array>());
    if (v.is<Uint8Array>()) return cast<T>(v.as<Uint8Array>());
    if (!v.is<Array<Value>>()) return value_error<T>("not an array", v, loc);
    // (the same array, as in the JS: no copy, and writes reach the Value's array)
    if constexpr (std::is_same_v<T, Array<Value>>) return v.as<Array<Value>>();
    using E = typename T::value_type;
    std::vector<E> out;
    out.reserve(v.as<Array<Value>>().vec().size());
    constexpr bool numbers = std::is_same_v<E, double> || std::is_same_v<E, std::optional<double>>;
    const bool blanks = numbers && blank_is_missing(v.as<Array<Value>>());
    for (const auto& e : v.as<Array<Value>>().vec()) {
      // ("" among numbers is a missing value, not Number(""): a row of survfit with the weight "" stayed, with the weight 0)
      if constexpr (numbers) {
        if (blanks && e.is<String>()) {
          if constexpr (std::is_same_v<E, double>) out.push_back(null_nan());
          else out.push_back(std::nullopt);
          continue;
        }
      }
      if constexpr (!is_optional_v<E> && !std::is_same_v<E, Value> && !std::is_same_v<E, Undefined>) {
        if (e.is<Undefined>()) {
          out.push_back(hole<E>());  // (a hole of `new Array(n)`)
          continue;
        }
        if constexpr (std::is_same_v<E, double>) {
          if (e.is<Null>()) {
            out.push_back(null_nan());  // (a missing value, not Number(null); elements_of has the same)
            continue;
          }
        }
      }
      out.push_back(from_value<E>(e, loc));
    }
    T typed(std::move(out));
    typed.p_->props = v.as<Array<Value>>().p_->props;
    return typed;
  } else if constexpr (is_typed_array_v<T>) {
    if (v.is<Float64Array>()) return T(v.as<Float64Array>());
    if (v.is<Uint8Array>()) return T(v.as<Uint8Array>());
    if (v.is<Array<Value>>()) return T(from_value<Array<double>>(v, loc));
    return value_error<T>("not a typed array", v, loc);
  } else if constexpr (is_std_array_v<T> || is_tuple_v<T>) {
    return cast<T>(from_value<Array<Value>>(v));
  } else if constexpr (is_dict_v<T>) {
    if (!v.is<Dict<Value>>()) return value_error<T>("not an object", v, loc);
    // (the same record, as in the JS: no copy; a typed copy shares the hidden properties, such as the mark of the user's
    // data that format() reads, dataMark.ts)
    if constexpr (std::is_same_v<T, Dict<Value>>) return v.as<Dict<Value>>();
    else {
      using E = typename T::value_type;
      T out;
      const auto& d = v.as<Dict<Value>>();
      for (const auto& k : d.keys()) out.ref(k) = from_value<E>(d.get(k), loc);
      if (!d.p_->props) d.p_->props = js::make_rc<Dict<Value>>();
      out.p_->props = d.p_->props;
      return out;
    }
  } else if constexpr (is_obj_v<T>) {
    using S = typename T::element_type;
    if (v.is<Undefined>() || v.is<Null>()) return nullptr;
    // (an object kept as itself, attach_state's: the same object when of this type)
    if (v.is<Opaque>()) {
      const Opaque& o = v.as<Opaque>();
      if (o.type && *o.type == typeid(T)) return *js::static_pointer_cast<T>(o.p);
      return value_error<T>("an object of another type", v, loc);
    }
    if (!v.is<Dict<Value>>()) return value_error<T>("not an object", v, loc);
    if constexpr (is_struct_v<S>) {
      const auto& d = v.as<Dict<Value>>();
      auto o = make<S>();
      std::vector<String> seen;
      o->js_fields([&](const char* k, auto& m) {
        using M = bare_t<decltype(m)>;
        seen.push_back(k);
        if (k[0] == '@' && is_symbol_key(k)) {  // (a Symbol's key: a hidden property of the record)
          if constexpr (!is_function_v<M>) {
            const auto* h = d.p_->props ? static_cast<const Dict<Value>*>(d.p_->props.get()) : nullptr;
            if (h && h->has(k)) m = from_value<M>(h->get(k), loc);
          }
          return;
        }
        if constexpr (is_function_v<M>) {
          // (the function itself when the Value kept it; else the field stays empty)
          if (d.has(k) && d.get(k).is<Opaque>()) {
            try {
              m = from_value<M>(d.get(k), loc);
            } catch (const TypeError&) {
            }
          }
        } else if (d.has(k) && !d.get(k).is<Undefined>()) {
          try {
            m = from_value<M>(d.get(k), loc);
          } catch (const TypeError&) {
            // (a value of another kind: the field stays at its default, as a property read of a foreign object)
          }
        }
      });
      for (const auto& k : d.keys()) {
        if (std::find(seen.begin(), seen.end(), k) != seen.end()) continue;
        o->js_extra_keys.push_back(k);
        if constexpr (has_extra<S>::value) o->js_extra.ref(k) = d.get(k);
      }
      if constexpr (has_origin<S>::value) {
        // (cast to another struct type later, every field of the value is there again)
        o->js_origin = js::make_rc<Value>(v);
        o->js_origin_type = &typeid(Value);
        o->js_origin_value = [](const js::Rc<void>& p) { return *js::static_pointer_cast<Value>(p); };
      }
      return o;
    } else {
      throw Unsupported("from_value of a non-struct object");
    }
  } else if constexpr (is_variant_v<T>) {
    return std::visit([&](const auto& a) -> T { return cast<T>(a, loc); }, v.v);
  } else {
    throw Unsupported("from_value of this type");
  }
}

// ---------------------------------------------------------------------------------------------------------------
// Strict equality (===)

// The object an object value stands for: the original of a struct copy (js_origin, set by a cast between struct types),
// else itself. (One level: a copy of a copy keeps the first original, see cast.)
template <class P>
const void* object_identity(const P& p) {
  if (!p) return nullptr;
  if constexpr (requires { p->js_origin; }) {
    if (p->js_origin) return p->js_origin.get();
  }
  return static_cast<const void*>(p.get());
}

template <class A, class B>
bool seq(const A& a, const B& b) {
  using X = bare_t<A>;
  using Y = bare_t<B>;
  if constexpr (is_optional_v<X>) {
    if (!a) return is_undefined(b);
    return seq(*a, b);
  } else if constexpr (is_optional_v<Y>) {
    return seq(b, a);
  } else if constexpr (is_variant_v<X>) {
    return std::visit([&](const auto& x) { return seq(x, b); }, a);
  } else if constexpr (is_variant_v<Y>) {
    return std::visit([&](const auto& y) { return seq(a, y); }, b);
  } else if constexpr (std::is_same_v<X, Value>) {
    return std::visit([&](const auto& x) { return seq(x, b); }, a.v);
  } else if constexpr (std::is_same_v<Y, Value>) {
    return std::visit([&](const auto& y) { return seq(a, y); }, b.v);
  } else if constexpr (std::is_same_v<X, bool> || std::is_same_v<Y, bool>) {
    if constexpr (std::is_same_v<X, Y>) return a == b;
    else return false;
  } else if constexpr (std::is_arithmetic_v<X> && std::is_arithmetic_v<Y>) {
    return static_cast<double>(a) == static_cast<double>(b);
  } else if constexpr (std::is_same_v<X, String> && std::is_same_v<Y, String>) {
    return a == b;
  } else if constexpr (std::is_same_v<X, String> && std::is_same_v<Y, const char*>) {
    return a == b;
  } else if constexpr (std::is_same_v<X, Undefined> || std::is_same_v<Y, Undefined>) {
    return std::is_same_v<X, Y>;
  } else if constexpr (std::is_same_v<X, Null> || std::is_same_v<Y, Null>) {
    if constexpr (std::is_same_v<X, Y>) return true;
    else if constexpr (is_obj_v<X>) return a == nullptr;
    else if constexpr (is_obj_v<Y>) return b == nullptr;
    else return false;
  } else if constexpr (std::is_same_v<X, Y>) {
    if constexpr (is_array_v<X> || is_dict_v<X> || is_map_v<X> || is_set_v<X>) return a.p_ == b.p_;
    else if constexpr (is_typed_array_v<X>) return a.bytes_ == b.bytes_ && a.boff_ == b.boff_ && a.len_ == b.len_;
    else if constexpr (is_obj_v<X>) return object_identity(a) == object_identity(b);
    else if constexpr (is_std_array_v<X> || is_tuple_v<X>) return a == b;  // value tuples: no identity
    else if constexpr (is_function_v<X>) return false;
    else return a == b;
  } else if constexpr (is_obj_v<X> && is_obj_v<Y>) {
    return object_identity(a) == object_identity(b);
  } else {
    return false;
  }
}
// f === fn, where fn is a function of a module (clmm's `map === fromSearch`, lmer's `criterion === exactCriterion`): a
// std::function cannot be compared, but it gives back the function it was made from
template <class S, class F>
bool is_the_function(const std::function<S>& f, F* fn) {
  F* const* p = f.template target<F*>();
  return p && *p == fn;
}
template <class T>
bool strict_equals(const T& a, const T& b) {
  return seq(a, b);
}

// ---------------------------------------------------------------------------------------------------------------
// Element access and length of the concrete containers (a variant receiver is visited by the generated code)

template <class T>
T get(const Array<T>& a, double i) {
  return a.get(i);
}
template <class T>
T get(const Array<T>& a, IntIdx i) {
  return a.get(i);
}
// a[i] as the receiver of another element access (m[i][j], m[i][j] = v; emit.mjs): the element by reference, without
// the copy of a reference-type element (a row: a shared_ptr copy, an atomic count up and down on every m[i][j]).
// get_row is for a read: outside the elements, a shared hole that nothing writes to (an element access only reads it,
// and ref_row below refuses it). ref_row is for a write through the element: outside, JS's TypeError, where a copy
// used to take the write silently.
template <class T>
const T& get_row(const Array<T>& a, double i) {
  return get_row_at(a, index_of_number(i));
}
template <class T>
const T& get_row(const Array<T>& a, IntIdx i) {
  return get_row_at(a, index_of_int(i.v));
}
// (the shared hole and the throw below out of line: the guard of the static, or the message, kept get_row_at and
// ref_row_at from being inlined, a call per row access in the loops over matrices)
template <class T>
[[gnu::noinline, gnu::cold]] const T& row_hole() {
  static const T h = hole<T>();
  return h;
}
template <class T>
[[gnu::always_inline]] inline const T& get_row_at(const Array<T>& a, std::size_t k) {
  static_assert(!std::is_same_v<T, bool>, "get_row: std::vector<bool> has no element references");
  if (k < a.size()) [[likely]] return a.vec()[k];
  return row_hole<T>();
}
[[noreturn, gnu::noinline, gnu::cold]] inline void throw_set_undefined_row(std::source_location loc) {
  throw TypeError(String("Cannot set properties of undefined (setting an element) at ") + loc_str(loc));
}
template <class T>
const T& ref_row(const Array<T>& a, double i, std::source_location loc = std::source_location::current()) {
  return ref_row_at(a, index_of_number(i), loc);
}
template <class T>
const T& ref_row(const Array<T>& a, IntIdx i, std::source_location loc = std::source_location::current()) {
  return ref_row_at(a, index_of_int(i.v), loc);
}
template <class T>
[[gnu::always_inline]] inline const T& ref_row_at(const Array<T>& a, std::size_t k, std::source_location loc) {
  if (k >= a.size()) [[unlikely]] throw_set_undefined_row(loc);
  return a.vec()[k];
}
// a[i] of a `(T | null)[]` (Array<Opt<X>>: the empty element is null) as a value where null and undefined are told
// apart (To = Opt<variant<..., Null>>, emit.mjs exprAs): an empty element is null, a read out of range undefined
template <class To, class X>
To get_null_aware(const Array<Opt<X>>& a, double i) {
  const std::size_t k = index_of_number(i);
  if (k >= a.size()) return std::nullopt;
  const auto& e = a.vec()[k];
  if (!e) return To(typename To::value_type(Null{}));
  return cast<To>(*e);
}
// x[i] of an array read as another element type (`(x2 as unknown[])[i]`, emit.mjs elementOf): the element only, converted.
// The cast of the whole array copied it on every read (numDEpi looped over its data: O(n^2), 5000 times the JS).
template <class E, class F>
E get_elem(const F& f, double i) {
  using X = bare_t<F>;
  if constexpr (is_variant_v<X>) return std::visit([&](const auto& a) { return get_elem<E>(a, i); }, f);
  else if constexpr (is_optional_v<X>) {
    if (!f) throw TypeError(String("Cannot read properties of undefined (reading '") + to_string(i) + "')");
    return get_elem<E>(*f, i);
  } else if constexpr (is_array_v<X>) {
    const std::size_t k = index_of_number(i);
    return k < f.size() ? cast<E>(f.vec()[k]) : cast<E>(undefined);
  } else if constexpr (is_typed_array_v<X>) {
    const std::size_t k = index_of_number(i);
    return k < f.size() ? cast<E>(f.get(i)) : cast<E>(undefined);
  } else return get(cast<Array<E>>(f), i);
}
// An argument for a parameter taken by const reference (emit.mjs, REF_TYPE_RE) that is not a stable local of the
// caller: a copy of an lvalue (a module variable, a field: the call keeps the object even if the variable is made to
// hold another one meanwhile, as JS's parameter does), a move of a temporary (no cost)
template <class T>
std::decay_t<T> arg_copy(T&& x) {
  return std::forward<T>(x);
}
// (another receiver, a Dict d[k][j] or a tuple t[i][j]: as before, the element by value)
template <class X, class K>
auto get_row(const X& x, const K& k) {
  return get(x, k);
}
template <class X, class K>
auto ref_row(const X& x, const K& k) {
  return get(x, k);
}
template <class S>
double get(const TypedArray<S>& a, IntIdx i) {
  return a.get(i);
}
template <class S>
double get(const TypedArray<S>& a, double i) {
  return a.get(i);
}
inline String get(const String& s, double i) {
  std::size_t k = index_of_number(i);
  if (k == npos) return String();
  U16Pos p = u16_locate(s, k);
  return p.byte < s.size() ? u16_unit_string(s, p) : String();
}
inline String get(const TextAt& t, double i) {
  std::size_t k = index_of_number(i);
  if (k == npos) return String();
  U16Pos p = t.locate(k);
  return p.byte < t.str().size() ? u16_unit_string(t.str(), p) : String();
}
template <class T>
T get(const Dict<T>& d, const String& k) {
  return d.get(k);
}
template <class T, std::size_t N>
T get(const std::array<T, N>& a, double i) {
  std::size_t k = index_of_number(i);
  return k < N ? a[k] : hole<T>();
}
template <class T>
Opt<T> get_opt(const Array<T>& a, IntIdx i) {
  return a.get_opt(i);
}
template <class T>
Opt<T> get_opt(const Array<T>& a, double i) {
  return a.get_opt(i);
}
template <class S>
Opt<double> get_opt(const TypedArray<S>& a, IntIdx i) {
  return a.get_opt(i);
}
template <class S>
Opt<double> get_opt(const TypedArray<S>& a, double i) {
  return a.get_opt(i);
}
inline Opt<String> get_opt(const String& s, double i) {
  std::size_t k = index_of_number(i);
  if (k == npos) return std::nullopt;
  U16Pos p = u16_locate(s, k);
  if (p.byte < s.size()) return u16_unit_string(s, p);
  return std::nullopt;
}
inline Opt<String> get_opt(const TextAt& t, double i) {
  std::size_t k = index_of_number(i);
  if (k == npos) return std::nullopt;
  U16Pos p = t.locate(k);
  if (p.byte < t.str().size()) return u16_unit_string(t.str(), p);
  return std::nullopt;
}
template <class T>
Opt<T> get_opt(const Dict<T>& d, const String& k) {
  return d.get_opt(k);
}
template <class T, std::size_t N>
Opt<T> get_opt(const std::array<T, N>& a, double i) {
  std::size_t k = index_of_number(i);
  if (k < N) return a[k];
  return std::nullopt;
}
// x[k] of the other receivers (an alternative of a union visited by the generated code): a tuple, a dynamic value,
// an optional, a record indexed by a number, a struct
template <class X, class K>
Value get(const X& x, const K& k) {
  using T = bare_t<X>;
  if constexpr (std::is_same_v<T, Poison> || std::is_same_v<bare_t<K>, Poison>) throw Unsupported("poison value indexed");
  else if constexpr (is_tuple_v<T>) return tuple_element_at<Value>(x, index_of_number(cast<double>(k)));
  else if constexpr (is_optional_v<T>) {
    if (!x) throw TypeError("Cannot read properties of undefined");
    return to_value(get(*x, k));
  } else if constexpr (is_variant_v<T>) return std::visit([&](const auto& a) { return to_value(get(a, k)); }, x);
  else if constexpr (is_dict_v<T>) return to_value(x.get(to_string(k)));
  else return prop(to_value(x), k);
}
template <class X, class K>
Opt<Value> get_opt(const X& x, const K& k) {
  Value v = get(x, k);
  if (v.template is<Undefined>()) return std::nullopt;
  return v;
}

template <class T>
decltype(auto) ref(const Array<T>& a, double i, std::source_location loc = std::source_location::current()) {
  return a.ref(i, loc);
}
template <class T>
decltype(auto) ref(const Array<T>& a, IntIdx i, std::source_location loc = std::source_location::current()) {
  return a.ref(i, loc);
}
template <class S>
decltype(auto) ref(const TypedArray<S>& a, double i) {
  return a.ref(i);
}
template <class S>
decltype(auto) ref(const TypedArray<S>& a, IntIdx i) {
  return a.ref(i);
}
template <class T>
T& ref(const Dict<T>& d, const String& k) {
  return d.ref(k);
}
template <class T, std::size_t N>
T& ref(std::array<T, N>& a, double i) {
  std::size_t k = index_of_number(i);
  if (k >= N) throw Unsupported("tuple element assignment out of range");
  return a[k];
}

template <class X>
double length(const X& x) {
  using T = bare_t<X>;
  if constexpr (std::is_same_v<T, String>) return static_cast<double>(u16_length(x));
  else if constexpr (std::is_same_v<T, Poison>) throw Unsupported("length of an unsupported value");
  else if constexpr (is_std_array_v<T>) return static_cast<double>(std::tuple_size_v<T>);
  else if constexpr (is_tuple_v<T>) return static_cast<double>(std::tuple_size_v<T>);
  else if constexpr (is_variant_v<T>) return std::visit([](const auto& a) { return length(a); }, x);
  else if constexpr (is_optional_v<T>) {
    if (!x) throw TypeError("Cannot read properties of undefined (reading 'length')");
    return length(*x);
  } else if constexpr (std::is_same_v<T, Value>) return from_value<double>(prop(x, String("length")));
  else if constexpr (is_obj_v<T>) {
    // an array-like object ({ length: n })
    if (!x) throw TypeError("Cannot read properties of null (reading 'length')");
    if constexpr (requires { x->length; }) return cast<double>(x->length);
    else return NaN;
  } else return x.length();
}

// The length of x asserted to be another kind of array (A), without converting its elements
template <class A, class X>
double length_as(const X& x) {
  using T = bare_t<X>;
  if constexpr (is_array_v<T> || is_typed_array_v<T>) return x.length();
  else if constexpr (is_variant_v<T>) return std::visit([](const auto& a) { return length_as<A>(a); }, x);
  else return length(cast<A>(x));
}

// A receiver of an array method that may be a tuple (an alternative of a union): tuples become arrays
template <class X>
decltype(auto) as_array(const X& x) {
  using T = bare_t<X>;
  if constexpr (is_std_array_v<T>) return Array<typename T::value_type>(elements_of<typename T::value_type>(x));
  else if constexpr (is_tuple_v<T>) return Array<Value>(elements_of<Value>(x));
  else if constexpr (std::is_same_v<T, Value>) return from_value<Array<Value>>(x);
  else if constexpr (is_obj_v<T>) return Array<Value>(elements_of<Value>(x));
  else return (x);
}

// Visits a variant receiver with the generated member access, converting each result to R
template <class R, class V, class F>
R visit_as(const V& v, F&& f) {
  if constexpr (is_variant_v<V>) return std::visit([&](const auto& a) -> R { return cast<R>(f(a)); }, v);
  else return cast<R>(f(v));
}

// A field every alternative of a variant variable has, of one type R: a reference to it (f returns const R&), not a copy
template <class R, class V, class F>
const R& visit_ref(const V& v, F&& f) {
  return std::visit([&](const auto& a) -> const R& { return f(a); }, v);
}

// ---------------------------------------------------------------------------------------------------------------
// typeof

enum class Kind : unsigned char { undefined_, object, boolean, number, string, bigint, function };
template <class T>
Kind kind_of(const T& x) {
  using X = bare_t<T>;
  if constexpr (std::is_same_v<X, bool>) return Kind::boolean;
  else if constexpr (std::is_same_v<X, double>) return is_null_nan(x) ? Kind::object : Kind::number;  // (a null carried as NaN)
  else if constexpr (std::is_arithmetic_v<X>) return Kind::number;
  else if constexpr (std::is_same_v<X, String>) return Kind::string;
  else if constexpr (std::is_same_v<X, BigInt>) return Kind::bigint;
  else if constexpr (std::is_same_v<X, Undefined>) return Kind::undefined_;
  else if constexpr (is_optional_v<X>) return x ? kind_of(*x) : Kind::undefined_;
  else if constexpr (is_variant_v<X>) return std::visit([](const auto& a) { return kind_of(a); }, x);
  else if constexpr (std::is_same_v<X, Value>) return std::visit([](const auto& a) { return kind_of(a); }, x.v);
  else if constexpr (is_function_v<X> || std::is_same_v<X, Opaque>) return Kind::function;
  else return Kind::object;  // null, arrays, objects
}
template <class T>
String typeof_(const T& x) {
  switch (kind_of(x)) {
    case Kind::undefined_: return "undefined";
    case Kind::boolean: return "boolean";
    case Kind::number: return "number";
    case Kind::string: return "string";
    case Kind::bigint: return "bigint";
    case Kind::function: return "function";
    default: return "object";
  }
}
// (without the string of typeof_: made and compared per element, it took most of the time of a loop over the values)
template <class T>
bool is_number(const T& x) {
  return kind_of(x) == Kind::number;
}
template <class T>
bool is_string(const T& x) {
  return kind_of(x) == Kind::string;
}
template <class T>
bool is_boolean(const T& x) {
  return kind_of(x) == Kind::boolean;
}
template <class T>
bool is_function_value(const T& x) {
  return kind_of(x) == Kind::function;
}
template <class T>
bool is_object(const T& x) {
  return kind_of(x) == Kind::object;
}
template <class T>
bool is_float64array(const T& x) {
  using X = bare_t<T>;
  if constexpr (std::is_same_v<X, Float64Array>) return true;
  else if constexpr (is_optional_v<X>) return x && is_float64array(*x);
  else if constexpr (is_variant_v<X>) return std::visit([](const auto& a) { return is_float64array(a); }, x);
  else if constexpr (std::is_same_v<X, Value>) return x.template is<Float64Array>();
  else return false;
}

// ---------------------------------------------------------------------------------------------------------------
// Array.from, spread and array building

// The elements of anything iterable (or array-like), each cast to E
template <class E, class S>
std::vector<E> elements_of(const S& src, std::source_location loc) {
  using X = bare_t<S>;
  std::vector<E> out;
  if constexpr (std::is_same_v<X, Poison>) {
    throw Unsupported("poison value iterated");
  } else if constexpr (is_variant_v<X>) {
    return std::visit([&](const auto& a) { return elements_of<E>(a, loc); }, src);
  } else if constexpr (is_optional_v<X>) {
    if (!src) throw TypeError("undefined is not iterable");
    return elements_of<E>(*src, loc);
  } else if constexpr (std::is_same_v<X, String>) {
    // (for-of and spread iterate a string by code points)
    for (std::size_t i = 0; i < src.size();) {
      std::size_t len = utf8_len_at(src, i);
      out.push_back(cast<E>(src.substr(i, len), loc));
      i += len;
    }
  } else if constexpr (is_array_v<X>) {
    using XE = bare_t<typename X::value_type>;
    out.reserve(src.vec().size());
    constexpr bool numbers = std::is_same_v<XE, Value> && (std::is_same_v<E, double> || std::is_same_v<E, std::optional<double>>);
    bool blanks = false;
    if constexpr (numbers) blanks = blank_is_missing(src);
    for (const auto& e : src.vec()) {
      // (as in from_value: "" among numbers is a missing value, not Number(""))
      if constexpr (numbers) {
        if (blanks && e.template is<String>()) {
          if constexpr (std::is_same_v<E, double>) out.push_back(null_nan());
          else out.push_back(std::nullopt);
          continue;
        }
      }
      if constexpr (!is_optional_v<E> && !std::is_same_v<E, Value> && !std::is_same_v<E, Undefined>) {
        // (a hole of `new Array(n)`, or an element of `[]` typed by its use: the hole of E, as reading it gives in JS)
        if constexpr (std::is_same_v<XE, Undefined>) {
          out.push_back(hole<E>());
          continue;
        } else if constexpr (std::is_same_v<XE, Value>) {
          if (e.template is<Undefined>()) {
            out.push_back(hole<E>());
            continue;
          }
          // (a null among numbers is a missing value, not Number(null): a None in the column of survfit's weights was
          // a weight of 0, and the row stayed)
          if constexpr (std::is_same_v<E, double>) {
            if (e.template is<Null>()) {
              out.push_back(null_nan());
              continue;
            }
          }
        }
      }
      // (an empty optional element as a value is null, as to_value of the whole array gives: `Array.from(w as
      // ArrayLike<unknown>, (x) => x === null ? NaN : ...)` of a column with missing values, modelFrame.ts:167)
      if constexpr (std::is_same_v<E, Value> && is_optional_v<XE>) {
        if (!e) {
          out.push_back(Value(Null{}));
          continue;
        }
      }
      out.push_back(cast<E>(e, loc));
    }
  } else if constexpr (is_typed_array_v<X>) {
    const auto all = src.to_doubles();
    out.reserve(all.size());
    for (double e : all) out.push_back(cast<E>(e, loc));
  } else if constexpr (is_map_v<X>) {
    for (const auto& e : src.entries()) out.push_back(cast<E>(e, loc));
  } else if constexpr (is_set_v<X>) {
    for (const auto& e : src.values()) out.push_back(cast<E>(e, loc));
  } else if constexpr (is_tuple_v<X>) {
    std::apply([&](const auto&... e) { (out.push_back(cast<E>(e, loc)), ...); }, src);
  } else if constexpr (std::is_same_v<X, Value>) {
    if (src.template is<Array<Value>>()) return elements_of<E>(src.template as<Array<Value>>(), loc);
    if (src.template is<Float64Array>()) return elements_of<E>(src.template as<Float64Array>(), loc);
    if (src.template is<Uint8Array>()) return elements_of<E>(src.template as<Uint8Array>(), loc);
    if (src.template is<String>()) return elements_of<E>(src.template as<String>(), loc);
    throw TypeError(String("value is not iterable [") + value_kind(src) + "] at " + loc_str(loc));
  } else if constexpr (is_iter_v<X>) {
    for (const auto& e : src.rest()) out.push_back(cast<E>(e, loc));
  } else if constexpr (is_obj_v<X>) {
    // an array-like object ({ length: n }): n holes
    if constexpr (requires { src->length; }) {
      std::size_t n = index_of_number(cast<double>(src->length));
      return std::vector<E>(n == npos ? 0 : n, hole<E>());
    } else throw TypeError("object is not iterable");
  } else if constexpr (requires { std::begin(src); }) {
    for (const auto& e : src) out.push_back(cast<E>(e));
  } else {
    throw TypeError("value is not iterable");
  }
  return out;
}

// The element type the mapper of Array.from receives for a source
template <class X>
struct iter_elem {
  using type = Value;
};
template <class T>
struct iter_elem<Array<T>> {
  using type = T;
};
template <class S>
struct iter_elem<TypedArray<S>> {
  using type = double;
};
template <>
struct iter_elem<String> {
  using type = String;
};
template <class T>
struct iter_elem<Set<T>> {
  using type = T;
};
template <class K, class V>
struct iter_elem<Map<K, V>> {
  using type = std::tuple<K, V>;
};
template <class T, std::size_t N>
struct iter_elem<std::array<T, N>> {
  using type = T;
};
template <class T>
struct iter_elem<Opt<T>> : iter_elem<bare_t<T>> {};
template <class T>
struct iter_elem<Iter<T>> {
  using type = T;
};
template <class T>
struct iter_elem<js::Rc<T>> {
  using type = Undefined;
};

template <class E, class S>
Array<E> Array_from(const S& src) {
  return Array<E>(elements_of<E>(src));
}
template <class E, class S, class F>
Array<E> Array_from(const S& src, F f) {
  using X = bare_t<S>;
  std::vector<E> out;
  if constexpr (std::is_same_v<X, Poison> || std::is_same_v<bare_t<F>, Poison>) {
    throw Unsupported("poison value in Array.from");
  } else if constexpr (is_variant_v<X>) {
    return std::visit([&](const auto& a) { return Array_from<E>(a, f); }, src);
  } else {
    using SE = typename iter_elem<X>::type;
    auto items = elements_of<SE>(src);
    for (std::size_t i = 0; i < items.size(); ++i) {
      if constexpr (std::is_invocable_v<F&, const SE&, double>) out.push_back(cast<E>(f(items[i], static_cast<double>(i))));
      else if constexpr (std::is_invocable_v<F&, const SE&>) out.push_back(cast<E>(f(items[i])));
      else if constexpr (callable_params<F>::known && callable_params<F>::arity >= 2)
        out.push_back(cast<E>(f(cast<callable_param_t<F, 0>>(items[i]), static_cast<double>(i))));
      else out.push_back(cast<E>(f(cast<callable_param_t<F, 0>>(items[i]))));
    }
  }
  return Array<E>(std::move(out));
}
// Array.from({ length: n }, (_, i) => ...): the mapper's first argument is undefined
template <class E, class F>
Array<E> Array_from_length(double n, F f) {
  double len = js::fp::isnan(n) ? 0 : std::trunc(n);
  if (len < 0) len = 0;
  if (len > 4294967295.0) throw RangeError("Invalid array length");
  std::vector<E> out;
  out.reserve(static_cast<std::size_t>(len));
  for (double i = 0; i < len; ++i) {
    if constexpr (std::is_invocable_v<F&, Undefined, double>) out.push_back(cast<E>(f(undefined, i)));
    else if constexpr (std::is_invocable_v<F&, Value, double>) out.push_back(cast<E>(f(Value(), i)));
    else if constexpr (std::is_invocable_v<F&, double, double>) out.push_back(cast<E>(f(NaN, i)));
    else if constexpr (std::is_invocable_v<F&, Undefined>) out.push_back(cast<E>(f(undefined)));
    else out.push_back(cast<E>(f()));
  }
  return Array<E>(std::move(out));
}
template <class E>
Array<E> Array_from_length(double n) {
  double len = js::fp::isnan(n) ? 0 : std::max(0.0, std::trunc(n));
  if (len > 4294967295.0) throw RangeError("Invalid array length");
  return Array<E>(std::vector<E>(static_cast<std::size_t>(len), hole<E>()));
}

template <class X>
struct Spread {
  const X& x;
};
// concat(...xs): each element of xs as an argument of its own
template <class T, class X>
void append_spread(std::vector<T>& out, const Spread<X>& s) {
  for (const auto& e : elements_of<typename bare_t<X>::value_type>(s.x)) {
    if constexpr (is_array_v<bare_t<decltype(e)>>) for (const auto& v : e.vec()) out.push_back(cast<T>(v));
    else out.push_back(cast<T>(e));
  }
}
template <class X>
Spread<X> spread(const X& x) {
  return Spread<X>{x};
}
template <class T>
struct is_spread : std::false_type {};
template <class X>
struct is_spread<Spread<X>> : std::true_type {};
template <class E, class P>
void push_part(std::vector<E>& out, const P& part) {
  if constexpr (is_spread<P>::value) {
    auto items = elements_of<E>(part.x);
    out.insert(out.end(), items.begin(), items.end());
  } else {
    out.push_back(cast<E>(part));
  }
}
// [a, ...b, c] of element type E
template <class E, class... P>
Array<E> array_of(const P&... parts) {
  std::vector<E> out;
  (push_part<E>(out, parts), ...);
  return Array<E>(std::move(out));
}
// The same for generated code, as `array_lit<E>{a, spread(b), c}.a`: the elements of a braced list are evaluated from
// left to right, the arguments of a function in any order (the MSVC ABI: from the right; two reads of a cursor)
template <class E>
struct array_lit {
  Array<E> a;
  template <class... P>
  explicit array_lit(const P&... parts) : a(array_of<E>(parts...)) {}
};
// The test of `x ??= v`: undefined or null, or an element of an array that was never written (`side[i] ??= f(i)`)
template <class T>
bool is_unset(const T& x) {
  return is_nullish(x) || Array<T>::is_elem_hole(x);
}
// A union asserted to be an array (`x as readonly unknown[]`) before its kind is looked at: no array where it is a
// record, which the code then does not read
template <class V>
Array<Value> array_or_none(const V& v) {
  const Value x = to_value(v);
  return x.template is<Dict<Value>>() ? hole<Array<Value>>() : cast<Array<Value>>(v);
}
// xs.includes(v as T): v may be of another type than the elements (undefined asserted to be a string)
// set.has(v as T): v itself, which may be undefined or of another type at run time
template <class T, class V>
bool has_any(const Set<T>& s, const V& v) {
  if constexpr (std::is_same_v<T, Value>) return s.has(to_value(v));
  else {
    for (const auto& e : s.p_->index) if (seq(e.first, v)) return true;
    return false;
  }
}
template <class A, class V>
bool includes_any(const A& xs, const V& v) {
  for (const auto& e : xs.vec()) if (seq(e, v)) return true;
  return false;
}

// ---------------------------------------------------------------------------------------------------------------
// Object.keys / values / entries and for-in

template <class T>
Array<String> Object_keys(const T& x) {
  using X = bare_t<T>;
  if constexpr (is_dict_v<X>) return x.keys();
  else if constexpr (is_array_v<X> || is_typed_array_v<X>) {
    std::vector<String> k;
    for (std::size_t i = 0; i < x.size(); ++i) k.push_back(std::to_string(i));
    return Array<String>(std::move(k));
  } else if constexpr (is_optional_v<X>) {
    if (!x) throw TypeError("Cannot convert undefined or null to object");
    return Object_keys(*x);
  } else if constexpr (is_variant_v<X>) {
    return std::visit([](const auto& a) { return Object_keys(a); }, x);
  } else if constexpr (std::is_same_v<X, Value>) {
    if (x.template is<Dict<Value>>()) return x.template as<Dict<Value>>().keys();
    if (x.template is<Array<Value>>()) return Object_keys(x.template as<Array<Value>>());
    return Array<String>();
  } else if constexpr (is_obj_v<X>) {
    std::vector<String> k;
    if (x) {
      if constexpr (is_struct_v<typename X::element_type>) {
        x->js_fields([&](const char* name, const auto& m) {
          if (!is_undefined(m) && !(name[0] == '@' && is_symbol_key(name))) k.push_back(name);
        });
        for (const auto& e : x->js_extra_keys) if (!is_symbol_key(e)) k.push_back(e);
      }
    }
    return Array<String>(std::move(k));
  } else {
    return Array<String>();
  }
}

// ---------------------------------------------------------------------------------------------------------------
// Short-circuit operators that yield values: a ?? b, a || b, a && b

template <class R, class A, class F>
R nullish(const A& a, F&& b) {
  if (is_nullish(a)) return cast<R>(b());
  return cast<R>(a);
}
template <class R, class A, class F>
R logical_or(const A& a, F&& b) {
  if (truthy(a)) return cast<R>(a);
  return cast<R>(b());
}
template <class R, class A, class F>
R logical_and(const A& a, F&& b) {
  if (!truthy(a)) return cast<R>(a);
  return cast<R>(b());
}

// ---------------------------------------------------------------------------------------------------------------
// String methods (byte strings: exact for the ASCII text the library produces)

// (the indices of the string methods are UTF-16 code units: js_core.hpp's u16_* map them to bytes)
inline std::size_t u16_byte_of(const String& s, double units) {
  std::size_t n = u16_length(s);
  double v = js::fp::isnan(units) ? 0 : std::trunc(units);
  std::size_t k = static_cast<std::size_t>(std::min(std::max(v, 0.0), static_cast<double>(n)));
  return u16_to_byte(s, k);
}
inline String s_slice(const String& s, double start, Opt<double> end = std::nullopt) {
  std::size_t n = u16_length(s);
  std::size_t a = relative_index(start, n, 0);
  std::size_t b = end ? relative_index(*end, n, n) : n;
  if (b <= a) return String();
  std::size_t ba = u16_to_byte(s, a), bb = u16_to_byte(s, b);
  return s.substr(ba, bb - ba);
}
inline String s_substring(const String& s, double start, Opt<double> end = std::nullopt) {
  double n = static_cast<double>(u16_length(s));
  auto clampi = [&](double v) { return js::fp::isnan(v) ? 0.0 : std::min(std::max(std::trunc(v), 0.0), n); };
  double a = clampi(start), b = end ? clampi(*end) : n;
  if (a > b) std::swap(a, b);
  std::size_t ba = u16_to_byte(s, static_cast<std::size_t>(a)), bb = u16_to_byte(s, static_cast<std::size_t>(b));
  return s.substr(ba, bb - ba);
}
inline double s_indexOf(const String& s, const String& t, double from = 0) {
  auto p = s.find(t, u16_byte_of(s, std::max(0.0, from)));
  return p == String::npos ? -1 : static_cast<double>(byte_to_u16(s, p));
}
inline double s_lastIndexOf(const String& s, const String& t) {
  auto p = s.rfind(t);
  return p == String::npos ? -1 : static_cast<double>(byte_to_u16(s, p));
}
inline bool s_includes(const String& s, const String& t, double from = 0) {
  return s.find(t, u16_byte_of(s, std::max(0.0, js::fp::isnan(from) ? 0 : from))) != String::npos;
}
inline bool s_startsWith(const String& s, const String& t, double pos = 0) {
  std::size_t p = u16_byte_of(s, pos);
  return s.compare(p, t.size(), t) == 0;
}
inline bool s_endsWith(const String& s, const String& t, Opt<double> endPos = std::nullopt) {
  std::size_t end = endPos ? u16_byte_of(s, *endPos) : s.size();
  return end >= t.size() && s.compare(end - t.size(), t.size(), t) == 0;
}
inline String s_toUpperCase(String s) {
  for (auto& c : s) c = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
  return s;
}
inline String s_toLowerCase(String s) {
  for (auto& c : s) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
  return s;
}
// String.prototype.normalize: on the code points of the UTF-16 view (a lone surrogate kept as itself), by libunicode
// (js_unicode.cpp). An ASCII string is its own normal form in all four.
inline std::vector<std::uint32_t> normal_form(const String& s, int f) {
  const std::u16string u = u16_of(s);
  std::vector<std::uint32_t> cp;
  cp.reserve(u.size());
  for (std::size_t i = 0; i < u.size(); ++i) {
    const char16_t c = u[i];
    if (c >= 0xD800 && c < 0xDC00 && i + 1 < u.size() && u[i + 1] >= 0xDC00 && u[i + 1] < 0xE000) {
      cp.push_back(0x10000 + ((static_cast<std::uint32_t>(c) - 0xD800) << 10) + (u[i + 1] - 0xDC00));
      ++i;
    } else cp.push_back(c);
  }
  std::vector<std::uint32_t> out;
  if (!utf::normalize(cp.data(), cp.size(), f, out)) throw RangeError("Invalid string length");
  return out;
}
inline String s_normalize(const String& s, const String& form = "NFC") {
  const int f = form == "NFC" ? 0 : form == "NFD" ? 1 : form == "NFKC" ? 2 : form == "NFKD" ? 3 : -1;
  if (f < 0) throw RangeError("The normalization form should be one of NFC, NFD, NFKC, NFKD.");
  if (utf::is_ascii(s.data(), s.size())) return s;
  const std::vector<std::uint32_t> out = normal_form(s, f);
  std::u16string r;
  r.reserve(out.size());
  for (std::uint32_t c : out) {
    if (c >= 0x10000) {
      c -= 0x10000;
      r.push_back(static_cast<char16_t>(0xD800 + (c >> 10)));
      r.push_back(static_cast<char16_t>(0xDC00 + (c & 0x3FF)));
    } else r.push_back(static_cast<char16_t>(c));
  }
  return utf8_of(r.data(), r.size());
}
// a.localeCompare(b, "en"): ICU's root order (js_unicode.cpp)
inline double s_localeCompare(const String& a, const String& b, const String& = "en") {
  return a == b ? 0 : utf::collate(normal_form(a, 1), normal_form(b, 1));
}
// JS's WhiteSpace and LineTerminator, as trim and StringToNumber strip them: the ASCII ones and U+00A0, U+1680,
// U+2000-200A, U+2028, U+2029, U+202F, U+205F, U+3000, U+FEFF (readCsv's "　12", an ideographic space, is 12)
inline bool js_space_cp(std::uint32_t c) {
  return c == 0x20 || (c >= 0x09 && c <= 0x0D) || c == 0xA0 || c == 0x1680 || (c >= 0x2000 && c <= 0x200A) || c == 0x2028 ||
         c == 0x2029 || c == 0x202F || c == 0x205F || c == 0x3000 || c == 0xFEFF;
}
// The code point of the UTF-8 sequence at s[i] (n bytes)
inline std::uint32_t utf8_cp_at(const String& s, std::size_t i, std::size_t n) {
  const auto u = [&](std::size_t k) { return static_cast<unsigned char>(s[i + k]); };
  if (n == 1) return u(0);
  if (n == 2) return ((u(0) & 0x1F) << 6) | (u(1) & 0x3F);
  if (n == 3) return ((u(0) & 0x0F) << 12) | ((u(1) & 0x3F) << 6) | (u(2) & 0x3F);
  return ((u(0) & 0x07) << 18) | ((u(1) & 0x3F) << 12) | ((u(2) & 0x3F) << 6) | (u(3) & 0x3F);
}
inline String s_trim(const String& s) {
  std::size_t a = 0, b = s.size();
  while (a < b) {
    const std::size_t n = std::min(utf8_len_at(s, a), b - a);
    if (!js_space_cp(utf8_cp_at(s, a, n))) break;
    a += n;
  }
  while (b > a) {
    std::size_t k = b - 1;
    while (k > a && (static_cast<unsigned char>(s[k]) & 0xC0) == 0x80) --k;  // (the start of the last character)
    if (!js_space_cp(utf8_cp_at(s, k, std::min(utf8_len_at(s, k), b - k)))) break;
    b = k;
  }
  return s.substr(a, b - a);
}
inline String s_repeat(const String& s, double n) {
  String out;
  for (double i = 0; i < n; ++i) out += s;
  return out;
}
// The padding of padStart / padEnd: `fill` repeated to exactly `units` code units
inline String s_padding(std::size_t units, const String& fill) {
  if (fill.empty() || units == 0) return String();
  String pad;
  std::size_t fu = u16_length(fill);
  while (u16_length(pad) < units) pad += fill;
  if (u16_length(pad) > units) pad = pad.substr(0, u16_to_byte(pad, units));
  (void)fu;
  return pad;
}
inline String s_padStart(const String& s, double len, const String& fill = " ") {
  std::size_t n = u16_length(s);
  if (js::fp::isnan(len) || len <= static_cast<double>(n)) return s;
  return s_padding(static_cast<std::size_t>(len) - n, fill) + s;
}
inline String s_padEnd(const String& s, double len, const String& fill = " ") {
  std::size_t n = u16_length(s);
  if (js::fp::isnan(len) || len <= static_cast<double>(n)) return s;
  return s + s_padding(static_cast<std::size_t>(len) - n, fill);
}
inline Array<String> s_split(const String& s, const String& sep) {
  std::vector<String> out;
  if (sep.empty()) {
    // (into code units: an astral character gives its two surrogate halves, as in JS)
    for (std::size_t i = 0; i < s.size();) {
      std::size_t len = utf8_len_at(s, i);
      if (len == 4) {
        out.push_back(u16_unit_string(s, {i, false}));
        out.push_back(u16_unit_string(s, {i, true}));
      } else out.push_back(s.substr(i, len));
      i += len;
    }
    return Array<String>(std::move(out));
  }
  std::size_t a = 0, p;
  while ((p = s.find(sep, a)) != String::npos) {
    out.push_back(s.substr(a, p - a));
    a = p + sep.size();
  }
  out.push_back(s.substr(a));
  return Array<String>(std::move(out));
}
inline String s_replace(const String& s, const String& from, const String& to) {
  auto p = s.find(from);
  if (p == String::npos) return s;
  return s.substr(0, p) + to + s.substr(p + from.size());
}
inline String s_replaceAll(const String& s, const String& from, const String& to) {
  if (from.empty()) return s;
  String out;
  std::size_t a = 0, p;
  while ((p = s.find(from, a)) != String::npos) {
    out += s.substr(a, p - a) + to;
    a = p + from.size();
  }
  return out + s.substr(a);
}
inline String s_charAt(const String& s, double i) { return get(s, i); }
inline double s_charCodeAt(const String& s, double i) {
  std::size_t k = index_of_number(i);
  if (k == npos) return NaN;
  U16Pos p = u16_locate(s, k);
  return p.byte < s.size() ? u16_unit_at(s, p) : NaN;
}
inline Opt<String> s_at(const String& s, double i) {
  double n = static_cast<double>(u16_length(s));
  double k = std::trunc(js::fp::isnan(i) ? 0 : i);
  if (k < 0) k += n;
  return get_opt(s, k);
}

inline double Number_parseFloat(const String& s) {
  String t = s_trim(s);
  if (t.rfind("Infinity", 0) == 0 || t.rfind("+Infinity", 0) == 0) return Infinity;
  if (t.rfind("-Infinity", 0) == 0) return -Infinity;
  double v = 0;
  auto r = parse_double(t.data(), t.data() + t.size(), v);
  if (r.ec != std::errc()) return NaN;
  return v;
}

}  // namespace js

namespace js {

// ---------------------------------------------------------------------------------------------------------------
// Helpers used by the generated statements

// A destructuring or parameter default: the default applies only to undefined (not to null)
template <class R, class A, class F>
R defaulted(const A& a, F&& dflt) {
  if (is_undefined(a)) return cast<R>(dflt());
  return cast<R>(a);
}

// A caught exception (catch (e)): its name and message, and the exception itself for a rethrow
struct Caught {
  String name = "Error";
  String message;
  std::vector<String> bases;
  js::Rc<void> obj;
  const std::type_info* obj_type = nullptr;
  Value (*obj_value)(const js::Rc<void>&) = nullptr;
  std::exception_ptr ptr;
  void take(const Error& e) {
    name = e.name;
    message = e.message;
    bases = e.bases;
    obj = e.obj;
    obj_type = e.obj_type;
    obj_value = e.obj_value;
  }
  static Caught current() {
    Caught c;
    c.ptr = std::current_exception();
    try {
      std::rethrow_exception(c.ptr);
    } catch (const Error& e) {
      c.take(e);
    } catch (const std::exception& e) {
      c.message = e.what();
    } catch (...) {
    }
    return c;
  }
};
[[noreturn]] inline void rethrow(const Caught& c) { std::rethrow_exception(c.ptr); }
// e === obj for a caught error: the object thrown itself
template <class S>
bool seq(const Caught& c, const js::Rc<S>& o) {
  return o && c.obj && c.obj.get() == static_cast<const void*>(o.get());
}
template <class S>
bool seq(const js::Rc<S>& o, const Caught& c) {
  return seq(c, o);
}
inline String to_string(const Caught& c) { return c.name + ": " + c.message; }
// e instanceof X for a caught error: X is in its class chain (an error renamed by `this.name = ...` keeps its chain)
inline bool is_error(const Caught& c, const String& name) {
  return name == "Error" || c.name == name || std::find(c.bases.begin(), c.bases.end(), name) != c.bases.end();
}
// throw x: the exception for a value. An instance of a program class extending an Error (js_error_bases) is thrown as
// a js::Error with its name, message and class chain, carrying the instance for `e.field` after `instanceof`
template <class T>
Error thrown(const T& x) {
  using X = bare_t<T>;
  if constexpr (is_obj_v<X>) {
    using S = typename X::element_type;
    if constexpr (requires { S::js_error_bases; }) {
      if (!x) throw TypeError("Cannot convert null to an error");
      Error e(cast<String>(x->message), cast<String>(x->name));
      e.bases.clear();
      for (const char* b : S::js_error_bases) e.bases.push_back(b);
      e.obj = x;
      e.obj_type = &typeid(S);
      e.obj_value = [](const js::Rc<void>& p) { return to_value(js::static_pointer_cast<S>(p)); };
      return e;
    } else if constexpr (is_struct_v<S>) {
      // (an object that is not an error: kept, for a catch that compares it, `e === EVAL_AT`)
      Error e(to_string(x));
      if (x) {
        e.obj = x;
        e.obj_type = &typeid(S);
        e.obj_value = [](const js::Rc<void>& p) { return to_value(js::static_pointer_cast<S>(p)); };
      }
      return e;
    } else return Error(to_string(x));
  } else if constexpr (std::is_base_of_v<Error, X>) return x;
  else if constexpr (std::is_same_v<X, Caught>) rethrow(x);
  else if constexpr (std::is_same_v<X, Value>) {
    // (a caught error kept in an `unknown` variable is {name, message} (to_value(Caught)): thrown again as that error)
    if (x.template is<Dict<Value>>()) {
      const auto& d = x.template as<Dict<Value>>();
      const auto msg = d.get_opt("message");
      const auto name = d.get_opt("name");
      if (msg && msg->template is<String>()) return Error(msg->template as<String>(), name && name->template is<String>() ? name->template as<String>() : String("Error"));
    }
    return Error(to_string(x));
  }
  else return Error(to_string(x));
}
// e.constructor === Error: the exact class (a caught error carries the name it was thrown with)
inline bool error_class_is(const Caught& c, const String& name) { return c.name == name; }
template <class T>
bool error_class_is(const T&, const String&) {
  return false;
}
// (x, c): the value of c after x was evaluated (Object.isExtensible(x) is true for every object here)
template <class T, class C>
C seq_value(const T&, C c) {
  return c;
}
// x instanceof T for a library or program type: whether the value's type (through optionals, unions and Value) is Tag
struct tag_map {};
struct tag_set {};
struct tag_array {};
template <class Tag, class T>
bool instance_of(const T& x) {
  using X = bare_t<T>;
  if constexpr (is_optional_v<X>) return x && instance_of<Tag>(*x);
  else if constexpr (is_variant_v<X>) return std::visit([](const auto& a) { return instance_of<Tag>(a); }, x);
  else if constexpr (std::is_same_v<X, Value>) {
    if constexpr (std::is_same_v<Tag, tag_array>) return x.template is<Array<Value>>();
    else if constexpr (std::is_same_v<Tag, Float64Array>) return x.template is<Float64Array>();
    else if constexpr (std::is_same_v<Tag, Uint8Array>) return x.template is<Uint8Array>();
    else return false;
  } else if constexpr (std::is_same_v<Tag, tag_map>) return is_map_v<X>;
  else if constexpr (std::is_same_v<Tag, tag_set>) return is_set_v<X>;
  else if constexpr (std::is_same_v<Tag, tag_array>) return is_array_v<X> || is_std_array_v<X> || is_tuple_v<X>;
  else if constexpr (is_obj_v<Tag> && is_obj_v<X>) {
    if (!x) return false;
    if constexpr (std::is_same_v<Tag, X>) return true;
    else if constexpr (std::is_base_of_v<typename Tag::element_type, typename X::element_type>) return true;
    else return false;
  } else return std::is_same_v<Tag, X>;
}
template <class T>
bool is_error(const T&, const String&) {
  return false;
}

// try { } finally { }: runs the finally block on every exit of the scope
struct Finally {
  std::function<void()> f;
  explicit Finally(std::function<void()> g) : f(std::move(g)) {}
  ~Finally() noexcept(false) { f(); }
};

// {...src} into a struct: the fields of src with the same names
template <bool Spread, class D, class S>
void assign_fields(const Obj<D>& dst, const S& src, std::source_location loc) {
  if constexpr (is_obj_v<S>) {
    using SS = typename bare_t<S>::element_type;
    if constexpr (is_struct_v<SS>) {
      if (!src) return;
      if constexpr (has_methods<SS>::value) {
        src->js_methods([&](const char* mk, const auto& fn) {
          dst->js_fields([&](const char* dk, auto& dv) {
            using DV = bare_t<decltype(dv)>;
            if constexpr (is_function_v<DV>) {
              if (std::strcmp(mk, dk) == 0) dv = cast<DV>(fn, loc);
            }
          });
        });
      }
      // (also for the same struct type: a whole-object copy would reset the fields already set from another spread)
      // (a model without one of its terms, `{ ...s, terms }`, had the whole model's cached layout: confintLmer's limits)
      auto kept = [&](const auto& key) {
        if constexpr (Spread && has_hidden<SS>::value) return std::find(src->js_hidden.begin(), src->js_hidden.end(), key) == src->js_hidden.end();
        else return true;
      };
      src->js_fields([&](const char* sk, const auto& sv) {
        if (is_undefined(sv) || !kept(sk)) return;
        bool found = false;
        dst->js_fields([&](const char* dk, auto& dv) {
          if (std::strcmp(sk, dk) == 0) {
            found = true;
            dv = cast<bare_t<decltype(dv)>>(sv, loc);
          }
        });
        if (!found) {
          // (a field the destination type lacks: kept as an extra key, so that a cast to a wider type finds it:
          // Object.assign(fit, { formula }) read back as CoxphFormulaResult)
          if (std::find(dst->js_extra_keys.begin(), dst->js_extra_keys.end(), sk) == dst->js_extra_keys.end()) dst->js_extra_keys.push_back(sk);
          if constexpr (has_extra<D>::value) {
            try {
              dst->js_extra.ref(sk) = to_value(sv, loc);
            } catch (const Unsupported&) {
            }
          }
        }
      });
      if constexpr (!Spread && has_hidden<SS>::value && has_hidden<D>::value) {
        for (const auto& k : src->js_hidden)
          if (std::find(dst->js_hidden.begin(), dst->js_hidden.end(), k) == dst->js_hidden.end()) dst->js_hidden.push_back(k);
      }
      if constexpr (has_extra<SS>::value) {
        for (const auto& k : src->js_extra.keys()) {
          if (!kept(k)) continue;
          const Value& sv = src->js_extra.get(k);
          bool found = false;
          dst->js_fields([&](const char* dk, auto& dv) {
            if (!found && k == dk) {
              found = true;
              try {
                dv = cast<bare_t<decltype(dv)>>(sv, loc);
              } catch (const TypeError&) {
              }
            }
          });
          if (!found) {
            if (std::find(dst->js_extra_keys.begin(), dst->js_extra_keys.end(), k) == dst->js_extra_keys.end()) dst->js_extra_keys.push_back(k);
            if constexpr (has_extra<D>::value) dst->js_extra.ref(k) = sv;
          }
        }
      }
    }
  } else if constexpr (is_optional_v<S>) {
    if (src) assign_fields<Spread>(dst, *src, loc);
  } else if constexpr (is_variant_v<S>) {
    std::visit([&](const auto& a) { assign_fields<Spread>(dst, a, loc); }, src);
  } else if constexpr (is_dict_v<S>) {
    for (const auto& k : src.keys()) {
      const auto& sv = src.get(k);
      if (is_undefined(sv)) continue;
      bool found = false;
      dst->js_fields([&](const char* dk, auto& dv) {
        if (k == dk) {
          dv = cast<bare_t<decltype(dv)>>(sv, loc);
          found = true;
        }
      });
      if (!found) {
        if (std::find(dst->js_extra_keys.begin(), dst->js_extra_keys.end(), k) == dst->js_extra_keys.end()) dst->js_extra_keys.push_back(k);
        if constexpr (has_extra<D>::value) dst->js_extra.ref(k) = to_value(sv, loc);
      }
    }
  } else if constexpr (std::is_same_v<S, Value>) {
    if (src.template is<Dict<Value>>()) assign_fields(dst, src.template as<Dict<Value>>(), loc);
    else if (!src.template is<Undefined>() && !src.template is<Null>()) throw Unsupported(String("object spread of a ") + value_kind(src));
  } else if constexpr (std::is_same_v<S, Undefined> || std::is_same_v<S, Null> || std::is_arithmetic_v<S> || std::is_same_v<S, String>) {
    // a primitive spreads nothing ({ ...(cond && obj) } with cond false)
  } else {
    throw Unsupported(String("object spread of this type [") + typeid(S).name() + "]");
  }
}

// The fields of each element of an array converted to another struct type (src), written back to the element of the
// array it was converted from (dst), by position: an array given to a function that writes its elements' fields
template <class D, class S>
void assign_element_fields(const Array<Obj<D>>& dst, const Array<Obj<S>>& src, std::source_location loc = std::source_location::current()) {
  const std::size_t n = std::min(dst.vec().size(), src.vec().size());
  for (std::size_t i = 0; i < n; ++i) {
    if (dst.vec()[i] && src.vec()[i]) assign_fields(dst.vec()[i], src.vec()[i], loc);
  }
}

// Array.isArray of a dynamic value (an `unknown` argument)
inline bool Array_isArray(const Value& v) { return v.is<Array<Value>>(); }
// [..].flat() of dynamic values: those that are arrays spread, one level
inline Array<Value> flat_values(const Array<Value>& a) {
  Array<Value> out;
  for (const auto& e : a.vec()) {
    if (e.is<Array<Value>>()) {
      const auto& in = e.as<Array<Value>>().vec();
      out.vec().insert(out.vec().end(), in.begin(), in.end());
    } else out.vec().push_back(e);
  }
  return out;
}

// Property of a dynamic value
// The named properties of an array (made on demand), and a pointer to them if any
template <class T>
Dict<Value>& array_props(const Array<T>& a) {
  if (!a.p_->props) a.p_->props = js::make_rc<Dict<Value>>();
  return *js::static_pointer_cast<Dict<Value>>(a.p_->props);
}
template <class T>
const Dict<Value>* array_props_if(const Array<T>& a) {
  return a.p_->props ? static_cast<const Dict<Value>*>(a.p_->props.get()) : nullptr;
}

// A symbol key (attachState's "@@symbol:rstats.js:..."): a hidden property of a record
inline bool hidden_key(const String& k) { return k.compare(0, 9, "@@symbol:") == 0; }
template <class T>
Dict<Value>& dict_props(const Dict<T>& d) {
  if (!d.p_->props) d.p_->props = js::make_rc<Dict<Value>>();
  return *js::static_pointer_cast<Dict<Value>>(d.p_->props);
}

inline Value prop(const Value& v, const String& key, std::source_location loc = std::source_location::current()) {
  if (v.is<Dict<Value>>()) {
    const auto& d = v.as<Dict<Value>>();
    if (hidden_key(key) && !d.has(key)) return d.p_->props ? static_cast<const Dict<Value>*>(d.p_->props.get())->get(key) : Value();
    return d.get(key);
  }
  if (v.is<Array<Value>>()) {
    if (const Dict<Value>* p = array_props_if(v.as<Array<Value>>()); p && p->has(key)) return p->get(key);
  }
  if (key == "length") {
    if (v.is<Array<Value>>()) return v.as<Array<Value>>().length();
    if (v.is<String>()) return static_cast<double>(v.as<String>().size());
    if (v.is<Float64Array>()) return v.as<Float64Array>().length();
    if (v.is<Uint8Array>()) return v.as<Uint8Array>().length();
  }
  if (v.is<Uint8Array>() || v.is<Float64Array>()) {
    if (key == "byteLength") return v.is<Uint8Array>() ? v.as<Uint8Array>().byteLength() : v.as<Float64Array>().byteLength();
    if (key == "byteOffset") return v.is<Uint8Array>() ? v.as<Uint8Array>().byteOffset() : v.as<Float64Array>().byteOffset();
  }
  if (v.is<Undefined>() || v.is<Null>())
    throw TypeError("Cannot read properties of " + String(v.is<Null>() ? "null" : "undefined") + " (reading '" + key + "') at " + loc_str(loc));
  return Value();
}
// v?.key
inline Value opt_prop(const Value& v, const String& key) {
  return v.is<Undefined>() || v.is<Null>() ? Value() : prop(v, key);
}
inline Value prop(const Value& v, double i, std::source_location loc = std::source_location::current());
// The groups of a match (re.exec(s), a record here) as the array that it is in JS
inline Array<String> match_groups(const Value& m) {
  std::vector<String> out;
  const double n = cast<double>(prop(m, String("length")));
  for (double i = 0; i < n; ++i) {
    const Value g = prop(m, i);
    out.push_back(g.is<String>() ? g.as<String>() : String());
  }
  return Array<String>(std::move(out));
}
inline Value prop(const Value& v, double i, std::source_location loc) {
  if (v.is<Array<Value>>()) return v.as<Array<Value>>().get(i);
  if (v.is<Float64Array>()) return v.as<Float64Array>().get(i);
  if (v.is<Uint8Array>()) return v.as<Uint8Array>().get(i);
  return prop(v, to_string(i), loc);
}

// The abstract relational comparison (<, >, <=, >=) of values that are not both numbers nor both strings: two
// strings compare by code unit, anything else as numbers
template <class T>
std::variant<double, String> rel_prim(const T& x);
inline double rel_num(const std::variant<double, String>& p);
template <class A, class B>
bool rel_lt(const A& a, const B& b) {
  auto x = rel_prim(a), y = rel_prim(b);
  if (x.index() == 1 && y.index() == 1) return std::get<1>(x) < std::get<1>(y);
  return rel_num(x) < rel_num(y);
}
template <class A, class B>
bool rel_gt(const A& a, const B& b) {
  return rel_lt(b, a);
}
template <class A, class B>
bool rel_le(const A& a, const B& b) {
  auto x = rel_prim(a), y = rel_prim(b);
  if (x.index() == 1 && y.index() == 1) return std::get<1>(x) <= std::get<1>(y);
  return rel_num(x) <= rel_num(y);
}
template <class A, class B>
bool rel_ge(const A& a, const B& b) {
  return rel_le(b, a);
}

// Number(x) and the unary plus
inline double to_number(const String& s) {
  String t = s_trim(s);
  if (t.empty()) return 0;
  if (t == "Infinity" || t == "+Infinity") return Infinity;
  if (t == "-Infinity") return -Infinity;
  // 0x / 0o / 0b: an unsigned integer of that base (no sign, no fraction)
  if (t.size() > 2 && t[0] == '0' && (t[1] == 'x' || t[1] == 'X' || t[1] == 'o' || t[1] == 'O' || t[1] == 'b' || t[1] == 'B')) {
    const int base = (t[1] == 'x' || t[1] == 'X') ? 16 : (t[1] == 'o' || t[1] == 'O') ? 8 : 2;
    double v = 0;
    for (std::size_t i = 2; i < t.size(); ++i) {
      const char c = t[i];
      int d = c >= '0' && c <= '9' ? c - '0' : c >= 'a' && c <= 'f' ? c - 'a' + 10 : c >= 'A' && c <= 'F' ? c - 'A' + 10 : 99;
      if (d >= base) return NaN;
      v = v * base + d;
    }
    return v;
  }
  // (only digits, a sign, a point and an exponent: from_chars also takes "inf", "nan" and "infinity", which are NaN)
  for (char c : t)
    if (!((c >= '0' && c <= '9') || c == '.' || c == 'e' || c == 'E' || c == '+' || c == '-')) return NaN;
  double v = 0;
  const char* b = t.data();
  if (*b == '+') ++b;
  auto r = parse_double(b, t.data() + t.size(), v);
  if (r.ptr != t.data() + t.size()) return NaN;
  if (r.ec == std::errc::result_out_of_range) return std::strtod(std::string(t).c_str(), nullptr);  // (Infinity, or 0)
  if (r.ec != std::errc()) return NaN;
  return v;
}
template <class T>
double to_number(const T& x) {
  using X = bare_t<T>;
  if constexpr (std::is_same_v<X, String>) return to_number(static_cast<const String&>(x));
  else if constexpr (std::is_same_v<X, Value>) {
    if (x.template is<String>()) return to_number(x.template as<String>());
    return from_value<double>(x);
  } else if constexpr (is_variant_v<X>) return std::visit([](const auto& a) { return to_number(a); }, x);
  else if constexpr (is_optional_v<X>) return x ? to_number(*x) : NaN;
  else if constexpr (std::is_same_v<X, Undefined>) return NaN;
  else if constexpr (std::is_same_v<X, Null>) return 0.0;
  else if constexpr (std::is_same_v<X, bool>) return x ? 1.0 : 0.0;
  else return cast<double>(x);
}
template <class T>
std::variant<double, String> rel_prim(const T& x) {
  using X = bare_t<T>;
  if constexpr (std::is_same_v<X, String>) return x;
  else if constexpr (is_variant_v<X>) return std::visit([](const auto& a) { return rel_prim(a); }, x);
  else if constexpr (std::is_same_v<X, Value>) return std::visit([](const auto& a) { return rel_prim(a); }, x.v);
  else if constexpr (is_optional_v<X>) return x ? rel_prim(*x) : std::variant<double, String>(NaN);
  else return to_number(x);
}
inline double rel_num(const std::variant<double, String>& p) {
  return p.index() == 1 ? to_number(std::get<1>(p)) : std::get<0>(p);
}

// Number.isNaN etc. of a value that may not be a number: false unless it is one
template <class T>
bool Number_isNaN_value(const T& x) {
  return is_number(x) && js::fp::isnan(cast<double>(x));
}
template <class T>
bool Number_isFinite_value(const T& x) {
  return is_number(x) && js::fp::isfinite(cast<double>(x));
}
template <class T>
bool Number_isInteger_value(const T& x) {
  return is_number(x) && Number::isInteger(cast<double>(x));
}
template <class T>
bool Number_isSafeInteger_value(const T& x) {
  return is_number(x) && Number::isSafeInteger(cast<double>(x));
}

// Math.max(...v) / Math.min(...v)
template <class S>
double Math_max_of(const S& v) {
  double r = -Infinity;
  bool nan = false;
  for (double x : elements_of<double>(v)) {
    if (js::fp::isnan(x)) nan = true;
    else r = Math::max(r, x);
  }
  return nan ? NaN : r;
}
template <class S>
double Math_min_of(const S& v) {
  double r = Infinity;
  bool nan = false;
  for (double x : elements_of<double>(v)) {
    if (js::fp::isnan(x)) nan = true;
    else r = Math::min(r, x);
  }
  return nan ? NaN : r;
}

template <class T>
Array<Value> Object_values(const T& x) {
  Array<Value> out;
  Value v = to_value(x);
  for (const auto& k : Object_keys(v)) out.vec().push_back(prop(v, k));
  return out;
}
template <class T>
Array<Value> Object_entries(const T& x) {
  Array<Value> out;
  Value v = to_value(x);
  for (const auto& k : Object_keys(v)) out.vec().push_back(Value(Array<Value>{Value(k), prop(v, k)}));
  return out;
}

}  // namespace js

namespace js {
// ArrayBuffer.isView
template <class T>
bool is_typed_array(const T& x) {
  using X = bare_t<T>;
  if constexpr (is_typed_array_v<X>) return true;
  else if constexpr (is_optional_v<X>) return x && is_typed_array(*x);
  else if constexpr (is_variant_v<X>) return std::visit([](const auto& a) { return is_typed_array(a); }, x);
  else if constexpr (std::is_same_v<X, Value>) return x.template is<Float64Array>() || x.template is<Uint8Array>();
  else return false;
}
template <class T>
struct typed_tag;
template <class S>
struct typed_tag<TypedArray<S>> {
  using type = S;
};
}  // namespace js

namespace js {
// x.toString(radix) of an integer number or a BigInt
inline String to_string_radix(const BigInt& b, double radix) {
  if (radix == 10) return b.to_string();
  if (radix != 2 && radix != 16 && radix != 8) throw Unsupported("BigInt toString radix");
  int bits = radix == 2 ? 1 : radix == 8 ? 3 : 4;
  if (b.is_zero()) return "0";
  String out;
  std::size_t L = b.bit_length();
  for (std::size_t i = 0; i < L; i += bits) {
    int d = 0;
    for (int k = bits - 1; k >= 0; --k) d = d * 2 + (b.bit(i + k) ? 1 : 0);
    out.insert(out.begin(), "0123456789abcdef"[d]);
  }
  while (out.size() > 1 && out[0] == '0') out.erase(0, 1);
  return (b.neg ? "-" : "") + out;
}
inline String to_string_radix(double x, double radix) {
  if (radix == 10) return to_string(x);
  if (!js::fp::isfinite(x) || std::trunc(x) != x) throw Unsupported("toString(radix) of a non-integer");
  return to_string_radix(BigInt::from_number(x), radix);
}
}  // namespace js

namespace js {
// Property of any value, through its dynamic form
template <class T, class K>
Value prop(const T& x, const K& key, std::source_location loc = std::source_location::current()) {
  if constexpr (std::is_same_v<bare_t<T>, Poison>) throw Unsupported("property of an unsupported value");
  // (the key as a String or a double, so that a string literal does not select this template again)
  else if constexpr (std::is_arithmetic_v<bare_t<K>>) return prop(to_value(x), static_cast<double>(key), loc);
  else return prop(to_value(x), String(key), loc);
}
inline String to_string(const Value& v) {
  return std::visit([](const auto& a) -> String {
    using A = bare_t<decltype(a)>;
    if constexpr (std::is_same_v<A, Dict<Value>>) return "[object Object]";
    else return to_string(a);
  }, v.v);
}
template <class T>
String to_string(const Obj<T>& o) {
  return o ? String("[object Object]") : String("null");
}
template <class T, std::size_t N>
String to_string(const std::array<T, N>& a) {
  String out;
  for (std::size_t i = 0; i < N; ++i) out += (i ? "," : "") + to_string(a[i]);
  return out;
}
template <class... T>
String to_string(const std::tuple<T...>& t) {
  String out;
  std::size_t i = 0;
  std::apply([&](const auto&... e) { ((out += (i++ ? "," : "") + to_string(e)), ...); }, t);
  return out;
}
inline String to_string(Poison) { throw Unsupported("string of an unsupported value"); }
inline String to_string(const Opaque&) { return "function () { [native code] }"; }
// The remaining types
template <class T>
String to_string(const T& x) {
  using X = bare_t<T>;
  if constexpr (std::is_same_v<X, Undefined>) return "undefined";
  else if constexpr (std::is_same_v<X, Null>) return "null";
  else if constexpr (is_optional_v<X>) return x ? to_string(*x) : String("undefined");
  else if constexpr (is_variant_v<X>) return std::visit([](const auto& a) -> String { return to_string(a); }, x);
  else if constexpr (std::is_arithmetic_v<X>) return to_string(static_cast<double>(x));
  else if constexpr (is_function_v<X>) return "function () { [native code] }";
  else if constexpr (is_dict_v<X>) return "[object Object]";
  else if constexpr (is_map_v<X>) return "[object Map]";
  else if constexpr (is_set_v<X>) return "[object Set]";
  else if constexpr (std::is_same_v<X, BigInt>) return x.to_string();
  else return "[object Object]";
}

// The global object: there is none in the C++ port, so every property of it is undefined until set. (A function:
// an inline variable is not guaranteed to be initialized before the module-level variables of _unity.cpp)
inline Value& globalThis() {
  static Value v = Value(Dict<Value>());
  return v;
}

// ---------------------------------------------------------------------------------------------------------------
// `key in x`, Object.hasOwn: whether x has the property (a struct field that is not undefined, or a record key)

// A key of a struct object given the value undefined (`{ start: undefined }`): kept among its extra keys, where `in`
// finds it (the field alone reads as missing)
template <class S>
void note_key(const Obj<S>& o, const String& key) {
  if constexpr (requires { o->js_extra_keys; }) {
    if (o && std::find(o->js_extra_keys.begin(), o->js_extra_keys.end(), key) == o->js_extra_keys.end()) o->js_extra_keys.push_back(key);
  }
}
template <class X>
bool has_in(const X& x, const String& key) {
  using T = bare_t<X>;
  if constexpr (std::is_same_v<T, Poison>) throw Unsupported("poison value in `in`");
  else if constexpr (is_optional_v<T>) {
    if (!x) throw TypeError("Cannot use 'in' operator to search for '" + key + "' in undefined");
    return has_in(*x, key);
  } else if constexpr (is_variant_v<T>) return std::visit([&](const auto& a) { return has_in(a, key); }, x);
  else if constexpr (is_dict_v<T>) return x.has(key);
  else if constexpr (is_map_v<T> || is_set_v<T>) return key == "size";
  else if constexpr (is_array_v<T> || is_typed_array_v<T>) {
    if (key == "length") return true;
    std::size_t k = index_of_number(to_number(key));
    return k != npos && k < x.size();
  } else if constexpr (std::is_same_v<T, Value>) {
    if (x.template is<Dict<Value>>()) return x.template as<Dict<Value>>().has(key);
    if (x.template is<Array<Value>>()) return has_in(x.template as<Array<Value>>(), key);
    if (x.template is<Float64Array>()) return has_in(x.template as<Float64Array>(), key);
    if (x.template is<Uint8Array>()) return has_in(x.template as<Uint8Array>(), key);
    throw TypeError("Cannot use 'in' operator to search for '" + key + "' in a primitive");
  } else if constexpr (is_obj_v<T>) {
    if (!x) throw TypeError("Cannot use 'in' operator to search for '" + key + "' in null");
    if constexpr (is_struct_v<typename T::element_type>) {
      bool found = false;
      x->js_fields([&](const char* k, const auto& m) {
        // (a null object field is a key the JSON of the argument did not have: not `in` the object)
        bool absent = is_undefined(m);
        if constexpr (is_obj_v<decltype(m)>) absent = absent || m == nullptr;
        if (!found && key == k && !absent) found = true;
      });
      if (found) return true;
      for (const auto& e : x->js_extra_keys)
        if (e == key) return true;
      return false;
    } else return false;
  } else {
    return false;
  }
}

// `key in x` where the types Sure declare the key as always there with null among its values: a field holding null reads
// as left out, so an object of one of those types answers by its type
template <class... Sure, class X>
bool has_in_of(const X& x, const String& key) {
  using T = bare_t<X>;
  if constexpr (is_optional_v<T>) {
    if (x) return has_in_of<Sure...>(*x, key);
  } else if constexpr (is_variant_v<T>) {
    return std::visit([&](const auto& a) { return has_in_of<Sure...>(a, key); }, x);
  } else if constexpr ((std::is_same_v<T, Sure> || ...)) {
    if (x) return true;
  }
  return has_in(x, key);
}

// Object.is: SameValue (NaN is NaN, +0 is not -0)
template <class A, class B>
bool same_value(const A& a, const B& b) {
  if constexpr (std::is_arithmetic_v<bare_t<A>> && std::is_arithmetic_v<bare_t<B>>) {
    double x = static_cast<double>(a), y = static_cast<double>(b);
    if (js::fp::isnan(x) && js::fp::isnan(y)) return true;
    if (x == 0 && y == 0) return js::fp::signbit(x) == js::fp::signbit(y);
    return x == y;
  } else {
    // (two numbers that a dynamic value, a union or an optional holds: lmerAnova's sameFrame, a missing value of the data)
    if constexpr (!std::is_same_v<bare_t<A>, String> && !std::is_same_v<bare_t<B>, String>) {
      const Value x = cast<Value>(a), y = cast<Value>(b);
      // (a null may be carried as a NaN of its own bits: a missing label of the data)
      // (an empty optional stands for null and for undefined: it reads as the one or the other)
      const auto empty = [](const auto& v) { if constexpr (is_optional_v<bare_t<decltype(v)>>) return !v.has_value(); else return false; };
      if (empty(a) || empty(b)) return is_nullish(x) && is_nullish(y);
      if (is_null(x) || is_null(y)) return is_null(x) && is_null(y);
      if (x.template is<double>() && y.template is<double>()) return same_value(x.template as<double>(), y.template as<double>());
    }
    return seq(a, b);
  }
}

// Whether checkOptions(o, keys, ...) has nothing to throw for an options struct, without building its js::Value: every
// key the js::Value would have (a field that is not undefined and not hidden, an extra key that is not a Symbol's, and
// the keys of the object a view was copied from, js_origin) is in keys. null or undefined: nothing to check. An object
// that is not a struct, or a view of an origin of a type not in origin_keys_table: false, and the call is made
// (emit.mjs optionsKnown).
template <class K>
bool key_listed(const void* keys, std::string_view k) {
  for (const auto& e : *static_cast<const K*>(keys))
    if (std::string_view(e) == k) return true;
  return false;
}
// Whether an option's value is R's NA to checkOptions (1.44.3 / 1.44.5): a NaN number or a null. checkOptions then
// runs: it refuses such a value unless the function lists the option (NAN_OPTIONS, NULLABLE_OPTIONS)
template <class M>
bool option_na(const M& m) {
  if constexpr (std::is_same_v<M, double>) return js::fp::isnan(m);
  else if constexpr (std::is_same_v<M, Null>) return true;
  else if constexpr (is_optional_v<M>) return m && option_na(*m);
  else if constexpr (is_variant_v<M>) return std::visit([](const auto& a) { return option_na(a); }, m);
  else return false;
}
template <class S>
bool struct_keys_known(const S& o, KeyListed listed, const void* keys) {
  if constexpr (has_origin<S>::value) {
    if (o.js_origin_type) {
      auto it = origin_keys_table().find(o.js_origin_type);
      if (it == origin_keys_table().end() || !it->second(o.js_origin, listed, keys)) return false;
    }
  }
  bool ok = true;
  o.js_fields([&](const char* k, const auto& m) {
    if (!ok || is_undefined(m)) return;
    if constexpr (has_hidden<S>::value) {
      if (std::find(o.js_hidden.begin(), o.js_hidden.end(), k) != o.js_hidden.end()) return;
    }
    // (a value checkOptions refuses: the check runs. Of an optional field only: a required number left out holds
    // NaN too, and the JS reaches its own check of it, ppr's nterms and nsdiffs' frequency)
    if (k[0] == '@' && is_symbol_key(k)) return;
    ok = listed(keys, k) && !(is_optional_v<bare_t<decltype(m)>> && option_na(m));
  });
  for (const auto& k : o.js_extra_keys) {
    if (!ok) break;
    if (!is_symbol_key(k)) ok = listed(keys, k);
  }
  return ok;
}
template <class S>
bool origin_keys_known(const Rc<void>& origin, KeyListed listed, const void* keys) {
  return !origin || struct_keys_known(*static_pointer_cast<S>(origin), listed, keys);
}
template <class S, class K>
bool options_known(const Obj<S>& o, const K& keys) {
  if (!o) return true;
  if constexpr (!is_struct_v<S>) return false;
  else return struct_keys_known(*o, &key_listed<K>, &keys);
}
template <class S, class K>
bool options_known(const Opt<Obj<S>>& o, const K& keys) {
  return !o || options_known(*o, keys);
}

// The option `key` of an options object as a record of that option alone when it is a string, else undefined: for
// checkOptionChoice, which looks at nothing else (emit.mjs optionChoice)
template <class S>
Value string_option(const Obj<S>& o, const String& key) {
  if (!o) return Value();
  Value v;
  if constexpr (is_struct_v<S>) {
    bool found = false;
    o->js_fields([&](const char* k, const auto& m) {
      using M = bare_t<decltype(m)>;
      if (found || key != k) return;
      found = true;
      if constexpr (!is_function_v<M>) {
        if (is_string(m)) v = to_value(m);
      }
    });
    if constexpr (has_extra<S>::value) {
      if (!found && o->js_extra.has(key)) v = o->js_extra.get(key);
    }
  }
  if (!v.template is<String>()) return Value();
  Dict<Value> d;
  d.ref(key) = v;
  return Value(d);
}
template <class S>
Value string_option(const Opt<Obj<S>>& o, const String& key) {
  return o ? string_option(*o, key) : Value();
}

// Object.fromEntries(entries) as R: a record, a struct (through its dynamic form) or a dynamic value
template <class R, class E>
R Object_fromEntries(const E& entries) {
  if constexpr (is_dict_v<R>) {
    using V = typename R::value_type;
    R out;
    // (an array of [string, value] tuples: read in place, not through a js::Value per entry; nls builds a row record
    // of each observation for every evaluation of the model)
    if constexpr (is_array_v<E>) {
      using T = typename bare_t<E>::value_type;
      if constexpr (is_tuple_v<T>) {
        if constexpr (std::tuple_size_v<T> == 2 && std::is_same_v<std::tuple_element_t<0, T>, String>) {
          for (const auto& e : entries) out.ref(std::get<0>(e)) = cast<V>(std::get<1>(e));
          return out;
        }
      }
    }
    for (const auto& e : elements_of<Value>(entries)) {
      Value k = element_as<Value>(e, 0);
      out.ref(to_string(k)) = element_as<V>(e, 1);
    }
    return out;
  } else {
    return cast<R>(Object_fromEntries<Dict<Value>>(entries));
  }
}

// {...src} into a record: the entries of src (a record, a struct, a dynamic object)
template <class T, class S>
void assign_fields(Dict<T>& dst, const S& src) {
  using X = bare_t<S>;
  if constexpr (is_dict_v<X>) {
    for (const auto& k : src.keys()) dst.ref(k) = cast<T>(src.get(k));
  } else if constexpr (is_optional_v<X>) {
    if (src) assign_fields(dst, *src);
  } else if constexpr (is_variant_v<X>) {
    std::visit([&](const auto& a) { assign_fields(dst, a); }, src);
  } else if constexpr (std::is_same_v<X, Value>) {
    if (src.template is<Dict<Value>>()) assign_fields(dst, src.template as<Dict<Value>>());
  } else if constexpr (is_obj_v<X>) {
    if (!src) return;
    if constexpr (is_struct_v<typename X::element_type>) {
      const auto kept = [&](const auto& key) {
        if constexpr (has_hidden<typename X::element_type>::value) return std::find(src->js_hidden.begin(), src->js_hidden.end(), key) == src->js_hidden.end();
        else return true;
      };
      src->js_fields([&](const char* k, const auto& m) {
        if (!is_undefined(m) && kept(k)) dst.ref(k) = cast<T>(m);
      });
      // (the keys that are not fields of the struct: rCode's `{ REML, ...FIT }` lost "control")
      if constexpr (has_extra<typename X::element_type>::value) {
        for (const auto& k : src->js_extra.keys()) {
          if (!is_symbol_key(k) && kept(k) && !src->js_extra.get(k).template is<Opaque>()) dst.ref(k) = cast<T>(src->js_extra.get(k));
        }
      }
    }
  } else if constexpr (std::is_same_v<X, Undefined> || std::is_same_v<X, Null> || std::is_arithmetic_v<X> || std::is_same_v<X, String>) {
  } else {
    throw Unsupported(String("object spread of this type into a record [") + typeid(X).name() + "]");
  }
}

// `{ ...src }`: the enumerable properties of src into the object being made
template <class D, class S>
void spread_fields(D& dst, const S& src, std::source_location loc = std::source_location::current()) {
  if constexpr (is_obj_v<D>) assign_fields<true>(dst, src, loc);
  else assign_fields(dst, src);
}

// Object.assign(target, ...sources): the sources' fields into target, which is returned
template <class D, class... S>
D Object_assign(const D& dst, const S&... srcs) {
  if constexpr (is_obj_v<D>) {
    (assign_fields<true>(dst, srcs), ...);
  } else if constexpr (is_dict_v<D>) {
    (assign_fields(const_cast<D&>(dst), srcs), ...);
  } else if constexpr (std::is_same_v<D, Value>) {
    // (`Object.assign({}, ...states)` of dynamic values: the record it holds)
    if (!dst.template is<Dict<Value>>()) throw Unsupported(String("Object.assign to a ") + value_kind(dst));
    Dict<Value> d = dst.template as<Dict<Value>>();
    (assign_fields(d, srcs), ...);
  } else {
    throw Unsupported("Object.assign to this type");
  }
  return dst;
}

// delete record[key]
template <class T>
bool delete_key(const Dict<T>& d, const String& key) {
  d.remove(key);
  return true;
}
inline bool delete_key(const Value& v, const String& key) {
  if (v.is<Dict<Value>>()) v.as<Dict<Value>>().remove(key);
  return true;
}

// Math.hypot(...v)
template <class S>
double Math_hypot_of(const S& v) {
  auto vals = elements_of<double>(v);
  return Math::hypot_range(vals.begin(), vals.end());
}

// Number.prototype.toExponential(fractionDigits) and toPrecision(precision), with JS's rounding of exact ties up
namespace detail {
// The decimal digits of |x| rounded to `digits` significant digits, and the exponent of the first digit
inline std::pair<String, int> significant(double x, int digits) {
  char buf[128];
  std::snprintf(buf, sizeof buf, "%.*e", digits - 1, std::fabs(x));
  String s(buf);
  auto epos = s.find('e');
  int e = std::stoi(s.substr(epos + 1));
  String mant = s.substr(0, epos);
  String d;
  for (char c : mant)
    if (c != '.') d += c;
  // printf rounds exact ties to even; JS rounds them up: check with more digits
  char probe[160];
  std::snprintf(probe, sizeof probe, "%.*e", digits - 1 + 25, std::fabs(x));
  String p(probe);
  String pm = p.substr(0, p.find('e'));
  String pd;
  for (char c : pm)
    if (c != '.') pd += c;
  if (std::stoi(p.substr(p.find('e') + 1)) == e) {
    String tail = pd.substr(digits);
    bool tie = !tail.empty() && tail[0] == '5' && tail.find_first_not_of('0', 1) == String::npos;
    bool even = ((pd[digits - 1] - '0') % 2) == 0;
    if (tie && even) {
      // round up by hand
      int i = digits - 1;
      while (i >= 0 && pd[i] == '9') pd[i--] = '0';
      if (i >= 0) pd[i]++;
      else {
        pd.insert(pd.begin(), '1');
        e += 1;
      }
      d = pd.substr(0, digits);
    }
  }
  return {d, e};
}
}  // namespace detail

inline String toExponential(double x, Opt<double> fractionDigits = std::nullopt) {
  if (js::fp::isnan(x)) return "NaN";
  if (js::fp::isinf(x)) return x > 0 ? "Infinity" : "-Infinity";
  String sign = x < 0 ? "-" : "";
  if (!fractionDigits) {
    // as many digits as needed: the shortest round-trip digits, in exponential layout
    if (x == 0) return sign + "0e+0";
    String s = to_string(std::fabs(x));
    auto ep = s.find('e');
    String mant = ep == String::npos ? s : s.substr(0, ep);
    int exp10 = ep == String::npos ? 0 : std::stoi(s.substr(ep + 1));
    auto dot = mant.find('.');
    String ip = dot == String::npos ? mant : mant.substr(0, dot);
    String fp = dot == String::npos ? "" : mant.substr(dot + 1);
    String all = ip + fp;
    std::size_t first = all.find_first_not_of('0');
    int e = static_cast<int>(ip.size()) - 1 - static_cast<int>(first) + exp10;
    String digits = all.substr(first);
    while (digits.size() > 1 && digits.back() == '0') digits.pop_back();
    String out = digits.substr(0, 1);
    if (digits.size() > 1) out += "." + digits.substr(1);
    return sign + out + "e" + (e >= 0 ? "+" : "-") + std::to_string(std::abs(e));
  }
  int f = static_cast<int>(*fractionDigits);
  if (f < 0 || f > 100) throw RangeError("toExponential() argument must be between 0 and 100");
  if (x == 0) return sign + "0" + (f ? "." + String(f, '0') : String()) + "e+0";
  auto [d, e] = detail::significant(x, f + 1);
  String out = d.substr(0, 1);
  if (f > 0) out += "." + d.substr(1);
  return sign + out + "e" + (e >= 0 ? "+" : "-") + std::to_string(std::abs(e));
}

inline String toPrecision(double x, Opt<double> precision = std::nullopt) {
  if (!precision) return to_string(x);
  if (js::fp::isnan(x)) return "NaN";
  if (js::fp::isinf(x)) return x > 0 ? "Infinity" : "-Infinity";
  int p = static_cast<int>(*precision);
  if (p < 1 || p > 100) throw RangeError("toPrecision() argument must be between 1 and 100");
  String sign = x < 0 ? "-" : "";
  if (x == 0) return sign + "0" + (p > 1 ? "." + String(p - 1, '0') : String());
  auto [d, e] = detail::significant(x, p);
  if (e < -6 || e >= p) {
    String out = d.substr(0, 1);
    if (p > 1) out += "." + d.substr(1);
    return sign + out + "e" + (e >= 0 ? "+" : "-") + std::to_string(std::abs(e));
  }
  if (e == p - 1) return sign + d;
  if (e >= 0) return sign + d.substr(0, e + 1) + "." + d.substr(e + 1);
  return sign + "0." + String(-(e + 1), '0') + d;
}

// JSON.stringify of a dynamic value (no indentation)
inline String JSON_quote(const String& s) {
  String out = "\"";
  for (unsigned char c : s) {
    switch (c) {
      case '"': out += "\\\""; break;
      case '\\': out += "\\\\"; break;
      case '\n': out += "\\n"; break;
      case '\r': out += "\\r"; break;
      case '\t': out += "\\t"; break;
      case '\b': out += "\\b"; break;
      case '\f': out += "\\f"; break;
      default:
        if (c < 0x20) {
          char buf[8];
          std::snprintf(buf, sizeof buf, "\\u%04x", c);
          out += buf;
        } else out += static_cast<char>(c);
    }
  }
  return out + "\"";
}
inline Opt<String> JSON_stringify(const Value& v) {
  return std::visit([](const auto& a) -> Opt<String> {
    using A = bare_t<decltype(a)>;
    if constexpr (std::is_same_v<A, Undefined>) return std::nullopt;
    else if constexpr (std::is_same_v<A, Null>) return String("null");
    else if constexpr (std::is_same_v<A, bool>) return String(a ? "true" : "false");
    else if constexpr (std::is_same_v<A, double>) return js::fp::isfinite(a) ? to_string(a) : String("null");
    else if constexpr (std::is_same_v<A, String>) return JSON_quote(a);
    else if constexpr (std::is_same_v<A, Array<Value>> || std::is_same_v<A, Float64Array> || std::is_same_v<A, Uint8Array>) {
      String out = "[";
      std::size_t i = 0;
      for (const auto& e : elements_of<Value>(a)) {
        if (i++) out += ",";
        out += JSON_stringify(e).value_or("null");
      }
      return out + "]";
    } else if constexpr (std::is_same_v<A, Opaque>) {
      return std::nullopt;  // (JSON.stringify leaves a function out)
    } else {
      String out = "{";
      bool first = true;
      for (const auto& k : a.keys()) {
        auto s = JSON_stringify(a.get(k));
        if (!s) continue;
        if (!first) out += ",";
        first = false;
        out += JSON_quote(k) + ":" + *s;
      }
      return out + "}";
    }
  }, v.v);
}

// JSON.parse(text)
class JsonReader {
 public:
  explicit JsonReader(const String& s) : s_(s) {}
  Value read() {
    Value v = value();
    space();
    if (i_ != s_.size()) fail();
    return v;
  }

 private:
  const String& s_;
  std::size_t i_ = 0;
  [[noreturn]] void fail() const {
    if (i_ >= s_.size()) throw SyntaxError("Unexpected end of JSON input");
    throw SyntaxError("Unexpected token in JSON at position " + to_string(static_cast<double>(i_)));
  }
  void space() {
    while (i_ < s_.size() && (s_[i_] == ' ' || s_[i_] == '\t' || s_[i_] == '\n' || s_[i_] == '\r')) ++i_;
  }
  bool take(char c) {
    space();
    if (i_ >= s_.size() || s_[i_] != c) return false;
    ++i_;
    return true;
  }
  void word(std::string_view w) {
    if (std::string_view(s_).substr(i_, w.size()) != w) fail();
    i_ += w.size();
  }
  unsigned hex4() {
    unsigned u = 0;
    for (int k = 0; k < 4; ++k, ++i_) {
      if (i_ >= s_.size() || !std::isxdigit(static_cast<unsigned char>(s_[i_]))) fail();
      const char c = s_[i_];
      u = u * 16 + static_cast<unsigned>(c <= '9' ? c - '0' : (c | 32) - 'a' + 10);
    }
    return u;
  }
  String string() {
    if (!take('"')) fail();
    String out;
    for (;;) {
      if (i_ >= s_.size() || static_cast<unsigned char>(s_[i_]) < 0x20) fail();
      const char c = s_[i_++];
      if (c == '"') return out;
      if (c != '\\') {
        out += c;
        continue;
      }
      if (i_ >= s_.size()) fail();
      const char e = s_[i_++];
      switch (e) {
        case '"': case '\\': case '/': out += e; break;
        case 'b': out += '\b'; break;
        case 'f': out += '\f'; break;
        case 'n': out += '\n'; break;
        case 'r': out += '\r'; break;
        case 't': out += '\t'; break;
        case 'u': {
          unsigned u = hex4();
          if (u >= 0xd800 && u < 0xdc00 && std::string_view(s_).substr(i_, 2) == "\\u") {
            i_ += 2;
            u = 0x10000 + ((u - 0xd800) << 10) + (hex4() - 0xdc00);
          }
          if (u < 0x80) out += static_cast<char>(u);
          else if (u < 0x800) (out += static_cast<char>(0xc0 | u >> 6)) += static_cast<char>(0x80 | (u & 63));
          else if (u < 0x10000) ((out += static_cast<char>(0xe0 | u >> 12)) += static_cast<char>(0x80 | (u >> 6 & 63))) += static_cast<char>(0x80 | (u & 63));
          else (((out += static_cast<char>(0xf0 | u >> 18)) += static_cast<char>(0x80 | (u >> 12 & 63))) += static_cast<char>(0x80 | (u >> 6 & 63))) += static_cast<char>(0x80 | (u & 63));
          break;
        }
        default: --i_; fail();
      }
    }
  }
  Value value() {
    space();
    if (i_ >= s_.size()) fail();
    const char c = s_[i_];
    if (c == '"') return Value(string());
    if (c == 't') return word("true"), Value(true);
    if (c == 'f') return word("false"), Value(false);
    if (c == 'n') return word("null"), Value(Null{});
    if (take('[')) {
      Array<Value> a;
      if (take(']')) return Value(a);
      do a.push(value());
      while (take(','));
      if (!take(']')) fail();
      return Value(a);
    }
    if (take('{')) {
      Dict<Value> d;
      if (take('}')) return Value(d);
      do {
        const String k = string();
        if (!take(':')) fail();
        d.ref(k) = value();
      } while (take(','));
      if (!take('}')) fail();
      return Value(d);
    }
    const std::size_t from = i_;
    while (i_ < s_.size() && (std::isdigit(static_cast<unsigned char>(s_[i_])) || std::strchr("+-.eE", s_[i_]))) ++i_;
    if (from == i_) fail();
    return Value(to_number(String(s_.substr(from, i_ - from))));
  }
};
inline Value JSON_parse(const String& text) { return JsonReader(text).read(); }

// for (const x of a) over an array the loop body cannot change (emit.mjs cannotChangeArrays): the elements in place,
// by const reference, where for-of copies each (the array handle is held for the loop)
template <class T>
struct ElementsRef {
  Array<T> a;
  auto begin() const { return a.vec().cbegin(); }
  auto end() const { return a.vec().cend(); }
};
template <class T>
ElementsRef<T> elements_ref(Array<T> a) {
  return {std::move(a)};
}

// `this` of a class member used as a value: the owning shared pointer
template <class C>
Obj<C> this_obj(C* p) {
  return p->shared_from_this();
}

// f(...) where f is a function value: an empty std::function (a field a JSON argument could not carry, a hole) is
// JS's TypeError rather than std::bad_function_call
template <class F>
const F& fn_of(const F& f, const char* what) {
  if constexpr (is_function_v<F>) {
    if (!f) throw TypeError(String(what) + " is not a function");
  }
  return f;
}
// (a local lambda held as itself, `auto f = [=](...) mutable {...}` (emit.mjs closureLocal): callable only as non-const)
template <class F>
F& fn_of(F& f, const char* what) {
  if constexpr (is_function_v<F>) {
    if (!f) throw TypeError(String(what) + " is not a function");
  }
  return f;
}

// x[Symbol.iterator]: a function that gives an iterator over x (a string iterates its code units here)
template <class X>
auto iterator_fn(const X& x) {
  using E = typename iter_elem<bare_t<X>>::type;
  return std::function<Iter<E>()>([x]() { return Iter<E>(Array<E>(elements_of<E>(x))); });
}

// internal/fitState's attachState(target, name, value) / stateOf<T>(target, name) on a struct (emit.mjs
// fitStateCall; key: keyOf(name), a Symbol's key). The generated functions took the target as a js::Value: a copy of
// the whole struct at every call, onto which the state was then written and lost (sparseSystemOf rebuilt glmer's
// sparse system at every deviance). Here the state is kept on the struct, non-enumerable as defineProperty makes it,
// and as the value itself (an Opaque of its C++ type: no conversion when read back as that type). A state of another
// type, or none, reads as undefined, except on a view, whose origin may hold it (through the dynamic form).
template <class O, class T>
void attach_state(const O& target, const String& key, const T& value) {
  if (!target) throw TypeError("Cannot set properties of null (setting '" + key + "')");
  if (std::find(target->js_extra_keys.begin(), target->js_extra_keys.end(), key) == target->js_extra_keys.end()) target->js_extra_keys.push_back(key);
  target->js_extra.ref(key) = Value(Opaque{js::make_rc<T>(value), &typeid(T)});
  if (std::find(target->js_hidden.begin(), target->js_hidden.end(), key) == target->js_hidden.end()) target->js_hidden.push_back(key);
}
template <class T, class O>
Opt<T> state_of(const O& target, const String& key) {
  if (!target) throw TypeError("Cannot read properties of null (reading '" + key + "')");
  // (a fit seen as another type, `fit as GlmResult` of emmeans, keeps its state on its origin, as an Opaque too)
  const bool own = target->js_extra.has(key);
  if (!own && !target->js_origin_type) return std::nullopt;
  const Value v = own ? target->js_extra.get(key) : prop(to_value(target), key);
  if constexpr (std::is_same_v<T, Value>) return v;
  else if (v.template is<Opaque>()) {
    const Opaque& o = v.template as<Opaque>();
    if (o.type && *o.type == typeid(T)) return *js::static_pointer_cast<T>(o.p);
    return std::nullopt;
  }
  return cast<Opt<T>>(v);
}

// Object.defineProperty(o, key, { value }): the property is set (enumerability is not modelled)
template <class O, class K, class D>
void define_property(const O& o, const K& key, const D& desc) {
  try {
    Value v = field_get<Value>(desc, String("value"));
    String k = cast<String>(key);
    field_set(o, k, v);
    Value en = field_get<Value>(desc, String("enumerable"));
    if constexpr (is_obj_v<bare_t<O>>) {
      if constexpr (has_hidden<typename bare_t<O>::element_type>::value) {
        if (o && en.is<bool>() && !en.as<bool>() && std::find(o->js_hidden.begin(), o->js_hidden.end(), k) == o->js_hidden.end()) o->js_hidden.push_back(k);
      }
    }
  } catch (const Unsupported&) {
    // (a value without a dynamic form, such as a Map kept on globalThis by sharedWeakMap: not stored)
  }
}

// BigInt64Array: a view on an ArrayBuffer (new BigInt64Array(f64.buffer)) reading and writing 64-bit signed
// integers, which is how rStats.js reads the bits of doubles
class BigInt64Array {
 public:
  js::Rc<std::vector<unsigned char>> bytes_;
  std::size_t boff_ = 0, len_ = 0;
  BigInt64Array() : bytes_(js::make_rc<std::vector<unsigned char>>()) {}
  explicit BigInt64Array(const Float64Array& f) : bytes_(f.bytes_), boff_(f.boff_), len_(f.len_) {}
  explicit BigInt64Array(const ArrayBuffer& b, double byteOffset = 0, Opt<double> length = std::nullopt) {
    std::size_t o = index_of_number(byteOffset);
    if (o == npos || o > b.size()) throw RangeError("Start offset " + to_string(byteOffset) + " is outside the bounds of the buffer");
    if (o % 8 != 0) throw RangeError("start offset of BigInt64Array should be a multiple of 8");
    if (!length) {
      if ((b.size() - o) % 8 != 0) throw RangeError("byte length of BigInt64Array should be a multiple of 8");
      len_ = (b.size() - o) / 8;
    } else {
      std::size_t k = index_of_number(*length);
      if (k == npos || o + k * 8 > b.size()) throw RangeError("Invalid typed array length: " + to_string(*length));
      len_ = k;
    }
    bytes_ = b.bytes;
    boff_ = o;
  }
  explicit BigInt64Array(double n) {
    std::size_t k = index_of_number(n);
    if (k == npos) throw RangeError("Invalid typed array length: " + to_string(n));
    bytes_ = js::make_rc<std::vector<unsigned char>>(k * 8, 0);
    len_ = k;
  }
  double length() const { return static_cast<double>(len_); }
  ArrayBuffer buffer() const { return ArrayBuffer(bytes_); }
  double byteOffset() const { return static_cast<double>(boff_); }
  double byteLength() const { return static_cast<double>(len_ * 8); }
  BigInt get(double i) const {
    std::size_t k = index_of_number(i);
    if (k == npos || k >= len_) return BigInt(0LL);
    std::uint64_t u;
    std::memcpy(&u, bytes_->data() + boff_ + 8 * k, 8);
    return BigInt::from_twos({static_cast<std::uint32_t>(u), static_cast<std::uint32_t>(u >> 32)});
  }
  void set(double i, const BigInt& v) const {
    std::size_t k = index_of_number(i);
    if (k == npos || k >= len_) return;
    auto w = v.twos(2);
    std::uint64_t u = (static_cast<std::uint64_t>(w[1]) << 32) | w[0];
    std::memcpy(bytes_->data() + boff_ + 8 * k, &u, 8);
  }
  struct Ref {
    const BigInt64Array* a;
    double i;
    Ref& operator=(const BigInt& v) {
      a->set(i, v);
      return *this;
    }
    operator BigInt() const { return a->get(i); }
  };
  Ref ref(double i) const { return Ref{this, i}; }
};
inline BigInt get(const BigInt64Array& a, double i) { return a.get(i); }
inline BigInt64Array::Ref ref(const BigInt64Array& a, double i) { return a.ref(i); }
inline double length(const BigInt64Array& a) { return a.length(); }

// obj->field with JS's TypeError instead of a crash when obj is null or undefined
// (the throw out of line: deref is in every field read, and with the message built inline it was not inlined; clmm's
// likelihood spent a fifth of its time in the calls)
[[noreturn, gnu::noinline, gnu::cold]] inline void throw_read_undefined(const char* key, std::source_location loc) {
  throw TypeError(String("Cannot read properties of undefined (reading '") + key + "') at " + loc_str(loc));
}
template <class T>
[[gnu::always_inline]] inline const Obj<T>& deref(const Obj<T>& o, const char* key, std::source_location loc = std::source_location::current()) {
  if (!o) [[unlikely]] throw_read_undefined(key, loc);
  return o;
}
// The value of an optional object or function TS has narrowed to present (`ct.logP` after `if (ct === undefined)
// return`, `add!(j, k, v)`), by reference: cast<T> copied the shared_ptr for every field read, the std::function (its
// captures) for every call. Empty: the null object or the empty function, as cast gives (only for those two kinds)
template <class T>
[[gnu::always_inline]] inline const T& opt_ref(const Opt<T>& o) {
  static_assert(is_obj_v<T> || is_function_v<T>, "opt_ref: an object or a function");
  static const T none{};
  return o ? *o : none;
}
template <class T>
T* deref(T* p, const char*) {
  return p;  // `this`
}

// v[key] = x on a dynamic value: the slot of its record
inline Value& prop_ref(const Value& v, const String& key) {
  if (v.is<Dict<Value>>()) return hidden_key(key) ? dict_props(v.as<Dict<Value>>()).ref(key) : v.as<Dict<Value>>().ref(key);
  if (v.is<Array<Value>>()) return array_props(v.as<Array<Value>>()).ref(key);
  throw TypeError("Cannot set properties of " + typeof_(v) + " (setting '" + key + "')");
}

// Number.parseInt(s, radix): the digits of the radix at the start of the string (after whitespace and a sign)
inline double Number_parseInt(const String& s, Opt<double> radix = std::nullopt) {
  String t = s_trim(s);
  std::size_t i = 0;
  double sign = 1;
  if (i < t.size() && (t[i] == '+' || t[i] == '-')) sign = t[i++] == '-' ? -1 : 1;
  int r = radix ? toInt32(*radix) : 0;
  bool strip = true;
  if (r != 0) {
    if (r < 2 || r > 36) return NaN;
    if (r != 16) strip = false;
  } else r = 10;
  if (strip && i + 1 < t.size() && t[i] == '0' && (t[i + 1] == 'x' || t[i + 1] == 'X')) {
    i += 2;
    r = 16;
  }
  std::size_t start = i;
  auto digit = [&](char c) {
    int d = c >= '0' && c <= '9' ? c - '0' : c >= 'a' && c <= 'z' ? c - 'a' + 10 : c >= 'A' && c <= 'Z' ? c - 'A' + 10 : 99;
    return d < r ? d : -1;
  };
  while (i < t.size() && digit(t[i]) >= 0) ++i;
  if (i == start) return NaN;
  if (r == 10) {
    double v = 0;
    parse_double(t.data() + start, t.data() + i, v);
    return sign * v;
  }
  double v = 0;
  for (std::size_t k = start; k < i; ++k) v = v * r + digit(t[k]);
  return sign * v;
}

// s.codePointAt(i): the code point at code unit i (the low surrogate when i is the second unit of a pair)
inline Opt<double> s_codePointAt(const String& s, double i) {
  std::size_t k = index_of_number(i);
  if (k == npos) return std::nullopt;
  U16Pos p = u16_locate(s, k);
  if (p.byte >= s.size()) return std::nullopt;
  if (p.second) return u16_unit_at(s, p);
  return static_cast<double>(code_point_at_byte(s, p.byte));
}

// ---------------------------------------------------------------------------------------------------------------
// Module-level initializers: an exception there would end the program before main. It is recorded instead, and the
// variable gets its hole value (the replay harness reports the failures).
inline std::vector<String>& init_failures() {
  static std::vector<String> v;
  return v;
}
template <class T, class F>
T module_init(F f, const char* where) {
  try {
    return f();
  } catch (const Error& e) {
    init_failures().push_back(String(where) + ": " + e.name + ": " + e.message);
  } catch (const std::exception& e) {
    init_failures().push_back(String(where) + ": " + e.what());
  }
  return hole<T>();
}
}  // namespace js

namespace js {
// `x as { a?: unknown } | null | undefined` of an unknown x: an array, a string or a number has none of the fields
template <class T, class S>
T object_or_empty(const Value& v) {
  const bool object = v.is<Dict<Value>>() || v.is<Opaque>() || v.is<Undefined>() || v.is<Null>();
  return object ? cast<T>(v) : cast<T>(make<S>());
}

// const { a, ...rest } = x: the remaining fields of x, as the struct type of rest
template <class R, class S>
R rest_of(const S& src, std::initializer_list<const char*> taken = {}) {
  if constexpr (is_obj_v<R>) {
    auto o = make<typename R::element_type>();
    assign_fields<true>(o, src);
    // (the keys the other elements of the pattern took are not in the rest; here they can only be extra keys, the
    // struct of the rest has no field for them)
    for (const char* k : taken) {
      auto it = std::find(o->js_extra_keys.begin(), o->js_extra_keys.end(), String(k));
      if (it != o->js_extra_keys.end()) o->js_extra_keys.erase(it);
      if constexpr (has_extra<typename R::element_type>::value) o->js_extra.remove(String(k));
    }
    return o;
  } else if constexpr (is_dict_v<R>) {
    R out;
    using E = typename R::value_type;
    Value sv = to_value(src);
    if (sv.template is<Dict<Value>>()) {
      const auto& sd = sv.template as<Dict<Value>>();
      for (const auto& k : sd.keys()) {
        if (std::find_if(taken.begin(), taken.end(), [&](const char* t) { return k == t; }) != taken.end()) continue;
        out.ref(k) = cast<E>(sd.get(k));
      }
    }
    return out;
  } else if constexpr (std::is_same_v<R, Value>) {
    // (a rest as a dynamic value, withoutNaAction's `const { naAction: _, ...rest } = options`: the object's keys
    // without the taken ones; the whole object kept naAction, and clm's state recorded it)
    Value sv = to_value(src);
    if (!sv.template is<Dict<Value>>()) return sv;
    Dict<Value> out;
    const auto& sd = sv.template as<Dict<Value>>();
    for (const auto& k : sd.keys()) {
      if (std::find_if(taken.begin(), taken.end(), [&](const char* t) { return k == t; }) != taken.end()) continue;
      out.ref(k) = sd.get(k);
    }
    return Value(out);
  } else if constexpr (is_variant_v<R>) {
    // (a rest of a union of struct types, glmNb's `const { initTheta, ...rest } = options`: the alternative the cast
    // picks, then without the taken keys as above; the cast alone kept them, and glm refused initTheta)
    const R picked = cast<R>(src);
    return std::visit([&](const auto& alt) -> R {
      using A = bare_t<decltype(alt)>;
      if constexpr (is_obj_v<A>) return R(rest_of<A>(alt, taken));
      else return R(alt);
    }, picked);
  } else {
    return cast<R>(src);
  }
}

// The values of a struct's keys that are not fields (js_extra, _types.hpp): the Dict made on the first write. Almost
// no object has any, and an empty Dict is a shared Store with an unordered_map, allocated and freed with every object
// made (getInitial's expression trees).
class ExtraDict {
 public:
  bool has(const String& k) const { return d_ && d_->has(k); }
  Value get(const String& k) const { return d_ ? d_->get(k) : hole<Value>(); }
  Value& ref(const String& k) const {
    if (!d_) d_.emplace();
    return d_->ref(k);
  }
  bool remove(const String& k) const { return d_ && d_->remove(k); }
  Array<String> keys() const { return d_ ? d_->keys() : Array<String>(); }
  explicit operator const Dict<Value>&() const {
    if (!d_) d_.emplace();
    return *d_;
  }

 private:
  mutable std::optional<Dict<Value>> d_;
};

// A union of objects narrowed to one of its alternatives (`switch (expr.type)`, a type guard): that alternative by
// reference, without a visit and a copy of the shared_ptr as cast<A> makes (getInitial's evaluation of an expression
// tree). A variant holding another alternative (two of the same shape) is converted by cast<A> into a slot of a small
// ring: the reference stays good for the expression it is used in. A temporary variant gives its alternative by value.
template <class A, class... Ts>
const A& alt(const std::variant<Ts...>& v, std::source_location loc = std::source_location::current()) {
  if (const A* p = std::get_if<A>(&v)) return *p;
  thread_local A ring[8];
  thread_local unsigned next = 0;
  A& slot = ring[next++ % 8];
  slot = cast<A>(v, loc);
  return slot;
}
template <class A, class... Ts>
A alt(std::variant<Ts...>&& v, std::source_location loc = std::source_location::current()) {
  if (A* p = std::get_if<A>(&v)) return std::move(*p);
  return cast<A>(v, loc);
}
// `x as T` of a union to one of its object alternatives, which the code checks afterwards (`const table = x as
// CaInputTable; if (table !== null && typeof table === "object" && Array.isArray(table.values))`, ca, cmdscale): the
// alternative, or the value converted to it, or null where it is not one (JS reads the missing fields as undefined and
// the check fails; a cast threw)
template <class A, class... Ts>
A alt_or_null(const std::variant<Ts...>& v, std::source_location loc = std::source_location::current()) {
  if (const A* p = std::get_if<A>(&v)) return *p;
  // (an array is none of the objects; the cast gives an object without any property for it)
  if constexpr (is_obj_v<A>) {
    if (std::visit([](const auto& a) { return is_array_v<bare_t<decltype(a)>> || is_typed_array_v<bare_t<decltype(a)>>; }, v)) return A();
  }
  try {
    return cast<A>(v, loc);
  } catch (const TypeError&) {
    return A();
  }
}

// alt_or_null of a union of options (`options as SurvfitOptions` of SurvfitOptions | SurvfitFormulaOptions): an option
// whose value the other type cannot hold (`weights` as the name of a column, given with arrays) is refused. The cast
// leaves such a field out, and survfit gave the curve without weights; JS sees the string and throws.
template <class A, class... Ts>
A alt_options(const std::variant<Ts...>& v, std::source_location loc = std::source_location::current()) {
  if (const A* p = std::get_if<A>(&v)) return *p;
  const A out = alt_or_null<A>(v, loc);
  std::visit([&](const auto& a) {
    using F = bare_t<decltype(a)>;
    if constexpr (is_obj_v<F> && !std::is_same_v<F, A>) {
      if constexpr (is_struct_v<typename F::element_type>) {
        if (!a) return;
        if (!out) throw TypeError("an option has a value of the wrong type");
        std::vector<const char*> given;
        std::as_const(*a).js_fields([&](const char* k, const auto& f) { if (!is_nullish(f)) given.push_back(k); });
        std::as_const(*out).js_fields([&](const char* k, const auto& f) {
          if (!is_undefined(f)) return;
          for (const char* g : given) if (std::strcmp(g, k) == 0) throw TypeError(String("'") + k + "' has a value of the wrong type");
        });
      }
    }
  }, v);
  return out;
}

// ---- naOptions(options, keys, numberKeys) (internal/missing.ts) of an options struct in which it has nothing to
// replace: the options as they are. The converted function made a Dict of the struct at every call of every function
// with number options: four fifths of a call of pnorm, which ptukey's integration makes up to 480,000 times.
template <class M>
bool na_nothing(const M& m) {
  using T = bare_t<M>;
  if constexpr (std::is_same_v<T, bool> || std::is_same_v<T, String> || std::is_same_v<T, Undefined>) return true;
  else if constexpr (std::is_same_v<T, double>) return !is_null_nan(m) && !Array<double>::is_elem_hole(m);
  else if constexpr (is_optional_v<T>) return !m || na_nothing(*m);
  else if constexpr (is_variant_v<T>) return std::visit([](const auto& a) { return na_nothing(a); }, m);
  else if constexpr (std::is_same_v<T, Array<double>>)
    return std::all_of(m.vec().begin(), m.vec().end(), [](double e) { return !is_null_nan(e) && !Array<double>::is_elem_hole(e); });
  else if constexpr (std::is_same_v<T, Array<Array<double>>>)
    return std::all_of(m.vec().begin(), m.vec().end(), [](const Array<double>& e) { return !e.is_array_hole() && na_nothing(e); });
  else return false;  // (a typed array becomes an array; the others are left to the function)
}
template <class S>
bool na_options_as_is(const Obj<S>& o, std::initializer_list<const char*> keys) {
  if constexpr (!is_struct_v<S>) return false;
  else {
    if (!o || !o->js_extra_keys.empty()) return false;
    if constexpr (has_extra<S>::value) {
      if (o->js_extra.keys().size() > 0) return false;
    }
    if constexpr (has_hidden<S>::value) {
      if (!o->js_hidden.empty()) return false;
    }
    if constexpr (has_origin<S>::value) {
      if (o->js_origin_type) return false;
    }
    bool ok = true;
    o->js_fields([&](const char* name, const auto& m) {
      if (ok && std::any_of(keys.begin(), keys.end(), [&](const char* k) { return std::strcmp(k, name) == 0; })) ok = na_nothing(m);
    });
    return ok;
  }
}
template <class T, class Slow>
T na_options(const T& options, std::initializer_list<const char*> keys, const Slow& slow) {
  if constexpr (is_obj_v<T>) {
    if (na_options_as_is(options, keys)) return options;
  }
  return slow();
}

// naNumbers(x) (internal/missing.ts): x itself when it has nothing to replace
template <class T, class Slow>
T na_numbers(const T& x, const Slow& slow) {
  return na_nothing(x) ? x : slow();
}
// checkSample(x) (internal/sampleForm.ts) passes whatever the values are: an array of numbers by its type
template <class T>
bool is_sample(const T& x) {
  if constexpr (is_optional_v<T>) return x && is_sample(*x);
  else if constexpr (is_variant_v<T>) return std::visit([](const auto& a) { return is_sample(a); }, x);
  else return std::is_same_v<T, Array<double>> || is_typed_array_v<T>;
}

// ---- recycleDpq (internal/recycle.ts) of a call without a vector parameter: the function of one set of parameters
// called as it is. The converted function takes dynamic values: the options became a js::Value, a Dict and a struct
// again at every call of pnorm, which ptukey's integration makes thousands of times.
template <class T>
bool is_one_value(const T& v) {
  if constexpr (is_optional_v<T>) return !v || is_one_value(*v);
  else if constexpr (is_variant_v<T>) return std::visit([](const auto& a) { return is_one_value(a); }, v);
  else return std::is_same_v<T, double> || std::is_same_v<T, bool> || std::is_same_v<T, String>;
}
// the options as the struct of the function (their fields by name); false when one of them is a vector or unknown
template <class T, class O>
bool plain_options(const O& options, T& to) {
  if constexpr (is_optional_v<T>) {
    typename T::value_type inner{};
    if (!plain_options(options, inner)) return false;
    if (inner) to = std::move(inner);
    return true;
  } else if constexpr (is_optional_v<O>) {
    return !options || plain_options(*options, to);
  } else if constexpr (is_obj_v<T> && is_obj_v<O>) {
    if (!options) return true;
    if (options->js_extra.keys().size() > 0 || !options->js_extra_keys.empty()) return false;
    if constexpr (requires { options->js_hidden.empty(); }) {
      if (!options->js_hidden.empty()) return false;
    }
    bool plain = true;
    options->js_fields([&](const char*, const auto& v) { plain = plain && is_one_value(v); });
    if (!plain) return false;
    if constexpr (std::is_same_v<T, O>) to = options;
    else {
      to = make<typename T::element_type>();
      std::size_t found = 0, given = 0;
      options->js_fields([&](const char* name, const auto& v) {
        if constexpr (is_optional_v<bare_t<decltype(v)>>) {
          if (!v) return;
        }
        ++given;
        to->js_fields([&](const char* key, auto& field) {
          if (std::strcmp(name, key) != 0) return;
          field = cast<bare_t<decltype(field)>>(v);
          ++found;
        });
      });
      return found == given;
    }
    return true;
  } else return false;
}
template <class S, class... A, class X, class O, class Slow, class... P>
auto recycle_dpq(S (*impl)(A...), const X& x, const O& options, const Slow& slow, const P&... params) -> std::invoke_result_t<const Slow&> {
  if constexpr (sizeof...(A) == sizeof...(P) + 2) {
    std::tuple<bare_t<A>...> args;
    if ((is_one_value(params) && ...) && plain_options(options, std::get<sizeof...(P) + 1>(args))) {
      std::get<0>(args) = cast<std::tuple_element_t<0, std::tuple<bare_t<A>...>>>(x);
      [&]<std::size_t... I>(std::index_sequence<I...>) {
        ((std::get<I + 1>(args) = cast<std::tuple_element_t<I + 1, std::tuple<bare_t<A>...>>>(params)), ...);
      }(std::index_sequence_for<P...>{});
      return std::apply([&](auto&... a) { return impl(a...); }, args);
    }
  }
  return slow();
}

}  // namespace js
