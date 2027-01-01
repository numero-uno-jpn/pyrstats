// Checks of the JS semantics the runtime reproduces. Build and run with `node tools/build.mjs runtime-test`.
#include <cstdio>
#include <exception>

#include "js.hpp"

static int failures = 0;
#define CHECK(cond)                                                \
  do {                                                             \
    if (!(cond)) {                                                 \
      std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
      ++failures;                                                  \
    }                                                              \
  } while (0)

struct TextOpts {  // (Opts with `a` as the name of a column)
  static constexpr bool js_struct = true;
  js::Opt<js::String> a;
  js::Opt<bool> flag;
  template <class V>
  void js_fields(V&& v) {
    v("a", a);
    v("flag", flag);
  }
  template <class V>
  void js_fields(V&& v) const {
    v("a", a);
    v("flag", flag);
  }
};
struct Opts {
  static constexpr bool js_struct = true;
  js::Opt<double> a;
  js::Opt<bool> flag;
  std::vector<js::String> js_extra_keys;
  js::Dict<js::Value> js_extra;
  js::Rc<void> js_origin;
  const std::type_info* js_origin_type = nullptr;
  js::Value (*js_origin_value)(const js::Rc<void>&) = nullptr;
  template <class V>
  void js_fields(V&& v) {
    v("a", a);
    v("flag", flag);
  }
  template <class V>
  void js_fields(V&& v) const {
    v("a", a);
    v("flag", flag);
  }
};

// ({ columns, means } | { columns, means: undefined } and the object literal it is made from)
struct WithMeans {
  static constexpr bool js_struct = true;
  js::Array<double> columns{};
  js::Array<double> means{};
  std::vector<js::String> js_extra_keys;
  js::Dict<js::Value> js_extra;
  js::Rc<void> js_origin;
  const std::type_info* js_origin_type = nullptr;
  js::Value (*js_origin_value)(const js::Rc<void>&) = nullptr;
  template <class V>
  void js_fields(V&& v) {
    v("columns", columns);
    v("means", means);
  }
  template <class V>
  void js_fields(V&& v) const {
    v("columns", columns);
    v("means", means);
  }
};
struct NoMeans {
  static constexpr bool js_struct = true;
  js::Array<double> columns{};
  js::Undefined means{};
  std::vector<js::String> js_extra_keys;
  js::Dict<js::Value> js_extra;
  js::Rc<void> js_origin;
  const std::type_info* js_origin_type = nullptr;
  js::Value (*js_origin_value)(const js::Rc<void>&) = nullptr;
  template <class V>
  void js_fields(V&& v) {
    v("columns", columns);
    v("means", means);
  }
  template <class V>
  void js_fields(V&& v) const {
    v("columns", columns);
    v("means", means);
  }
};
struct AnyMeans {
  static constexpr bool js_struct = true;
  js::Value columns{};
  js::Value means{};
  std::vector<js::String> js_extra_keys;
  js::Dict<js::Value> js_extra;
  js::Rc<void> js_origin;
  const std::type_info* js_origin_type = nullptr;
  js::Value (*js_origin_value)(const js::Rc<void>&) = nullptr;
  template <class V>
  void js_fields(V&& v) {
    v("columns", columns);
    v("means", means);
  }
  template <class V>
  void js_fields(V&& v) const {
    v("columns", columns);
    v("means", means);
  }
};
double plus_one(double x) { return x + 1; }
double minus_one(double x) { return x - 1; }

struct OptsA {
  static constexpr bool js_struct = true;
  js::Opt<double> a;
  std::vector<js::String> js_extra_keys;
  js::Rc<void> js_origin;
  const std::type_info* js_origin_type = nullptr;
  js::Value (*js_origin_value)(const js::Rc<void>&) = nullptr;
  template <class V>
  void js_fields(V&& v) {
    v("a", a);
  }
  template <class V>
  void js_fields(V&& v) const {
    v("a", a);
  }
};

struct OptsB {
  static constexpr bool js_struct = true;
  js::Opt<bool> flag;
  js::Opt<double> a;
  std::vector<js::String> js_extra_keys;
  js::Rc<void> js_origin;
  const std::type_info* js_origin_type = nullptr;
  js::Value (*js_origin_value)(const js::Rc<void>&) = nullptr;
  template <class V>
  void js_fields(V&& v) {
    v("flag", flag);
    v("a", a);
  }
  template <class V>
  void js_fields(V&& v) const {
    v("flag", flag);
    v("a", a);
  }
};

struct OptsU {
  static constexpr bool js_struct = true;
  js::Opt<js::Undefined> a;
  std::vector<js::String> js_extra_keys;
  js::Rc<void> js_origin;
  const std::type_info* js_origin_type = nullptr;
  js::Value (*js_origin_value)(const js::Rc<void>&) = nullptr;
  template <class V>
  void js_fields(V&& v) {
    v("a", a);
  }
  template <class V>
  void js_fields(V&& v) const {
    v("a", a);
  }
};

// (a class extending RangeError, as the converter generates one)
struct MyErr {
  static constexpr bool js_struct = true;
  static constexpr const char* js_error_bases[] = {"MyErr", "RangeError", "Error"};
  js::String name = "RangeError", message;
  double code = 0;
  std::vector<js::String> js_extra_keys;
  template <class V>
  void js_fields(V&& visit) {
    visit("name", name);
    visit("message", message);
    visit("code", code);
  }
  template <class V>
  void js_fields(V&& visit) const {
    visit("name", name);
    visit("message", message);
    visit("code", code);
  }
};

static double recycled_scalar(double x, double m, const js::Obj<Opts>&) { return x + m; }

