// JS regular expressions on QuickJS's libregexp (third_party/quickjs): the regular expression engine of a JS engine,
// so the ES semantics throughout (lookbehind, \p{...}, the u / v / m / s / y flags, case folding). The engine reads
// UTF-16 code units, or one byte per unit: an ASCII string is matched as it is, any other as its UTF-16 units
// (u16_of), and the positions are code units, as JS counts them. A match result is a dynamic value with the numbered
// groups, "index" and "input" (as the generated code reads RegExpExecArray through js::Value).
#pragma once

#include <cmath>
#include <cstdlib>
#include <memory>
#include <unordered_map>

#include "js_value.hpp"

extern "C" {
#include "quickjs/libregexp.h"
}

namespace js {

namespace re_detail {
// A compiled pattern: libregexp's bytecode
struct Code {
  std::vector<std::uint8_t> bc;
  int captures = 0;
  int alloc = 0;
};
// The bytecode of (source, flags), compiled once: a regular expression literal is a new RegExp each time it is
// evaluated (encoding.ts's `count(t, /�/g)` in a loop), and its bytecode never changes
inline std::shared_ptr<const Code> compile(const String& source, const String& flags, int reFlags) {
  static std::unordered_map<String, std::shared_ptr<const Code>> cache;
  String key = flags + '/' + source;
  if (auto it = cache.find(key); it != cache.end()) return it->second;
  char err[128] = {0};
  int len = 0;
  // (the source must end with a zero byte: a std::string's does)
  std::uint8_t* bc = lre_compile(&len, err, sizeof err, source.c_str(), source.size(), reFlags, nullptr);
  if (!bc) throw SyntaxError("Invalid regular expression: /" + source + "/" + flags + ": " + err);
  auto code = std::make_shared<Code>();
  code->bc.assign(bc, bc + len);
  std::free(bc);
  code->captures = lre_get_capture_count(code->bc.data());
  code->alloc = lre_get_alloc_count(code->bc.data());
  // (a bound on what the patterns built at run time can hold)
  if (cache.size() >= 4096) cache.clear();
  cache.emplace(std::move(key), code);
  return code;
}

// The string being matched, made once per operation: its bytes when ASCII (one unit each), else its UTF-16 units
struct Subject {
  const String& s;
  bool ascii;
  std::u16string w;
  std::size_t n;
  explicit Subject(const String& str) : s(str), ascii(str.empty() || utf::is_ascii(str.data(), str.size())) {
    if (!ascii) w = u16_of(s);
    n = ascii ? s.size() : w.size();
  }
  const std::uint8_t* buf() const { return ascii ? reinterpret_cast<const std::uint8_t*>(s.data()) : reinterpret_cast<const std::uint8_t*>(w.data()); }
  int type() const { return ascii ? 0 : 1; }
  // units a..b as a string (a lone surrogate as its 3-byte form)
  String slice(std::size_t a, std::size_t b) const { return ascii ? s.substr(a, b - a) : utf8_of(w.data() + a, b - a); }
  // the index after an empty match at `at`: past the whole surrogate pair with the u flag (AdvanceStringIndex)
  std::size_t advance(std::size_t at, bool unicode) const {
    if (unicode && !ascii && at + 1 < n && w[at] >= 0xD800 && w[at] < 0xDC00 && w[at + 1] >= 0xDC00 && w[at + 1] < 0xE000) return at + 2;
    return at + 1;
  }
};

// A text built from slices of a Subject and other strings: UTF-16 for a subject beyond ASCII, so that a slice that
// ends between the halves of a surrogate pair joins the next one again
struct Builder {
  const Subject& sub;
  String a;
  std::u16string w;
  explicit Builder(const Subject& x) : sub(x) {}
  void slice(std::size_t from, std::size_t to) {
    if (sub.ascii) a.append(sub.s, from, to - from);
    else w.append(sub.w, from, to - from);
  }
  void text(const String& t) {
    if (sub.ascii) a += t;
    else w += u16_of(t);
  }
  String str() const { return sub.ascii ? a : utf8_of(w.data(), w.size()); }
};

// The groups of one match, as code units (npos for a group that did not take part)
struct Match {
  std::vector<std::pair<std::size_t, std::size_t>> g;
  std::size_t size() const { return g.size(); }
  bool matched(std::size_t i) const { return i < g.size() && g[i].first != npos; }
  std::size_t start(std::size_t i = 0) const { return g[i].first; }
  std::size_t end(std::size_t i = 0) const { return g[i].second; }
  std::size_t length(std::size_t i = 0) const { return g[i].second - g[i].first; }
};
}  // namespace re_detail

class RegExp {
  struct State {
    std::shared_ptr<const re_detail::Code> code;
    String source;
    String flags;
    bool global = false;
    bool sticky = false;
    bool unicode = false;
    double lastIndex = 0;
  };
  js::Rc<State> s_ = js::make_rc<State>();

