// An explicit -fcontracts-p3097 enables P3097 under C++26 too:
// __cpp_contracts is the greatest value of the enabled papers, P3097's
// 202612L, and a contract on a virtual function is accepted.
// { dg-do compile }
// { dg-options "-std=c++26 -fcontracts-p3097" }

#if __cpp_contracts != 202612L
#error "P3097's value"
#endif

struct B
{
  virtual int f (int x) pre (x > 0) { return x; }
};
