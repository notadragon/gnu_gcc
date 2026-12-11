// GCC-1011, without a temporary: the narrowing check of a braced initializer
// evaluates its source as manifestly constant-evaluated, and reports a
// precondition that is not constant (an error under the default enforce),
// though x is an automatic, non-const variable whose initialization is not
// manifestly constant-evaluated.  `long x = r.peek (0);' is accepted.
//
//   g++ -std=c++26 -fcontracts -c gcc-1011-narrowing-check.cpp

struct R {
  int n;
  constexpr int peek (int o) const pre (o < n) { return o; }
};

long g (const R &r)
{
  long x{r.peek (0)};
  return x;
}
