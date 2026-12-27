// JS arrays (reference semantics) and Float64Array (a view on a shared buffer).
#pragma once

#include <bit>

#include "js_core.hpp"

namespace js {

template <class T>
class Array;
template <class T>
struct is_array : std::false_type {};
template <class T>
struct is_array<Array<T>> : std::true_type {};
template <class T>
inline constexpr bool is_array_v = is_array<bare_t<T>>::value;

// An array index from a JS number: npos when it is not a non-negative integer (a property, not an element)
inline constexpr std::size_t npos = static_cast<std::size_t>(-1);
// (the integer test is a cast and back, not std::trunc: without SSE4.1 that is a call into the CRT, 3x the cost of the
// whole check, and this runs on every element access)
// (ToNumber, js_value.hpp: new TypedArray(array) below)
template <class T>
double to_number(const T& x);

// The element type of the (first) array alternative of a variant; void for another type
template <class T>
struct array_value_of {
  using type = void;
};
template <class U>
struct array_value_of<Array<U>> {
  using type = U;
};
template <class... Ts>
struct first_array_value {
  using type = void;
};
template <class T, class... Ts>
struct first_array_value<T, Ts...> {
  using type = std::conditional_t<!std::is_void_v<typename array_value_of<T>::type>, typename array_value_of<T>::type, typename first_array_value<Ts...>::type>;
};
template <class T>
struct variant_array_elem {
  using type = void;
};
template <class... Ts>
struct variant_array_elem<std::variant<Ts...>> : first_array_value<Ts...> {};

inline std::size_t index_of_number(double i) {
  if (!(i >= 0) || i >= 9007199254740992.0) return npos;
  const std::size_t k = static_cast<std::size_t>(i);
  return static_cast<double>(k) == i ? k : npos;
}

// An index the converter knows to be an integer (or ±Infinity) whenever it is evaluated (emit.mjs isIntExpr: loop
// counters, lengths, sums and products of them): js::ii(i). Its element access skips the check that the number is an
// integer, which was a third of the time of autoArima's Kalman filter. Only Array and the typed arrays take it.
struct IntIdx {
  double v;
};
inline IntIdx ii(double v) { return {v}; }
inline std::size_t index_of_int(double i) {
#if defined(__aarch64__)
  // (fcvtzs saturates: ±Infinity gives the largest or smallest integer, out of range either way)
  std::int64_t k;
  __asm__("fcvtzs %x0, %d1" : "=r"(k) : "w"(i));
#else
  if (!(i > -9.2e18 && i < 9.2e18)) return npos;
  const std::int64_t k = static_cast<std::int64_t>(i);
#endif
  return static_cast<std::uint64_t>(k) < (std::uint64_t{1} << 53) ? static_cast<std::size_t>(k) : npos;
}

// The parameter types of a callable with one (non-template) call operator: a std::function or a plain lambda
template <class M>
struct member_params {
  static constexpr bool known = false;
};
template <class C, class R, class... A>
struct member_params<R (C::*)(A...) const> {
  static constexpr bool known = true;
  static constexpr std::size_t arity = sizeof...(A);
  using tuple = std::tuple<bare_t<A>...>;
};
template <class C, class R, class... A>
struct member_params<R (C::*)(A...)> : member_params<R (C::*)(A...) const> {};
template <class F, class = void>
struct callable_params {
  static constexpr bool known = false;
  static constexpr std::size_t arity = 0;
};
template <class F>
struct callable_params<F, std::void_t<decltype(&F::operator())>> : member_params<decltype(&F::operator())> {};
template <class F, std::size_t I>
using callable_param_t = std::tuple_element_t<I, typename callable_params<F>::tuple>;

// Calls a callback with as many of (value, index, array) as it accepts, as JS does. A callback whose parameter type
// differs from the element type (a std::function declared with a wider or narrower TS type) gets the element cast.
template <class F, class T, class A>
decltype(auto) invoke_cb(F& f, const T& v, double i, const A& arr) {
  using CP = callable_params<F>;
  if constexpr (is_optional_v<F>) {
    // a callback parameter typed `f?: (...) => ...`
    if (!f) throw TypeError("undefined is not a function");
    return invoke_cb(*f, v, i, arr);
  } else {
    // (an empty std::function: a field a JSON argument could not carry, a hole)
    if constexpr (is_function_v<F>) {
      if (!f) throw TypeError("undefined is not a function");
    }
    if constexpr (std::is_invocable_v<F&, const T&, double, const A&>) return f(v, i, arr);
    else if constexpr (std::is_invocable_v<F&, const T&, double>) return f(v, i);
    else if constexpr (std::is_invocable_v<F&, const T&>) return f(v);
    else if constexpr (std::is_invocable_v<F&>) return f();
    else if constexpr (CP::known && CP::arity >= 3) return f(cast<callable_param_t<F, 0>>(v), i, cast<callable_param_t<F, 2>>(arr));
    else if constexpr (CP::known && CP::arity == 2) return f(cast<callable_param_t<F, 0>>(v), i);
    else return f(cast<callable_param_t<F, 0>>(v));
  }
}
template <class F, class Acc, class T, class A>
decltype(auto) invoke_reduce_cb(F& f, const Acc& acc, const T& v, double i, const A& arr) {
  using CP = callable_params<F>;
  if constexpr (is_function_v<F>) {
    if (!f) throw TypeError("undefined is not a function");
  }
  if constexpr (std::is_invocable_v<F&, const Acc&, const T&, double, const A&>) return f(acc, v, i, arr);
  else if constexpr (std::is_invocable_v<F&, const Acc&, const T&, double>) return f(acc, v, i);
  else if constexpr (std::is_invocable_v<F&, const Acc&, const T&>) return f(acc, v);
  else if constexpr (CP::known && CP::arity >= 3) return f(cast<callable_param_t<F, 0>>(acc), cast<callable_param_t<F, 1>>(v), i);
  else return f(cast<callable_param_t<F, 0>>(acc), cast<callable_param_t<F, 1>>(v));
}

// An element of an Array<bool> as an assignment target (std::vector<bool> has no bool&)
struct BoolRef {
  std::vector<bool>* v;
  std::size_t k;
  operator bool() const { return (*v)[k]; }
  BoolRef& operator=(bool b) {
    (*v)[k] = b;
    return *this;
  }
  BoolRef& operator=(const BoolRef& o) { return *this = static_cast<bool>(o); }
};

// The relative index of slice / splice / fill: negative counts from the end, clamped to [0, len]
inline std::size_t relative_index(double rel, std::size_t len, std::size_t dflt) {
  if (js::fp::isnan(rel)) return 0;
  double r = std::trunc(rel);
  double l = static_cast<double>(len);
  if (r < 0) return static_cast<std::size_t>(std::max(l + r, 0.0));
  (void)dflt;
  return static_cast<std::size_t>(std::min(r, l));
}

// A stable merge sort with a JS comparator (a before b when cmp(a, b) < 0; NaN counts as 0). Unlike std::sort it
// stays well defined for an inconsistent comparator.
template <class T, class Less>
void stable_merge_sort(std::vector<T>& v, Less less) {
  std::size_t n = v.size();
  if (n < 2) return;
  std::vector<T> tmp(n);
  for (std::size_t width = 1; width < n; width *= 2) {
    for (std::size_t lo = 0; lo < n; lo += 2 * width) {
      std::size_t mid = std::min(lo + width, n), hi = std::min(lo + 2 * width, n);
      std::size_t i = lo, j = mid, k = lo;
      while (i < mid && j < hi) tmp[k++] = less(v[j], v[i]) ? v[j++] : v[i++];
      while (i < mid) tmp[k++] = v[i++];
      while (j < hi) tmp[k++] = v[j++];
    }
    v.swap(tmp);
  }
}

template <class T>
bool strict_equals(const T& a, const T& b);
template <class T>
bool same_value_zero(const T& a, const T& b) {
  if constexpr (std::is_same_v<T, double>) return a == b || (js::fp::isnan(a) && js::fp::isnan(b));
  else return strict_equals(a, b);
}

template <class T>
class Array {
 public:
  using value_type = T;
  // The elements, and the named properties set on the array (`attachState(matrix, ...)`: a Dict<Value> made on
  // demand by js_value.hpp's array_props; shared by the dynamic-value copies of the array)
  struct Store : std::vector<T> {
    using std::vector<T>::vector;
    Store() = default;
    Store(std::vector<T> v) : std::vector<T>(std::move(v)) {}
    js::Rc<void> props;
    bool hole = false;  // (the store of hole_instance)
  };
  js::Rc<Store> p_;

