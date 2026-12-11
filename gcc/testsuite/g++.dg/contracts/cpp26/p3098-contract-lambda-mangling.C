// P3098: a lambda in a postcondition capture's initializer is part of the
// postcondition's specifier, so it is numbered among that specifier's
// lambdas, before the predicate's, and mangled in its Ec scope
// (notadragon_wg21 DECISIONS.md E276 (b), E280 rule 1).
// { dg-do compile { target c++26 } }
// { dg-additional-options "-fcontracts -fcontracts-p3098 -fcontract-evaluation-semantic=observe" }

inline int pc (int x)
  pre (x > 0)
  post [g = [] (int q) { return q; }] (r: g (r) > 0
					   && [] (int q) { return q > 0; } (r))
{ return x; }
// { dg-final { scan-assembler "_ZZ2pciEc0_NKUliE_clEi:" } }
// { dg-final { scan-assembler "_ZZ2pciEc0_NKUliE0_clEi:" } }

int use () { return pc (1); }
