// A lambda with contract assertions of its own, in a function contract
// specifier: its call operator is mangled in the function's specifier
// (Ec_, Ec0_, ...), and the closure types in the lambda's own contract
// specifiers are mangled in its call operator's (notadragon_wg21
// DECISIONS.md E276).  The shapes of
// lambda-own-contracts-in-contract-specifier.C.
//
// Mirror: clang/test/Contracts/lambda-own-contracts-in-contract-specifier-codegen.cpp
// in the llvm_llvm-project fork.
// { dg-do compile { target c++26 } }
// { dg-additional-options "-fcontracts -fcontract-evaluation-semantic=quick_enforce" }

inline int f1 (int x) pre ([] (int q) pre (q > 0) { return q > 0; } (x))
{ return x; }
// { dg-final { scan-assembler "_ZZ2f1iEc_NKUliE_clEi:" } }

inline int f2 (int x) pre ([] (int q) post (r: r > 0) { return q; } (x) > 0)
{ return x; }
// { dg-final { scan-assembler "_ZZ2f2iEc_NKUliE_clEi:" } }

inline int f3 (int x)
  pre ([] (int q) { contract_assert (q > 0); return q > 0; } (x))
{ return x; }
// { dg-final { scan-assembler "_ZZ2f3iEc_NKUliE_clEi:" } }

struct S
{
  int g (int x) pre ([] (int q) pre (q > 0) { return q > 0; } (x));
};
int S::g (int x) { return x; }
// { dg-final { scan-assembler "_ZZN1S1gEiEc_NKUliE_clEi:" } }

template <class T>
bool t (T x) pre ([] (T q) pre (q > 0) { return q > 0; } (x))
{ return true; }
template bool t<int> (int);
// { dg-final { scan-assembler "_ZZ1tIiEbT_Ec_NKUliE_clEi:" } }

// The lambda in a postcondition, the second specifier.
inline int f6 (int x)
  pre (x != 3)
  post (r: [] (const int q) pre (q > 0) post (s: s == q) { return q; } (r) > 0)
{ return x; }
// { dg-final { scan-assembler "_ZZ2f6iEc0_NKUliE_clEi:" } }

inline int f7 (int x)
  pre ([] (auto q) pre (q > 0) post (r: r) { return q > 0; } (x))
{ return x; }
// { dg-final { scan-assembler "_ZZ2f7iEc_NKUlT_E_clIiEEDaS_:" } }

// A lambda in the lambda's own precondition and one in its own
// postcondition: numbered in the call operator's specifiers.
inline int nest (int x)
  pre ([x] (int q)
	 pre ([=] { return x > 0 && q > 0; } ())
	 post (r: [] (bool b) { return b; } (r)) { return q > 0; } (x))
{ return x; }
// { dg-final { scan-assembler "_ZZ4nestiEc_NKUliE_clEi:" } }
// { dg-final { scan-assembler "_ZZZ4nestiEc_NKUliE_clEiEc_NKUlvE_clEv:" } }
// { dg-final { scan-assembler "_ZZZ4nestiEc_NKUliE_clEiEc0_NKUlbE_clEb:" } }

// A lambda with its own precondition in the lambda's body.
inline int nestb (int x)
  pre ([] (int q) { return [] (int w) pre (w > 0) { return w > 0; } (q); } (x))
{ return x; }
// { dg-final { scan-assembler "_ZZ5nestbiEc_NKUliE_clEi:" } }
// { dg-final { scan-assembler "_ZZZ5nestbiEc_NKUliE_clEiENKUliE_clEi:" } }

// An explicit capture named in the lambda's own precondition.
inline int k1 (int x) pre ([x] (int q) pre (x > 0) { return q > 0; } (x))
{ return x; }
// { dg-final { scan-assembler "_ZZ2k1iEc_NKUliE_clEi:" } }

int
use (int a)
{
  S s;
  return f1 (a) + f2 (a) + f3 (a) + s.g (a) + t (a) + f6 (a) + f7 (a)
	 + nest (a) + nestb (a) + k1 (a);
}