  Array() : p_(js::make_rc<Store>()) {}
  Array(std::initializer_list<T> il) : p_(js::make_rc<Store>(il)) {}
  explicit Array(std::vector<T> v) : p_(js::make_rc<Store>(std::move(v))) {}
  template <std::size_t N>
  Array(const std::array<T, N>& a) : p_(js::make_rc<Store>(a.begin(), a.end())) {}
  // The array a hole of an array of arrays holds (elem_hole): shared, always empty
  static const Array& hole_instance() {
    static const Array h = [] {
      Array a;
      a.p_->hole = true;
      return a;
    }();
    return h;
  }
  // (a flag of the store, not a comparison with hole_instance: a function-local static is a thread-safe
  // initialization check at every use, at every push)
  bool is_array_hole() const { return p_ && p_->hole; }
  // A hole: undefined (NaN for numbers; for an array element the shared hole_instance, which get_opt reads undefined)
  // (a number hole is a NaN of its own bits, which get_opt reads as undefined: `sums[ix] = (sums[ix] ?? 0) + t` of a
  // `[]` written out of order, gee.ts's unstructured alpha, where a plain NaN stayed NaN. As a value it is NaN; one
  // computed from it may keep its bits, an approximation)
  static constexpr std::uint64_t HOLE_NAN = 0x7FF80000000BAD01ull;
  // (a variant with a number alternative, survreg's `new Array<string | number | boolean>(n)`: the number hole, which
  // `out[c] === undefined` finds; its default, false, was taken for a value)
  template <class V>
  struct number_variant : std::false_type {};
  template <class... A>
  struct number_variant<std::variant<A...>> : std::bool_constant<(std::is_same_v<A, double> || ...)> {};
  static T elem_hole() {
    if constexpr (is_array_v<T>) return T::hole_instance();
    else if constexpr (std::is_same_v<T, double>) return std::bit_cast<double>(HOLE_NAN);
    else if constexpr (number_variant<T>::value) return T(std::bit_cast<double>(HOLE_NAN));
    else return hole<T>();
  }
  static bool is_elem_hole(const T& e) {
    if constexpr (is_array_v<T>) return e.is_array_hole();
    else if constexpr (std::is_same_v<T, double>) return std::bit_cast<std::uint64_t>(e) == HOLE_NAN;
    else if constexpr (number_variant<T>::value) return std::holds_alternative<double>(e) && std::bit_cast<std::uint64_t>(std::get<double>(e)) == HOLE_NAN;
    else return false;
  }
  // new Array(n): n holes (undefined; NaN for numbers)
  static Array of_length(double n) {
    if (index_of_number(n) == npos || n > 4294967295.0) throw RangeError("Invalid array length");
    return Array(std::vector<T>(static_cast<std::size_t>(n), elem_hole()));
  }

  std::vector<T>& vec() const { return *p_; }
  std::size_t size() const { return p_->size(); }
  double length() const { return static_cast<double>(p_->size()); }
  // a.length = n: its value is n (`a.length = b.length = 0`)
  double set_length(double n) {
    if (index_of_number(n) == npos || n > 4294967295.0) throw RangeError("Invalid array length");
    p_->resize(static_cast<std::size_t>(n), elem_hole());
    return n;
  }

