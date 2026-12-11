// As contract-lambda-linkage.C, with the precondition of a function that is
// only declared here checked at the call site: this translation unit emits
// the closure too, with vague linkage, as every other caller does.
// { dg-do compile { target { c++26 && *-*-linux* } } }
// { dg-additional-options "-fcontracts -fcontract-evaluation-semantic=observe -fcontracts-client-check=all" }

int nf (int x) pre ([] (int q) { return q > 0; } (x));
// { dg-final { scan-assembler "_ZZ2nfiEc_NKUliE_clEi:" } }
// { dg-final { scan-assembler "\\.weak\[ \t\]+_ZZ2nfiEc_NKUliE_clEi" } }

int use () { return nf (1); }
