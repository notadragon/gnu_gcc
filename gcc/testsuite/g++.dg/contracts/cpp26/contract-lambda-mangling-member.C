// The Ec scope of a lambda in a function contract specifier of a member
// function, a const member function, a constructor (under the C4 encoding
// GCC gives every local name of a constructor), an inherited constructor's
// base constructor, and a lambda's own operator(), generic or not
// (notadragon_wg21 DECISIONS.md E276 (b), E280).
// { dg-do compile { target c++26 } }
// { dg-additional-options "-fcontracts -fcontract-evaluation-semantic=observe" }

struct S
{
  int g (int x) pre ([] (int q) { return q > 0; } (x)) { return x; }
  int c (int x) const pre ([] (int q) { return q > 0; } (x)) { return x; }
  S (int x) pre ([] (int q) { return q > 0; } (x))
  { [] (int q) { return q; } (x); }
};
// { dg-final { scan-assembler "_ZZN1S1gEiEc_NKUliE_clEi:" } }
// { dg-final { scan-assembler "_ZZNK1S1cEiEc_NKUliE_clEi:" } }
// { dg-final { scan-assembler "_ZZN1SC4EiEc_NKUliE_clEi:" } }
// The same encoding as a lambda in the constructor's body.
// { dg-final { scan-assembler "_ZZN1SC4EiENKUliE_clEi:" } }

// A lambda's own contract specifiers are those of its operator().
inline int m (int y)
{
  auto l = [] (int x) pre ([] (int q) { return q > 0; } (x)) { return x; };
  return l (y);
}
// { dg-final { scan-assembler "_ZZ1miENKUliE_clEi:" } }
// { dg-final { scan-assembler "_ZZZ1miENKUliE_clEiEc_NKUliE_clEi:" } }

// A generic lambda's own contract specifiers: the operator() template's
// specialization encloses the scope.
inline int gl (int y)
{
  auto l = [] (auto x) pre ([] (int q) { return q > 0; } (x)) { return x; };
  return l (y);
}
// { dg-final { scan-assembler "_ZZZ2gliENKUlT_E_clIiEEDaS_Ec_NKUliE_clEi:" } }

// An inherited constructor: the closure belongs to the base constructor.
struct B
{
  B (int x) pre ([] (int q) { return q > 0; } (x)) {}
};
struct D : B { using B::B; };
// { dg-final { scan-assembler "_ZZN1BC4EiEc_NKUliE_clEi:" } }

int
use ()
{
  S s (1);
  D d (1);
  return s.g (1) + s.c (1) + m (1) + gl (1);
}
