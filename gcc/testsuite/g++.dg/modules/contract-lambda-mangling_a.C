// A lambda in a contract of an inline function attached to a named module
// is mangled in its specifier's scope under the function's module-attached
// encoding; an importer that checks the contract names the same closure
// (contract-lambda-mangling_b.C).  notadragon_wg21 DECISIONS.md E276 (b),
// E285.
// { dg-do compile { target c++26 } }
// { dg-additional-options "-fmodules -fcontracts -fcontract-evaluation-semantic=observe" }

export module clm;
// { dg-module-cmi clm }

export inline int f (int x) pre ([] (int q) { return q > 0; } (x)) { return x; }

int use () { return f (1); }

// { dg-final { scan-assembler "_ZZW3clm1fiEc_NKUliE_clEi:" } }