 public:
  RegExp() : RegExp("(?:)") {}
  RegExp(const String& source, const String& flags = "") {
    s_->source = source;
    s_->flags = flags;
    int f = 0;
    for (char c : flags) {
      if (c == 'g') f |= LRE_FLAG_GLOBAL, s_->global = true;
      else if (c == 'i') f |= LRE_FLAG_IGNORECASE;
      else if (c == 'm') f |= LRE_FLAG_MULTILINE;
      else if (c == 's') f |= LRE_FLAG_DOTALL;
      else if (c == 'u') f |= LRE_FLAG_UNICODE, s_->unicode = true;
      else if (c == 'v') f |= LRE_FLAG_UNICODE_SETS, s_->unicode = true;
      else if (c == 'y') f |= LRE_FLAG_STICKY, s_->sticky = true;
      else if (c == 'd') f |= LRE_FLAG_INDICES;
      else throw SyntaxError("Invalid regular expression flags");
    }
    s_->code = re_detail::compile(source, flags, f);
  }

  const String& source() const { return s_->source; }
  const String& flags() const { return s_->flags; }
  bool global() const { return s_->global; }
  bool unicode() const { return s_->unicode; }
  double& lastIndex() const { return s_->lastIndex; }

  // One match at or after code unit `from` (at it with the y flag), or none
  bool search(const re_detail::Subject& sub, std::size_t from, re_detail::Match& m) const {
    if (from > sub.n) return false;
    const re_detail::Code& c = *s_->code;
    std::uint8_t* fixed[64];
    std::vector<std::uint8_t*> big;
    std::uint8_t** cap = fixed;
    if (c.alloc > 64) {
      big.resize(c.alloc);
      cap = big.data();
    }
    int r = lre_exec(cap, c.bc.data(), sub.buf(), static_cast<int>(from), static_cast<int>(sub.n), sub.type(), nullptr);
    if (r < 0) throw RangeError("Maximum call stack size exceeded");
    if (r == 0) return false;
    const std::uint8_t* base = sub.buf();
    const int shift = sub.type();
    m.g.assign(c.captures, {npos, npos});
    for (int i = 0; i < c.captures; ++i) {
      if (cap[2 * i] && cap[2 * i + 1])
        m.g[i] = {static_cast<std::size_t>(cap[2 * i] - base) >> shift, static_cast<std::size_t>(cap[2 * i + 1] - base) >> shift};
    }
    return true;
  }
  // The match object: groups by number (undefined for a group that did not take part), index and input
  static Value match_value(const re_detail::Match& m, const re_detail::Subject& sub) {
    Dict<Value> d;
    for (std::size_t i = 0; i < m.size(); ++i) d.ref(std::to_string(i)) = m.matched(i) ? Value(sub.slice(m.start(i), m.end(i))) : Value();
    d.ref("length") = Value(static_cast<double>(m.size()));
    d.ref("index") = Value(static_cast<double>(m.start(0)));
    d.ref("input") = Value(sub.s);
    return Value(d);
  }