  // a[i] read: undefined (a hole value) outside the elements
  T get(double i) const { return get_at(index_of_number(i)); }
  T get(IntIdx i) const { return get_at(index_of_int(i.v)); }
  T get_at(std::size_t k) const { return k < p_->size() ? (*p_)[k] : hole<T>(); }
  Opt<T> get_opt(double i) const { return get_opt_at(index_of_number(i)); }
  Opt<T> get_opt(IntIdx i) const { return get_opt_at(index_of_int(i.v)); }
  Opt<T> get_opt_at(std::size_t k) const {
    if (k < p_->size() && !is_elem_hole((*p_)[k])) return (*p_)[k];
    return std::nullopt;
  }
  // a[i] as an assignment target: grows the array as JS does
  decltype(auto) ref(double i, std::source_location loc = std::source_location::current()) const { return ref_at(index_of_number(i), i, loc); }
  decltype(auto) ref(IntIdx i, std::source_location loc = std::source_location::current()) const { return ref_at(index_of_int(i.v), i.v, loc); }
  // (the growth and the throw out of line: with them inline, ref_at was a call in every element write; it was most of
  // the inner loop of mvrnorm's jacobiEigen)
  [[gnu::always_inline]] decltype(auto) ref_at(std::size_t k, double i, std::source_location loc) const {
    if (k >= p_->size()) [[unlikely]] grow_to(k, i, loc);
    if constexpr (std::is_same_v<T, bool>) return BoolRef{p_.get(), k};
    else return static_cast<T&>((*p_)[k]);
  }
  [[gnu::noinline, gnu::cold]] void grow_to(std::size_t k, double i, std::source_location loc) const {
    if (k == npos) {
      // (with the call site: the generated code carries the TS line in a comment there)
      String f = loc.file_name();
      f = f.substr(f.find_last_of("/\\") + 1);
      throw Unsupported("array property assignment with a non-index key (" + to_string(i) + ") at " + f + ":" + std::to_string(loc.line()));
    }
    p_->resize(k + 1, elem_hole());
  }
  // copyWithin(target, start, end): copies a range of the array to another position in place
  const Array& copyWithin(double target, double start, Opt<double> end = std::nullopt) const {
    std::size_t n = p_->size();
    std::size_t to = relative_index(target, n, 0), from = relative_index(start, n, 0);
    std::size_t e = end ? relative_index(*end, n, n) : n;
    if (e < from) e = from;
    std::size_t count = std::min(e - from, n - to);
    std::vector<T> tmp(p_->begin() + from, p_->begin() + from + count);
    std::copy(tmp.begin(), tmp.end(), p_->begin() + to);
    return *this;
  }

  Opt<T> at(double i) const {
    double n = length();
    double k = std::trunc(js::fp::isnan(i) ? 0 : i);
    if (k < 0) k += n;
    return get_opt(k);
  }

  // push(...items): an item is converted to T; a js::spread(x) argument appends the elements of x
  template <class... A>
  double push(const A&... a) const {
    if (is_array_hole()) throw TypeError("Cannot read properties of undefined (reading 'push')");
    (push_part<T>(*p_, a), ...);
    return length();
  }
  Opt<T> pop() const {
    if (p_->empty()) return std::nullopt;
    T v = p_->back();
    p_->pop_back();
    return v;
  }
  Opt<T> shift() const {
    if (p_->empty()) return std::nullopt;
    T v = p_->front();
    p_->erase(p_->begin());
    return v;
  }
  template <class... A>
  double unshift(const A&... a) const {
    std::vector<T> front;
    (push_part<T>(front, a), ...);
    p_->insert(p_->begin(), front.begin(), front.end());
    return length();
  }

  Array slice(double start = 0, Opt<double> end = std::nullopt) const {
    std::size_t n = p_->size();
    std::size_t s = relative_index(start, n, 0);
    std::size_t e = end ? relative_index(*end, n, n) : n;
    if (e < s) e = s;
    return Array(std::vector<T>(p_->begin() + s, p_->begin() + e));
  }
  template <class... A>
  Array splice(double start, Opt<double> deleteCount = std::nullopt, const A&... items) const {
    std::size_t n = p_->size();
    std::size_t s = relative_index(start, n, 0);
    std::size_t dc = n - s;
    if (deleteCount) dc = static_cast<std::size_t>(std::clamp(std::trunc(js::fp::isnan(*deleteCount) ? 0 : *deleteCount), 0.0, static_cast<double>(n - s)));
    Array removed(std::vector<T>(p_->begin() + s, p_->begin() + s + dc));
    p_->erase(p_->begin() + s, p_->begin() + s + dc);
    std::vector<T> ins;
    (push_part<T>(ins, items), ...);
    p_->insert(p_->begin() + s, ins.begin(), ins.end());
    return removed;
  }
  // concat of arrays and single values
  template <class... A>
  Array concat(const A&... parts) const {
    std::vector<T> out(*p_);
    (append_part(out, parts), ...);
    return Array(std::move(out));
  }

