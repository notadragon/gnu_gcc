// -fno-contracts-p3097 turns P3097 off under C++29 even with
// -fcontracts-p3850, which implies it, given after it.
// { dg-do compile }
// { dg-options "-std=c++2d -fno-contracts-p3097 -fcontracts-p3850" }

#if __cpp_contracts != 202611L
#error "P4451's value"
#endif

struct B
{
  virtual int f (int x) pre (x > 0) { return x; }	// { dg-error "contracts cannot be added to virtual functions" }
};
