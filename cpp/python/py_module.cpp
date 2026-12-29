// The Python extension module pyrstats._core: Python objects <-> rspy::Node (py_node.hpp), and the Result type that holds a
// C++ object. The stable ABI (abi3, Python 3.11 and later): one build serves every later version.
#define Py_LIMITED_API 0x030B0000
#define PY_SSIZE_T_CLEAN
#include <Python.h>

#include <cmath>
#include <cstdint>
#include <cstring>
#include <limits>

#include "py_node.hpp"

using namespace rspy;

namespace {

// Python functions of the package (pyrstats/_convert.py), set by set_hooks:
PyObject* g_adapt = nullptr;     // an object of another library (pandas, numpy strings) -> plain Python
PyObject* g_to_numpy = nullptr;  // (bytearray of doubles, shape) -> numpy array
PyObject* g_repr = nullptr;
PyObject* g_to_dict = nullptr;
PyObject* g_callable = nullptr;  // a Python function -> one that drops the arguments it does not take, as in JS
PyObject* g_warn = nullptr;      // gives the warnings of a call to `warnings`
PyObject* g_frame = nullptr;     // the dict that keeps the marks of a record: a subclass, its attribute _marks a capsule
PyObject* g_result_type = nullptr;
PyObject* g_function_type = nullptr;

struct ResultObject {
  PyObject_HEAD
  std::shared_ptr<HandleBase>* h;
};

struct FunctionObject {
  PyObject_HEAD
  std::shared_ptr<CallableBase>* f;
};

// A Python error is already set
struct PyFailure {};
struct Ref {
  PyObject* p;
  explicit Ref(PyObject* x) : p(x) {
    if (!p) throw PyFailure{};
  }
  Ref(const Ref&) = delete;
  Ref& operator=(const Ref&) = delete;
  ~Ref() { Py_XDECREF(p); }
  PyObject* release() {
    PyObject* r = p;
    p = nullptr;
    return r;
  }
};
[[noreturn]] void fail(PyObject* type, const std::string& m) {
  PyErr_SetString(type, m.c_str());
  throw PyFailure{};
}

std::string utf8(PyObject* s) {
  Py_ssize_t n = 0;
  const char* p = PyUnicode_AsUTF8AndSize(s, &n);
  if (!p) throw PyFailure{};
  return std::string(p, static_cast<std::size_t>(n));
}

// ---------------------------------------------------------------------------------------------------------------
// Python -> Node

struct Buffer {
  Py_buffer b{};
  bool ok;
  explicit Buffer(PyObject* o) : ok(PyObject_GetBuffer(o, &b, PyBUF_FORMAT | PyBUF_STRIDES) == 0) {
    if (!ok) PyErr_Clear();
  }
  ~Buffer() {
    if (ok) PyBuffer_Release(&b);
  }
};
template <class T>
double read_as(const char* p) {
  T x;
  std::memcpy(&x, p, sizeof x);
  return static_cast<double>(x);
}
// The reader of a buffer's items; null for a format that is not a number of this machine's byte order
using Reader = double (*)(const char*);
Reader reader(const char* f, Py_ssize_t size) {
  if (!f) return size == 1 ? read_as<std::uint8_t> : nullptr;
  if (*f == '@' || *f == '=' || *f == '<') ++f;
  if (!*f || f[1]) return nullptr;
  switch (*f) {
    case 'd': return read_as<double>;
    case 'f': return read_as<float>;
    case 'b': case 'h': case 'i': case 'l': case 'q': case 'n':
      return size == 1 ? read_as<std::int8_t> : size == 2 ? read_as<std::int16_t> : size == 4 ? read_as<std::int32_t> : read_as<std::int64_t>;
    case 'B': case 'H': case 'I': case 'L': case 'Q': case 'N':
      return size == 1 ? read_as<std::uint8_t> : size == 2 ? read_as<std::uint16_t> : size == 4 ? read_as<std::uint32_t> : read_as<std::uint64_t>;
    default: return nullptr;
  }
}

Node nums(std::vector<double> v, bool typed) {
  auto p = std::make_shared<Nums>();
  p->v = std::move(v);
  p->typed = typed;
  return Node(p);
}

// (false: not a buffer of numbers or booleans)
bool from_buffer(PyObject* o, Node& out) {
  Buffer buf(o);
  if (!buf.ok) return false;
  const Py_buffer& b = buf.b;
  const char* f = b.format;
  if (f && (*f == '@' || *f == '=' || *f == '<')) ++f;
  const bool boolean = f && f[0] == '?' && !f[1];
  const Reader read = boolean ? read_as<std::uint8_t> : reader(b.format, b.itemsize);
  if (!read) return false;
  const char* p = static_cast<const char*>(b.buf);
  auto row = [&](const char* q, Py_ssize_t n, Py_ssize_t stride) {
    if (boolean) {
      auto a = std::make_shared<Arr>();
      for (Py_ssize_t i = 0; i < n; ++i) a->push_back(Node(read(q + i * stride) != 0));
      return Node(a);
    }
    std::vector<double> v(static_cast<std::size_t>(n));
    for (Py_ssize_t i = 0; i < n; ++i) v[static_cast<std::size_t>(i)] = read(q + i * stride);
    return nums(std::move(v), true);
  };
  if (b.ndim == 0) out = boolean ? Node(read(p) != 0) : Node(read(p));
  else if (b.ndim == 1) out = row(p, b.shape[0], b.strides[0]);
  else if (b.ndim == 2) {
    auto a = std::make_shared<Arr>();
    for (Py_ssize_t i = 0; i < b.shape[0]; ++i) a->push_back(row(p + i * b.strides[0], b.shape[1], b.strides[1]));
    out = Node(a);
  } else fail(PyExc_TypeError, "arrays of more than 2 dimensions are not accepted");
  return true;
}

PyObject* to_python(const Node& n);
Node from_python(PyObject* o, int depth = 0);

// The exception that a Python function raised while C++ was calling it: the converted code sees a JS error of its name
// and message, and when that error comes out of the call the exception itself is raised again (finish)
struct Raised {
  PyObject* e = nullptr;
  std::string message;
};
Raised g_raised;

struct PyCallable final : CallableBase {
  PyObject* original;
  PyObject* f;
  explicit PyCallable(PyObject* o) : original(o), f(PyObject_CallFunctionObjArgs(g_callable, o, nullptr)) {
    if (!f) throw PyFailure{};
    Py_INCREF(original);
  }
  ~PyCallable() override {
    if (!Py_IsInitialized()) return;
    Py_DECREF(f);
    Py_DECREF(original);
  }
  Node call(const std::vector<Node>& args) override {
    // (KeyboardInterrupt and the like end the call, whatever the converted code does with the error)
    if (g_raised.e && !PyObject_IsInstance(g_raised.e, PyExc_Exception)) throw_js("Error", g_raised.message);
    try {
      Ref t(PyTuple_New(static_cast<Py_ssize_t>(args.size())));
      for (std::size_t i = 0; i < args.size(); ++i)
        if (PyTuple_SetItem(t.p, static_cast<Py_ssize_t>(i), Ref(to_python(args[i])).release()) < 0) throw PyFailure{};
      Ref r(PyObject_CallObject(f, t.p));
      return from_python(r.p);
    } catch (const PyFailure&) {
      PyObject *type = nullptr, *value = nullptr, *trace = nullptr;
      PyErr_Fetch(&type, &value, &trace);
      PyErr_NormalizeException(&type, &value, &trace);
      if (value && trace) PyException_SetTraceback(value, trace);
      std::string name = "Error", message;
      if (value) {
        if (PyObject* s = PyObject_Str(value)) {
          if (const char* p = PyUnicode_AsUTF8AndSize(s, nullptr)) message = p;
          Py_DECREF(s);
        }
        if (PyErr_GivenExceptionMatches(value, PyExc_TypeError)) name = "TypeError";
        PyErr_Clear();
      }
      Py_XDECREF(type);
      Py_XDECREF(trace);
      Py_XDECREF(g_raised.e);
      g_raised.e = value;
      g_raised.message = message;
      throw_js(name, message);
    }
  }
};

Node from_python(PyObject* o, int depth) {
  if (depth > 64) fail(PyExc_ValueError, "the argument is nested too deeply");
  if (o == Py_None) return Node(Null{});
  if (PyBool_Check(o)) return Node(o == Py_True);
  if (PyFloat_Check(o)) return Node(PyFloat_AsDouble(o));
  if (PyLong_Check(o)) {
    const double d = PyLong_AsDouble(o);
    if (d == -1.0 && PyErr_Occurred()) throw PyFailure{};
    return Node(d);
  }
  if (PyUnicode_Check(o)) return Node(utf8(o));
  if (g_result_type && PyObject_TypeCheck(o, reinterpret_cast<PyTypeObject*>(g_result_type)))
    return Node(*reinterpret_cast<ResultObject*>(o)->h);
  if (g_function_type && PyObject_TypeCheck(o, reinterpret_cast<PyTypeObject*>(g_function_type)))
    return Node(*reinterpret_cast<FunctionObject*>(o)->f);
  if (PyList_Check(o) || PyTuple_Check(o)) {
    const bool list = PyList_Check(o);
    const Py_ssize_t n = list ? PyList_Size(o) : PyTuple_Size(o);
    auto item = [&](Py_ssize_t i) { return list ? PyList_GetItem(o, i) : PyTuple_GetItem(o, i); };
    // (all floats: the common case, one flat array)
    bool flat = n > 0;
    for (Py_ssize_t i = 0; i < n && flat; ++i) {
      PyObject* e = item(i);
      flat = PyFloat_Check(e) || (PyLong_Check(e) && !PyBool_Check(e));
    }
    if (flat) {
      std::vector<double> v;
      v.reserve(static_cast<std::size_t>(n));
      for (Py_ssize_t i = 0; i < n; ++i) v.push_back(*from_python(item(i)).as<double>());
      return nums(std::move(v), false);
    }
    auto a = std::make_shared<Arr>();
    a->reserve(static_cast<std::size_t>(n));
    for (Py_ssize_t i = 0; i < n; ++i) {
      // (held: converting an element can run Python code, which may change the list)
      PyObject* e = item(i);
      if (!e) throw PyFailure{};
      Py_INCREF(e);
      Ref keep(e);
      a->push_back(from_python(e, depth + 1));
    }
    return Node(a);
  }
  if (PyDict_Check(o)) {
    auto d = std::make_shared<Dict>();
    if (g_frame && PyObject_TypeCheck(o, reinterpret_cast<PyTypeObject*>(g_frame))) {
      Ref marks(PyObject_GetAttrString(o, "_marks"));
      if (PyCapsule_IsValid(marks.p, "pyrstats.marks")) d->marks = *static_cast<std::shared_ptr<void>*>(PyCapsule_GetPointer(marks.p, "pyrstats.marks"));
    }
    Ref items(PyDict_Items(o));
    const Py_ssize_t n = PyList_Size(items.p);
    for (Py_ssize_t i = 0; i < n; ++i) {
      PyObject* kv = PyList_GetItem(items.p, i);
      PyObject* k = PyTuple_GetItem(kv, 0);
      if (!PyUnicode_Check(k)) fail(PyExc_TypeError, "the keys of a dict must be strings");
      d->emplace_back(utf8(k), from_python(PyTuple_GetItem(kv, 1), depth + 1));
    }
    return Node(d);
  }
  if (PyBytes_Check(o)) {
    char* p = nullptr;
    Py_ssize_t n = 0;
    if (PyBytes_AsStringAndSize(o, &p, &n) < 0) throw PyFailure{};
    auto b = std::make_shared<Bytes>();
    b->v.assign(p, static_cast<std::size_t>(n));
    return Node(b);
  }
  Node out;
  if (from_buffer(o, out)) return out;
  if (g_callable && PyCallable_Check(o)) return Node(std::shared_ptr<CallableBase>(std::make_shared<PyCallable>(o)));
  if (!g_adapt) fail(PyExc_RuntimeError, "pyrstats._core is used without its package");
  Ref plain(PyObject_CallFunctionObjArgs(g_adapt, o, nullptr));
  return from_python(plain.p, depth + 1);
}

// ---------------------------------------------------------------------------------------------------------------
// Node -> Python

PyObject* numpy(const std::vector<const Nums*>& rows, bool matrix) {
  const std::size_t cols = rows.empty() ? 0 : rows[0]->v.size();
  const std::size_t bytes = cols * sizeof(double);
  Ref buf(PyByteArray_FromStringAndSize(nullptr, static_cast<Py_ssize_t>(bytes * rows.size())));
  char* p = PyByteArray_AsString(buf.p);
  for (const Nums* r : rows) {
    if (bytes) std::memcpy(p, r->v.data(), bytes);
    p += bytes;
  }
  Ref shape(matrix ? Py_BuildValue("(nn)", static_cast<Py_ssize_t>(rows.size()), static_cast<Py_ssize_t>(cols))
                   : Py_BuildValue("(n)", static_cast<Py_ssize_t>(cols)));
  return Ref(PyObject_CallFunctionObjArgs(g_to_numpy, buf.p, shape.p, nullptr)).release();
}

PyObject* str(const std::string& s) { return PyUnicode_DecodeUTF8(s.data(), static_cast<Py_ssize_t>(s.size()), "surrogatepass"); }

PyObject* to_python(const Node& n) {
  if (n.none()) return Py_NewRef(Py_None);
  if (auto p = n.as<double>()) return PyFloat_FromDouble(*p);
  if (auto p = n.as<bool>()) return PyBool_FromLong(*p);
  if (auto p = n.as<std::string>()) return Ref(str(*p)).release();
  if (const Nums* a = n.nums()) return numpy({a}, false);
  if (const Bytes* b = n.bytes()) return PyBytes_FromStringAndSize(b->v.data(), static_cast<Py_ssize_t>(b->v.size()));
  if (const Arr* a = n.arr()) {
    // rows of numbers of one length: a matrix
    std::vector<const Nums*> rows;
    for (const auto& e : *a) {
      const Nums* r = e.nums();
      if (!r || (!rows.empty() && r->v.size() != rows[0]->v.size())) {
        rows.clear();
        break;
      }
      rows.push_back(r);
    }
    if (!rows.empty()) return numpy(rows, true);
    Ref list(PyList_New(0));
    for (const auto& e : *a) {
      Ref x(to_python(e));
      if (PyList_Append(list.p, x.p) < 0) throw PyFailure{};
    }
    return list.release();
  }
  if (const Dict* d = n.dict()) {
    Ref out(d->marks ? PyObject_CallObject(g_frame, nullptr) : PyDict_New());
    if (d->marks) {
      Ref marks(PyCapsule_New(new std::shared_ptr<void>(d->marks), "pyrstats.marks", [](PyObject* c) { delete static_cast<std::shared_ptr<void>*>(PyCapsule_GetPointer(c, "pyrstats.marks")); }));
      if (PyObject_SetAttrString(out.p, "_marks", marks.p) < 0) throw PyFailure{};
    }
    for (const auto& [k, v] : *d) {
      Ref key(str(k));
      Ref x(to_python(v));
      if (PyDict_SetItem(out.p, key.p, x.p) < 0) throw PyFailure{};
    }
    return out.release();
  }
  if (auto h = n.as<std::shared_ptr<HandleBase>>()) {
    auto alloc = reinterpret_cast<allocfunc>(PyType_GetSlot(reinterpret_cast<PyTypeObject*>(g_result_type), Py_tp_alloc));
    Ref r(alloc(reinterpret_cast<PyTypeObject*>(g_result_type), 0));
    reinterpret_cast<ResultObject*>(r.p)->h = new std::shared_ptr<HandleBase>(*h);
    return r.release();
  }
  if (auto c = n.callable()) {
    if (auto own = dynamic_cast<const PyCallable*>(c.get())) return Py_NewRef(own->original);
    auto alloc = reinterpret_cast<allocfunc>(PyType_GetSlot(reinterpret_cast<PyTypeObject*>(g_function_type), Py_tp_alloc));
    Ref r(alloc(reinterpret_cast<PyTypeObject*>(g_function_type), 0));
    reinterpret_cast<FunctionObject*>(r.p)->f = new std::shared_ptr<CallableBase>(std::move(c));
    return r.release();
  }
  auto o = n.as<Opaque>();
  return Ref(str("<" + (o ? o->what : std::string("object")) + ">")).release();
}

// ---------------------------------------------------------------------------------------------------------------
// pyrstats.Result

HandleBase& held(PyObject* self) { return **reinterpret_cast<ResultObject*>(self)->h; }

template <class F>
PyObject* guarded(F f) {
  try {
    return f();
  } catch (const PyFailure&) {
    return nullptr;
  } catch (const std::bad_alloc&) {
    return PyErr_NoMemory();
  } catch (const std::exception& e) {
    PyErr_SetString(PyExc_RuntimeError, e.what());
    return nullptr;
  }
}

void result_dealloc(PyObject* self) {
  PyTypeObject* t = Py_TYPE(self);
  delete reinterpret_cast<ResultObject*>(self)->h;
  reinterpret_cast<freefunc>(PyType_GetSlot(t, Py_tp_free))(self);
  Py_DECREF(t);
}
// (a method first, then a field by its Python name, then by its JS name)
PyObject* result_getattro(PyObject* self, PyObject* name) {
  if (PyObject* r = PyObject_GenericGetAttr(self, name)) return r;
  if (!PyErr_ExceptionMatches(PyExc_AttributeError)) return nullptr;
  return guarded([&]() -> PyObject* {
    PyErr_Clear();
    const std::string want = utf8(name);
    Node out;
    for (const auto& k : held(self).keys())
      if ((snake(k) == want || snake(k) + "_" == want) && held(self).get(k, out)) return to_python(out);
    if (held(self).get(want, out)) return to_python(out);
    for (const auto& k : held(self).empty_fields())
      if (snake(k) == want || snake(k) + "_" == want || k == want) return Py_NewRef(Py_None);
    fail(PyExc_AttributeError, "this " + held(self).type_name() + " has no field '" + want + "'");
  });
}
PyObject* result_fields(PyObject* self, PyObject*) {
  return guarded([&] {
    Ref list(PyList_New(0));
    for (const auto& k : held(self).keys()) {
      Ref s(str(k));
      if (PyList_Append(list.p, s.p) < 0) throw PyFailure{};
    }
    return list.release();
  });
}
PyObject* result_get(PyObject* self, PyObject* name) {
  return guarded([&]() -> PyObject* {
    if (!PyUnicode_Check(name)) fail(PyExc_TypeError, "a field name must be a string");
    Node out;
    const std::string k = utf8(name);
    if (!held(self).get(k, out)) fail(PyExc_KeyError, k);
    return to_python(out);
  });
}
PyObject* result_type_name(PyObject* self, PyObject*) {
  return guarded([&] { return str(held(self).type_name()); });
}
PyObject* result_dir(PyObject* self, PyObject*) {
  return guarded([&] {
    Ref list(PyList_New(0));
    auto add = [&](const std::string& s) {
      Ref x(str(s));
      if (PyList_Append(list.p, x.p) < 0) throw PyFailure{};
    };
    add("to_dict");
    for (const auto& k : held(self).keys()) add(snake(k));
    return list.release();
  });
}
PyObject* result_to_dict(PyObject* self, PyObject*) { return PyObject_CallFunctionObjArgs(g_to_dict, self, nullptr); }
PyObject* result_repr(PyObject* self) { return PyObject_CallFunctionObjArgs(g_repr, self, nullptr); }
PyObject* result_reduce(PyObject*, PyObject*) {
  PyErr_SetString(PyExc_TypeError, "a Result cannot be copied or pickled; use to_dict()");
  return nullptr;
}

PyMethodDef result_methods[] = {
    {"to_dict", result_to_dict, METH_NOARGS, "The fields as a dict, nested results included."},
    {"_fields", result_fields, METH_NOARGS, "The JS names of the fields."},
    {"_get", result_get, METH_O, "A field by its JS name."},
    {"_type_name", result_type_name, METH_NOARGS, "The name of the C++ struct."},
    {"__dir__", result_dir, METH_NOARGS, nullptr},
    {"__reduce__", result_reduce, METH_NOARGS, nullptr},
    {nullptr, nullptr, 0, nullptr}};
PyType_Slot result_slots[] = {{Py_tp_dealloc, reinterpret_cast<void*>(result_dealloc)},
                              {Py_tp_getattro, reinterpret_cast<void*>(result_getattro)},
                              {Py_tp_repr, reinterpret_cast<void*>(result_repr)},
                              {Py_tp_methods, result_methods},
                              {Py_tp_doc, const_cast<char*>("What a function of pyrstats returned: its fields are attributes.")},
                              {0, nullptr}};
PyType_Spec result_spec = {"pyrstats.Result", sizeof(ResultObject), 0, Py_TPFLAGS_DEFAULT | Py_TPFLAGS_DISALLOW_INSTANTIATION, result_slots};

// ---------------------------------------------------------------------------------------------------------------
// Module functions

PyObject* error_type(const std::string& name) {
  if (name == "TypeError") return PyExc_TypeError;
  if (name == "TS2CPP_UNSUPPORTED") return PyExc_NotImplementedError;
  if (name == "bad_alloc") return PyExc_MemoryError;
  if (name == "internal") return PyExc_RuntimeError;
  return PyExc_ValueError;  // (RangeError, SyntaxError, and a plain Error: nearly always the data, "not enough observations")
}

// Runs f (an Outcome) and gives (value, [(source, message), ...]), or raises its error: the exception of a Python function
// that C++ called when that is what came out, else one made from the JS error, whose name is in js_name
template <class F>
PyObject* finish(F f) {
  Raised outer = std::exchange(g_raised, Raised{});
  Outcome o = f();
  Raised raised = std::exchange(g_raised, std::move(outer));
  if (raised.e) {
    Ref e(raised.e);
    if (!PyObject_IsInstance(e.p, PyExc_Exception) || (!o.error.empty() && o.message.find(raised.message) != std::string::npos)) {
      PyErr_SetObject(reinterpret_cast<PyObject*>(Py_TYPE(e.p)), e.p);
      throw PyFailure{};
    }
  }
  if (!o.error.empty()) {
    PyObject* type = error_type(o.error);
    Ref message(str(o.message));
    Ref e(PyObject_CallFunctionObjArgs(type, message.p, nullptr));
    Ref name(str(o.error));
    if (PyObject_SetAttrString(e.p, "js_name", name.p) < 0) throw PyFailure{};
    PyErr_SetObject(type, e.p);
    throw PyFailure{};
  }
  Ref warnings(PyList_New(0));
  for (const auto& [source, message] : o.warnings) {
    Ref s(str(source)), m(str(message));
    Ref pair(PyTuple_Pack(2, s.p, m.p));
    if (PyList_Append(warnings.p, pair.p) < 0) throw PyFailure{};
  }
  Ref value(to_python(o.ret));
  return PyTuple_Pack(2, value.p, warnings.p);
}

// pyrstats.Function: a function that C++ returned
void function_dealloc(PyObject* self) {
  PyTypeObject* t = Py_TYPE(self);
  delete reinterpret_cast<FunctionObject*>(self)->f;
  reinterpret_cast<freefunc>(PyType_GetSlot(t, Py_tp_free))(self);
  Py_DECREF(t);
}
// (keyword arguments are the last argument, an object of options: splinefun's deriv)
PyObject* function_call(PyObject* self, PyObject* args, PyObject* kwargs) {
  return guarded([&]() -> PyObject* {
    std::vector<Node> in;
    for (Py_ssize_t i = 0; i < PyTuple_Size(args); ++i) {
      PyObject* a = PyTuple_GetItem(args, i);
      in.push_back(a == Py_None ? Node() : from_python(a));
    }
    if (kwargs && PyDict_Size(kwargs) > 0) in.push_back(from_python(kwargs));
    std::shared_ptr<CallableBase> f = *reinterpret_cast<FunctionObject*>(self)->f;
    Ref r(finish([&] { return call_callable(*f, in); }));
    PyObject* warnings = PyTuple_GetItem(r.p, 1);
    if (PyList_Size(warnings) > 0) Ref(PyObject_CallFunctionObjArgs(g_warn, warnings, nullptr));
    return Py_NewRef(PyTuple_GetItem(r.p, 0));
  });
}
PyType_Slot function_slots[] = {{Py_tp_dealloc, reinterpret_cast<void*>(function_dealloc)},
                                {Py_tp_call, reinterpret_cast<void*>(function_call)},
                                {Py_tp_doc, const_cast<char*>("A function that a function of pyrstats returned.")},
                                {0, nullptr}};
PyType_Spec function_spec = {"pyrstats.Function", sizeof(FunctionObject), 0, Py_TPFLAGS_DEFAULT | Py_TPFLAGS_DISALLOW_INSTANTIATION, function_slots};

// call(id, args) -> (value, [(source, message), ...]); an error of the call is raised, with the JS error's name in js_name
PyObject* core_call(PyObject*, PyObject* args) {
  return guarded([&]() -> PyObject* {
    const char* id = nullptr;
    PyObject* list = nullptr;
    if (!PyArg_ParseTuple(args, "sO!", &id, &PyTuple_Type, &list)) throw PyFailure{};
    const int index = find_function(id);
    if (index < 0) fail(PyExc_NotImplementedError, std::string("not in this build: ") + id);
    std::vector<Node> in;
    for (Py_ssize_t i = 0; i < PyTuple_Size(list); ++i) {
      PyObject* a = PyTuple_GetItem(list, i);
      in.push_back(a == Py_None ? Node() : from_python(a));  // (an argument None is left out)
    }
    return finish([&] { return call_function(index, in); });
  });
}
PyObject* core_function_ids(PyObject*, PyObject*) {
  return guarded([&] {
    Ref list(PyList_New(0));
    for (const auto& s : function_ids()) {
      Ref x(str(s));
      if (PyList_Append(list.p, x.p) < 0) throw PyFailure{};
    }
    return list.release();
  });
}
PyObject* core_snake(PyObject*, PyObject* s) {
  return guarded([&]() -> PyObject* {
    if (!PyUnicode_Check(s)) fail(PyExc_TypeError, "a string is expected");
    return str(snake(utf8(s)));
  });
}
PyObject* core_set_hooks(PyObject*, PyObject* args) {
  PyObject *a, *n, *r, *d, *c, *w, *m;
  if (!PyArg_ParseTuple(args, "OOOOOOO!", &a, &n, &r, &d, &c, &w, &PyType_Type, &m)) return nullptr;
  g_adapt = Py_NewRef(a);
  g_to_numpy = Py_NewRef(n);
  g_repr = Py_NewRef(r);
  g_to_dict = Py_NewRef(d);
  g_callable = Py_NewRef(c);
  g_warn = Py_NewRef(w);
  g_frame = Py_NewRef(m);
  return Py_NewRef(Py_None);
}
PyObject* core_seed(PyObject*, PyObject* v) {
  const long long s = PyLong_AsLongLong(v);
  if (s == -1 && PyErr_Occurred()) return nullptr;
  seed_math_random(s);
  return Py_NewRef(Py_None);
}

PyObject* core_random_used(PyObject*, PyObject*) { return PyBool_FromLong(math_random_used()); }

PyMethodDef core_methods[] = {{"call", core_call, METH_VARARGS, nullptr},
                              {"function_ids", core_function_ids, METH_NOARGS, nullptr},
                              {"snake", core_snake, METH_O, nullptr},
                              {"set_hooks", core_set_hooks, METH_VARARGS, nullptr},
                              {"seed_math_random", core_seed, METH_O, nullptr},
                              {"math_random_used", core_random_used, METH_NOARGS, nullptr},
                              {nullptr, nullptr, 0, nullptr}};
PyModuleDef core_module = {PyModuleDef_HEAD_INIT, "pyrstats._core", nullptr, -1, core_methods, nullptr, nullptr, nullptr, nullptr};

}  // namespace

PyMODINIT_FUNC PyInit__core() {
  return guarded([&]() -> PyObject* {
    const auto errors = init_errors();
    if (!errors.empty()) fail(PyExc_ImportError, "pyrstats._core: " + errors[0]);
    setup();
    Ref m(PyModule_Create(&core_module));
    if (!g_result_type) g_result_type = Ref(PyType_FromSpec(&result_spec)).release();
    if (!g_function_type) g_function_type = Ref(PyType_FromSpec(&function_spec)).release();
    if (PyModule_AddObjectRef(m.p, "Result", g_result_type) < 0) throw PyFailure{};
    if (PyModule_AddObjectRef(m.p, "Function", g_function_type) < 0) throw PyFailure{};
    return m.release();
  });
}