  template <class F>
  auto map(F f) const {
    using R0 = decltype(invoke_cb(f, std::declval<const T&>(), 0.0, *this));
    std::size_t n = p_->size();
    if constexpr (std::is_void_v<R0>) {
      // a callback without a result: an array of undefined
      for (std::size_t i = 0; i < n; ++i) invoke_cb(f, get(static_cast<double>(i)), static_cast<double>(i), *this);
      return Array<Undefined>(std::vector<Undefined>(n));
    } else {
      using R = bare_t<R0>;
      std::vector<R> out;
      out.reserve(n);
      for (std::size_t i = 0; i < n; ++i) out.push_back(invoke_cb(f, get(static_cast<double>(i)), static_cast<double>(i), *this));
      return Array<R>(std::move(out));
    }
  }
  template <class F>
  Array filter(F f) const {
    std::size_t n = p_->size();
    std::vector<T> out;
    for (std::size_t i = 0; i < n && i < p_->size(); ++i) {
      T v = (*p_)[i];
      if (truthy(invoke_cb(f, v, static_cast<double>(i), *this))) out.push_back(v);
    }
    return Array(std::move(out));
  }
  template <class F>
  auto flatMap(F f) const {
    using R = bare_t<decltype(invoke_cb(f, std::declval<const T&>(), 0.0, *this))>;
    if constexpr (is_variant_v<R>) {
      // (Value is defined after this header: a type that depends on R keeps the check for the instantiation)
      using V = std::conditional_t<std::is_void_v<R>, int, Value>;
      std::vector<V> out;
      std::size_t n = p_->size();
      for (std::size_t i = 0; i < n && i < p_->size(); ++i) {
        R r = invoke_cb(f, (*p_)[i], static_cast<double>(i), *this);
        std::visit([&](const auto& a) {
          if constexpr (is_array_v<bare_t<decltype(a)>>) {
            for (const auto& e : a.vec()) out.push_back(to_value(e));
          } else out.push_back(to_value(a));
        }, r);
      }
      return Array<V>(std::move(out));
    } else if constexpr (is_array_v<R>) {
      using E = typename R::value_type;
      std::vector<E> out;
      std::size_t n = p_->size();
      for (std::size_t i = 0; i < n && i < p_->size(); ++i) {
        R r = invoke_cb(f, (*p_)[i], static_cast<double>(i), *this);
        for (std::size_t j = 0; j < r.size(); ++j) out.push_back(r.vec()[j]);
      }
      return Array<E>(std::move(out));
    } else {
      return map(f);
    }
  }
  template <class F>
  void forEach(F f) const {
    std::size_t n = p_->size();
    for (std::size_t i = 0; i < n && i < p_->size(); ++i) invoke_cb(f, (*p_)[i], static_cast<double>(i), *this);
  }
  template <class F>
  T reduce(F f) const {
    if (p_->empty()) throw TypeError("Reduce of empty array with no initial value");
    T acc = (*p_)[0];
    // (the length at the start, as JS: elements the callback appends are not visited)
    const std::size_t n = p_->size();
    for (std::size_t i = 1; i < n && i < p_->size(); ++i) acc = cast<T>(invoke_reduce_cb(f, acc, (*p_)[i], static_cast<double>(i), *this));
    return acc;
  }
  template <class F, class U>
  U reduce(F f, U init) const {
    U acc = init;
    std::size_t n = p_->size();
    for (std::size_t i = 0; i < n && i < p_->size(); ++i) acc = cast<U>(invoke_reduce_cb(f, acc, (*p_)[i], static_cast<double>(i), *this));
    return acc;
  }
  template <class F>
  T reduceRight(F f) const {
    if (p_->empty()) throw TypeError("Reduce of empty array with no initial value");
    std::size_t i = p_->size() - 1;
    T acc = (*p_)[i];
    while (i-- > 0) acc = cast<T>(invoke_reduce_cb(f, acc, (*p_)[i], static_cast<double>(i), *this));
    return acc;
  }
  template <class F, class U>
  U reduceRight(F f, U init) const {
    U acc = init;
    for (std::size_t i = p_->size(); i-- > 0;) acc = cast<U>(invoke_reduce_cb(f, acc, (*p_)[i], static_cast<double>(i), *this));
    return acc;
  }
  template <class F>
  bool some(F f) const {
    // (the length at the start, as JS: elements the callback appends are not visited)
    const std::size_t n = p_->size();
    for (std::size_t i = 0; i < n && i < p_->size(); ++i)
      if (truthy(invoke_cb(f, (*p_)[i], static_cast<double>(i), *this))) return true;
    return false;
  }
  template <class F>
  bool every(F f) const {
    // (the length at the start, as JS: elements the callback appends are not visited)
    const std::size_t n = p_->size();
    for (std::size_t i = 0; i < n && i < p_->size(); ++i)
      if (!truthy(invoke_cb(f, (*p_)[i], static_cast<double>(i), *this))) return false;
    return true;
  }
  template <class F>
  Opt<T> find(F f) const {
    // (the length at the start, as JS: elements the callback appends are not visited)
    const std::size_t n = p_->size();
    for (std::size_t i = 0; i < n && i < p_->size(); ++i)
      if (truthy(invoke_cb(f, (*p_)[i], static_cast<double>(i), *this))) return (*p_)[i];
    return std::nullopt;
  }
  template <class F>
  double findIndex(F f) const {
    // (the length at the start, as JS: elements the callback appends are not visited)
    const std::size_t n = p_->size();
    for (std::size_t i = 0; i < n && i < p_->size(); ++i)
      if (truthy(invoke_cb(f, (*p_)[i], static_cast<double>(i), *this))) return static_cast<double>(i);
    return -1;
  }
  template <class F>
  Opt<T> findLast(F f) const {
    for (std::size_t i = p_->size(); i-- > 0;)
      if (truthy(invoke_cb(f, (*p_)[i], static_cast<double>(i), *this))) return (*p_)[i];
    return std::nullopt;
  }
  template <class F>
  double findLastIndex(F f) const {
    for (std::size_t i = p_->size(); i-- > 0;)
      if (truthy(invoke_cb(f, (*p_)[i], static_cast<double>(i), *this))) return static_cast<double>(i);
    return -1;
  }
  double indexOf(const T& v, double from = 0) const {
    std::size_t s = relative_index(from, p_->size(), 0);
    for (std::size_t i = s; i < p_->size(); ++i) {
      T e = (*p_)[i];
      if (strict_equals(e, v)) return static_cast<double>(i);
    }
    return -1;
  }
  double lastIndexOf(const T& v) const {
    for (std::size_t i = p_->size(); i-- > 0;) {
      T e = (*p_)[i];
      if (strict_equals(e, v)) return static_cast<double>(i);
    }
    return -1;
  }
  bool includes(const T& v) const {
    for (const T& e : *p_)
      if (same_value_zero(e, v)) return true;
    return false;
  }
  String join(const String& sep = ",") const {
    String out;
    for (std::size_t i = 0; i < p_->size(); ++i) {
      if (i) out += sep;
      out += join_item((*p_)[i]);
    }
    return out;
  }
  String join(const Opt<String>& sep) const { return join(sep.value_or(String(","))); }
  String join(const char* sep) const { return join(String(sep)); }
  const Array& reverse() const {
    std::reverse(p_->begin(), p_->end());
    return *this;
  }
  template <class F>
  const Array& sort(F cmp) const {
    if constexpr (is_optional_v<F>) {
      // sort(cmp) with `cmp?: (a, b) => number`
      if (cmp) return sort(*cmp);
      return sort();
    } else {
      stable_merge_sort(*p_, [&](const T& a, const T& b) { return cast<double>(cmp(a, b)) < 0; });
      return *this;
    }
  }
  // sort() without a comparator compares the string forms
  const Array& sort() const {
    stable_merge_sort(*p_, [](const T& a, const T& b) { return to_string(a) < to_string(b); });
    return *this;
  }
  template <class F>
  Array toSorted(F cmp) const {
    Array c = slice();
    c.sort(cmp);
    return c;
  }
  Array toSorted() const {
    Array c = slice();
    c.sort();
    return c;
  }
  Array toReversed() const {
    Array c = slice();
    c.reverse();
    return c;
  }
  const Array& fill(const T& v, double start = 0, Opt<double> end = std::nullopt) const {
    std::size_t n = p_->size();
    std::size_t s = relative_index(start, n, 0);
    std::size_t e = end ? relative_index(*end, n, n) : n;
    for (std::size_t i = s; i < e; ++i) (*p_)[i] = v;
    return *this;
  }
  Array<double> keys() const {
    std::vector<double> k(p_->size());
    for (std::size_t i = 0; i < k.size(); ++i) k[i] = static_cast<double>(i);
    return Array<double>(std::move(k));
  }
  Array<std::tuple<double, T>> entries() const {
    std::vector<std::tuple<double, T>> e;
    for (std::size_t i = 0; i < p_->size(); ++i) e.emplace_back(static_cast<double>(i), (*p_)[i]);
    return Array<std::tuple<double, T>>(std::move(e));
  }
  Array values() const { return slice(); }
  // flat(): one level
  auto flat() const {
    if constexpr (is_array_v<T>) {
      using E = typename T::value_type;
      std::vector<E> out;
      for (const auto& a : *p_) out.insert(out.end(), a.vec().begin(), a.vec().end());
      return Array<E>(std::move(out));
    } else if constexpr (!std::is_void_v<typename variant_array_elem<T>::type>) {
      // (a union of an array and single values: the arrays spread, the others as they are)
      using E = typename variant_array_elem<T>::type;
      std::vector<E> out;
      for (const auto& v : *p_) {
        std::visit([&](const auto& a) {
          using A = bare_t<decltype(a)>;
          if constexpr (is_array_v<A>) {
            for (const auto& e : a.vec()) out.push_back(cast<E>(e));
          } else out.push_back(cast<E>(a));
        }, v);
      }
      return Array<E>(std::move(out));
    } else if constexpr (std::is_same_v<T, Value>) {
      return flat_values(*this);  // (js_value.hpp: the dynamic values that are arrays spread)
    } else {
      return slice();
    }
  }

