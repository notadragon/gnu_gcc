// The closures named are those of the first declaration, whose specifiers
// are the function's contract assertions; the body's lambdas are numbered
// apart from them (notadragon_wg21 DECISIONS.md E276 (b), E286).  A
// block-scope first declaration may carry function contract specifiers
// ([dcl.decl.general] asks only that the declarator declare a function), and
// its closures are mangled in the scope of the function it declares, so
// that they correspond with a namespace-scope first declaration in another
// translation unit (E287).
// { dg-do compile { target c++26 } }
// { dg-additional-options "-fcontracts -fcontract-evaluation-semantic=observe" }

inline int r (int x) pre ([] (int q) { return q > 0; } (x));
inline int r (int x) { return [] (int q) { return q; } (x); }
// { dg-final { scan-assembler "_ZZ1riEc_NKUliE_clEi:" } }
// { dg-final { scan-assembler "_ZZ1riENKUliE_clEi:" } }

inline int bg (int y)
{
  int bh (int x) pre ([] (int q) { return q > 0; } (x));
  return bh (y);
}
int bh (int x) { return x; }
// { dg-final { scan-assembler "_ZZ2bhiEc_NKUliE_clEi:" } }

int use () { return r (1) + bg (1); }
