// Base's key function is defined in another translation unit, so this module
// only declares Base's vtable.
struct Base {
  virtual int foo();
  virtual int bar() { return 1; }
};

struct Child : Base {
  int foo() override { return 2; }
  virtual int baz() { return -17; }
};

int main() {
  Child c;
  Base *b = &c;
  return b->bar();
}
