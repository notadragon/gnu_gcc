// As contract-lambda-linkage.C, with the checks outlined.
// { dg-do compile { target { c++26 && *-*-linux* } } }
// { dg-additional-options "-fcontracts -fcontract-evaluation-semantic=observe -fcontract-checks-outlined" }

int nf (int x)
  pre ([] (int q) { return q > 0; } (x))
  post (r: [] (int q) { return q > 0; } (r))
{ return x; }
// { dg-final { scan-assembler "_ZZ2nfiEc_NKUliE_clEi:" } }
// { dg-final { scan-assembler "\\.weak\[ \t\]+_ZZ2nfiEc_NKUliE_clEi" } }
// { dg-final { scan-assembler "_ZZ2nfiEc0_NKUliE_clEi:" } }
// { dg-final { scan-assembler "\\.weak\[ \t\]+_ZZ2nfiEc0_NKUliE_clEi" } }

int use () { return nf (1); }
