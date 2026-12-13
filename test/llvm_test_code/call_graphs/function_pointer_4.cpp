struct Small {
  int Value;
};

struct Large {
  int Values[16];
};

// Both functions take a pointer as their only argument. Opaque pointers make
// the parameter types equal; only the dereferenceable requirement tells them
// apart.
__attribute__((noinline)) int readSmall(const Small &S) { return S.Value; }

__attribute__((noinline)) int readLarge(const Large &L) { return L.Values[15]; }

int main() {
  Small S{42};
  int (*Fn)(const Small &) = readSmall;
  return Fn(S) + readLarge(Large{});
}
