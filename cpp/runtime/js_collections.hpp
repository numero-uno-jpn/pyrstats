// Map, Set and string-keyed records (Record<string, T>), insertion-ordered with reference semantics, as in JS.
#pragma once

#include <unordered_map>

#include "js_array.hpp"

namespace js {

inline bool is_nan_value(const Value& v);
template <class T>
class Dict;

// SameValueZero hashing: NaN equals NaN, +0 equals -0
struct KeyHash {
  std::size_t operator()(double d) const {
    if (d == 0) d = 0;
    if (js::fp::isnan(d)) return 0x7ff8;
    return std::hash<double>()(d);
  }
  std::size_t operator()(const String& s) const { return std::hash<String>()(s); }
  std::size_t operator()(bool b) const { return b ? 1 : 0; }
  template <class T>
  std::size_t operator()(const js::Rc<T>& p) const {
    return std::hash<const void*>()(p.get());
  }
  template <class T>
  std::size_t operator()(const Array<T>& a) const {
    return std::hash<const void*>()(a.p_.get());
  }
  template <class S>
  std::size_t operator()(const TypedArray<S>& a) const {
    return std::hash<const void*>()(a.bytes_.get()) ^ a.boff_;
  }
  std::size_t operator()(const Value& v) const { return hash_value(v); }
  // (an object key, render's WeakMap cache of a terms record: by identity, as an array)
  template <class T>
  std::size_t operator()(const Dict<T>& d) const {
    return std::hash<const void*>()(d.p_.get());
  }
  template <class... T>
  std::size_t operator()(const std::variant<T...>& v) const {
    return std::visit([this](const auto& a) { return (*this)(a); }, v) ^ v.index();
  }
  template <class T>
  std::size_t operator()(const std::optional<T>& v) const {
    return v ? (*this)(*v) ^ 0x9e37 : 0x55;
  }
  std::size_t operator()(Undefined) const { return 0x55; }
  std::size_t operator()(Null) const { return 0x56; }
  template <class T, std::size_t N>
  std::size_t operator()(const std::array<T, N>& a) const {
    std::size_t h = N;
    for (const auto& e : a) h = h * 31 + (*this)(e);
    return h;
  }
  template <class... T>
  std::size_t operator()(const std::tuple<T...>& t) const {
    std::size_t h = sizeof...(T);
    std::apply([&](const auto&... e) { ((h = h * 31 + (*this)(e)), ...); }, t);
    return h;
  }
};
struct KeyEq {
  bool operator()(double a, double b) const { return a == b || (js::fp::isnan(a) && js::fp::isnan(b)); }
  template <class T>
  bool operator()(const Dict<T>& a, const Dict<T>& b) const {
    return a.p_ == b.p_;
  }
  template <class T>
  bool operator()(const T& a, const T& b) const {
    if constexpr (is_array_v<T>) return a.p_ == b.p_;
    else if constexpr (std::is_same_v<T, Value>) return seq(a, b) || (is_nan_value(a) && is_nan_value(b)) || same_dict_key(a, b);
    else if constexpr (is_optional_v<T>) return a.has_value() == b.has_value() && (!a || (*this)(*a, *b));
    else if constexpr (is_variant_v<T>) {
      if (a.index() != b.index()) return false;
      return std::visit([&](const auto& x) {
        using X = bare_t<decltype(x)>;
        return (*this)(x, std::get<X>(b));
      }, a);
    } else return a == b;
  }
};

template <class K, class V>
class Map {
  struct Store {
    std::vector<std::pair<K, V>> items;
    std::vector<bool> live;
    std::unordered_map<K, std::size_t, KeyHash, KeyEq> index;
    std::size_t count = 0;
  };

 public:
  js::Rc<Store> p_ = js::make_rc<Store>();

  Map() = default;
  explicit Map(const Array<std::tuple<K, V>>& entries) {
    for (const auto& e : entries.vec()) set(std::get<0>(e), std::get<1>(e));
  }
  // new Map(iterable of [key, value])
  template <class S, std::enable_if_t<!std::is_same_v<S, Array<std::tuple<K, V>>>, int> = 0>
  explicit Map(const S& src) {
    for (const auto& e : elements_of<std::tuple<K, V>>(src)) set(std::get<0>(e), std::get<1>(e));
  }

  double size() const { return static_cast<double>(p_->count); }
  bool has(const K& k) const { return p_->index.count(k) > 0; }
  Opt<V> get(const K& k) const {
    auto it = p_->index.find(k);
    if (it == p_->index.end()) return std::nullopt;
    return p_->items[it->second].second;
  }
  const Map& set(const K& k, const V& v) const {
    auto it = p_->index.find(k);
    if (it != p_->index.end()) {
      p_->items[it->second].second = v;
    } else {
      p_->index.emplace(k, p_->items.size());
      p_->items.emplace_back(k, v);
      p_->live.push_back(true);
      ++p_->count;
    }
    return *this;
  }
  bool delete_(const K& k) const {
    auto it = p_->index.find(k);
    if (it == p_->index.end()) return false;
    p_->live[it->second] = false;
    p_->index.erase(it);
    --p_->count;
    return true;
  }
  void clear() const { *p_ = Store(); }
  Array<K> keys() const {
    std::vector<K> out;
    for (std::size_t i = 0; i < p_->items.size(); ++i)
      if (p_->live[i]) out.push_back(p_->items[i].first);
    return Array<K>(std::move(out));
  }
  Array<V> values() const {
    std::vector<V> out;
    for (std::size_t i = 0; i < p_->items.size(); ++i)
      if (p_->live[i]) out.push_back(p_->items[i].second);
    return Array<V>(std::move(out));
  }
  Array<std::tuple<K, V>> entries() const {
    std::vector<std::tuple<K, V>> out;
    for (std::size_t i = 0; i < p_->items.size(); ++i)
      if (p_->live[i]) out.emplace_back(p_->items[i].first, p_->items[i].second);
    return Array<std::tuple<K, V>>(std::move(out));
  }
  template <class F>
  void forEach(F f) const {
    for (std::size_t i = 0; i < p_->items.size(); ++i)
      if (p_->live[i]) {
        if constexpr (std::is_invocable_v<F&, const V&, const K&>) f(p_->items[i].second, p_->items[i].first);
        else f(p_->items[i].second);
      }
  }
  // for-of over a Map gives [key, value] entries
  auto begin() const { return entries_cache().begin(); }
  auto end() const { return entries_cache().end(); }