  // for-of: indexes the live array, so elements pushed during the loop are visited, as in JS
  struct iterator {
    const Array* a;
    std::size_t i;
    T operator*() const { return (*a->p_)[i]; }
    iterator& operator++() {
      ++i;
      return *this;
    }
    bool operator!=(const iterator&) const { return i < a->p_->size(); }
  };
  iterator begin() const { return {this, 0}; }
  iterator end() const { return {this, 0}; }

 private:
  template <class U>
  static String join_item(const U& v) {
    if constexpr (is_optional_v<U>) return v ? join_item(*v) : String();
    else return to_string(v);
  }
  // concat: an array argument (of any element type) contributes its elements, anything else is one element
  template <class P>
  static void append_part(std::vector<T>& out, const P& part) {
    if constexpr (std::is_same_v<P, Array>) out.insert(out.end(), part.p_->begin(), part.p_->end());
    else if constexpr (is_array_v<P>) {
      for (const auto& e : part.vec()) out.push_back(cast<T>(e));
    } else if constexpr (requires { append_spread(out, part); }) append_spread(out, part);
    else out.push_back(cast<T>(part));
  }
};

template <class T>
String to_string(const Array<T>& a) {
  return a.join(String(","));
}

// An iterator over the elements of an array (a.values(), map.keys(), set.entries(), ...): next() and for-of consume it
template <class T>
class Iter {
 public:
  using value_type = T;
  Array<T> a_;
  js::Rc<std::size_t> i_ = js::make_rc<std::size_t>(0);

  Iter() = default;
  template <class U>
  Iter(const Array<U>& a) : a_(cast<Array<T>>(a)) {}

  std::size_t size() const { return *i_ < a_.size() ? a_.size() - *i_ : 0; }
  double length() const { return static_cast<double>(size()); }
  // { value, done } as a dynamic value (defined in js_value.hpp)
  Value next() const;
  // the remaining elements (consumed)
  std::vector<T> rest() const {
    std::vector<T> out(a_.vec().begin() + std::min(*i_, a_.size()), a_.vec().end());
    *i_ = a_.size();
    return out;
  }

