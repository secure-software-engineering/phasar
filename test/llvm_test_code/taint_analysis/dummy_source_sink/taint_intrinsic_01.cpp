extern int source();     // dummy source
extern void sink(int p); // dummy sink

int main(int argc, char **argv) {
  int a = source();
  int m = a > argc ? a : argc;
  sink(m);
  return 0;
}
