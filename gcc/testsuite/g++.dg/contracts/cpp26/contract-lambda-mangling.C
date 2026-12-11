// The closure type of a lambda in a function contract specifier is numbered
// among the lambdas of that specifier only, and mangled in the specifier's
// scope: Z <function encoding> Ec [<n>] _ <entity name>, where the number is
// omitted for the first specifier and is N-2 for the Nth, counting every
// specifier (notadragon_wg21 DECISIONS.md E276 (b), E280-E283).  Lambdas in
// the function-body, contract_assert included, keep their own sequence.
// { dg-do compile { target c++26 } }
// { dg-additional-options "-fcontracts -fcontract-evaluation-semantic=observe" }

#include <typeinfo>

// A lambda in a precondition.
inline int f (int x) pre ([] (int q) { return q > 0; } (x)) { return x; }
// { dg-final { scan-assembler "_ZZ1fiEc_NKUliE_clEi:" } }

// In a postcondition, the second specifier; the body's is independent.
inline int f2 (int x)
  pre (x != 3)
  post (r: [] (int q) { return q > 0; } (r))
{ return [] (int q) { return q; } (x); }
// { dg-final { scan-assembler "_ZZ2f2iEc0_NKUliE_clEi:" } }
// { dg-final { scan-assembler "_ZZ2f2iENKUliE_clEi:" } }

// contract_assert is in the body's sequence.
inline int g (int x)
{
  contract_assert ([] (int q) { return q > 0; } (x));
  return [] (int q) { return q; } (x);
}
// { dg-final { scan-assembler "_ZZ1giENKUliE_clEi:" } }
// { dg-final { scan-assembler "_ZZ1giENKUliE0_clEi:" } }

// Two signatures in one specifier, numbered per signature.
inline int h (int x)
  pre ([] { return true; } () && [] (int q) { return q > 0; } (x)
       && [] { return false; } () == false)
{ return x; }
// { dg-final { scan-assembler "_ZZ1hiEc_NKUlvE_clEv:" } }
// { dg-final { scan-assembler "_ZZ1hiEc_NKUliE_clEi:" } }
// { dg-final { scan-assembler "_ZZ1hiEc_NKUlvE0_clEv:" } }

// Lambdas in two specifiers with one without a lambda between them.
inline int k (int x)
  pre ([] (int q) { return q > 0; } (x))
  pre (x < 100)
  post (r: [] (int q) { return q > 0; } (r))
{ return x; }
// { dg-final { scan-assembler "_ZZ1kiEc_NKUliE_clEi:" } }
// { dg-final { scan-assembler "_ZZ1kiEc1_NKUliE_clEi:" } }

// Nested lambdas: one in a capture initializer shares the specifier and is
// numbered first; one in a lambda's body is local to that operator().
inline int n (int x)
  pre ([g = [] (int q) { return q; }] (int v) { return g (v) > 0; } (x))
  pre ([] (int v) { return [] (int w) { return w > 0; } (v); } (x))
{ return x; }
// { dg-final { scan-assembler "_ZZ1niEc_NKUliE_clEi:" } }
// { dg-final { scan-assembler "_ZZ1niEc_NKUliE0_clEi:" } }
// { dg-final { scan-assembler "_ZZ1niEc0_NKUliE_clEi:" } }
// { dg-final { scan-assembler "_ZZZ1niEc0_NKUliE_clEiENKUliE_clEi:" } }

// A static local in a contract lambda, and a contract closure as a template
// argument.
int zero ();
inline int fs (int x) pre ([] { static int n = zero (); return ++n > 0; } ())
{ return x; }
// { dg-final { scan-assembler "_ZZZ2fsiEc_NKUlvE_clEvE1n:" } }
// { dg-final { scan-assembler "_ZGVZZ2fsiEc_NKUlvE_clEvE1n:" } }
template<class F> bool call (F f, int x) { return f (x); }
inline int fc (int x) pre (call ([] (int q) { return q > 0; }, x))
{ return x; }
// { dg-final { scan-assembler "_Z4callIZ2fciEc_UliE_EbT_i:" } }

// The type_info object of a contract closure.
inline int ti (int x) pre (typeid ([] (int q) { return q; }) != typeid (int))
{ return x; }
// { dg-final { scan-assembler "_ZTIZ2tiiEc_UliE_:" } }
// { dg-final { scan-assembler "_ZTSZ2tiiEc_UliE_:" } }

// A function that is not inline, with a lambda of the same signature in the
// body as in its precondition (GCC-1036).
int cf (int x) pre ([] { return true; } ())
{ auto l = [] { return 2; }; return l () + [] { return 3; } (); }
// { dg-final { scan-assembler "_ZZ2cfiEc_NKUlvE_clEv:" } }
// { dg-final { scan-assembler "_ZZ2cfiENKUlvE_clEv:" } }
// { dg-final { scan-assembler "_ZZ2cfiENKUlvE0_clEv:" } }

int
use ()
{
  return f (1) + f2 (1) + g (1) + h (1) + k (1) + n (1) + fs (1) + fc (1)
	 + cf (1) + ti (1);
}
