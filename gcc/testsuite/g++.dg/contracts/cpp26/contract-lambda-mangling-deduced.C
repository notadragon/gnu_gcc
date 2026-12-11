// A lambda in a postcondition of a function whose return type is deduced
// keeps, when the predicate is rebuilt after deduction, the number it got
// in its specifier when it was parsed, whatever lambdas the body has
// before the return statement (notadragon_wg21 DECISIONS.md E276 (b),
// E256).
// { dg-do compile { target c++26 } }
// { dg-additional-options "-fcontracts -fcontract-evaluation-semantic=observe" }

inline auto f1 (int x)
  pre ([] (int q) { return q > 0; } (x))
  post (r: [] (int q) { return q > 0; } (r))
{ return [] (int q) { return q; } (x); }
// { dg-final { scan-assembler "_ZZ2f1iEc_NKUliE_clEi:" } }
// { dg-final { scan-assembler "_ZZ2f1iEc0_NKUliE_clEi:" } }
// { dg-final { scan-assembler "_ZZ2f1iENKUliE_clEi:" } }

inline auto f0 () post (r: [] (int q) { return q > 0; } (r)) { return 1; }
// { dg-final { scan-assembler "_ZZ2f0vEc_NKUliE_clEi:" } }

inline auto f5 (int x)
  post (r: [] (int q) { return q > 0; } (r))
  post (r: [] (int q) { return q < 100; } (r))
{
  auto l = [] (int q) { return q; };
  return l (x);
}
// { dg-final { scan-assembler "_ZZ2f5iEc_NKUliE_clEi:" } }
// { dg-final { scan-assembler "_ZZ2f5iEc0_NKUliE_clEi:" } }
// { dg-final { scan-assembler "_ZZ2f5iENKUliE_clEi:" } }

int use () { return f1 (1) + f0 () + f5 (1); }
