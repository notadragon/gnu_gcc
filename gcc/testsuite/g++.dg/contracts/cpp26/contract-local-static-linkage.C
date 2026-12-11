// A static local variable declared in a function contract specifier has
// vague linkage whenever the function has external or module linkage, as
// the closure types there do, since every translation unit that checks the
// contract emits it (notadragon_wg21 DECISIONS.md E295 (a), E285 (a)).
// GCC accepts a statement expression only in a function body, so the
// statics here are in a lambda in the precondition of a function that is
// not inline: one in the lambda's own precondition, one in its body, and a
// local class in the lambda's own precondition.  Here
// the callee-side check.
// { dg-do compile { target { c++26 && *-*-linux* } } }
// { dg-additional-options "-fcontracts -fcontract-evaluation-semantic=observe" }

extern int flag;

int nf (int x)
  pre ([] (int y)
	 pre (__extension__ ({ static int n = flag; ++n > 0; }))
       { return __extension__ ({ static int m = flag; ++m > y; }); } (x))
{ return x; }
// { dg-final { scan-assembler "_ZZZ2nfiEc_NKUliE_clEiEc_1n:" } }
// { dg-final { scan-assembler "\\.weak\[ \t\]+_ZZZ2nfiEc_NKUliE_clEiEc_1n" } }
// { dg-final { scan-assembler "\\.weak\[ \t\]+_ZGVZZ2nfiEc_NKUliE_clEiEc_1n" } }
// { dg-final { scan-assembler "_ZZZ2nfiEc_NKUliE_clEiE1m:" } }
// { dg-final { scan-assembler "\\.weak\[ \t\]+_ZZZ2nfiEc_NKUliE_clEiE1m" } }

// The member functions of a local class there.
int nc (int x)
  pre ([] (int y)
	 pre (__extension__ ({ struct S { int g () { return 1; } };
			       S ().g () > 0; }))
       { return y > 0; } (x))
{ return x; }
// { dg-final { scan-assembler "_ZZZ2nciEc_NKUliE_clEiEc_N1S1gEv:" } }
// { dg-final { scan-assembler "\\.weak\[ \t\]+_ZZZ2nciEc_NKUliE_clEiEc_N1S1gEv" } }

// A function with internal linkage keeps them internal.
static int sf (int x)
  pre ([] (int y)
	 pre (__extension__ ({ static int n = flag; ++n > 0; }))
       { return y > 0; } (x))
{ return x; }
// { dg-final { scan-assembler-not "\\.(weak|globl)\[ \t\]+_ZZZL2sfiEc_NKUliE_clEiEc_1n" } }

int use () { return nf (1) + nc (1) + sf (1); }
