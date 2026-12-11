// The closure of a lambda in a function contract specifier has linkage
// whenever the function has external linkage, inline or not, and its
// members vague linkage, so that the copies emitted by every translation
// unit that checks the function's contracts fold (notadragon_wg21
// DECISIONS.md E285 (a), E255).  Here the callee-side check of a function
// that is not inline.
// { dg-do compile { target { c++26 && *-*-linux* } } }
// { dg-additional-options "-fcontracts -fcontract-evaluation-semantic=observe" }

int nf (int x) pre ([] (int q) { return q > 0; } (x)) { return x; }
// { dg-final { scan-assembler "_ZZ2nfiEc_NKUliE_clEi:" } }
// { dg-final { scan-assembler "\\.weak\[ \t\]+_ZZ2nfiEc_NKUliE_clEi" } }

// A function with internal linkage keeps a closure with internal linkage.
static int sf (int x) pre ([] (int q) { return q > 0; } (x)) { return x; }
// { dg-final { scan-assembler "_ZZL2sfiEc_NKUliE_clEi:" } }
// { dg-final { scan-assembler-not "\\.weak\[ \t\]+_ZZL2sfiEc_NKUliE_clEi" } }
// { dg-final { scan-assembler-not "\\.globl\[ \t\]+_ZZL2sfiEc_NKUliE_clEi" } }

int use () { return nf (1) + sf (1); }
