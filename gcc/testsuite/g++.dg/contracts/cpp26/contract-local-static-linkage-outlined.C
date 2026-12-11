// As contract-local-static-linkage.C, with the checks outlined.
// { dg-do compile { target { c++26 && *-*-linux* } } }
// { dg-additional-options "-fcontracts -fcontract-evaluation-semantic=observe -fcontract-checks-outlined" }

extern int flag;

int nf (int x)
  pre ([] (int y)
	 pre (__extension__ ({ static int n = flag; ++n > 0; }))
       { return __extension__ ({ static int m = flag; ++m > y; }); } (x))
{ return x; }
// { dg-final { scan-assembler "_ZZZ2nfiEc_NKUliE_clEiEc_1n:" } }
// { dg-final { scan-assembler "\\.weak\[ \t\]+_ZZZ2nfiEc_NKUliE_clEiEc_1n" } }
// { dg-final { scan-assembler "_ZZZ2nfiEc_NKUliE_clEiE1m:" } }
// { dg-final { scan-assembler "\\.weak\[ \t\]+_ZZZ2nfiEc_NKUliE_clEiE1m" } }

int use () { return nf (1); }
