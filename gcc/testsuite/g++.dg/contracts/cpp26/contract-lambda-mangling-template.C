// A lambda in a function contract specifier of a function template keeps
// its specifier's Ec scope and numbering in each instantiation, apart from
// the body's lambdas of the same signature; a pack expansion in a predicate
// is numbered as if expanded (notadragon_wg21 DECISIONS.md E276 (b), E284).
// { dg-do compile { target c++26 } }
// { dg-additional-options "-fcontracts -fcontract-evaluation-semantic=observe" }

template<class T> bool pos (T x) pre ([] (T q) { return q > 0; } (x))
{ return [] (T q) { return q != 0; } (x); }
template bool pos<int> (int);
// { dg-final { scan-assembler "_ZZ3posIiEbT_Ec_NKUliE_clEi:" } }
// { dg-final { scan-assembler "_ZZ3posIiEbT_ENKUliE_clEi:" } }

template<class... T> void v (T... t) pre ((... && [] (T) { return true; } (t)))
{}
template void v<int, long> (int, long);
// { dg-final { scan-assembler "_ZZ1vIJilEEvDpT_Ec_NKUliE_clEi:" } }
// { dg-final { scan-assembler "_ZZ1vIJilEEvDpT_Ec_NKUllE_clEl:" } }

// A member function of a class template, and a postcondition after a
// precondition.
template<class T> struct C
{
  T f (T x)
    pre ([] (T q) { return q > 0; } (x))
    post (r: [] (T q) { return q > 0; } (r))
  { return [] (T q) { return q; } (x); }
};
template struct C<int>;
// { dg-final { scan-assembler "_ZZN1CIiE1fEiEc_NKUliE_clEi:" } }
// { dg-final { scan-assembler "_ZZN1CIiE1fEiEc0_NKUliE_clEi:" } }
// { dg-final { scan-assembler "_ZZN1CIiE1fEiENKUliE_clEi:" } }
