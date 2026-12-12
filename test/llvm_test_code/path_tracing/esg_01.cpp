// Straight-line code in a single basic block. Used as a source of instructions
// to drive the ExplodedSuperGraph directly.

int main() {
  int A = 1;
  int B = 2;
  int C = 3;
  int D = 4;
  return A + B + C + D;
}
