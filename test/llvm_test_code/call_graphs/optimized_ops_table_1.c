// C-style operation tables in optimized code. The calls have the same shape
// as optimized C++ virtual calls (load the table from the object, then load
// the target from the table), but there is no vtable.

struct Obj;

struct Ops {
  int (*Open)(struct Obj *);
  int (*Close)(struct Obj *);
};

struct Obj {
  const struct Ops *Table;
};

static int fileOpen(struct Obj *O) { return O != 0; }
static int fileClose(struct Obj *O) { return O == 0; }
static int sockOpen(struct Obj *O) { return 2 * (O != 0); }
static int sockClose(struct Obj *O) { return 2 * (O == 0); }

static const struct Ops FileOps = {fileOpen, fileClose};
static const struct Ops SockOps = {sockOpen, sockClose};

__attribute__((noinline)) int callOpen(struct Obj *O) {
  return O->Table->Open(O);
}

__attribute__((noinline)) int callClose(struct Obj *O) {
  return O->Table->Close(O);
}

int main(int Argc, char **Argv) {
  (void)Argv;
  struct Obj File = {&FileOps};
  struct Obj Sock = {&SockOps};
  struct Obj *O = Argc > 1 ? &File : &Sock;
  return callOpen(O) + callClose(O);
}
