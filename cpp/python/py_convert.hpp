// Conversion between rspy::Node (py_node.hpp) and the C++ types of the port, through the structs' js_fields reflection.
// The rules follow port/replay/replay.hpp (from_json, variant_from_json, match_score), but for Python's callers:
// - a missing value (None) among numbers is NaN, among labels null; a None for an optional argument leaves it out;
// - a None among booleans, or a number for a boolean, is a TypeError: the C++ bool cannot hold them, and free1way's
//   `event` would count such a row as censored without a word;
// - the fields of an options object are found by their Python or their JS names.
#pragma once
#include <cstdlib>
#include <functional>
#include <typeinfo>
#ifndef _MSC_VER
#include <cxxabi.h>
#endif

#include "js.hpp"
#include "py_node.hpp"

namespace rspy {

struct Binding {
  const char* mod;
  const char* fn;
  Node (*call)(const std::vector<Node>&);
};

using js::bare_t;

[[noreturn]] inline void type_error(const std::string& m) { throw js::TypeError(m); }

inline std::string describe(const Node& n) {
  struct V {
    std::string operator()(const Undef&) const { return python_words ? "None" : "a missing value"; }
    std::string operator()(const Null&) const { return python_words ? "None" : "a missing value"; }
    std::string operator()(double) const { return "a number"; }
    std::string operator()(bool) const { return "a bool"; }
    std::string operator()(const std::string& s) const { return "the string '" + s.substr(0, 40) + "'"; }
    std::string operator()(const std::shared_ptr<Nums>&) const { return "an array of numbers"; }
    std::string operator()(const std::shared_ptr<Arr>&) const { return "a list"; }
    std::string operator()(const std::shared_ptr<Dict>&) const { return python_words ? "a dict" : "a dictionary"; }
    std::string operator()(const std::shared_ptr<HandleBase>& h) const { return "a " + h->type_name(); }
    std::string operator()(const std::shared_ptr<Bytes>&) const { return "bytes"; }
    std::string operator()(const std::shared_ptr<CallableBase>&) const { return "a function"; }
    std::string operator()(const Opaque&) const { return "an object"; }
  };
  return std::visit(V{}, n.v);
}

// The key of a field in a dict: its JS name or its Python name
inline const std::string& snake_of(const char* k) {
  static std::unordered_map<const void*, std::string> cache;
  auto it = cache.find(k);
  if (it == cache.end()) it = cache.emplace(k, snake(k)).first;
  return it->second;
}
inline const Node* find_key(const Dict& d, const char* k) {
  for (const auto& [n, v] : d)
    if (n == k) return &v;
  for (const auto& [n, v] : d)
    if (n == snake_of(k)) return &v;
  return nullptr;
}

// The same for a field of the struct S: a key that is the exact name of another field is that field's (autoArima has d and D)
template <class S>
bool shares_name(const char* k) {
  static const std::vector<std::string> shared = [] {
    std::vector<std::string> names, out;
    js::make<S>()->js_fields([&](const char* f, auto&) { names.push_back(f); });
    for (const auto& f : names)
      if (snake(f) != f && std::find(names.begin(), names.end(), snake(f)) != names.end()) out.push_back(f);
    return out;
  }();
  return std::find(shared.begin(), shared.end(), k) != shared.end();
}
template <class S>
const Node* find_field(const Dict& d, const char* k) {
  if (!shares_name<S>(k)) return find_key(d, k);
  for (const auto& [n, v] : d)
    if (n == k) return &v;
  return nullptr;
}

template <class T>
T from_node(const Node& n);
template <class T>
Node to_node(const T& v);

// ---------------------------------------------------------------------------------------------------------------
// C++ objects held by Python

template <class S>
std::string struct_name() {
  std::string s = typeid(S).name();  // ("struct rs::htest::tTest::TTestResult")
#ifndef _MSC_VER  // (Linux and macOS give the mangled name; _display.py asks for the names of the grids)
  int status = 0;
  if (char* d = abi::__cxa_demangle(s.c_str(), nullptr, nullptr, &status)) {
    s = d;
    std::free(d);
  }
#endif
  const auto p = s.rfind(':');
  return p == std::string::npos ? s : s.substr(p + 1);
}

struct JsHandle : HandleBase {
  js::Rc<void> p;
  const std::type_info* type = nullptr;
  js::Value (*value)(const js::Rc<void>&) = nullptr;
  const void* identity() const override { return p.get(); }
};
template <class S>
struct StructHandle final : JsHandle {
  js::Obj<S> o;
  explicit StructHandle(js::Obj<S> x) : o(std::move(x)) {
    p = o;
    type = &typeid(S);
    value = [](const js::Rc<void>& q) { return js::to_value(js::static_pointer_cast<S>(q)); };
  }
  std::string type_name() const override { return struct_name<S>(); }
  bool hidden(const char* k) const {
    if constexpr (js::has_hidden<S>::value) return std::find(o->js_hidden.begin(), o->js_hidden.end(), k) != o->js_hidden.end();
    else return false;
  }
  std::vector<std::string> keys() const override {
    std::vector<std::string> out;
    std::as_const(*o).js_fields([&](const char* k, const auto& f) {
      if (!js::is_undefined(f) && !hidden(k)) out.push_back(k);
    });
    if constexpr (js::has_extra<S>::value) {
      for (const auto& k : o->js_extra.keys())
        if (!js::is_symbol_key(k) && !hidden(k.c_str()) && std::find(out.begin(), out.end(), k) == out.end()) out.push_back(k);
    }
    return out;
  }
  std::vector<std::string> empty_fields() const override {
    std::vector<std::string> out;
    std::as_const(*o).js_fields([&](const char* k, const auto& f) {
      if (js::is_undefined(f) && !hidden(k)) out.push_back(k);
    });
    return out;
  }
  bool get(const std::string& key, Node& out) const override {
    bool found = false;
    std::as_const(*o).js_fields([&](const char* k, const auto& f) {
      if (found || key != k || js::is_undefined(f) || hidden(k)) return;
      out = to_node(f);
      found = true;
    });
    if constexpr (js::has_extra<S>::value) {
      if (!found && !js::is_symbol_key(key) && o->js_extra.has(key)) {
        out = to_node(o->js_extra.get(key));
        found = true;
      }
    }
    return found;
  }
};
inline const JsHandle* js_handle(const Node& n) { return static_cast<const JsHandle*>(n.handle()); }

// ---------------------------------------------------------------------------------------------------------------
// C++ -> Python

inline Node num_node(double v) { return js::is_null_nan(v) ? Node(Null{}) : Node(v); }
inline Node nums_node(std::vector<double> v) {
  auto p = std::make_shared<Nums>();
  p->v = std::move(v);
  return Node(p);
}
// (an array whose elements are all numbers or missing: one array of numbers, the missing ones NaN)
inline Node arr_node(Arr a) {
  bool any = false, all = !a.empty();
  for (const auto& e : a) {
    if (e.as<double>()) any = true;
    else if (!e.none()) all = false;
  }
  if (all && any) {
    std::vector<double> v;
    v.reserve(a.size());
    for (const auto& e : a) v.push_back(e.as<double>() ? *e.as<double>() : js::NaN);
    return nums_node(std::move(v));
  }
  return Node(std::make_shared<Arr>(std::move(a)));
}

template <class E>
E element_from_node(const Node& n);
template <class T>
T arg(const std::vector<Node>& a, std::size_t i);

template <class F>
struct Fn;
// An argument of a function that C++ returned. An object of one option may be given as the value of that option:
// splinefun's s(x, 1) for s(x, { deriv: 1 }), as in R
template <class T>
T option_arg(const std::vector<Node>& a, std::size_t i) {
  if constexpr (js::is_obj_v<T>) {
    using S = typename T::element_type;
    if constexpr (js::is_struct_v<S>) {
      if (i < a.size() && (a[i].template as<double>() || a[i].template as<bool>())) {
        std::vector<std::string> names;
        js::make<S>()->js_fields([&](const char* f, auto&) { names.push_back(f); });
        if (names.size() == 1) {
          auto d = std::make_shared<Dict>();
          d->emplace_back(names[0], a[i]);
          std::vector<Node> with(a);
          with[i] = Node(d);
          return arg<T>(with, i);
        }
      }
    }
  }
  return arg<T>(a, i);
}
template <class R, class... A>
struct Fn<std::function<R(A...)>> {
  using F = std::function<R(A...)>;
  // a C++ function for Python
  struct Cpp final : CallableBase {
    F f;
    explicit Cpp(F x) : f(std::move(x)) {}
    Node call(const std::vector<Node>& a) override { return call(a, std::index_sequence_for<A...>{}); }
    template <std::size_t... I>
    Node call(const std::vector<Node>& a, std::index_sequence<I...>) {
      if (a.size() > sizeof...(A)) type_error("too many arguments: " + std::to_string(a.size()) + " given, " + std::to_string(sizeof...(A)) + " accepted");
      if constexpr (std::is_void_v<R>) {
        f(option_arg<bare_t<A>>(a, I)...);
        return Node();
      } else return to_node(f(option_arg<bare_t<A>>(a, I)...));
    }
  };
  static Node to(const F& f) {
    if (!f) return Node();
    return Node(std::shared_ptr<CallableBase>(std::make_shared<Cpp>(f)));
  }
  // a Python function for C++
  static F from(std::shared_ptr<CallableBase> c) {
    return F([c](A... a) -> R {
      std::vector<Node> v{to_node(a)...};
      while (!v.empty() && v.back().template as<Undef>()) v.pop_back();
      const Node r = c->call(v);
      if constexpr (!std::is_void_v<R>) {
        try {
          return element_from_node<bare_t<R>>(r);
        } catch (const js::TypeError& e) {
          type_error("the value the function returned: " + std::string(e.message));
        }
      }
    });
  }
};

template <class T>
Node to_node(const T& v) {
  using X = bare_t<T>;
  if constexpr (std::is_same_v<X, double>) return num_node(v);
  else if constexpr (std::is_same_v<X, bool> || std::is_same_v<X, std::vector<bool>::reference> || std::is_same_v<X, std::vector<bool>::const_reference>)
    return Node(static_cast<bool>(v));
  else if constexpr (std::is_same_v<X, js::String>) return Node(std::string(v));
  else if constexpr (std::is_same_v<X, js::Undefined>) return Node();
  else if constexpr (std::is_same_v<X, js::Null>) return Node(Null{});
  else if constexpr (std::is_same_v<X, js::BigInt>) return Node(std::string(v.to_string()));
  else if constexpr (std::is_same_v<X, js::Value>) return std::visit([](const auto& a) { return to_node(a); }, v.v);
  else if constexpr (std::is_same_v<X, js::Uint8Array>) {
    auto b = std::make_shared<Bytes>();
    b->v.reserve(v.size());
    for (std::size_t i = 0; i < v.size(); ++i) b->v.push_back(static_cast<char>(static_cast<unsigned char>(v.at_index(i))));
    return Node(b);
  } else if constexpr (std::is_same_v<X, js::Float64Array>) return nums_node(std::vector<double>(v.data(), v.data() + v.size()));
  else if constexpr (js::is_typed_array_v<X>) {
    std::vector<double> out;
    out.reserve(v.size());
    for (std::size_t i = 0; i < v.size(); ++i) out.push_back(static_cast<double>(v.at_index(i)));
    return nums_node(std::move(out));
  } else if constexpr (js::is_optional_v<X>) return v ? to_node(*v) : Node();
  else if constexpr (js::is_variant_v<X>) return std::visit([](const auto& a) { return to_node(a); }, v);
  else if constexpr (js::is_array_v<X>) {
    if constexpr (std::is_same_v<typename X::value_type, double>) return nums_node(std::vector<double>(v.vec().begin(), v.vec().end()));
    else {
      Arr a;
      a.reserve(v.vec().size());
      for (const auto& e : v.vec()) a.push_back(to_node(e));
      return arr_node(std::move(a));
    }
  } else if constexpr (js::is_std_array_v<X>) {
    Arr a;
    for (const auto& e : v) a.push_back(to_node(e));
    return arr_node(std::move(a));
  } else if constexpr (js::is_tuple_v<X>) {
    Arr a;
    std::apply([&](const auto&... e) { (a.push_back(to_node(e)), ...); }, v);
    return arr_node(std::move(a));
  } else if constexpr (js::is_dict_v<X>) {
    auto d = std::make_shared<Dict>();
    for (const auto& k : v.keys())
      if (!js::is_symbol_key(k)) d->emplace_back(k, to_node(v.get(k)));
    if (v.p_->props) d->marks = std::make_shared<js::Rc<void>>(v.p_->props);
    return Node(d);
  } else if constexpr (js::is_set_v<X>) {
    Arr a;
    for (const auto& e : v.values()) a.push_back(to_node(e));
    return arr_node(std::move(a));
  } else if constexpr (js::is_map_v<X>) {
    using K = bare_t<decltype(std::get<0>(v.entries().vec()[0]))>;
    if constexpr (std::is_same_v<K, js::String>) {
      auto d = std::make_shared<Dict>();
      for (const auto& e : v.entries()) d->emplace_back(std::get<0>(e), to_node(std::get<1>(e)));
      return Node(d);
    } else {
      Arr a;  // (keys that are not strings: a list of pairs)
      for (const auto& e : v.entries()) a.push_back(Node(std::make_shared<Arr>(Arr{to_node(std::get<0>(e)), to_node(std::get<1>(e))})));
      return Node(std::make_shared<Arr>(std::move(a)));
    }
  } else if constexpr (js::is_obj_v<X>) {
    if (!v) return Node(Null{});
    using S = typename X::element_type;
    if constexpr (js::is_struct_v<S>) return Node(std::shared_ptr<HandleBase>(std::make_shared<StructHandle<S>>(v)));
    else return Node(Opaque{"object"});
  } else if constexpr (std::is_same_v<X, js::Caught>) return Node(std::string(v.name + ": " + v.message));
  else if constexpr (js::is_function_v<X>) return Fn<X>::to(v);
  else return Node(Opaque{"object"});
}

// ---------------------------------------------------------------------------------------------------------------
// Python -> C++

template <class T>
bool matches(const Node& n);
template <class T>
int match_score(const Node& n);

// The alternatives of a union
template <class T, class A>
struct has_alt : std::false_type {};
template <class... S, class A>
struct has_alt<std::variant<S...>, A> : std::bool_constant<(std::is_same_v<S, A> || ...)> {};

// (an element of a list: a missing number is written None, a missing label None or NaN)
inline bool is_nan(const Node& n) {
  auto p = n.as<double>();
  return p && *p != *p;
}
template <class T>
bool matches_element(const Node& n) {
  if constexpr (std::is_same_v<T, double> || has_alt<T, double>::value) return n.none() || matches<T>(n);
  else if constexpr (has_alt<T, js::Null>::value) return is_nan(n) || matches<T>(n);
  else if constexpr (std::is_same_v<T, js::Opt<js::String>>) return is_nan(n) || matches<T>(n);
  else return matches<T>(n);
}

// A data frame of which a function takes the columns of numbers alone (loess): the others are left out, as the JS ignores
// the columns that it does not use. (A record of plain Array<double>, such as the contrasts of emmeans, is not a data
// frame: there another value is an error.)
template <class V>
struct numeric_column : std::is_same<V, js::Array<js::Opt<double>>> {};
template <class V>
bool skipped_column(const Node& n) {
  if constexpr (numeric_column<V>::value) return n.arr() && !matches<V>(n);
  else return false;
}
inline bool hidden(const std::string& k) { return k.compare(0, 9, "@@symbol:") == 0; }

// The fields of a dict or of a held object, for the structural match with a struct
struct Fields {
  const Dict* d;
  const HandleBase* h;
  std::vector<std::string> hk;
  explicit Fields(const Node& n) : d(n.dict()), h(n.handle()) {
    if (h) hk = h->keys();
  }
  bool ok() const { return d || h; }
  // the value of the field k into out; false when it is not there (or None in a dict: left out)
  bool get(const char* k, Node& out) const {
    if (d) {
      const Node* p = find_key(*d, k);
      if (!p) return false;
      out = *p;
      return true;
    }
    return h->get(k, out);
  }
  bool has(const char* k) const {
    if (d) {
      const Node* p = find_key(*d, k);
      return p && !p->as<Undef>();
    }
    return std::find(hk.begin(), hk.end(), k) != hk.end();
  }
};

template <class M>
struct opt_inner {
  using type = M;
};
template <class M>
struct opt_inner<std::optional<M>> {
  using type = M;
};

template <class S>
bool struct_matches(const Node& n) {
  Fields f(n);
  if (!f.ok()) return false;
  S probe;
  bool ok = true;
  probe.js_fields([&](const char* k, const auto& m) {
    using M = bare_t<decltype(m)>;
    using MS = typename opt_inner<M>::type;
    if (!ok) return;
    const bool has = f.has(k);
    if constexpr (std::is_same_v<MS, double> || std::is_same_v<MS, js::String> || std::is_same_v<MS, bool> || js::is_array_v<MS>) {
      if (has) {
        Node v;
        f.get(k, v);
        if (!(js::is_optional_v<M> && v.none()) && !(std::is_same_v<MS, double> && v.none()) && !matches<MS>(v)) ok = false;
      }
    }
    if constexpr (!js::is_optional_v<M> && !js::is_function_v<M> && !std::is_same_v<M, js::Value>) {
      if (!has) ok = false;
    }
  });
  return ok;
}

template <class T>
bool matches(const Node& n) {
  if constexpr (std::is_same_v<T, double>) return n.as<double>();
  else if constexpr (std::is_same_v<T, bool>) return n.as<bool>();
  else if constexpr (std::is_same_v<T, js::String>) return n.as<std::string>();
  else if constexpr (std::is_same_v<T, js::Undefined>) return n.as<Undef>();
  else if constexpr (std::is_same_v<T, js::Null>) return n.none();
  else if constexpr (std::is_same_v<T, js::Value>) return true;
  else if constexpr (std::is_same_v<T, js::Float64Array>) return n.nums();
  else if constexpr (std::is_same_v<T, js::Uint8Array>) return n.bytes();
  else if constexpr (js::is_typed_array_v<T>) return n.nums() && n.nums()->typed;
  else if constexpr (js::is_optional_v<T>) return n.none() || matches<typename T::value_type>(n);
  else if constexpr (js::is_variant_v<T>) {
    return [&]<std::size_t... I>(std::index_sequence<I...>) {
      return (matches<std::variant_alternative_t<I, T>>(n) || ...);
    }(std::make_index_sequence<std::variant_size_v<T>>{});
  } else if constexpr (js::is_array_v<T>) {
    using E = typename T::value_type;
    if (const Nums* a = n.nums()) return a->v.empty() || matches_element<E>(Node(a->v[0]));
    const Arr* a = n.arr();
    if (!a) return false;
    for (const auto& e : *a)
      if (!matches_element<E>(e)) return false;
    return true;
  } else if constexpr (js::is_std_array_v<T>) {
    using E = typename T::value_type;
    if (const Nums* a = n.nums()) return a->v.size() == std::tuple_size_v<T> && matches<E>(Node(0.0));
    const Arr* a = n.arr();
    if (!a || a->size() != std::tuple_size_v<T>) return false;
    for (const auto& e : *a)
      if (!matches_element<E>(e)) return false;
    return true;
  } else if constexpr (js::is_tuple_v<T>) {
    const Nums* q = n.nums();
    const Arr* a = n.arr();
    if ((q ? q->v.size() : a ? a->size() : std::size_t(-1)) != std::tuple_size_v<T>) return false;
    return [&]<std::size_t... I>(std::index_sequence<I...>) {
      return (matches<std::tuple_element_t<I, T>>(q ? Node(q->v[I]) : (*a)[I]) && ...);
    }(std::make_index_sequence<std::tuple_size_v<T>>{});
  } else if constexpr (js::is_dict_v<T>) {
    const Dict* d = n.dict();
    if (!d) return false;
    for (const auto& [k, v] : *d)
      if (!hidden(k) && !skipped_column<typename T::value_type>(v) && !matches_element<typename T::value_type>(v)) return false;
    return true;
  } else if constexpr (js::is_obj_v<T>) {
    using S = typename T::element_type;
    if constexpr (js::is_struct_v<S>) {
      if (const JsHandle* h = js_handle(n); h && *h->type == typeid(S)) return true;
      return struct_matches<S>(n);
    } else return false;
  } else if constexpr (js::is_function_v<T>) return n.callable() != nullptr;
  else return false;
}

template <class T>
int match_score(const Node& n) {
  if constexpr (js::is_obj_v<T>) {
    using S = typename T::element_type;
    if constexpr (js::is_struct_v<S>) {
      if (const JsHandle* h = js_handle(n); h && *h->type == typeid(S)) return 1 << 20;
      Fields f(n);
      if (!f.ok()) return -1;
      S probe;
      int s = 0;
      probe.js_fields([&](const char* k, const auto&) { s += f.has(k); });
      return s;
    }
    return -1;
  } else if constexpr (js::is_optional_v<T>) return n.none() ? 0 : match_score<typename T::value_type>(n);
  else if constexpr (std::is_same_v<T, js::Float64Array>) return n.nums() && n.nums()->typed ? 1 : 0;
  else return 0;
}

template <class T>
T variant_from_node(const Node& n) {
  int best = -1, score = -1;
  auto consider = [&](int k, bool ok, auto&& f) {
    if (!ok) return;
    const int s = f();
    if (s > score) score = s, best = k;
  };
  [&]<std::size_t... K>(std::index_sequence<K...>) {
    (consider(static_cast<int>(K), matches<std::variant_alternative_t<K, T>>(n), [&] { return match_score<std::variant_alternative_t<K, T>>(n); }), ...);
    if (best < 0) {
      // (a held object of another type: the dynamic value of it, whose cast knows the views; a dict that fits none: the
      // struct with the most of its keys, whose own check then speaks)
      (consider(static_cast<int>(K), js::is_obj_v<std::variant_alternative_t<K, T>>, [&] { return match_score<std::variant_alternative_t<K, T>>(n); }), ...);
    }
  }(std::make_index_sequence<std::variant_size_v<T>>{});
  if (best < 0) type_error("no accepted type of this argument fits " + describe(n));
  return [&]<std::size_t... K>(std::index_sequence<K...>) {
    T out;
    ((static_cast<int>(K) == best ? (out = T(std::in_place_index<K>, from_node<std::variant_alternative_t<K, T>>(n)), 0) : 0), ...);
    return out;
  }(std::make_index_sequence<std::variant_size_v<T>>{});
}

template <class E>
E element_from_node(const Node& n) {
  if constexpr (std::is_same_v<E, double>) {
    if (n.none()) return js::NaN;
  } else if constexpr (has_alt<E, js::Null>::value) {
    if (n.none() || (!has_alt<E, double>::value && is_nan(n))) return E(js::Null{});
  } else if constexpr (has_alt<E, double>::value) {
    if (n.none()) return E(js::NaN);
  } else if constexpr (std::is_same_v<E, js::Opt<js::String>>) {
    if (is_nan(n)) return std::nullopt;
  }
  return from_node<E>(n);
}

template <class T>
T from_node(const Node& n) {
  if constexpr (std::is_same_v<T, double>) {
    if (auto p = n.as<double>()) return *p;
    if (auto p = n.as<bool>()) return *p ? 1 : 0;
    type_error("expected a number, got " + describe(n));
  } else if constexpr (std::is_same_v<T, bool>) {
    if (auto p = n.as<bool>()) return *p;
    if (python_words) type_error(n.none() ? "a missing value (None) where only True or False is accepted" : "expected True or False, got " + describe(n));
    type_error(n.none() ? "a missing value where only true or false is accepted" : "expected true or false, got " + describe(n));
  } else if constexpr (std::is_same_v<T, js::String>) {
    if (auto p = n.as<std::string>()) return js::String(*p);
    type_error("expected a string, got " + describe(n));
  } else if constexpr (std::is_same_v<T, js::Undefined>) return js::undefined;
  else if constexpr (std::is_same_v<T, js::Null>) return nullptr;
  else if constexpr (std::is_same_v<T, js::Value>) {
    if (n.as<Undef>()) return js::Value();
    if (n.as<Null>()) return js::Value(js::Null{});
    if (auto p = n.as<double>()) return js::Value(*p);
    if (auto p = n.as<bool>()) return js::Value(*p);
    if (auto p = n.as<std::string>()) return js::Value(js::String(*p));
    if (const JsHandle* h = js_handle(n)) return h->value(h->p);
    if (n.bytes()) return js::Value(from_node<js::Uint8Array>(n));
    if (n.dict()) return js::Value(from_node<js::Dict<js::Value>>(n));
    if (n.arr() || n.nums()) return js::Value(from_node<js::Array<js::Value>>(n));
    type_error("unexpected " + describe(n));
  } else if constexpr (std::is_same_v<T, js::Float64Array>) {
    if (const Nums* a = n.nums()) return js::Float64Array(a->v);
    if (const Arr* a = n.arr()) {
      std::vector<double> v;
      for (const auto& e : *a) v.push_back(element_from_node<double>(e));
      return js::Float64Array(std::move(v));
    }
    type_error("expected an array of numbers, got " + describe(n));
  } else if constexpr (js::is_typed_array_v<T>) {
    std::vector<double> v;
    if (const Bytes* b = n.bytes()) {
      for (unsigned char c : b->v) v.push_back(c);
    } else if (const Nums* a = n.nums()) v = a->v;
    else type_error("expected bytes, got " + describe(n));
    return T(v);
  } else if constexpr (js::is_optional_v<T>) {
    if constexpr (js::variant_has_null_v<typename T::value_type>) {
      if (n.as<Null>()) return typename T::value_type(js::Null{});
    }
    if (n.none()) return std::nullopt;
    return from_node<typename T::value_type>(n);
  } else if constexpr (js::is_variant_v<T>) return variant_from_node<T>(n);
  else if constexpr (js::is_array_v<T>) {
    using E = typename T::value_type;
    if (const Nums* a = n.nums()) {
      if constexpr (std::is_same_v<E, double>) return T(std::vector<double>(a->v));
      else {
        std::vector<E> v;
        v.reserve(a->v.size());
        for (double x : a->v) v.push_back(from_node<E>(Node(x)));
        return T(std::move(v));
      }
    }
    const Arr* a = n.arr();
    if (!a) type_error("expected a list or an array, got " + describe(n));
    std::vector<E> v;
    v.reserve(a->size());
    for (const auto& e : *a) v.push_back(element_from_node<E>(e));
    return T(std::move(v));
  } else if constexpr (js::is_std_array_v<T> || js::is_tuple_v<T>) {
    const Nums* q = n.nums();
    const Arr* a = n.arr();
    if ((q ? q->v.size() : a ? a->size() : std::size_t(-1)) != std::tuple_size_v<T>)
      type_error("expected " + std::to_string(std::tuple_size_v<T>) + " values, got " + describe(n));
    auto at = [&](std::size_t i) { return q ? Node(q->v[i]) : (*a)[i]; };
    return [&]<std::size_t... I>(std::index_sequence<I...>) {
      return T{element_from_node<std::tuple_element_t<I, T>>(at(I))...};
    }(std::make_index_sequence<std::tuple_size_v<T>>{});
  } else if constexpr (js::is_dict_v<T>) {
    if (const JsHandle* h = js_handle(n)) return js::from_value<T>(h->value(h->p));
    const Dict* d = n.dict();
    if (!d) type_error((python_words ? "expected a dict, got " : "expected a dictionary, got ") + describe(n));
    T out;
    if (d->marks) out.p_->props = *std::static_pointer_cast<js::Rc<void>>(d->marks);
    for (const auto& [k, v] : *d) {
      if (hidden(k)) {
        js::dict_props(out).ref(k) = from_node<js::Value>(v);
        continue;
      }
      if (skipped_column<typename T::value_type>(v)) continue;
      try {
        out.ref(k) = element_from_node<typename T::value_type>(v);
      } catch (const js::TypeError& e) {
        type_error("'" + k + "': " + e.message);
      }
    }
    return out;
  } else if constexpr (js::is_set_v<T>) {
    T s;
    for (const auto& e : from_node<js::Array<bare_t<decltype(s.values().vec()[0])>>>(n).vec()) s.add(e);
    return s;
  } else if constexpr (js::is_obj_v<T>) {
    using S = typename T::element_type;
    if constexpr (js::is_struct_v<S>) {
      if (n.none()) return nullptr;
      if (const JsHandle* h = js_handle(n)) {
        if (*h->type == typeid(S)) return js::static_pointer_cast<S>(h->p);
        // (another type of the same object, an LmFormulaResult given as an LmResult: a view that remembers the original,
        // as a cast between struct types makes it)
        T o = js::from_value<T>(h->value(h->p));
        if constexpr (js::has_origin<S>::value) {
          o->js_origin = h->p;
          o->js_origin_type = h->type;
          o->js_origin_value = h->value;
        }
        return o;
      }
      const Dict* d = n.dict();
      if (!d) type_error((python_words ? "expected a dict or a result, got " : "expected a dictionary or a result, got ") + describe(n));
      auto o = js::make<S>();
      std::vector<const Node*> used;
      o->js_fields([&](const char* k, auto& field) {
        using M = bare_t<decltype(field)>;
        const Node* v = find_field<S>(*d, k);
        if (v) used.push_back(v);
        if (!v || v->as<Undef>()) {
          if constexpr (!js::is_optional_v<M> && !std::is_same_v<M, js::Value> && !js::is_function_v<M>)
            type_error("'" + snake_of(k) + "' is required");
          return;
        }
        try {
          field = element_from_node<M>(*v);
        } catch (const js::TypeError& e) {
          type_error("'" + snake_of(k) + "': " + e.message);
        }
      });
      for (const auto& [k, v] : *d) {
        if (std::find(used.begin(), used.end(), &v) != used.end()) continue;
        o->js_extra_keys.push_back(k);
        if constexpr (js::has_extra<S>::value) o->js_extra.ref(k) = from_node<js::Value>(v);
      }
      return o;
    } else type_error(python_words ? "this argument cannot be given from Python" : "this argument cannot be given here");
  } else if constexpr (js::is_function_v<T>) {
    if (auto c = n.callable()) return Fn<T>::from(c);
    type_error("expected a function, got " + describe(n));
  }
  else type_error(python_words ? "this argument cannot be given from Python" : "this argument cannot be given here");
}

template <class T>
T arg(const std::vector<Node>& a, std::size_t i) {
  static const Node undef;
  try {
    return from_node<T>(i < a.size() ? a[i] : undef);
  } catch (const js::TypeError& e) {
    type_error("argument " + std::to_string(i + 1) + ": " + e.message);
  }
}
template <class T>
T rest(const std::vector<Node>& a, std::size_t i) {
  std::vector<typename T::value_type> v;
  for (std::size_t k = i; k < a.size(); ++k) v.push_back(element_from_node<typename T::value_type>(a[k]));
  return T(std::move(v));
}

// rCode(name, args): the names of the function and of its options as they are written here (glm_summary, na_action) are
// taken for those of rStats.js, which the table of the functions has. A name of rStats.js, or an unknown one, stays.
template <class Table>
void r_code_names(js::String& name, js::Array<js::Value>& args, const Table& table) {
  const auto js_name = [](const auto& keys, const js::String& given) {
    const std::string g = std::string(given);
    std::string found;
    for (const js::String& k : keys) {
      const std::string own = std::string(k);
      if (own == g) return given;
      if (snake(own) == g || snake(own) + "_" == g) found = own;
    }
    return found.empty() ? given : js::String(found);
  };
  // (None in the place of an argument: left out, as in a call of the function)
  for (js::Value& a : args.vec()) if (a.is<js::Null>()) a = js::Value();
  name = js_name(js::Object_keys(table), name);
  if (!js::has_in(table, name)) return;
  const auto fn = js::get(table, name);
  const double at = fn->optionsAt ? (*fn->optionsAt)(args) : fn->arity - 1;
  if (!(at >= 0 && at < js::length(args))) return;
  const js::Value given = js::get(args, at);
  if (!given.is<js::Dict<js::Value>>()) return;
  const auto known = js::Object_keys(fn->options);
  js::Dict<js::Value> options;
  const auto from = js::cast<js::Dict<js::Value>>(given);
  // (None as an option: left out too, except where null has a meaning, the quantity a power function solves for)
  for (const js::String& k : js::Object_keys(from)) {
    const js::String key = js_name(known, k);
    const js::Value v = js::get(from, k);
    const bool keep = !v.is<js::Null>() || !js::has_in(fn->options, key) || (fn->nullable && fn->nullable->includes(key));
    options.ref(key) = keep ? v : js::Value();
  }
  args.vec()[static_cast<std::size_t>(at)] = js::Value(options);
}

}  // namespace rspy