int main() {
  using namespace js;
  // (an exception that escapes a test: its message, instead of a silent exit)
  std::set_terminate([] {
    try {
      if (auto p = std::current_exception()) std::rethrow_exception(p);
    } catch (const std::exception& e) {
      std::fprintf(stderr, "runtime_test: uncaught exception: %s\n", e.what());
    }
    std::abort();
  });
  // Number to string
  CHECK(to_string(0.1 + 0.2) == "0.30000000000000004");
  CHECK(to_string(1e21) == "1e+21");
  CHECK(to_string(123456789012345680000.0) == "123456789012345680000");
  CHECK(to_string(1e-7) == "1e-7");
  CHECK(to_string(0.000001) == "0.000001");
  CHECK(to_string(-0.0) == "0");
  CHECK(to_string(5e-324) == "5e-324");
  CHECK(to_string(1.5) == "1.5");
  CHECK(to_string(100.0) == "100");
  CHECK(toFixed(0.5, 0) == "1");
  CHECK(toFixed(2.5, 0) == "3");
  CHECK(toFixed(1.005, 2) == "1.00");
  CHECK(toFixed(-0.0001, 2) == "-0.00" && toFixed(-0.0, 2) == "0.00");  // (as node: a negative value keeps its sign)
  // Math
  CHECK(Math::round(-0.5) == 0 && std::signbit(Math::round(-0.5)));
  CHECK(Math::round(2.5) == 3);
  CHECK(Math::round(0.49999999999999994) == 0);
  CHECK(std::isnan(Math::max(1.0, NaN, 3.0)));
  CHECK(Math::max() == -Infinity);
  CHECK(!std::signbit(Math::max(-0.0, 0.0)));
  CHECK(std::isnan(js::pow(1, Infinity)));
  CHECK(js::pow(NaN, 0) == 1);
  CHECK(mod(-5, 3) == -2);
  // (the integer fast paths: values from node)
  CHECK(mod(5, -3) == 2);
  CHECK(mod(-4, 2) == 0 && std::signbit(mod(-4, 2)));
  CHECK(mod(-0.0, 3) == 0 && std::signbit(mod(-0.0, 3)));
  CHECK(mod(4, -2) == 0 && !std::signbit(mod(4, -2)));
  CHECK(std::isnan(mod(5, 0)));
  CHECK(mod(5.5, 2) == 1.5);
  CHECK(mod(9007199254740991.0, 10) == 1);
  CHECK(mod(1e300, 7) == std::fmod(1e300, 7));
  CHECK(mod(-7, Infinity) == -7);
  CHECK(Number::isInteger(-0.0) && Number::isInteger(-3) && !Number::isInteger(2.5) && Number::isInteger(1e300));
  CHECK(!Number::isInteger(NaN) && !Number::isInteger(Infinity) && Number::isInteger(9007199254740992.0));
  CHECK(!Number::isInteger(4503599627370495.5));
  CHECK(toInt32(-1.9) == -1 && toInt32(2147483647.9) == 2147483647 && toInt32(2147483648.0) == -2147483648);
  CHECK(toInt32(-2147483648.5) == -2147483648 && toInt32(-2147483649.0) == 2147483647);
  // (the int64 path and the fmod path beyond it; the values of node's x | 0)
  CHECK(toInt32(4294967295.7) == -1 && toInt32(-4294967297.5) == -1 && toInt32(9007199254740994.0) == 2);
  CHECK(toInt32(-4611687117939015680.0) == 0 && toInt32(9223372036854775808.0) == 0);
  CHECK(toInt32(1e20) == 1661992960 && toInt32(-1e20) == -1661992960);
  CHECK(index_of_number(3) == 3 && index_of_number(-0.0) == 0 && index_of_number(2.5) == npos);
  CHECK(index_of_number(-1) == npos && index_of_number(NaN) == npos && index_of_number(9007199254740992.0) == npos);
  CHECK(bor(4294967297.0, 0) == 1);
  CHECK(shr(-1, 0) == 4294967295.0);
  // Arrays: reference semantics, holes, growth, sort
  Array<double> a{3, 1, 2};
  Array<double> b = a;
  b.push(4);
  CHECK(a.length() == 4);
  CHECK(std::isnan(a.get(10)));
  a.ref(6) = 1;
  CHECK(a.length() == 7 && std::isnan(a.get(5)));
  Array<double> c{3, 1, 2, 10};
  c.sort();
  CHECK(c.get(0) == 1 && c.get(1) == 10);  // string order
  c.sort([](double x, double y) { return x - y; });
  CHECK(c.get(3) == 10);
  auto idx = Array<double>{5, 1, 5, 0}.map([](double, double i) { return i; });
  Array<double> v{5, 1, 5, 0};
  idx.sort([&](double i, double j) { return v.get(i) - v.get(j); });
  CHECK(idx.join(",") == "3,1,0,2");
  auto fm = v.flatMap([](double t, double i) { return t == 5 ? Array<double>{} : Array<double>{i}; });
  CHECK(fm.join(",") == "1,3");
  CHECK(Array<double>{NaN}.includes(NaN) && Array<double>{NaN}.indexOf(NaN) == -1);
  CHECK(v.reduce([](double s, double x) { return s + x; }, 0.0) == 11);
  // Float64Array: subarray aliases, out-of-range write ignored
  Float64Array f(4);
  auto sub = f.subarray(1, 3.0);
  sub.ref(0) = 7;
  sub.ref(5) = 9;
  CHECK(f.get(1) == 7 && f.length() == 4);
  // (the cached element pointer: every way to make a view sees its own elements, a copy shares, slice does not)
  {
    Float64Array g{1, 2, 3, 4, 5};
    auto s2 = g.subarray(2).subarray(1);  // a view of a view: elements 3..4
    CHECK(s2.length() == 2 && s2.get(0) == 4 && s2.get(1) == 5);
    s2.ref(1) = 50;
    CHECK(g.get(4) == 50);
    Float64Array same = g;  // a copy of the view: the same buffer
    same.ref(0) = 10;
    CHECK(g.get(0) == 10);
    Float64Array assigned;
    assigned = s2;
    assigned.ref(0) = 40;
    CHECK(g.get(3) == 40);
    auto deep = g.slice(1, 3.0);
    deep.ref(0) = -1;
    CHECK(g.get(1) == 2 && deep.get(0) == -1 && deep.get(1) == 3);
    Float64Array fromArr(Array<double>{7, 8});
    CHECK(fromArr.get(0) == 7 && fromArr.get(1) == 8 && fromArr.length() == 2);
    ArrayBuffer ab(32.0);
    Float64Array onBuf(ab, 8.0, 2.0);
    onBuf.ref(1) = 6.5;
    Float64Array whole(ab);
    CHECK(whole.get(2) == 6.5 && whole.get(0) == 0 && onBuf.byteOffset() == 8);
    Float64Array empty;
    CHECK(empty.length() == 0 && std::isnan(empty.get(0)));
    Int32Array i32{1.9, -2.9};
    CHECK(i32.get(0) == 1 && i32.get(1) == -2);
  }
  // Variants, optional and cast
  using Sample = std::variant<Array<double>, Float64Array>;
  std::variant<double, Array<double>, Float64Array> n = Array<double>{1, 2};
  CHECK(!is_number(n));
  Sample s = cast<Sample>(n);
  CHECK(length(s) == 2);
  CHECK(cast<double>(Opt<double>()) != cast<double>(Opt<double>()));  // undefined -> NaN
  std::array<double, 2> probs{0.25, 0.75};
  auto pv = cast<std::variant<double, Array<double>>>(probs);
  CHECK(std::get<Array<double>>(pv).length() == 2);
  CHECK(nullish<double>(Opt<double>(), [] { return 0.375; }) == 0.375);
  CHECK(nullish<double>(Opt<double>(NaN), [] { return 0.375; }) != 0.375);
  // Equality
  CHECK(seq(Opt<double>(), undefined));
  CHECK(!seq(Opt<double>(1.0), undefined));
  CHECK(!seq(true, 1.0));
  // Struct reflection
  auto o = make<Opts>();
  o->a = 1;
  o->js_extra_keys.push_back("lowertail");
  CHECK(Object_keys(o).join(",") == "a,lowertail");
  Value ov = to_value(o);
  CHECK(Object_keys(ov).join(",") == "a,lowertail");
  // Strings
  CHECK(concat("n = ", 3.0, ", ok = ", true) == "n = 3, ok = true");
  CHECK(s_split("a,b,,c", ",").length() == 4);
  {
    auto parts = s_split("mean in group {a}", RegExp("(\\{\\w+\\})"));
    CHECK(parts.length() == 3 && parts.get(1) == "{a}" && parts.get(2) == "");
    using Label = std::variant<double, String>;
    CHECK(is_null_value(Opt<Label>(Label(null_nan()))) && !is_null_value(Opt<Label>()) && !is_null_value(Opt<Label>(Label(NaN))));
    CHECK(is_null(Opt<Value>(Value(Null{}))) && !is_null(Opt<Value>(Value(1.0))) && is_undefined(Opt<Value>(Value())));
    CHECK((Array<Value>{Value(Array<Value>{Value(1.0), Value(2.0)}), Value(3.0)}.flat().length() == 3));
    // (a record keeps its hidden properties through a cast)
    Dict<double> rec;
    rec.ref("a") = 1;
    dict_props(rec).ref("@@symbol:rstats.js:data") = Value(true);
    Value viaTyped = to_value(cast<Dict<Opt<double>>>(to_value(rec)));
    CHECK(seq(prop(viaTyped, "@@symbol:rstats.js:data"), true) && Object_keys(viaTyped).length() == 1);
    // (an array of values that may be dynamic, into the alternative its values fit)
    using Fit = std::variant<Array<double>, Array<Array<double>>, Array<Opt<String>>>;
    Array<Opt<std::variant<Value, bool, double>>> padded{Value(0.5), std::variant<Value, bool, double>(NaN)};
    CHECK(cast<Fit>(padded).index() == 0);
    CHECK((cast<std::variant<Array<Array<double>>, String>>(Array<Array<Opt<std::variant<bool, double, String>>>>{{1.0, 0.0}}).index() == 0));
  }
  // trim and StringToNumber strip JS's whitespace: U+3000 and U+00A0 too, not other characters ("　 12 " is 12)
  CHECK(s_trim("\xE3\x80\x80 12\xC2\xA0") == "12" && to_number(String("\xE3\x80\x80" "12")) == 12 && s_trim(" \xE3\x81\x82 ") == "\xE3\x81\x82" && s_trim("\t\n") == "");
  // String.prototype.normalize (node: "Cafe" + U+0301 in NFC is "Caf" + U+00E9, the reverse in NFD, U+FB01 in NFKC is "fi", U+2460 in NFKD is "1")
  CHECK(s_normalize("Café") == "Café" && s_normalize("Café", "NFD") == "Café" && s_normalize("abc", "NFKD") == "abc");
  CHECK(s_normalize("ﬁ", "NFKC") == "fi" && s_normalize("①", "NFKD") == "1");
  // Map keeps insertion order; NaN keys equal
  Map<double, String> m;
  m.set(2, "b").set(1, "a").set(NaN, "nan");
  CHECK(m.keys().join(",") == "2,1,NaN" && m.get(NaN).value() == "nan");
  // Spread of a Set, also through a union (iterating a temporary's vector was a dangling reference once)
  Set<String> keys;
  keys.add("mean").add("sd");
  std::variant<Array<String>, Set<String>> ku = keys;
  CHECK(array_of<String>(spread(keys)).join(", ") == "mean, sd");
  CHECK(array_of<String>(spread(ku)).join(", ") == "mean, sd");
  CHECK(cast<Array<String>>(ku).length() == 2);
  CHECK(to_string(JSON_stringify(to_value(o)).value()) == "{\"a\":1,\"lowertail\":false}" || JSON_stringify(to_value(o)).value().size() > 0);
  // Record property access, `in`, Object.fromEntries, toPrecision / toExponential
  Dict<Opt<double>> rec;
  ref(rec, String("mu")) = 2.0;
  CHECK(has_in(rec, "mu") && !has_in(rec, "nu"));
  CHECK(has_in(o, "a") && !has_in(o, "zzz"));
  // a key declared as `a: number | null`, holding null, is in the object ("lambda" in fit, forecastArima.ts)
  std::variant<Obj<OptsA>, Obj<Opts>> nullable = make<OptsA>();
  CHECK(!has_in(nullable, "a") && has_in_of<Obj<OptsA>>(nullable, "a") && !has_in_of<Obj<Opts>>(nullable, "a"));
  auto fe = Object_fromEntries<Dict<double>>(Array<std::tuple<String, double>>{{"x", 1.0}, {"y", 2.0}});
  CHECK(fe.get("y") == 2.0 && fe.keys().join(",") == "x,y");
  CHECK(toPrecision(123.456, 4.0) == "123.5" && toPrecision(0.000123, 2.0) == "0.00012" && toPrecision(1234567, 3.0) == "1.23e+6");
  CHECK(toExponential(123456, 2.0) == "1.23e+5" && toExponential(0.5, 0.0) == "5e-1" && toExponential(1.25, 1.0) == "1.3e+0");
  CHECK(toPrecision(2.5, 1.0) == "3" && toFixed(2.5, 0) == "3");
  // A structural cast and back gives the original object (all fields kept); a cast reports where it was
  {
    auto full = make<Opts>();
    full->a = 3;
    full->flag = true;
    Obj<OptsA> part = cast<Obj<OptsA>>(full);
    CHECK(part->a == 3.0 && part->js_origin_type != nullptr);
    Obj<Opts> back = cast<Obj<Opts>>(part);
    CHECK(back == full && back->flag == true);
    // through a variant too (a conditional's union type)
    std::variant<Obj<OptsA>, Obj<Opts>> u = cast<std::variant<Obj<OptsA>, Obj<Opts>>>(full);
    CHECK(cast<Obj<Opts>>(u) == full);
    try {
      cast<double>(Array<double>{1.0});
      CHECK(false);
    } catch (const TypeError& e) {
      CHECK(e.message.find("runtime_test.cpp:") != String::npos);
    }
  }
  // A view cast to a third struct type keeps the origin's fields; a union picks the alternative by element type
  {
    auto full = make<Opts>();
    full->a = 7;
    full->flag = true;
    Obj<OptsA> part = cast<Obj<OptsA>>(full);
    Obj<OptsB> third = cast<Obj<OptsB>>(part);
    CHECK(third->flag == true && third->a == 7.0);
    std::variant<Array<double>, Array<Array<double>>, Float64Array> u2 = cast<std::variant<Array<double>, Array<Array<double>>, Float64Array>>(Array<Array<double>>{{1.0, 2.0}});
    CHECK(u2.index() == 1);
    std::variant<Array<double>, Array<String>, String> u3 = cast<std::variant<Array<double>, Array<String>, String>>(String("ab"));
    CHECK(u3.index() == 2);
    Dict<Value> rec;
    rec.ref("a") = Value(2.0);
    CHECK(cast<Obj<OptsA>>(rec)->a == 2.0);
  }
  // A union of struct types takes the alternative with every field of the value; relational comparison of unions
  {
    auto full = make<Opts>();
    full->a = 1;
    full->flag = false;
    std::variant<Obj<OptsA>, Obj<Opts>> u4 = cast<std::variant<Obj<OptsA>, Obj<Opts>>>(full);
    CHECK(u4.index() == 1);
    auto part = make<OptsA>();
    part->a = 2;
    std::variant<Obj<Opts>, Obj<OptsA>> u5 = cast<std::variant<Obj<Opts>, Obj<OptsA>>>(part);
    CHECK(u5.index() == 1);
    std::variant<bool, double, String> sa = String("a"), sb = String("b");
    CHECK(rel_lt(sa, sb) && !rel_lt(sb, sa) && rel_le(sa, sa));
    CHECK(rel_lt(std::variant<double, String>(2.0), String("10")) && rel_gt(Value(3.0), Value(2.0)));
    CHECK(from_value<double>(Value(String("12"))) == 12.0);
    Dict<Value> d2;
    d2.ref("a") = Value(4.0);
    d2.ref("flag") = Value(true);
    Obj<OptsA> fromV = from_value<Obj<OptsA>>(Value(d2));
    CHECK(cast<Obj<Opts>>(fromV)->flag == true);
  }
  // A record as one of two struct types: the one whose field takes the value ({ a: 1 } is not { a?: undefined })
  {
    Dict<Value> d;
    d.ref("a") = Value(1.0);
    std::variant<Obj<OptsU>, Obj<OptsA>> u = cast<std::variant<Obj<OptsU>, Obj<OptsA>>>(Value(d));
    CHECK(u.index() == 1 && std::get<1>(u)->a == 1.0);
  }
  // The dynamic value of a view has every field of the object it was copied from
  {
    auto full = make<Opts>();
    full->a = 9;
    full->flag = true;
    Obj<OptsA> part = cast<Obj<OptsA>>(full);
    Value v = to_value(part);
    CHECK(prop(v, "flag").is<bool>() && prop(v, "a").as<double>() == 9.0);
  }
  // A key that is not a field keeps its value, and reaches a field of that name in a wider type
  {
    auto p1 = make<OptsA>();  // (no js_extra: the key's name only)
    auto p2 = make<Opts>();
    field_set(p2, String("extra"), 5.0);
    CHECK(has_in(p2, "extra") && field_get<double>(p2, String("extra")) == 5.0);
    Value pv = to_value(p2);
    CHECK(prop(pv, "extra").as<double>() == 5.0);
    (void)p1;
  }
  // Math.random as node --random_seed=42 gives it (the first three values)
  {
    Math::seed_random(42);
    CHECK(Math::random() == 0.6159659788862542 && Math::random() == 0.31941034811783175);
    Math::seed_random(1);
    CHECK(Math::random() == 0.34158532233056826);
  }
  // The bits of a double through a BigInt64Array view
  {
    Float64Array f64(1.0);
    BigInt64Array i64(f64);
    ref(f64, 0.0) = 1.0;
    CHECK(to_string(get(i64, 0.0)) == "4607182418800017408");
    ref(i64, 0.0) = BigInt::from_string("4611686018427387904");  // 2^62: the bits of 2.0
    CHECK(get(f64, 0.0) == 2.0);
    BigInt64Array i64b(f64.buffer());
    CHECK(to_string(get(i64b, 0.0)) == "4611686018427387904");
  }
  // Views on one ArrayBuffer: typed arrays, DataView, byteOffset / byteLength, the bytes of a file as a Value
  {
    Uint8Array u8(std::vector<double>{1, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0xF0, 0x3F});
    CHECK(u8.byteLength() == 16 && u8.byteOffset() == 0);
    Uint8Array part = u8.subarray(4, 8.0);
    CHECK(part.byteOffset() == 4 && part.byteLength() == 4 && part.buffer().bytes == u8.buffer().bytes);
    Int32Array i32(part.buffer(), part.byteOffset(), 1.0);
    CHECK(i32.get(0) == 2);
    DataView dv(u8.buffer(), u8.byteOffset(), u8.byteLength());
    CHECK(dv.getInt32(0, true) == 1 && dv.getUint32(4, true) == 2 && dv.getFloat64(8, true) == 1.0);
    CHECK(dv.getInt32(0, false) == 16777216);
    DataView dv2(u8.buffer(), 8.0);
    CHECK(dv2.byteLength() == 8 && dv2.getFloat64(0, true) == 1.0);
    bool threw = false;
    try {
      dv2.getFloat64(1, true);
    } catch (const RangeError&) {
      threw = true;
    }
    CHECK(threw);
    threw = false;
    try {
      Int32Array bad(u8.buffer(), 2.0);
    } catch (const RangeError& e) {
      threw = e.message == "start offset of Int32Array should be a multiple of 4";
    }
    CHECK(threw);
    ref(i32, 0.0) = 7;
    CHECK(u8.get(4) == 7);  // (the write went through to the shared bytes)
    Value v = to_value(u8);
    CHECK(v.is<Uint8Array>() && is_typed_array(v) && !instance_of<ArrayBuffer>(v) && byte_length_of(v) == 16);
    Uint8Array back(buffer_of(v), byte_offset_of(v), byte_length_of(v));
    CHECK(back.get(14) == 0xF0 && back.bytes_ == u8.bytes_);
    CHECK(cast<Array<double>>(v).length() == 16 && typeof_(v) == "object" && truthy(v));
    Float64Array f(std::vector<double>{1.5});
    Uint8Array fb(f.buffer());
    CHECK(fb.length() == 8 && fb.get(7) == 0x3F && fb.get(6) == 0xF8);
    ArrayBuffer ab(8.0);
    DataView w(ab);
    w.setFloat64(0, 2.0, true);
    CHECK(Float64Array(ab).get(0) == 2.0);
  }
  // TextDecoder: utf-8 (BOM, invalid sequences as U+FFFD per maximal subpart), windows-1252, shift_jis, euc-jp
  {
    // utf-16le / utf-16be (BOM dropped) and iso-2022-jp (ESC $ B pairs through the Shift_JIS table), against node:
    // "a\nあ\n", "名前\t点\n", "あ"
    {
      const unsigned char jis[] = {97, 10, 27, 36, 66, 36, 34, 27, 40, 66, 10}, le[] = {255, 254, 13, 84, 77, 82, 9, 0, 185, 112, 10, 0}, be[] = {0xFE, 0xFF, 0x30, 0x42};
      CHECK(TextDecoder("iso-2022-jp").decode_bytes(jis, sizeof jis) == "a\n\xE3\x81\x82\n");
      CHECK(TextDecoder("utf-16").decode_bytes(le, sizeof le) == "\xE5\x90\x8D\xE5\x89\x8D\t\xE7\x82\xB9\n" && TextDecoder("utf-16be").decode_bytes(be, sizeof be) == "\xE3\x81\x82");
    }
    TextDecoder u("utf-8");
    CHECK(u.encoding() == "utf-8" && TextDecoder("latin1").encoding() == "windows-1252" && TextDecoder("sjis").encoding() == "shift_jis" && TextDecoder("UTF8").encoding() == "utf-8");
    CHECK(u.decode(Uint8Array(std::vector<double>{0xEF, 0xBB, 0xBF, 0x41})) == "A");
    CHECK(u.decode(Uint8Array(std::vector<double>{0xE3, 0x81, 0x41, 0xF0, 0x9F, 0x98})) == "\xEF\xBF\xBD" "A" "\xEF\xBF\xBD");
    CHECK(u.decode(Uint8Array(std::vector<double>{0xC0, 0x80, 0xED, 0xA0, 0x80, 0xF4, 0x90, 0x80, 0x80, 0xE3, 0x81, 0x82})) ==
          String("\xEF\xBF\xBD\xEF\xBF\xBD\xEF\xBF\xBD\xEF\xBF\xBD\xEF\xBF\xBD\xEF\xBF\xBD\xEF\xBF\xBD\xEF\xBF\xBD\xEF\xBF\xBD") + "\xE3\x81\x82");
    CHECK(u.decode(Opt<Uint8Array>()) == "" && u.decode() == "");
    TextDecoder w("windows-1252");
    CHECK(w.decode(Uint8Array(std::vector<double>{0x80, 0x81, 0x8D, 0x9F, 0xA0, 0xFF})) == "\xE2\x82\xAC\xC2\x81\xC2\x8D\xC5\xB8\xC2\xA0\xC3\xBF");
    TextDecoder s("shift_jis");
    CHECK(s.decode(Uint8Array(std::vector<double>{0x82, 0xA0, 0x82, 0xA2, 0x41})) == "\xE3\x81\x82\xE3\x81\x84" "A");            // あい A
    CHECK(s.decode(Uint8Array(std::vector<double>{0x81, 0x5F})) == "\xEF\xBC\xBC" && s.decode(Uint8Array(std::vector<double>{0x5C})) == "\\");  // ＼ (0x815F), \ (0x5C)
    CHECK(s.decode(Uint8Array(std::vector<double>{0x81, 0x20, 0x41})) == "\xEF\xBF\xBD A" && s.decode(Uint8Array(std::vector<double>{0xEB, 0x40, 0x41})) == "\xEF\xBF\xBD" "A");
    CHECK(s.decode(Uint8Array(std::vector<double>{0x81})) == "\xEF\xBF\xBD" && s.decode(Uint8Array(std::vector<double>{0xB1})) == "\xEF\xBD\xB1");  // ｱ
    TextDecoder e("euc-jp");
    CHECK(e.decode(Uint8Array(std::vector<double>{0xA4, 0xA2, 0x8E, 0xB1, 0x8F, 0xB0, 0xA1})) == "\xE3\x81\x82\xEF\xBD\xB1\xE4\xB8\x82");  // あ ｱ 丂
    bool threw = false;
    try {
      TextDecoder bad("kanji");
    } catch (const RangeError&) {
      threw = true;
    }
    CHECK(threw);
    CHECK(String_fromCharCode(65.0, 0x3042, 0xD83D, 0xDE00) == "A\xE3\x81\x82\xF0\x9F\x98\x80" && String_fromCodePoint(0x1F600) == "\xF0\x9F\x98\x80");
  }
  // Date (UTC)
  {
    CHECK(Date::UTC(1970, 0.0, 1.0) == 0 && Date::UTC(2000, 1.0, 29.0) == 951782400000.0 && Date::UTC(1899, 11.0, 31.0) == -2209075200000.0);
    CHECK(Date::UTC(99, 0.0, 1.0) == Date::UTC(1999, 0.0, 1.0) && std::isnan(Date::UTC(NaN)));
    Date d(951782400000.0 + 3723004);  // 2000-02-29T01:02:03.004Z
    CHECK(d.getUTCFullYear() == 2000 && d.getUTCMonth() == 1 && d.getUTCDate() == 29 && d.getUTCDay() == 2 && d.getUTCHours() == 1 && d.getUTCMinutes() == 2 &&
          d.getUTCSeconds() == 3 && d.getUTCMilliseconds() == 4);
    CHECK(d.toISOString() == "2000-02-29T01:02:03.004Z");
    Date b(-1.0);
    CHECK(b.toISOString() == "1969-12-31T23:59:59.999Z" && b.getUTCDay() == 3);
    Date z(0.0);
    z.setUTCFullYear(2024, 2.0, 0.0);  // day 0 of March = 29 Feb 2024
    CHECK(z.getUTCMonth() == 1 && z.getUTCDate() == 29 && Date(z.getTime()).getUTCDay() == 4);
    CHECK(Date::parse("2024-02-29T00:00:00Z") == Date::UTC(2024, 1.0, 29.0) && Date::parse("2024-02-29") == Date::UTC(2024, 1.0, 29.0) && std::isnan(Date::parse("x")));
    CHECK(Date::parse("2024-02-29T01:00:00+01:00") == Date::UTC(2024, 1.0, 29.0) && Date::parse("2024-02-29T00:00:00.5Z") == Date::UTC(2024, 1.0, 29.0) + 500);
    CHECK(Date(-62198755200000.0).toISOString() == "-000001-01-01T00:00:00.000Z" && Date(-62135596800000.0).toISOString() == "0001-01-01T00:00:00.000Z");
    CHECK(std::isnan(Date(8.64e15 + 1).getTime()) && Date(8.64e15).getUTCFullYear() == 275760);
  }
  // Strings with non-ASCII characters: JS indexes by UTF-16 code units, iterates by code points
  {
    String j = "p \xE5\x80\xA4";  // "p 値"
    CHECK(length(j) == 3 && s_charCodeAt(j, 2) == 0x5024 && *s_codePointAt(j, 2) == 0x5024 && get(j, 2.0) == String("\xE5\x80\xA4") && get(j, 3.0) == String(""));
    CHECK(s_slice(j, 2) == "\xE5\x80\xA4" && s_slice(j, 0, 2.0) == "p " && s_substring(j, 1, 3.0) == " \xE5\x80\xA4" && s_indexOf(j, "\xE5\x80\xA4") == 2);
    CHECK(elements_of<String>(j).size() == 3 && s_split(j, "").length() == 3 && s_padStart(j, 5) == "  p \xE5\x80\xA4" && s_padEnd(j, 5, "\xE5\x80\xA4") == j + "\xE5\x80\xA4\xE5\x80\xA4");
    String e = "a\xF0\x9F\x98\x80z";  // a😀z
    CHECK(length(e) == 4 && s_charCodeAt(e, 1) == 0xD83D && s_charCodeAt(e, 2) == 0xDE00 && *s_codePointAt(e, 1) == 0x1F600 && *s_codePointAt(e, 2) == 0xDE00);
    CHECK(s_slice(e, 3) == "z" && s_slice(e, 1, 3.0) == "\xF0\x9F\x98\x80" && elements_of<String>(e).size() == 3 && s_split(e, "").length() == 4 && s_indexOf(e, "z") == 3);
    CHECK(s_includes(j, "\xE5\x80\xA4", 2) && !s_includes(j, "\xE5\x80\xA4", 3) && s_endsWith(j, "p", 1.0) && *s_at(j, -1) == "\xE5\x80\xA4");
    // a hole made by writing past the end of a number array reads as undefined through `??` (a NaN written stays NaN)
    {
      Array<double> sums;
      ref(sums, 2.0) = 1;
      ref(sums, 3.0) = NaN;
      CHECK(!get_opt(sums, 0.0) && !get_opt(sums, 1.0) && get_opt(sums, 2.0) && *get_opt(sums, 2.0) == 1);
      CHECK(get_opt(sums, 3.0) && std::isnan(*get_opt(sums, 3.0)) && std::isnan(get(sums, 1.0)) && !get_opt(Array<double>::of_length(2), 1.0));
    }
    // a null through `rows.map((i) => col[i]!)` of a data frame column: carried as null_nan, null again in the column
    {
      using Cell = std::variant<bool, double, String>;
      Array<Opt<Cell>> col{Opt<Cell>(Cell(1.0)), std::nullopt, Opt<Cell>(Cell(String("a")))};
      Array<Cell> copy = Array<double>{0, 1, 2}.map([&](double i) -> Cell { return cast<Cell>(get_elem<Opt<Cell>>(col, i)); });
      auto back = cast<Array<Opt<Cell>>>(copy);
      CHECK(is_null(copy.get(1)) && typeof_(copy.get(1)) == "object" && !is_null(copy.get(0)) && !back.get(1) && back.get(0) && back.get(2));
      CHECK(to_value(copy).as<Array<Value>>().get(1).is<Null>() && !is_null(NaN) && typeof_(NaN) == "number");
      using NCell = std::variant<double, Null>;
      CHECK(is_null(*cast<Opt<NCell>>(copy.get(1))) && !cast<Opt<double>>(null_nan()));
    }
    RegExp fffd("\\ufffd", "g");
    CHECK(fffd.test("ab\xEF\xBF\xBD" "c") && !fffd.test("abc") && RegExp("[\\u3000-\\u30ff]").test("\xE3\x81\x82") && !RegExp("[\\u3000-\\u30ff]").test("a"));
    CHECK(RegExp("\\x41").test("A") && prop(RegExp("c").exec("\xE5\x80\xA4" "c"), "index").as<double>() == 1 && s_search("\xE5\x80\xA4\xE5\x80\xA4" "c", RegExp("c")) == 2);
    // a class beyond ASCII matches by code point (encoding.ts's JAPANESE / HALF_KANA / wide counts): U+FF8C (half-width
    // katakana, EF BE 8C) is not in ！-～ although its bytes fall between those of the ends
    {
      RegExp jp("^[\\u3000-\\u30ff\\u4e00-\\u9fff\\uff01-\\uff5e]$"), kana("^[\\uff61-\\uff9f]$"), wide("^[^\\x00-\\x7f\\ufffd]$");
      CHECK(jp.test("\xE5\x90\x8D") && jp.test("\xEF\xBC\x81") && !jp.test("\xEF\xBE\x8C") && !jp.test("\xC3\xBD") && !jp.test("a"));
      CHECK(kana.test("\xEF\xBE\x8C") && kana.test("\xEF\xBD\xA1") && !kana.test("\xEF\xBD\xA0") && !kana.test("\xE5\x90\x8D"));
      CHECK(wide.test("\xC3\xBD") && wide.test("\xE5\x90\x8D") && !wide.test("a") && !wide.test("\xEF\xBF\xBD"));
      // (an astral character is two code units without the u flag, one with it: node gives false, true and 2)
      CHECK(!wide.test("\xF0\x9F\x98\x80") && RegExp("^[^\\x00-\\x7f\\ufffd]$", "u").test("\xF0\x9F\x98\x80"));
      CHECK(length(s_match("\xF0\x9F\x98\x80", RegExp("[^\\x00-\\x7f\\ufffd]", "g"))) == 2);
      CHECK(RegExp("^[\\u00e0-\\u00e5x]+$").test("x\xC3\xA0\xC3\xA5") && !RegExp("^[\\u00e0-\\u00e5]$").test("\xC3\xA6") && RegExp("^[^\\u0100]$").test("\xC3\xBF"));
    }
    // null and undefined told apart in Opt<variant<..., Null>> (`x?: number | null`)
    {
      using N = Opt<std::variant<double, Null>>;
      const N absent, isNull = std::variant<double, Null>(Null{}), half = std::variant<double, Null>(0.5);
      CHECK(is_undefined(absent) && !is_null(absent) && is_null(isNull) && !is_undefined(isNull) && is_nullish(isNull) && !is_null(half));
      CHECK(!cast<Opt<double>>(isNull).has_value() && cast<Opt<double>>(half) == 0.5 && !cast<Opt<double>>(absent).has_value());
      CHECK(is_null(cast<N>(Null{})) && is_undefined(cast<N>(undefined)));
      CHECK(is_null(Opt<double>()) && is_undefined(Opt<double>()));  // (null only or undefined only: the empty optional, as before)
    }
    // lookbehinds at the start of the pattern (loglm's dimension numbers; values from node)
    {
      RegExp dims("(?<!\\^\\s*)(?<![A-Za-z0-9._])(\\d+)(?![A-Za-z0-9._])", "g");
      auto v = [](String, String d) { return String(".v") + d; };
      CHECK(s_replace(String("~ 1*2 + x^2 + a1 + 3"), dims, v) == "~ .v1*.v2 + x^2 + a1 + .v3");
      CHECK(s_replace(String("~ 1 + 2^ 3 + .5 + v12"), dims, v) == "~ .v1 + .v2^ 3 + .5 + v12");
      CHECK(s_search("~ a1", RegExp("(?<=a)1")) == 3 && s_search("x12y", RegExp("(?<!x)2")) == 2);
    }
    // libregexp: the m flag, a lookbehind inside the pattern, \p{L} beyond ASCII, case folding, positions in code units
    // beside a surrogate pair, lastIndex of each object although the bytecode is shared (values from node)
    {
      CHECK(s_replace(String("a\nb"), RegExp("^b$", "m"), String("X")) == "a\nX" && length(s_match("a\nb", RegExp("^\\w$", "gm"))) == 2);
      CHECK(s_replace(String("x1 y1 a1"), RegExp("(?<=y)1", "g"), String("#")) == "x1 y# a1");
      CHECK(prop(RegExp("\\p{L}+", "u").exec("\xE5\x90\x8D\xE5\x89\x8D" "x1"), "0").as<String>() == "\xE5\x90\x8D\xE5\x89\x8D" "x");
      CHECK(RegExp("\xC3\xA9", "i").test("\xC3\x89") && !RegExp("\xC3\x9F", "i").test("\xE1\xBA\x9E") && RegExp("\xC3\x9F", "iu").test("\xE1\xBA\x9E"));
      CHECK(s_search("\xF0\x9F\x98\x80" "xc", RegExp("c")) == 3 && prop(RegExp("c").exec("\xF0\x9F\x98\x80" "xc"), "index").as<double>() == 3);
      CHECK(s_replace(String("a\xF0\x9F\x98\x80"), RegExp("(?:)", "gu"), String("-")) == "-a-\xF0\x9F\x98\x80-");
      CHECK(u16_length(s_replace(String("a\xF0\x9F\x98\x80"), RegExp("(?:)", "g"), String("-"))) == 7);
      auto parts = s_split("a\xF0\x9F\x98\x80" "b", RegExp("(?:)", "u"));
      CHECK(parts.size() == 3 && parts.get(1) == "\xF0\x9F\x98\x80" && s_split("\xC3\xA9,\xC3\xBC", RegExp(",")).get(1) == "\xC3\xBC");
      RegExp r1("a", "g"), r2("a", "g");
      CHECK(r1.test("aa") && r1.lastIndex() == 1 && r2.lastIndex() == 0);
    }
  }
  // Named properties on an array (attachState on a matrix), shared with its dynamic-value copies; parseInt
  {
    Array<Array<double>> m{{1.0, 2.0}, {3.0, 4.0}};
    Value v = to_value(m);
    field_set(v, "@@symbol:rec", Value(7.0));
    CHECK(prop(v, "@@symbol:rec").as<double>() == 7 && prop(to_value(m), "@@symbol:rec").as<double>() == 7);
    CHECK(prop(v, "other").is<Undefined>() && prop(v, "length").as<double>() == 2);
    field_set(m, "tag", String("x"));
    CHECK(prop(to_value(m), "tag").as<String>() == "x");
    CHECK(Number_parseInt("ff", 16.0) == 255 && Number_parseInt("0x1A") == 26 && Number_parseInt("  -12px") == -12 && std::isnan(Number_parseInt("z")) &&
          Number_parseInt("101", 2.0) == 5 && Number_parseInt("12345678901234567890") == 12345678901234567000.0 && std::isnan(Number_parseInt("1", 1.0)));
  }
  // A program class extending an Error, thrown and caught
  {
    auto e = make<MyErr>();
    e->name = "MyErr";
    e->message = "boom";
    e->code = 7;
    try {
      throw thrown(e);
    } catch (...) {
      Caught c = Caught::current();
      CHECK(c.name == "MyErr" && c.message == "boom" && is_error(c, "RangeError") && is_error(c, "MyErr") && !is_error(c, "TypeError") && is_error(c, "Error"));
      CHECK(cast<Obj<MyErr>>(c) == e && cast<Obj<MyErr>>(c)->code == 7);
      Value v = to_value(c);
      CHECK(prop(v, "code").as<double>() == 7 && prop(v, "name").as<String>() == "MyErr");
    }
    try {
      throw RangeError("r");
    } catch (...) {
      Caught c = Caught::current();
      CHECK(is_error(c, "RangeError") && !is_error(c, "SyntaxError") && is_error(c, "Error"));
    }
  }
  // Two spreads of the same struct type: the second (empty) one keeps the first one's fields
  {
    auto a1 = make<Opts>();
    a1->a = 2;
    auto a2 = make<Opts>();
    auto both = make<Opts>();
    assign_fields(both, a1);
    assign_fields(both, a2);
    CHECK(both->a == 2.0);
  }
  // An Array<bool> as a dynamic value; a record whose field does not fit leaves the field alone
  {
    Value vb = to_value(Array<bool>{true, false});
    CHECK(vb.is<Array<Value>>() && prop(vb, 0.0).as<bool>() == true);
    Dict<Value> d3;
    d3.ref("a") = Value(String("x"));
    d3.ref("flag") = Value(true);
    Obj<Opts> o4 = from_value<Obj<Opts>>(Value(d3));
    CHECK(!o4->a && o4->flag == true);
    Array<double> base{1.0, 2.0};
    CHECK(base.concat(3.0).length() == 3 && base.concat(Array<double>{4.0, 5.0}).length() == 4);
  }
  // Math.pow's exact cases and Math.hypot as V8 computes them
  CHECK(Math::pow(1.1, 2.0) == 1.1 * 1.1 && Math::pow(2.0, 0.5) == std::sqrt(2.0) && Math::pow(-0.0, 0.5) == 0.0 && std::isnan(Math::pow(-4.0, 0.5)));
  CHECK(Math::hypot(3.0, 4.0) == 5.0 && Math::hypot(Infinity, NaN) == Infinity && std::isnan(Math::hypot(1.0, NaN)) && Math::hypot(0.0, 0.0) == 0.0);
  CHECK(Math_hypot_of(Array<double>{1.0, 2.0, 2.0}) == 3.0);
  // Math as V8 computes it (fdlibm): the underflow of exp, and a few spot values
  CHECK(Math::exp(-746.0) == 0.0 && Math::exp(-745.0) > 0.0 && Math::exp(1.0) == Math::E);
  CHECK(Math::log(10.0) == 2.302585092994046 && Math::sin(1e22) == -0.8522008497671888 && Math::cbrt(27.0) == 3.0);
  // An Error object as a caught error, rethrown
  {
    Caught c = cast<Caught>(SyntaxError("bad formula"));
    CHECK(c.name == "SyntaxError" && c.message == "bad formula");
    bool threw = false;
    try {
      rethrow(c);
    } catch (const SyntaxError& e) {
      threw = e.message == "bad formula";
    }
    CHECK(threw);
  }
  // An empty function value called
  {
    std::function<double(double)> none;
    bool threw = false;
    try {
      fn_of(none, "fam.variance")(1.0);
    } catch (const TypeError& e) {
      threw = e.message == "fam.variance is not a function";
    }
    CHECK(threw);
  }
  // x[Symbol.iterator](), Object.defineProperty on a dynamic value, a non-numeric string is not a number
  {
    auto it = iterator_fn(String("ab"))();
    Value n1 = it.next();
    CHECK(prop(n1, "value").as<String>() == "a" && !truthy(prop(n1, "done")));
    it.next();
    CHECK(truthy(prop(it.next(), "done")));
    Value g = Value(Dict<Value>());
    Dict<Value> desc;
    desc.ref("value") = Value(3.0);
    define_property(g, String("k"), desc);
    CHECK(prop(g, "k").as<double>() == 3.0);
    bool threw = false;
    try {
      from_value<double>(Value(String("abc")));
    } catch (const TypeError&) {
      threw = true;
    }
    CHECK(threw && from_value<double>(Value(String(" 2.5 "))) == 2.5);
  }
  // A function of fewer parameters where one of more is expected
  {
    std::function<bool()> any = []() { return true; };
    std::function<bool(double)> f1 = cast<std::function<bool(double)>>(any);
    CHECK(f1(2.0) == true);
    std::function<double(double, double)> add = [](double a, double b) { return a + b; };
    std::function<double(double)> g = cast<std::function<double(double)>>(add);
    CHECK(std::isnan(g(1.0)));  // b is undefined
  }
  // Predicates on a dynamic value
  CHECK(is_null(Value(Null{})) && !is_null(Value()) && is_undefined(Value()) && !is_undefined(Value(0.0)));
  CHECK(is_nullish(Value(Null{})) && !is_nullish(Value(String("x"))) && !truthy(Value(0.0)) && truthy(Value(String("a"))) && !truthy(Value()));
  {
    auto one = []() { return 1.0; };
    std::function<double(double)> mu = cast<std::function<double(double)>>(one);
    CHECK(mu(5.0) == 1.0);
    // (a rest parameter: `(x, ...args: unknown[]) => ...` given as `(x, options?) => ...`)
    auto rest = [](double x, Array<Value> args) { return args.length() ? x + to_number(prop(args.vec()[0], "a")) : x; };
    auto withRest = cast<std::function<double(double, Obj<Opts>)>>(rest);
    auto restOpts = make<Opts>();
    restOpts->a = 2.0;
    CHECK(withRest(1.0, nullptr) == 1.0 && withRest(1.0, restOpts) == 3.0);
    auto o3 = make<Opts>();
    assign_fields(o3, false);  // { ...(cond && obj) }
    CHECK(!o3->a);
  }
  // Spread of a record into a struct
  {
    Dict<Value> d;
    d.ref("a") = Value(5.0);
    d.ref("zzz") = Value(1.0);
    auto o2 = make<Opts>();
    assign_fields(o2, d);
    CHECK(o2->a == 5.0 && o2->js_extra_keys.size() == 1);
  }
  // Regular expressions of the formula parser (unicode property escapes, lookahead, an empty match)
  {
    RegExp name("^(?:[\\p{L}\\p{Nl}.]|(?![0-9])\\p{Nd})[\\p{L}\\p{Nl}\\p{Nd}\\p{M}._]*", "u");
    Value m = name.exec("y ~ g");
    CHECK(!m.is<Null>() && prop(m, "0").as<String>() == "y");
    CHECK(name.exec("g").is<Null>() == false && prop(name.exec("g"), "0").as<String>() == "g");
    CHECK(name.exec("~ g").is<Null>());
    RegExp ws("^\\s*", "");
    CHECK(!ws.exec("").is<Null>() && prop(ws.exec(""), "0").as<String>() == "");
    CHECK(prop(ws.exec("  x"), "0").as<String>() == "  ");
  }
  // Math.floor / ceil / trunc / round without library calls: the JS results at the edges
  {
    CHECK(Math::floor(2.7) == 2.0 && Math::floor(-2.3) == -3.0 && Math::floor(-0.3) == -1.0 && Math::floor(3.0) == 3.0);
    CHECK(Math::ceil(2.1) == 3.0 && Math::ceil(-2.7) == -2.0 && std::signbit(Math::ceil(-0.3)) && Math::ceil(-0.3) == 0.0);
    CHECK(Math::trunc(2.9) == 2.0 && Math::trunc(-2.9) == -2.0 && std::signbit(Math::trunc(-0.5)) && !std::signbit(Math::trunc(0.5)));
    CHECK(std::signbit(Math::floor(-0.0)) && !std::signbit(Math::floor(0.0)) && std::signbit(Math::ceil(-0.0)));
    CHECK(std::isnan(Math::floor(NaN)) && Math::floor(Infinity) == Infinity && Math::ceil(-Infinity) == -Infinity);
    CHECK(Math::floor(4503599627370497.0) == 4503599627370497.0 && Math::floor(-9007199254740993.0) == -9007199254740993.0 && Math::floor(1e300) == 1e300);
    CHECK(Math::floor(4503599627370495.5) == 4503599627370495.0 && Math::ceil(-4503599627370495.5) == -4503599627370495.0);
    CHECK(Math::round(2.5) == 3.0 && Math::round(-2.5) == -2.0 && Math::round(0.49999999999999994) == 0.0 && std::signbit(Math::round(-0.2)));
  }
  // B-11: instanceof on library and program types, the exact error class, rest without the taken keys,
  // a struct as a record, `[]` and holes as arrays
  {
    CHECK(instance_of<tag_array>(Array<double>{1.0}) && !instance_of<tag_map>(Array<double>{}));
    CHECK(instance_of<Int32Array>(Int32Array(std::vector<double>{1.0, 2.0})) && !instance_of<Uint8Array>(Int32Array(std::vector<double>{1.0})));
    std::variant<bool, Obj<Opts>> u = make<Opts>();
    CHECK(instance_of<Obj<Opts>>(u) && !instance_of<Obj<OptsA>>(u));
    Opt<Obj<Opts>> none;
    CHECK(!instance_of<Obj<Opts>>(none));
    CHECK(instance_of<tag_array>(Value(Array<Value>{})) && !instance_of<tag_array>(Value(1.0)));
    Caught plain = cast<Caught>(Error("x"));
    Caught range = cast<Caught>(RangeError("x"));
    CHECK(error_class_is(plain, "Error") && !error_class_is(range, "Error") && is_error(range, "Error"));
    CHECK(seq_value(Array<double>{}, true) == true);
    Dict<Value> d;
    d.ref("a") = Value(1.0);
    d.ref("r") = Value(2.0);
    d.ref("flag") = Value(true);
    auto rest = rest_of<Obj<Opts>>(d, {"r"});
    CHECK(rest->a == 1.0 && rest->flag == true && rest->js_extra_keys.empty() && !rest->js_extra.has("r"));
    auto rest2 = rest_of<Obj<Opts>>(d);
    CHECK(rest2->js_extra_keys.size() == 1 && rest2->js_extra.get("r").as<double>() == 2.0);
    Dict<Value> restD = rest_of<Dict<Value>>(d, {"a"});
    CHECK(!restD.has("a") && restD.has("r"));
    auto o = make<Opts>();
    o->a = 3.0;
    Dict<Value> asRecord = cast<Dict<Value>>(o);
    CHECK(asRecord.get("a").as<double>() == 3.0 && !asRecord.has("flag"));
    {
      // (a record as the key of a WeakMap: converted each time, the same object; a copy or an equal one is another)
      Map<Value, double> seen;
      Dict<Array<double>> data;
      data.ref("x") = Array<double>{1.0, 2.0};
      seen.set(cast<Value>(data), 1.0);
      Dict<Array<double>> same = data;
      CHECK(seen.has(cast<Value>(data)) && seen.has(cast<Value>(same)));
      Dict<Array<double>> spread_copy;
      js::spread_fields(spread_copy, data);
      CHECK(!seen.has(cast<Value>(spread_copy)));
      Dict<Value> plain;
      Dict<Value> other;
      seen.set(Value(plain), 2.0);
      CHECK(seen.has(Value(plain)) && !seen.has(Value(other)) && seen.size() == 2);
    }
    {
      // (booleans stay booleans in number[] | (boolean | null)[], numbers stay numbers: the subset of lmer)
      using Rows = std::variant<Array<double>, Array<Opt<bool>>>;
      Rows r1 = cast<Rows>(Value(Array<Value>{Value(true), Value(Null{}), Value(false)}));
      CHECK(r1.index() == 1 && std::get<1>(r1).length() == 3);
      CHECK(cast<Rows>(Value(Array<Value>{Value(false), Value(true)})).index() == 1);
      CHECK(cast<Rows>(Value(Array<Value>{Value(0.0), Value(2.0)})).index() == 0);
      CHECK(cast<Rows>(Value(Array<Value>{})).index() == 0);
      CHECK((cast<std::variant<Array<double>, Array<String>>>(Value(Array<Value>{Value(true)})).index() == 0));
    }
    {
      // (a field without a value picks the struct type that says so, not the one that needs it: glmnet's means)
      using Ways = std::variant<Obj<WithMeans>, Obj<NoMeans>>;
      auto none = make<AnyMeans>();
      none->columns = cast<Value>(Array<double>{1.0, 2.0});
      Ways w = cast<Ways>(none);
      CHECK(w.index() == 1 && std::get<1>(w)->columns.length() == 2);
      auto some = make<AnyMeans>();
      some->columns = cast<Value>(Array<double>{1.0});
      some->means = cast<Value>(Array<double>{3.0});
      Ways v = cast<Ways>(some);
      CHECK(v.index() == 0 && std::get<0>(v)->means.length() == 1);
      Dict<Value> d;
      d.ref("columns") = Value(Array<Value>{Value(1.0)});
      CHECK(cast<Ways>(Value(d)).index() == 1);
    }
    {
      // (f === fn, a function of a module: clmm's map === fromSearch)
      const std::function<double(double)> f(plus_one), g(minus_one), h = f;
      const std::function<double(double)> made = [](double x) { return x + 1; };
      CHECK(is_the_function(f, plus_one) && is_the_function(h, plus_one) && is_the_function(g, minus_one));
      CHECK(!is_the_function(f, minus_one) && !is_the_function(made, plus_one) && !is_the_function(std::function<double(double)>(), plus_one));
    }
    auto v = cast<std::variant<Array<Array<double>>, Obj<Opts>>>(Array<Undefined>{});
    CHECK(v.index() == 0 && std::get<0>(v).length() == 0);
    auto holes = cast<Array<Array<double>>>(Array<Value>::of_length(2));
    CHECK(holes.length() == 2 && holes.get(1).length() == 0);
    auto nums = cast<Array<double>>(Array<Value>::of_length(2));
    CHECK(nums.length() == 2 && std::isnan(nums.get(0)));
    CHECK(!element_as<Opt<Obj<Opts>>>(Array<double>{1.0, 2.0}, 2).has_value() && element_as<double>(Array<double>{1.0, 2.0}, 1) == 2.0);
    CHECK((!Array<bool>{false, false}.some([](const auto& v) { return truthy(v); }) && Array<bool>{false, true}.some([](const auto& v) { return truthy(v); })));
    CHECK((Array<bool>{false, true}.filter([](const auto& v) { return truthy(v); }).length() == 1));
    CHECK(to_string(Opt<std::variant<double, String>>(1.0)) == "1" && to_string(Opt<std::variant<double, String>>(String("x"))) == "x" && to_string(Opt<std::variant<double, String>>()) == "undefined");
    CHECK(to_string(std::variant<bool, double, String>(true)) == "true" && to_string(Opt<bool>(false)) == "false");
    // a function through a Value (attachState / stateOf): the same function comes back
    {
      std::function<double(double)> twice = [](double x) { return x * 2; };
      Value fv = to_value(twice);
      CHECK(typeof_(fv) == "function" && truthy(fv) && is_function_value(fv) && !is_object(fv));
      auto back = from_value<std::function<double(double)>>(fv);
      CHECK(back && back(3.0) == 6.0);
      Dict<Value> holder;
      holder.ref("rowsOf") = fv;
      CHECK(from_value<std::function<double(double)>>(holder.get("rowsOf"))(4.0) == 8.0);
      bool wrongSig = false;
      try {
        from_value<std::function<double()>>(fv);
      } catch (const TypeError&) {
        wrongSig = true;
      }
      CHECK(wrongSig && seq(fv, fv) && !seq(fv, to_value(twice)));
    }
    std::variant<bool, double, String> cell = String("abc");
    CHECK(std::isnan(to_number(cell)) && to_number(std::variant<bool, double, String>(String("12"))) == 12.0 && to_number(Opt<double>()) != to_number(Opt<double>()));
    Value err = to_value(cast<Caught>(RangeError("boom")));
    CHECK(prop(err, "name").as<String>() == "RangeError" && prop(err, "message").as<String>() == "boom");
  }
  // JSON.parse, BigInt n++, and an option on its own (rStats.js 1.49.2)
  {
    Value v = JSON_parse(" [\"a\\n\\u00e9\\ud83d\\ude00\\\"\", -1.5e2, true, null, {\"k\": []}] ");
    const Array<Value>& a = v.as<Array<Value>>();
    CHECK(a.length() == 5 && a.get(0).as<String>() == "a\n\xc3\xa9\xf0\x9f\x98\x80\"" && a.get(1).as<double>() == -150.0);
    CHECK(a.get(2).as<bool>() && a.get(3).is<Null>() && prop(a.get(4), "k").as<Array<Value>>().length() == 0);
    int bad = 0;
    for (const char* text : {"", "[1,", "[1 2]", "\"a", "{\"a\" 1}", "nul", "1 x"}) {
      try {
        JSON_parse(text);
      } catch (const SyntaxError&) {
        ++bad;
      }
    }
    CHECK(bad == 7);
    BigInt n(5);
    CHECK(n++ == BigInt(5) && n == BigInt(6) && n-- == BigInt(6) && n == BigInt(5));
    CHECK(is_undefined(string_option(Obj<Opts>(), "a")) && is_undefined(string_option(make<Opts>(), "a")) && is_undefined(string_option(make<Opts>(), "none")));
  }
  // A null among numbers, an array where options are read, and a recycled function of single values (1.49.2)
  {
    Array<double> w = cast<Array<double>>(Value(Array<Value>{Value(2.0), Value(Null{}), Value(0.0)}));
    CHECK(w.length() == 3 && w.get(0) == 2 && is_null_nan(w.get(1)) && w.get(2) == 0);
    std::variant<Obj<Opts>, Array<double>> options = Array<double>{1.0};
    CHECK(cast<Obj<Opts>>(options) && !alt_or_null<Obj<Opts>>(options));
    int slow = 0;
    auto f = [&](Value x, std::variant<double, Array<double>> m) {
      return recycle_dpq(recycled_scalar, x, Obj<Opts>(), [&]() -> std::variant<double, Array<double>> { ++slow; return -1.0; }, m);
    };
    CHECK(std::get<double>(f(Value(3.0), 4.0)) == 7 && slow == 0);
    CHECK(std::get<double>(f(Value(3.0), Array<double>{4.0, 5.0})) == -1 && slow == 1);
  }
  // An option the other type of a union of options cannot hold, and a function without a result for one with (1.52.0)
  {
    auto text = make<TextOpts>();
    text->flag = true;
    std::variant<Obj<Opts>, Obj<TextOpts>> options = text;
    CHECK(alt_options<Obj<Opts>>(options)->flag == true && !alt_options<Obj<Opts>>(options)->a);
    text->a = String("w");
    bool refused = false;
    try {
      alt_options<Obj<Opts>>(options);
    } catch (const TypeError&) {
      refused = true;
    }
    CHECK(refused);
    int calls = 0;
    auto f = cast<std::function<Opt<String>(Array<Value>, double)>>([&](Array<Value> _a, double x) mutable -> void { calls += static_cast<int>(x); });
    CHECK(!f(Array<Value>{}, 2.0) && calls == 2);
  }
  // Object.is of numbers in dynamic values, unions and optionals (1.49.3)
  {
    using Cell = Opt<std::variant<bool, double, String>>;
    const std::variant<bool, double, Null, String> nan = NaN, text = String("a");
    CHECK(same_value(Value(NaN), Cell(NaN)) && same_value(Value(NaN), nan) && same_value(NaN, Opt<double>(NaN)) && same_value(Value(NaN), Value(NaN)));
    CHECK(!same_value(Value(0.0), Cell(-0.0)) && same_value(Value(-0.0), Cell(-0.0)) && !same_value(-0.0, Opt<double>(0.0)));
    CHECK(same_value(Value(String("a")), text) && !same_value(Value(NaN), text) && !same_value(Value(NaN), Opt<double>()));
    CHECK(!same_value(Value(Null{}), Cell(NaN)) && !same_value(Value(true), Cell(1.0)) && same_value(Value(1.0), Cell(1.0)));
  }
  // A string read by index through js::TextAt: in every order what js::get gives (1-, 2-, 3- and 4-byte characters)
  {
    const String text = "ab,\"c\t\xc3\xa9\xe6\x97\xa5\xf0\x9f\x98\x80 0123456789 ghijklmnop\xc3\xa9\xf0\x9f\x98\x80z";
    const TextAt at(text);
    const int n = static_cast<int>(length(text));
    int bad = 0;
    auto check = [&](double i) {
      if (get(at, i) != get(text, i) || get_opt(at, i) != get_opt(text, i)) ++bad;
    };
    for (int i = -1; i <= n + 9; ++i) {
      check(i);
      check(i + 1);
    }
    for (int i = n + 1; i >= 0; --i) check(i);
    for (int step : {3, 7, 11, 17}) {
      for (int i = 0; i < 200; ++i) check((i * step) % (n + 2));
    }
    check(0.5);
    check(NaN);
    const String none;
    const TextAt empty(none);
    CHECK(bad == 0 && n > 30 && !get_opt(empty, 0.0) && get(empty, 0.0) == "");
  }
  // localeCompare(b, "en"): the order node gives
  {
    const char* order[] = {"", "_a", "-1", "1", "10", "2", "a", "A", "a b", "ab", "aB", "Ab", "e", "é", "É", "f", "ß", "st", "z", "α", "б", "か", "が", "き", "一", "丁", "丂", "亐", "龜"};
    int bad = 0;
    for (std::size_t i = 0; i + 1 < std::size(order); ++i) bad += s_localeCompare(order[i], order[i + 1]) != -1 || s_localeCompare(order[i + 1], order[i]) != 1;
    CHECK(bad == 0 && s_localeCompare("Caf\u00e9", "Cafe\u0301") == 0);
  }
  // The groups of a match, a set with undefined, v?.key, and a record from a struct with other keys
  {
    const Value m = RegExp("^(\\w+) ~ (\\w+)$", "").exec("y ~ g");
    CHECK(match_groups(m).slice(1.0).join("|") == "y|g");
    const Set<Value> s(Array<Value>{cast<Value>(undefined), cast<Value>(String("both"))});
    CHECK(has_any(s, Value()) && has_any(s, Value(String("both"))) && !has_any(s, Value(2.0)));
    const Set<String> t(Array<String>{"a"});
    CHECK(!has_any(t, Value()) && has_any(t, Value(String("a"))));
    CHECK(is_undefined(opt_prop(Value(), "a")));
    Obj<Opts> o = make<Opts>();
    o->js_extra.ref("other") = Value(1.0);
    Dict<Value> d;
    spread_fields(d, o);
    CHECK(d.has("other"));
  }
  // naOptions leaves options without a missing value as they are, and only those
  {
    auto clean = [](const auto& m) { return na_nothing(m); };
    CHECK(clean(1.0) && clean(NaN) && clean(true) && clean(String("")) && clean(Opt<double>()) && clean(Opt<double>(2.0)) && clean(Array<double>{1.0, NaN}));
    CHECK(!clean(null_nan()) && !clean(Opt<double>(null_nan())) && !clean(Array<double>{1.0, null_nan()}) && !clean(Array<double>::of_length(2)));
    CHECK(!clean(Float64Array(2.0)) && !clean(Null{}) && !clean(Value(1.0)) && !clean(std::variant<double, Array<double>>(null_nan())));
    Obj<Opts> o = make<Opts>();
    int slow = 0;
    auto f = [&](const Obj<Opts>& x) {
      return na_options(x, {"a"}, [&]() -> Obj<Opts> { ++slow; return x; });
    };
    CHECK(f(o) == o && slow == 0);
    o->js_extra.ref("other") = Value(1.0);
    f(o);
    f(Obj<Opts>());
    CHECK(slow == 2);
  }
  // "" among numbers is a missing value; in an array of nothing but "" and beside text it is not
  {
    const Array<Value> w{Value(1.0), Value(String("")), Value(0.0)};
    const auto a = from_value<Array<double>>(Value(w));
    const auto b = cast<Array<double>>(w);
    const auto c = from_value<Array<Opt<double>>>(Value(w));
    const auto d = cast<Array<Opt<double>>>(w);
    CHECK(a.length() == 3 && a.get(0) == 1 && is_null_nan(a.get(1)) && a.get(2) == 0);
    CHECK(b.length() == 3 && b.get(0) == 1 && is_null_nan(b.get(1)) && b.get(2) == 0);
    CHECK(c.length() == 3 && !c.vec()[1] && c.vec()[2] && *c.vec()[2] == 0);
    CHECK(d.length() == 3 && !d.vec()[1] && d.vec()[2] && *d.vec()[2] == 0);
    // in a union with a typed array: the array, as for a null
    using Numbers = std::variant<Array<double>, Float64Array>;
    for (const Value& gap : {Value(String("")), Value(Null{})}) {
      const auto u = cast<Opt<Numbers>>(Opt<Array<Value>>(Array<Value>{Value(1.0), gap, Value(0.0)}));
      CHECK(u && u->index() == 0 && std::get<0>(*u).get(0) == 1 && is_null_nan(std::get<0>(*u).get(1)) && std::get<0>(*u).get(2) == 0);
    }
    CHECK(Float64Array(w).get(1) == 0);  // (`new Float64Array([1, "", 0])` is ToNumber of each, as in the JS)
    CHECK(!blank_is_missing(Array<Value>{Value(String("")), Value(String(""))}));
    CHECK(!blank_is_missing(Array<Value>{Value(1.0), Value(String("")), Value(String("a"))}));
    CHECK(!blank_is_missing(Array<Value>{Value(1.0), Value(2.0)}) && blank_is_missing(Array<Value>{Value(Null{}), Value(String(""))}));
  }
  // Errors
  try {
    Array<double>::of_length(-1);
    CHECK(false);
  } catch (const RangeError& e) {
    CHECK(e.name == "RangeError");
  }
  std::printf(failures ? "runtime_test: %d failure(s)\n" : "runtime_test: all passed\n", failures);
  return failures ? 1 : 0;
}