  // re.exec(s) without the match object: with g or y the search starts at lastIndex, which is advanced
  bool exec_match(const re_detail::Subject& sub, re_detail::Match& m) const {
    bool stateful = s_->global || s_->sticky;
    std::size_t from = stateful ? index_of_number(std::trunc(s_->lastIndex)) : 0;
    if (from == npos || !search(sub, from, m)) {
      if (stateful) s_->lastIndex = 0;
      return false;
    }
    if (stateful) s_->lastIndex = static_cast<double>(m.end(0));
    return true;
  }
  // re.exec(s): null when there is no match
  Value exec(const String& s) const {
    re_detail::Subject sub(s);
    re_detail::Match m;
    if (!exec_match(sub, m)) return Value(Null{});
    return match_value(m, sub);
  }
  bool test(const String& s) const {
    re_detail::Subject sub(s);
    re_detail::Match m;
    return exec_match(sub, m);
  }
};

template <class T>
struct is_regexp : std::false_type {};
template <>
struct is_regexp<RegExp> : std::true_type {};
template <class T>
inline constexpr bool is_regexp_v = is_regexp<bare_t<T>>::value;

inline String to_string(const RegExp& r) { return "/" + r.source() + "/" + r.flags(); }

// The replacement of one match: a template ($1, $&, $$, $<...> is not supported) or a function of the match
namespace detail {
inline void expand_replacement(re_detail::Builder& out, const String& tpl, const re_detail::Match& m, const re_detail::Subject& sub) {
  String lit;
  auto flush = [&]() {
    if (!lit.empty()) out.text(lit);
    lit.clear();
  };
  for (std::size_t i = 0; i < tpl.size(); ++i) {
    char c = tpl[i];
    if (c != '$' || i + 1 >= tpl.size()) {
      lit += c;
      continue;
    }
    char d = tpl[i + 1];
    if (d == '$') {
      lit += '$';
      ++i;
    } else if (d == '&') {
      flush();
      out.slice(m.start(0), m.end(0));
      ++i;
    } else if (d == '`') {
      flush();
      out.slice(0, m.start(0));
      ++i;
    } else if (d == '\'') {
      flush();
      out.slice(m.end(0), sub.n);
      ++i;
    } else if (d >= '0' && d <= '9') {
      // one or two digits, the two-digit form only when that group exists
      std::size_t n = d - '0';
      std::size_t used = 1;
      if (i + 2 < tpl.size() && tpl[i + 2] >= '0' && tpl[i + 2] <= '9') {
        std::size_t n2 = n * 10 + (tpl[i + 2] - '0');
        if (n2 >= 1 && n2 < m.size()) {
          n = n2;
          used = 2;
        }
      }
      if (n >= 1 && n < m.size()) {
        flush();
        if (m.matched(n)) out.slice(m.start(n), m.end(n));
        i += used;
      } else {
        lit += '$';
      }
    } else {
      lit += '$';
    }
  }
  flush();
}
template <class F>
String call_replacer(F& f, const re_detail::Match& m, const re_detail::Subject& sub) {
  using CP = callable_params<F>;
  auto group = [&](std::size_t i) { return m.matched(i) ? Value(sub.slice(m.start(i), m.end(i))) : Value(); };
  if constexpr (std::is_invocable_v<F&, String>) return to_string(f(sub.slice(m.start(0), m.end(0))));
  else if constexpr (CP::known) {
    std::vector<Value> args;
    for (std::size_t i = 0; i < CP::arity; ++i) {
      if (i == 0) args.push_back(group(0));
      else if (i < m.size()) args.push_back(group(i));
      else if (i == m.size()) args.push_back(Value(static_cast<double>(m.start(0))));
      else args.push_back(Value(sub.s));
    }
    if constexpr (CP::arity == 1) return to_string(f(cast<callable_param_t<F, 0>>(args[0])));
    else if constexpr (CP::arity == 2) return to_string(f(cast<callable_param_t<F, 0>>(args[0]), cast<callable_param_t<F, 1>>(args[1])));
    else if constexpr (CP::arity == 3)
      return to_string(f(cast<callable_param_t<F, 0>>(args[0]), cast<callable_param_t<F, 1>>(args[1]), cast<callable_param_t<F, 2>>(args[2])));
    else if constexpr (CP::arity == 4)
      return to_string(f(cast<callable_param_t<F, 0>>(args[0]), cast<callable_param_t<F, 1>>(args[1]), cast<callable_param_t<F, 2>>(args[2]),
                         cast<callable_param_t<F, 3>>(args[3])));
    else throw Unsupported("replace callback with more than 4 parameters");
  } else {
    throw Unsupported("replace callback of unknown arity");
  }
}
}  // namespace detail

// s.replace(re, replacement) / s.replaceAll(re, replacement): every match with g, else the first
template <class R>
String s_replace_re(const String& s, const RegExp& re, const R& repl, bool all) {
  re_detail::Subject sub(s);
  re_detail::Builder out(sub);
  re_detail::Match m;
  // (pos: the text not copied yet)
  std::size_t pos = 0;
  while (pos <= sub.n && re.search(sub, pos, m)) {
    std::size_t at = m.start(0);
    out.slice(pos, at);
    if constexpr (std::is_same_v<bare_t<R>, String> || std::is_same_v<bare_t<R>, const char*>) detail::expand_replacement(out, repl, m, sub);
    else out.text(detail::call_replacer(const_cast<R&>(repl), m, sub));
    if (m.length(0) == 0) {
      // an empty match: copy one character and go on
      pos = sub.advance(at, re.unicode());
      if (at < sub.n) out.slice(at, std::min(pos, sub.n));
    } else {
      pos = m.end(0);
    }
    if (!all) break;
  }
  if (pos <= sub.n) out.slice(pos, sub.n);
  return out.str();
}
template <class R>
String s_replace(const String& s, const RegExp& re, const R& repl) {
  return s_replace_re(s, re, repl, re.global());
}
template <class R>
String s_replaceAll(const String& s, const RegExp& re, const R& repl) {
  if (!re.global()) throw TypeError("replaceAll must be called with a global RegExp");
  return s_replace_re(s, re, repl, true);
}

// s.split(re): the pieces between the matches, with what the capture groups matched after each piece (an unmatched
// group, undefined in JS, as the empty string)
inline Array<String> s_split(const String& s, const RegExp& re, Opt<double> = std::nullopt) {
  std::vector<String> out;
  re_detail::Subject sub(s);
  re_detail::Match m;
  if (sub.n == 0) {
    if (!re.search(sub, 0, m)) out.push_back(s);
    return Array<String>(std::move(out));
  }
  std::size_t pos = 0, from = 0;
  auto captures = [&]() {
    for (std::size_t i = 1; i < m.size(); i++) out.push_back(m.matched(i) ? sub.slice(m.start(i), m.end(i)) : String(""));
  };
  while (from < sub.n && re.search(sub, from, m)) {
    std::size_t at = m.start(0);
    std::size_t len = m.length(0);
    if (len == 0) {
      if (at >= sub.n) break;
      if (at == pos) {
        from = sub.advance(at, re.unicode());
        if (from >= sub.n) break;
        out.push_back(sub.slice(pos, from));
        pos = from;
        continue;
      }
    }
    out.push_back(sub.slice(pos, at));
    captures();
    pos = at + len;
    from = len == 0 ? sub.advance(at, re.unicode()) : pos;
  }
  out.push_back(sub.slice(pos, sub.n));
  return Array<String>(std::move(out));
}

// s.match(re): with g, all the matched strings (null when none); else the first match object (null when none)
inline Value s_match(const String& s, const RegExp& re) {
  if (!re.global()) return re.exec(s);
  re_detail::Subject sub(s);
  re_detail::Match m;
  Array<Value> all;
  std::size_t pos = 0;
  while (pos <= sub.n && re.search(sub, pos, m)) {
    all.vec().push_back(Value(sub.slice(m.start(0), m.end(0))));
    pos = m.length(0) ? m.end(0) : sub.advance(m.start(0), re.unicode());
  }
  if (all.size() == 0) return Value(Null{});
  return Value(all);
}
// s.matchAll(re): every match object
inline Iter<Value> s_matchAll(const String& s, const RegExp& re) {
  if (!re.global()) throw TypeError("matchAll must be called with a global RegExp");
  re_detail::Subject sub(s);
  re_detail::Match m;
  Array<Value> all;
  std::size_t pos = 0;
  while (pos <= sub.n && re.search(sub, pos, m)) {
    all.vec().push_back(RegExp::match_value(m, sub));
    pos = m.length(0) ? m.end(0) : sub.advance(m.start(0), re.unicode());
  }
  return Iter<Value>(all);
}
// s.search(re): the index of the first match, or -1
inline double s_search(const String& s, const RegExp& re) {
  re_detail::Subject sub(s);
  re_detail::Match m;
  if (!re.search(sub, 0, m)) return -1;
  return static_cast<double>(m.start(0));
}
inline bool s_includes(const String& s, const RegExp&) { throw TypeError("First argument to String.prototype.includes must not be a regular expression"); }

}  // namespace js
