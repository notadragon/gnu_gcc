// C++29 enables -fcontracts-p3097 with no contracts option at all, in the
// GNU dialect too: __cpp_contracts takes P3097's value, 202612L, and a
// contract on a virtual function is accepted.
// { dg-do compile }
// { dg-options "-std=gnu++2d" }

#if __cpp_contracts != 202612L
#error "P3097's value"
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
