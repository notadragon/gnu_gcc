extern "C" int printf(const char *, ...);
static int made, copied, destroyed;
struct [[clang::trivial_abi]] S {
  int val;
  S(int v) : val(v) { ++made; }
  S(const S &o) : val(o.val) { ++copied; }
  ~S() { ++destroyed; }
};
[[gnu::noinline]] int f(S s) { return s.val; }
int main() {
  int seen = (f(S(5)), destroyed);
  printf("at return %d, made %d, copied %d, destroyed %d\n", seen, made,
         copied, destroyed);
}
