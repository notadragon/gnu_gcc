// A lambda in a contract assertion of a function is numbered among the
// lambdas of its own function contract specifier, so the closure's mangled
// name depends only on the function and the specifier: f2's is the same
// whether or not f1, with the same lambda, comes before it in the
// translation unit (GCC-1035, fixed; notadragon_wg21 DECISIONS.md E276 (b)).
// The same holds for a function template's instantiation and for a lambda's
// own contract specifiers.
// { dg-do compile { target c++26 } }
// { dg-additional-options "-fcontracts -fcontract-evaluation-semantic=observe" }

inline int f1 (int x) pre ([] (int q) { return q > 0; } (x)) { return x; }
inline int f2 (int x) pre ([] (int q) { return q > 0; } (x)) { return x; }
// { dg-final { scan-assembler "_ZZ2f1iEc_NKUliE_clEi:" } }
// { dg-final { scan-assembler "_ZZ2f2iEc_NKUliE_clEi:" } }

template<class T> int t1 (T x) pre ([] (int q) { return q > 0; } (x))
{ return x; }
template<class T> int t2 (T x) pre ([] (int q) { return q > 0; } (x))
{ return x; }
// { dg-final { scan-assembler "_ZZ2t1IiEiT_Ec_NKUliE_clEi:" } }
// { dg-final { scan-assembler "_ZZ2t2IiEiT_Ec_NKUliE_clEi:" } }

inline int l1 (int y)
{
  auto l = [] (int x) pre ([] (int q) { return q > 0; } (x)) { return x; };
  auto m = [] (int x) pre ([] (int q) { return q > 0; } (x)) { return x; };
  return l (y) + m (y);
}
// { dg-final { scan-assembler "_ZZZ2l1iENKUliE_clEiEc_NKUliE_clEi:" } }
// { dg-final { scan-assembler "_ZZZ2l1iENKUliE0_clEiEc_NKUliE_clEi:" } }

int u = f1 (1) + f2 (2) + t1 (1) + t2 (2) + l1 (3);
