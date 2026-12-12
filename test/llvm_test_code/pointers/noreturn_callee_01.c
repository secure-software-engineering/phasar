__attribute__((noreturn, noinline)) int *never_returns(void) {
  for (;;) {
  }
}

int main(int argc, char **argv) {
  int *A = 0;
  int *B = 0;
  if (argc > 1) {
    A = never_returns();
  } else {
    B = never_returns();
  }
  return A == B;
}
