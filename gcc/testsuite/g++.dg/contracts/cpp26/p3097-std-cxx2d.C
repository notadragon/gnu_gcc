// C++29 enables -fcontracts-p3097 with no contracts option at all:
// __cpp_contracts takes P3097's value, 202612L (__cpp_lib_contracts keeps
// P4451R2's), and a contract on a virtual function is accepted.
// { dg-do compile }
// { dg-options "-std=c++2d" }
// { dg-skip-if "requires hosted libstdc++ for stdc++exp" { ! hostedlib } }

#include <contracts>

#if __cpp_contracts != 202612L
#error "P3097's value"
#endif
#if __cpp_lib_contracts != 202611L
#error "__cpp_lib_contracts"
#endif

struct B
{
  virtual int f (int x) pre (x > 0) { return x; }
};
struct D : B
{
  int f (int x) override pre (x > 1) { return x; }
};

int g (B &b) { return b.f (2); }
