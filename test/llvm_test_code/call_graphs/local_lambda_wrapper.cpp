// A class template instantiated with a local lambda: DWARF spells the class
// "CallbackWrapper<(lambda at ...)>", its vtable symbol demangles to
// "CallbackWrapper<make_local_callback::$_0>".

extern void observe_pointer(void *);

struct CallbackInterface {
  virtual ~CallbackInterface() = default;
  virtual void invoke() = 0;
};

template <typename Callback> struct CallbackWrapper final : CallbackInterface {
  Callback callback;
  explicit CallbackWrapper(Callback value) : callback(value) {}
  ~CallbackWrapper() override { observe_pointer(this); }
  void invoke() override { callback(); }
};

extern "C" CallbackInterface *make_local_callback(int *value) {
  auto callback = [value] { ++*value; };
  return new CallbackWrapper<decltype(callback)>(callback);
}

int main() {
  int value = 0;
  auto *callback = make_local_callback(&value);
  callback->invoke();
  delete callback;
  return value;
}