 private:
  const Array<std::tuple<K, V>>& entries_cache() const {
    cache_ = entries();
    return cache_;
  }
  mutable Array<std::tuple<K, V>> cache_;
};

template <class T>
class Set {
  struct Store {
    std::vector<T> items;
    std::vector<bool> live;
    std::unordered_map<T, std::size_t, KeyHash, KeyEq> index;
    std::size_t count = 0;
  };

 public:
  using value_type = T;
  js::Rc<Store> p_ = js::make_rc<Store>();

  Set() = default;
  template <class S>
  explicit Set(const S& src) {
    for (const auto& v : elements_of<T>(src)) add(v);
  }

  double size() const { return static_cast<double>(p_->count); }
  bool has(const T& v) const { return p_->index.count(v) > 0; }
  const Set& add(const T& v) const {
    if (!has(v)) {
      p_->index.emplace(v, p_->items.size());
      p_->items.push_back(v);
      p_->live.push_back(true);
      ++p_->count;
    }
    return *this;
  }
  bool delete_(const T& v) const {
    auto it = p_->index.find(v);
    if (it == p_->index.end()) return false;
    p_->live[it->second] = false;
    p_->index.erase(it);
    --p_->count;
    return true;
  }
  void clear() const { *p_ = Store(); }
  Array<T> values() const {
    std::vector<T> out;
    for (std::size_t i = 0; i < p_->items.size(); ++i)
      if (p_->live[i]) out.push_back(p_->items[i]);
    return Array<T>(std::move(out));
  }
  Array<T> keys() const { return values(); }
  template <class F>
  void forEach(F f) const {
    for (std::size_t i = 0; i < p_->items.size(); ++i)
      if (p_->live[i]) f(p_->items[i]);
  }
  auto begin() const {
    cache_ = values();
    return cache_.begin();
  }
  auto end() const { return cache_.end(); }

 private:
  mutable Array<T> cache_;
};

// A string-keyed record (Record<string, T>, an index signature): insertion-ordered, reference semantics
template <class T>
class Dict {
  struct Store {
    std::vector<String> keys;
    std::unordered_map<String, T> map;
    // hidden properties (symbol keys, js_value.hpp dict_props): a Dict<Value> made on demand
    js::Rc<void> props;
  };

 public:
  using value_type = T;
  js::Rc<Store> p_ = js::make_rc<Store>();

  bool has(const String& k) const { return p_->map.count(k) > 0; }
  T get(const String& k) const {
    auto it = p_->map.find(k);
    return it == p_->map.end() ? hole<T>() : it->second;
  }
  Opt<T> get_opt(const String& k) const {
    auto it = p_->map.find(k);
    if (it == p_->map.end()) return std::nullopt;
    return it->second;
  }
  T& ref(const String& k) const {
    auto it = p_->map.find(k);
    if (it != p_->map.end()) return it->second;
    p_->keys.push_back(k);
    return p_->map.emplace(k, hole<T>()).first->second;
  }
  bool remove(const String& k) const {
    if (!p_->map.erase(k)) return false;
    p_->keys.erase(std::find(p_->keys.begin(), p_->keys.end(), k));
    return true;
  }
  Array<String> keys() const { return Array<String>(p_->keys); }
  Array<T> values() const {
    std::vector<T> v;
    for (const auto& k : p_->keys) v.push_back(p_->map.at(k));
    return Array<T>(std::move(v));
  }
  Array<std::tuple<String, T>> entries() const {
    std::vector<std::tuple<String, T>> v;
    for (const auto& k : p_->keys) v.emplace_back(k, p_->map.at(k));
    return Array<std::tuple<String, T>>(std::move(v));
  }
};

template <class T>
struct is_dict : std::false_type {};
template <class T>
struct is_dict<Dict<T>> : std::true_type {};
template <class T>
inline constexpr bool is_dict_v = is_dict<bare_t<T>>::value;

template <class T>
std::size_t KeyHash_dict(const Dict<T>& d) {
  return std::hash<const void*>()(d.p_.get());
}

template <class T>
struct is_set : std::false_type {};
template <class T>
struct is_set<Set<T>> : std::true_type {};
template <class T>
inline constexpr bool is_set_v = is_set<bare_t<T>>::value;

template <class T>
struct is_map : std::false_type {};
template <class K, class V>
struct is_map<Map<K, V>> : std::true_type {};
template <class T>
inline constexpr bool is_map_v = is_map<bare_t<T>>::value;

}  // namespace js
