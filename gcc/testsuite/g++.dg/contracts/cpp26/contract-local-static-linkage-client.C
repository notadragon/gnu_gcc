// As contract-local-static-linkage.C, under caller-side checking: the
// statics in the own precondition and the body of a lambda called in the
// precondition of a function that is only declared here are emitted with
// vague linkage, as every other translation unit that checks the
// precondition emits them (notadragon_wg21 DECISIONS.md E295 (a)).  The
// lambda's own precondition is checked both in its operator() and in that
// operator's caller-side wrapper, which shared a temporary of the
// predicate and ICEd in gimple_add_tmp_var (GCC-1041).
// Mirror: none (Clang has no caller-side checking).
// { dg-do compile { target { c++26 && *-*-linux* } } }
// { dg-additional-options "-fcontracts -fcontract-evaluation-semantic=observe -fcontracts-client-check=all" }

extern int flag;

int nf (int x)
  pre ([] (int y)
	 pre (__extension__ ({ static int n = flag; ++n > 0; }))
       { return __extension__ ({ static int m = flag; ++m > y; }); } (x));
// { dg-final { scan-assembler "_ZZZ2nfiEc_NKUliE_clEiEc_1n:" } }
// { dg-final { scan-assembler "\\.weak\[ \t\]+_ZZZ2nfiEc_NKUliE_clEiEc_1n" } }
// { dg-final { scan-assembler "\\.weak\[ \t\]+_ZGVZZ2nfiEc_NKUliE_clEiEc_1n" } }
// { dg-final { scan-assembler "_ZZZ2nfiEc_NKUliE_clEiE1m:" } }
// { dg-final { scan-assembler "\\.weak\[ \t\]+_ZZZ2nfiEc_NKUliE_clEiE1m" } }

int use () { return nf (1); }