  struct iterator {
    const Iter* it;
    T operator*() const { return it->a_.get(static_cast<double>(*it->i_)); }
    iterator& operator++() {
      ++*it->i_;
      return *this;
    }
    bool operator!=(const iterator&) const { return *it->i_ < it->a_.size(); }
  };
  iterator begin() const { return {this}; }
  iterator end() const { return {this}; }
};
template <class T>
struct is_iter : std::false_type {};
template <class T>
struct is_iter<Iter<T>> : std::true_type {};
template <class T>
inline constexpr bool is_iter_v = is_iter<bare_t<T>>::value;

// Array.isArray
template <class T>
bool Array_isArray(const T& v) {
  if constexpr (is_variant_v<T>) return std::visit([](const auto& a) { return Array_isArray(a); }, v);
  else if constexpr (is_optional_v<T>) return v && Array_isArray(*v);
  // (a tuple is a JS array too: `Array.isArray(sparse)` on `readonly [number, number] | false`)
  else return is_array_v<T> || is_std_array_v<T> || is_tuple_v<T>;
}

// ---------------------------------------------------------------------------------------------------------------
// ---------------------------------------------------------------------------------------------------------------
// Typed arrays: a view (offset, length) on a shared buffer, so that subarray aliases its parent. Elements are read
// as numbers and converted on write as JS does (Int32Array wraps modulo 2^32, Uint8ClampedArray rounds and clamps).

struct Clamped8 {};  // the storage tag of Uint8ClampedArray

template <class S>
struct typed_storage {
  using type = S;
};
template <>
struct typed_storage<Clamped8> {
  using type = std::uint8_t;
};

template <class S>
typename typed_storage<S>::type typed_convert(double v) {
  if constexpr (std::is_same_v<S, double>) return v;
  else if constexpr (std::is_same_v<S, float>) return static_cast<float>(v);
  else if constexpr (std::is_same_v<S, Clamped8>) {
    if (js::fp::isnan(v) || v <= 0) return 0;
    if (v >= 255) return 255;
    double f = std::floor(v);
    double r = v - f;
    if (r > 0.5 || (r == 0.5 && std::fmod(f, 2) != 0)) f += 1;
    return static_cast<std::uint8_t>(f);
  } else if constexpr (std::is_signed_v<S>) return static_cast<S>(toInt32(v));
  else return static_cast<S>(toUint32(v));
}

// An element of a non-Float64 typed array as an assignment target
template <class S>
struct TypedRef {
  using E = typename typed_storage<S>::type;
  E* p;
  operator double() const { return p ? static_cast<double>(*p) : NaN; }
  TypedRef& operator=(double v) {
    if (p) *p = typed_convert<S>(v);
    return *this;
  }
  TypedRef& operator=(const TypedRef& o) { return *this = static_cast<double>(o); }
  TypedRef& operator+=(double v) { return *this = static_cast<double>(*this) + v; }
  TypedRef& operator-=(double v) { return *this = static_cast<double>(*this) - v; }
  TypedRef& operator*=(double v) { return *this = static_cast<double>(*this) * v; }
  TypedRef& operator/=(double v) { return *this = static_cast<double>(*this) / v; }
  TypedRef& operator++() { return *this += 1; }
  TypedRef& operator--() { return *this -= 1; }
  double operator++(int) {
    double old = *this;
    *this += 1;
    return old;
  }
  double operator--(int) {
    double old = *this;
    *this -= 1;
    return old;
  }
};

template <class S>
inline constexpr const char* typed_name() {
  if constexpr (std::is_same_v<S, double>) return "Float64Array";
  else if constexpr (std::is_same_v<S, float>) return "Float32Array";
  else if constexpr (std::is_same_v<S, Clamped8>) return "Uint8ClampedArray";
  else if constexpr (std::is_same_v<S, std::int8_t>) return "Int8Array";
  else if constexpr (std::is_same_v<S, std::uint8_t>) return "Uint8Array";
  else if constexpr (std::is_same_v<S, std::int16_t>) return "Int16Array";
  else if constexpr (std::is_same_v<S, std::uint16_t>) return "Uint16Array";
  else if constexpr (std::is_same_v<S, std::int32_t>) return "Int32Array";
  else return "Uint32Array";
}

// ArrayBuffer: a shared, fixed-length block of bytes. Typed arrays, DataViews and BigInt64Array are views on it
// (byteOffset, length), so that `new Uint8Array(x.buffer, x.byteOffset, x.byteLength)` and
// `new DataView(bytes.buffer, ...)` alias the same bytes as in JS.
class ArrayBuffer {
 public:
  js::Rc<std::vector<unsigned char>> bytes;
  ArrayBuffer() : bytes(js::make_rc<std::vector<unsigned char>>()) {}
  explicit ArrayBuffer(double n) {
    std::size_t k = index_of_number(n);
    if (k == npos) throw RangeError("Array buffer allocation failed");
    bytes = js::make_rc<std::vector<unsigned char>>(k, 0);
  }
  explicit ArrayBuffer(js::Rc<std::vector<unsigned char>> b) : bytes(std::move(b)) {}
  std::size_t size() const { return bytes->size(); }
  double byteLength() const { return static_cast<double>(bytes->size()); }
  unsigned char* data() const { return bytes->data(); }
  ArrayBuffer slice(double begin = 0, Opt<double> end = std::nullopt) const {
    std::size_t s = relative_index(begin, size(), 0);
    std::size_t e = end ? relative_index(*end, size(), size()) : size();
    if (e < s) e = s;
    return ArrayBuffer(js::make_rc<std::vector<unsigned char>>(data() + s, data() + e));
  }
};

template <class S>
class TypedArray {
 public:
  using value_type = double;
  using E = typename typed_storage<S>::type;
  static constexpr std::size_t BYTES = sizeof(E);
  js::Rc<std::vector<unsigned char>> bytes_;  // the ArrayBuffer
  std::size_t boff_ = 0, len_ = 0;                      // byteOffset, length (in elements)
  // the first element: bytes_->data() + boff_, kept so that an element access is one load and not two through the
  // shared_ptr and the vector. Set by sync_() wherever bytes_ or boff_ is set (the constructors, subarray); an
  // ArrayBuffer never changes its size, so the pointer stays valid as long as bytes_ holds the buffer. A copy of the
  // view copies it with bytes_ (the same buffer).
  E* ptr_ = nullptr;
  // where a write outside the view goes (ref): a member, not a thread_local, whose address took a TLS lookup on every
  // element write (arima's Kalman filter)
  mutable double scratch_ = 0;
  void sync_() { ptr_ = reinterpret_cast<E*>(bytes_->data() + boff_); }

