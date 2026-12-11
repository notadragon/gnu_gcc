// P3097 is enabled by the language mode only from C++29: plain -std=c++26
// leaves it off, so __cpp_contracts has P4451R2's value, 202611L, and a
// contract on a virtual function is rejected.
// { dg-do compile }
// { dg-options "-std=c++26" }

#if __cpp_contracts != 202611L
#error "P4451's value"
#endif

struct B
{
  virtual int f (int x) pre (x > 0) { return x; }	// { dg-error "contracts cannot be added to virtual functions" }
};
