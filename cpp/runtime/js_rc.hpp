// js::Rc<T>: the reference-counted pointer of the runtime (js::Obj, the stores of Array / Dict / Map / Set, the buffers of
// the typed arrays), in place of std::shared_ptr.
//
// The count is not atomic. The converted library is single-threaded, as the JS is (decided 2026-12-12: an object is
// not shared between threads; separate computations on separate threads are fine). MSVC's STL counts shared_ptr
// with interlocked instructions in every process, and the converted code copies these pointers wherever the JS
// copies a reference: making the count plain took a third off nlsConfint, ets, coxme and clmm (PROGRESS.md B-17).
//
// Only what the runtime and the generated code use: make_rc (one allocation, as make_shared), copy and move,
// conversion to a base class or to Rc<void> (type erasure: js_origin, Value's opaque objects) and back with
// static_pointer_cast, comparison, and js::EnableRcFromThis for the classes (shared_from_this / weak_from_this, the
// names the generated code calls). There are no weak references: weak_from_this().lock() gives a strong one.
#pragma once

#include <cstddef>
#include <functional>
#include <new>
#include <type_traits>
#include <utility>

namespace js {

struct RcHeader {
  long count = 1;
  void (*destroy)(RcHeader*) noexcept = nullptr;
};
template <class T>
struct RcBox : RcHeader {
  T value;
  template <class... A>
  explicit RcBox(A&&... a) : value(std::forward<A>(a)...) {}
};

template <class T>
class Rc;
template <class T>
class EnableRcFromThis;

template <class T>
class Rc {
 public:
  using element_type = T;
  Rc() noexcept = default;
  Rc(std::nullptr_t) noexcept {}
  Rc(const Rc& o) noexcept : h_(o.h_), p_(o.p_) { acquire(); }
  Rc(Rc&& o) noexcept : h_(o.h_), p_(o.p_) {
    o.h_ = nullptr;
    o.p_ = nullptr;
  }
  template <class U, std::enable_if_t<std::is_convertible_v<U*, T*>, int> = 0>
  Rc(const Rc<U>& o) noexcept : h_(o.h_), p_(o.p_) {
    acquire();
  }
  template <class U, std::enable_if_t<std::is_convertible_v<U*, T*>, int> = 0>
  Rc(Rc<U>&& o) noexcept : h_(o.h_), p_(o.p_) {
    o.h_ = nullptr;
    o.p_ = nullptr;
  }
  // (an owner and a pointer into it: make_rc, static_pointer_cast, shared_from_this; the count already taken)
  Rc(RcHeader* h, T* p, bool adopt) noexcept : h_(h), p_(p) {
    if (!adopt) acquire();
  }
  ~Rc() { release(); }

  Rc& operator=(const Rc& o) noexcept {
    if (o.h_) ++o.h_->count;  // (first: o may be owned by what this releases)
    release();
    h_ = o.h_;
    p_ = o.p_;
    return *this;
  }
  Rc& operator=(Rc&& o) noexcept {
    if (this != &o) {
      RcHeader* h = h_;
      h_ = o.h_;
      p_ = o.p_;
      o.h_ = nullptr;
      o.p_ = nullptr;
      if (h && --h->count == 0) h->destroy(h);
    }
    return *this;
  }
  Rc& operator=(std::nullptr_t) noexcept {
    reset();
    return *this;
  }
  void reset() noexcept {
    RcHeader* h = h_;
    h_ = nullptr;
    p_ = nullptr;
    if (h && --h->count == 0) h->destroy(h);
  }

  T* get() const noexcept { return p_; }
  template <class U = T, std::enable_if_t<!std::is_void_v<U>, int> = 0>
  U& operator*() const noexcept {
    return *p_;
  }
  T* operator->() const noexcept { return p_; }
  explicit operator bool() const noexcept { return p_ != nullptr; }
  long use_count() const noexcept { return h_ ? h_->count : 0; }

  RcHeader* h_ = nullptr;
  T* p_ = nullptr;

 private:
  void acquire() noexcept {
    if (h_) ++h_->count;
  }
  void release() noexcept {
    // (the members cleared before the destruction runs: a destructor reaching this pointer again sees it empty)
    RcHeader* h = h_;
    if (h && --h->count == 0) {
      h_ = nullptr;
      p_ = nullptr;
      h->destroy(h);
    }
  }
};

// The base of a class's struct: shared_from_this() is the pointer that owns the object (set by make_rc)
template <class T>
class EnableRcFromThis {
 public:
  Rc<T> shared_from_this() const {
    if (!rc_header_) throw std::bad_weak_ptr();
    return Rc<T>(rc_header_, const_cast<T*>(static_cast<const T*>(this)), false);
  }
  struct WeakThis {
    Rc<T> p;
    Rc<T> lock() const { return p; }
  };
  WeakThis weak_from_this() const {
    if (!rc_header_) return {};
    return {shared_from_this()};
  }

 protected:
  EnableRcFromThis() noexcept = default;
  // (a copy of the object is another object: its owner is not copied, as std::enable_shared_from_this)
  EnableRcFromThis(const EnableRcFromThis&) noexcept {}
  EnableRcFromThis& operator=(const EnableRcFromThis&) noexcept { return *this; }
  ~EnableRcFromThis() = default;

 private:
  template <class U, class... A>
  friend Rc<U> make_rc(A&&... a);
  mutable RcHeader* rc_header_ = nullptr;
};

template <class T, class... A>
Rc<T> make_rc(A&&... a) {
  auto* b = new RcBox<T>(std::forward<A>(a)...);
  b->destroy = [](RcHeader* h) noexcept { delete static_cast<RcBox<T>*>(h); };
  if constexpr (requires { b->value.weak_from_this(); }) {
    using Base = std::remove_cv_t<decltype(b->value.shared_from_this())>;
    static_cast<EnableRcFromThis<typename Base::element_type>&>(b->value).rc_header_ = b;
  }
  return Rc<T>(b, &b->value, true);
}

template <class T, class U>
Rc<T> static_pointer_cast(const Rc<U>& o) noexcept {
  return Rc<T>(o.h_, static_cast<T*>(o.p_), false);
}

template <class T, class U>
bool operator==(const Rc<T>& a, const Rc<U>& b) noexcept {
  return a.get() == b.get();
}
template <class T>
bool operator==(const Rc<T>& a, std::nullptr_t) noexcept {
  return a.get() == nullptr;
}
template <class T, class U>
bool operator<(const Rc<T>& a, const Rc<U>& b) noexcept {
  return std::less<const void*>()(a.get(), b.get());
}

}  // namespace js

template <class T>
struct std::hash<js::Rc<T>> {
  std::size_t operator()(const js::Rc<T>& p) const noexcept { return std::hash<const void*>()(p.get()); }
};
