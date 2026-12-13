// Virtual calls in optimized code: the slot-zero call loads its target
// directly from the vtable pointer (the zero-offset GEP is folded away), and
// the slot-two call addresses its slot with a byte offset.

struct Shape {
  virtual int area() const;
  virtual int sides() const;
  virtual int id() const;
};

struct Square : Shape {
  int area() const override;
  int sides() const override;
};

struct Circle : Shape {
  int area() const override;
  int id() const override;
};

int Shape::area() const { return 0; }
int Shape::sides() const { return 0; }
int Shape::id() const { return 0; }
int Square::area() const { return 4; }
int Square::sides() const { return 4; }
int Circle::area() const { return 3; }
int Circle::id() const { return 2; }

__attribute__((noinline)) int callArea(const Shape *S) { return S->area(); }

__attribute__((noinline)) int callId(const Shape *S) { return S->id(); }

int main(int Argc, char ** /*Argv*/) {
  Square Sq;
  Circle Ci;
  const Shape *S = Argc > 1 ? static_cast<const Shape *>(&Sq) : &Ci;
  return callArea(S) + callId(S);
}
