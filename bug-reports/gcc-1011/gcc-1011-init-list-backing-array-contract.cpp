// GCC-1011 / PR125459 comment 6: a precondition that is not a constant
// expression, on a constexpr function called to initialize the backing array
// of a std::initializer_list, is rejected as "contract condition is not
// constant" (twice).  The backing array's initializer is not manifestly
// constant-evaluated -- the initializer_list is an automatic variable, not
// constexpr -- so the trial evaluation must simply fail and leave the array
// to run-time initialization, where the precondition is checked.
//
//   g++ -std=c++26 -fcontracts -c gcc-1011-init-list-backing-array-contract.cpp
//
// PR125459 comment 6 has the same shape with a non-constexpr peek and
// -fimplicit-constexpr.

#include <initializer_list>

struct R {
  int n;
  constexpr int peek (int o) const pre (o < n) { return o; }
};

unsigned g (const R &r)
{
  std::initializer_list<int> l{r.peek (0)};
  return l.size ();
}
