// P3097 is enabled by the language mode C++29, and not by -fcontracts:
// C++23 with -fcontracts has P2900's value of __cpp_contracts, and a
// contract on a virtual function is rejected.
// { dg-do compile }
// { dg-options "-std=c++23 -fcontracts -Wno-c++26-extensions" }

#if __cpp_contracts != 202502L
#error "P2900's value"
#endif

struct B
{
  virtual int f (int x) pre (x > 0) { return x; }	// { dg-error "contracts cannot be added to virtual functions" }
};
