// P3097 is enabled by C++29 unless -fno-contracts-p3097 is given: then
// __cpp_contracts has P4451R2's value, 202611L, and a contract on a virtual
// function is rejected.
// { dg-do compile }
// { dg-options "-std=c++2d -fno-contracts-p3097" }

#if __cpp_contracts != 202611L
#error "P4451's value"
#endif

struct B
{
  virtual int f (int x) pre (x > 0) { return x; }	// { dg-error "contracts cannot be added to virtual functions" }
};