  TypedArray() : bytes_(js::make_rc<std::vector<unsigned char>>()) { sync_(); }
  explicit TypedArray(double n) {
    std::size_t k = index_of_number(n);
    if (k == npos) throw RangeError("Invalid typed array length: " + to_string(n));
    bytes_ = js::make_rc<std::vector<unsigned char>>(k * BYTES, 0);
    len_ = k;
    sync_();
  }
  TypedArray(std::initializer_list<double> il) : TypedArray(std::vector<double>(il)) {}
  explicit TypedArray(const std::vector<double>& v) : TypedArray(static_cast<double>(v.size())) {
    for (std::size_t i = 0; i < v.size(); ++i) data()[i] = typed_convert<S>(v[i]);
  }
  // new TypedArray(buffer, byteOffset?, length?): a view on the buffer (the messages are V8's)
  explicit TypedArray(const ArrayBuffer& b, double byteOffset = 0, Opt<double> length = std::nullopt) {
    const String name = typed_name<S>();
    std::size_t o = index_of_number(byteOffset);
    if (o == npos || o > b.size()) throw RangeError("Start offset " + to_string(byteOffset) + " is outside the bounds of the buffer");
    if (o % BYTES != 0) throw RangeError("start offset of " + name + " should be a multiple of " + to_string(static_cast<double>(BYTES)));
    if (!length) {
      if ((b.size() - o) % BYTES != 0) throw RangeError("byte length of " + name + " should be a multiple of " + to_string(static_cast<double>(BYTES)));
      len_ = (b.size() - o) / BYTES;
    } else {
      std::size_t k = index_of_number(*length);
      if (k == npos || o + k * BYTES > b.size()) throw RangeError("Invalid typed array length: " + to_string(*length));
      len_ = k;
    }
    bytes_ = b.bytes;
    boff_ = o;
    sync_();
  }
  // new TypedArray(arrayLike): a copy, each element ToNumber ("3" is 3)
  template <class T>
  explicit TypedArray(const Array<T>& a) {
    std::vector<double> v;
    v.reserve(a.size());
    for (const auto& e : a.vec()) v.push_back(to_number(e));
    *this = TypedArray(v);
  }
  template <class S2>
  explicit TypedArray(const TypedArray<S2>& o) : TypedArray(o.to_doubles()) {}
  static TypedArray copy_of(const TypedArray& o) { return TypedArray(o.to_doubles()); }

  E* data() const { return ptr_; }
  std::size_t size() const { return len_; }
  double length() const { return static_cast<double>(len_); }
  ArrayBuffer buffer() const { return ArrayBuffer(bytes_); }
  double byteOffset() const { return static_cast<double>(boff_); }
  double byteLength() const { return static_cast<double>(len_ * BYTES); }
  std::vector<double> to_doubles() const {
    std::vector<double> v(len_);
    for (std::size_t i = 0; i < len_; ++i) v[i] = static_cast<double>(data()[i]);
    return v;
  }
  std::vector<double> vec_copy() const { return to_doubles(); }
  double at_index(std::size_t i) const { return static_cast<double>(data()[i]); }

  double get(double i) const { return get_at(index_of_number(i)); }
  double get(IntIdx i) const { return get_at(index_of_int(i.v)); }
  double get_at(std::size_t k) const { return k < len_ ? static_cast<double>(data()[k]) : NaN; }
  Opt<double> get_opt(double i) const { return get_opt_at(index_of_number(i)); }
  Opt<double> get_opt(IntIdx i) const { return get_opt_at(index_of_int(i.v)); }
  Opt<double> get_opt_at(std::size_t k) const {
    if (k < len_) return static_cast<double>(data()[k]);
    return std::nullopt;
  }
  // a[i] as an assignment target. A write outside the view is ignored.
  decltype(auto) ref(double i) const { return ref_at(index_of_number(i)); }
  decltype(auto) ref(IntIdx i) const { return ref_at(index_of_int(i.v)); }
  decltype(auto) ref_at(std::size_t k) const {
    if constexpr (std::is_same_v<S, double>) {
      return static_cast<double&>(k < len_ ? data()[k] : scratch_);
    } else {
      return TypedRef<S>{k < len_ ? data() + k : nullptr};
    }
  }

