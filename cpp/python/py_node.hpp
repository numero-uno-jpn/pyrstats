// The values that pass between Python and the converted C++: a small tree, so that neither side sees the other's headers
// (py_module.cpp includes Python.h, py_bindings.cpp the generated code, and they are compiled apart).
#pragma once
#include <functional>
#include <memory>
#include <string>
#include <utility>
#include <variant>
#include <vector>

namespace rspy {

struct Node;

// A C++ object given to Python (a fit, a test's result): kept as itself, so that a function it is passed to later gets
// the same object. Its fields are converted when they are read.
struct HandleBase {
  virtual ~HandleBase() = default;
  virtual std::string type_name() const = 0;
  virtual std::vector<std::string> keys() const = 0;         // the fields that are set, by their JS names
  virtual bool get(const std::string& key, Node& out) const = 0;  // false: no such field
  // the fields that the type of the result has and that hold no value (r_code's `call` where there is no R code)
  virtual std::vector<std::string> empty_fields() const { return {}; }
  virtual const void* identity() const = 0;
};

// A function: one of Python that C++ calls (optim's fn), or one that C++ returned (ecdf)
struct CallableBase {
  virtual ~CallableBase() = default;
  virtual Node call(const std::vector<Node>& args) = 0;
};

struct Undef {};
struct Null {};
// A flat array of numbers. typed: from a buffer (numpy), where the JS would have a typed array
struct Nums {
  std::vector<double> v;
  bool typed = false;
};
using Arr = std::vector<Node>;
// In insertion order. marks: the hidden properties of a record (what tmerge keeps with its result, the mark of a data
// frame), held as they are for the next function it is given to
struct Dict : std::vector<std::pair<std::string, Node>> {
  std::shared_ptr<void> marks;
};
struct Bytes {
  std::string v;
};
// A value with no Python form
struct Opaque {
  std::string what;
};

struct Node {
  std::variant<Undef, Null, double, bool, std::string, std::shared_ptr<Nums>, std::shared_ptr<Arr>, std::shared_ptr<Dict>,
               std::shared_ptr<HandleBase>, std::shared_ptr<Bytes>, std::shared_ptr<CallableBase>, Opaque>
      v;
  Node() = default;
  template <class T>
  explicit Node(T x) : v(std::move(x)) {}
  template <class T>
  const T* as() const { return std::get_if<T>(&v); }
  const Nums* nums() const { auto p = as<std::shared_ptr<Nums>>(); return p ? p->get() : nullptr; }
  const Arr* arr() const { auto p = as<std::shared_ptr<Arr>>(); return p ? p->get() : nullptr; }
  const Dict* dict() const { auto p = as<std::shared_ptr<Dict>>(); return p ? p->get() : nullptr; }
  const Bytes* bytes() const { auto p = as<std::shared_ptr<Bytes>>(); return p ? p->get() : nullptr; }
  const HandleBase* handle() const { auto p = as<std::shared_ptr<HandleBase>>(); return p ? p->get() : nullptr; }
  std::shared_ptr<CallableBase> callable() const { auto p = as<std::shared_ptr<CallableBase>>(); return p ? *p : nullptr; }
  bool none() const { return as<Undef>() || as<Null>(); }
};

// The Python name of a JS name: pValue -> p_value, ci.lb -> ci_lb, AICc -> aicc (an upper-case run is one word; its last
// letter starts the next word only when two or more lower-case letters follow). tools/python/names.mjs is the same.
inline std::string snake(const std::string& s) {
  auto up = [](char c) { return c >= 'A' && c <= 'Z'; };
  auto low = [](char c) { return c >= 'a' && c <= 'z'; };
  auto digit = [](char c) { return c >= '0' && c <= '9'; };
  std::string out;
  for (std::size_t i = 0; i < s.size(); ++i) {
    const char c = s[i];
    if (up(c)) {
      if (i > 0) {
        const char p = s[i - 1];
        const bool next = i + 2 < s.size() && low(s[i + 1]) && low(s[i + 2]);
        if (low(p) || digit(p) || (up(p) && next)) out += '_';
      }
      out += static_cast<char>(c - 'A' + 'a');
    } else if (low(c) || digit(c) || c == '_' || static_cast<unsigned char>(c) >= 0x80) out += c;
    else out += '_';
  }
  return out;
}

// Whether the messages speak of Python's values (None, True, a dict); the C interface (cxx/src/c_api.cpp) turns it off
inline bool python_words = true;

// What a call gave: a value, or the name and message of the JS error
struct Outcome {
  Node ret;
  std::string error;  // "" when it returned
  std::string message;
  std::vector<std::pair<std::string, std::string>> warnings;  // (source, message), in order
};

int find_function(const std::string& id);  // "module/function", -1 when there is none
Outcome call_function(int index, const std::vector<Node>& args);
Outcome call_callable(CallableBase& f, const std::vector<Node>& args);
[[noreturn]] void throw_js(const std::string& name, const std::string& message);  // an error that the converted code can catch
std::vector<std::string> function_ids();
std::vector<std::string> init_errors();  // the module-level initializers that failed
void seed_math_random(long long seed);
bool math_random_used();  // whether it was drawn from, or the clock read, since the start (tools/python/replay.py)
void setup();

}  // namespace rspy
