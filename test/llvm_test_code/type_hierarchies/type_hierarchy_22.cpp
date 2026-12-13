// Two classes with the same name in different anonymous namespaces.

namespace api {
struct Target {
  virtual ~Target() = default;
  virtual void touch() {}
};

namespace {
struct Local final : Target {
  ~Local() override {}
  void touch() override {}
};
} // namespace

Target *make() { return new Local; }
} // namespace api

namespace unrelated {
struct Target {
  virtual ~Target() = default;
  virtual void touch() {}
};

namespace {
struct Local final : Target {
  ~Local() override {}
  void touch() override {}
};
} // namespace

Target *make() { return new Local; }
} // namespace unrelated

int main() {
  auto *A = api::make();
  auto *B = unrelated::make();
  delete A;
  delete B;
}