  const TypedArray& copyWithin(double target, double start, Opt<double> end = std::nullopt) const {
    std::size_t to = relative_index(target, len_, 0), from = relative_index(start, len_, 0);
    std::size_t e = end ? relative_index(*end, len_, len_) : len_;
    if (e < from) e = from;
    std::size_t count = std::min(e - from, len_ - to);
    std::vector<E> tmp(data() + from, data() + from + count);
    std::copy(tmp.begin(), tmp.end(), data() + to);
    return *this;
  }
  TypedArray subarray(double begin = 0, Opt<double> end = std::nullopt) const {
    std::size_t s = relative_index(begin, len_, 0);
    std::size_t e = end ? relative_index(*end, len_, len_) : len_;
    if (e < s) e = s;
    TypedArray v;
    v.bytes_ = bytes_;
    v.boff_ = boff_ + s * BYTES;
    v.len_ = e - s;
    v.sync_();
    return v;
  }
  TypedArray slice(double begin = 0, Opt<double> end = std::nullopt) const { return copy_of(subarray(begin, end)); }
  template <class F>
  TypedArray map(F f) const {
    std::vector<double> out(len_);
    for (std::size_t i = 0; i < len_; ++i) out[i] = static_cast<double>(invoke_cb(f, at_index(i), static_cast<double>(i), *this));
    return TypedArray(out);
  }
  template <class F>
  TypedArray filter(F f) const {
    std::vector<double> out;
    for (std::size_t i = 0; i < len_; ++i)
      if (truthy(invoke_cb(f, at_index(i), static_cast<double>(i), *this))) out.push_back(at_index(i));
    return TypedArray(out);
  }
  template <class F>
  void forEach(F f) const {
    for (std::size_t i = 0; i < len_; ++i) invoke_cb(f, at_index(i), static_cast<double>(i), *this);
  }
  template <class F>
  double reduce(F f) const {
    if (len_ == 0) throw TypeError("Reduce of empty array with no initial value");
    double acc = at_index(0);
    for (std::size_t i = 1; i < len_; ++i) acc = invoke_reduce_cb(f, acc, at_index(i), static_cast<double>(i), *this);
    return acc;
  }
  template <class F, class U>
  U reduce(F f, U init) const {
    U acc = init;
    for (std::size_t i = 0; i < len_; ++i) acc = invoke_reduce_cb(f, acc, at_index(i), static_cast<double>(i), *this);
    return acc;
  }
  template <class F>
  bool some(F f) const {
    for (std::size_t i = 0; i < len_; ++i)
      if (truthy(invoke_cb(f, at_index(i), static_cast<double>(i), *this))) return true;
    return false;
  }
  template <class F>
  bool every(F f) const {
    for (std::size_t i = 0; i < len_; ++i)
      if (!truthy(invoke_cb(f, at_index(i), static_cast<double>(i), *this))) return false;
    return true;
  }
  template <class F>
  Opt<double> find(F f) const {
    for (std::size_t i = 0; i < len_; ++i)
      if (truthy(invoke_cb(f, at_index(i), static_cast<double>(i), *this))) return at_index(i);
    return std::nullopt;
  }
  template <class F>
  double findIndex(F f) const {
    for (std::size_t i = 0; i < len_; ++i)
      if (truthy(invoke_cb(f, at_index(i), static_cast<double>(i), *this))) return static_cast<double>(i);
    return -1;
  }
  double indexOf(double v, double from = 0) const {
    for (std::size_t i = relative_index(from, len_, 0); i < len_; ++i)
      if (at_index(i) == v) return static_cast<double>(i);
    return -1;
  }
  bool includes(double v) const {
    for (std::size_t i = 0; i < len_; ++i)
      if (same_value_zero(at_index(i), v)) return true;
    return false;
  }
  const TypedArray& fill(double v, double start = 0, Opt<double> end = std::nullopt) const {
    std::size_t s = relative_index(start, len_, 0);
    std::size_t e = end ? relative_index(*end, len_, len_) : len_;
    for (std::size_t i = s; i < e; ++i) data()[i] = typed_convert<S>(v);
    return *this;
  }
  // set(source, offset)
  template <class Src>
  void set(const Src& src, Opt<double> offset = std::nullopt) const {
    std::size_t o = index_of_number(offset.value_or(0));
    std::vector<double> vals = values_of(src);
    if (o == npos || o + vals.size() > len_) throw RangeError("offset is out of bounds");
    for (std::size_t i = 0; i < vals.size(); ++i) data()[o + i] = typed_convert<S>(vals[i]);
  }
  // sort() of a typed array is numeric, NaN last
  const TypedArray& sort() const {
    std::vector<double> v = to_doubles();
    stable_merge_sort(v, [](double a, double b) {
      if (js::fp::isnan(a)) return false;
      if (js::fp::isnan(b)) return true;
      if (a == 0 && b == 0) return js::fp::signbit(a) && !js::fp::signbit(b);
      return a < b;
    });
    for (std::size_t i = 0; i < len_; ++i) data()[i] = typed_convert<S>(v[i]);
    return *this;
  }
  template <class F>
  const TypedArray& sort(F cmp) const {
    if constexpr (is_optional_v<F>) {
      if (cmp) return sort(*cmp);
      return sort();
    } else {
      std::vector<double> v = to_doubles();
      stable_merge_sort(v, [&](double a, double b) { return cast<double>(cmp(a, b)) < 0; });
      for (std::size_t i = 0; i < len_; ++i) data()[i] = typed_convert<S>(v[i]);
      return *this;
    }
  }
  const TypedArray& reverse() const {
    std::reverse(data(), data() + len_);
    return *this;
  }
  String join(const String& sep = ",") const {
    String out;
    for (std::size_t i = 0; i < len_; ++i) {
      if (i) out += sep;
      out += to_string(at_index(i));
    }
    return out;
  }
  String join(const Opt<String>& sep) const { return join(sep.value_or(String(","))); }
  String join(const char* sep) const { return join(String(sep)); }
  Array<double> keys() const {
    std::vector<double> k(len_);
    for (std::size_t i = 0; i < len_; ++i) k[i] = static_cast<double>(i);
    return Array<double>(std::move(k));
  }

  struct iterator {
    const TypedArray* a;
    std::size_t i;
    double operator*() const { return a->at_index(i); }
    iterator& operator++() {
      ++i;
      return *this;
    }
    bool operator!=(const iterator&) const { return i < a->len_; }
  };
  iterator begin() const { return {this, 0}; }
  iterator end() const { return {this, 0}; }

  template <class Src>
  static std::vector<double> values_of(const Src& src) {
    if constexpr (requires { src.to_doubles(); }) return src.to_doubles();
    else return elements_of<double>(src);
  }
};

using Float64Array = TypedArray<double>;
using Float32Array = TypedArray<float>;
using Int8Array = TypedArray<std::int8_t>;
using Uint8Array = TypedArray<std::uint8_t>;
using Uint8ClampedArray = TypedArray<Clamped8>;
using Int16Array = TypedArray<std::int16_t>;
using Uint16Array = TypedArray<std::uint16_t>;
using Int32Array = TypedArray<std::int32_t>;
using Uint32Array = TypedArray<std::uint32_t>;

template <class T>
struct is_typed_array_t : std::false_type {};
template <class S>
struct is_typed_array_t<TypedArray<S>> : std::true_type {};
template <class T>
inline constexpr bool is_typed_array_v = is_typed_array_t<bare_t<T>>::value;

template <class S>
String to_string(const TypedArray<S>& a) {
  return a.join(String(","));
}

}  // namespace js
