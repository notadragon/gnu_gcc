// Before C++29 an explicit -fcontracts-p3097 still enables P3097:
// __cpp_contracts takes P3097's value, 202612L.
// { dg-do compile }
// { dg-options "-std=c++23 -fcontracts-p3097 -Wno-c++26-extensions" }

#if __cpp_contracts != 202612L
#error "P3097's value"
#endif

struct B
{
  virtual int f (int x) pre (x > 0) { return x; }
};
