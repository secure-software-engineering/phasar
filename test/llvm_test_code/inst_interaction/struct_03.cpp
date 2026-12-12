struct A {
  int i;
};

struct B {
  A a;
};

struct C {
  B b;
};

int main() {
  C c;
  c.b.a.i = 1000;
  return 0;
}
