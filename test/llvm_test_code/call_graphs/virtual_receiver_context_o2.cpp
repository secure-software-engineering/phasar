extern void observe_pointer(void *);

namespace api {
struct Target {
  virtual ~Target();
  virtual void touch();
};
Target::~Target() { observe_pointer(this); }
void Target::touch() { observe_pointer(this); }

namespace {
struct Local final : Target {
  ~Local() override { observe_pointer(this); }
  void touch() override { observe_pointer(this); }
};
} // namespace

__attribute__((noinline)) Target *make() { return new Local; }
} // namespace api

namespace unrelated {
struct Target {
  virtual ~Target();
  virtual void touch();
};
Target::~Target() { observe_pointer(this); }
void Target::touch() { observe_pointer(this); }

namespace {
struct Local final : Target {
  ~Local() override { observe_pointer(this); }
  void touch() override { observe_pointer(this); }
};
} // namespace

__attribute__((noinline)) Target *make() { return new Local; }
} // namespace unrelated

inline void erase_pointer(void *pointer) { observe_pointer(pointer); }

// The destructor call uses Target*. The following inlined helper describes
// the same SSA value as void*, in a different debug context.
extern "C" __attribute__((noinline)) void destroy_target(api::Target *object) {
  object->~Target();
  erase_pointer(object);
}

int main() {
  auto *Object = api::make();
  auto *Other = unrelated::make();
  destroy_target(Object);
  // Object's lifetime has ended explicitly; do not destroy it again.
  delete Other;
}
