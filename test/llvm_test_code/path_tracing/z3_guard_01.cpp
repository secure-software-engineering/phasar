// Branch guards that the Z3 encoder cannot translate to an Int/Bool term.

int floatGuard(float F) {
  if (F < 0) {
    if (F > 10) {
      return 1;
    }
  }
  return 0;
}

int pointerGuard(int *P) {
  if (P == nullptr) {
    if (P != nullptr) {
      return 1;
    }
  }
  return 0;
}

int bitwiseGuard(int X) {
  if ((X & 1) == 0) {
    if ((X & 1) == 1) {
      return 1;
    }
  }
  return 0;
}

// Encodable guards: must still produce a constraint.
int rangeGuard(int X) {
  if (X < 0) {
    if (X > 10) {
      return 1;
    }
  }
  return 0;
}

int main(int Argc, char **Argv) {
  return floatGuard(Argc) + pointerGuard(&Argc) + bitwiseGuard(Argc) +
         rangeGuard(Argc);
}
