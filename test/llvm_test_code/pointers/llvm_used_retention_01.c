__attribute__((used, noinline)) void retained_one(void *value) {
  (void)value;
}

__attribute__((used, noinline)) void retained_two(void *value) {
  (void)value;
}

void (*retained_one_slot)(void *) = retained_one;
void (*retained_two_slot)(void *) = retained_two;

int main(void) {
  retained_one_slot(0);
  retained_two_slot(0);
  return 0;
}
