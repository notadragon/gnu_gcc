// Every local entity declared in a function contract specifier, outside the
// body of a lambda there, is numbered among that specifier's and mangled in
// its scope, Z <function encoding> Ec [<n>] _ <entity name>, as a closure
// type there is (contract-lambda-mangling.C): here static local variables,
// local classes and enumerations, and closure types declared in a GNU
// statement expression in a predicate (notadragon_wg21 DECISIONS.md E292
// (a)).  The function's body numbers its own, so a same-named one there
// keeps the name it would have without the contract.
//
// GCC accepts a statement expression only in a function body, so the
// specifiers here are a lambda's own, whose predicates are in the body of
// the enclosing function.
//
// Mirror: clang/test/Contracts/contract-local-entity-mangling-scope.cpp in
// the llvm_llvm-project fork.
// { dg-do compile { target c++26 } }
// { dg-additional-options "-fcontracts -fcontract-evaluation-semantic=observe" }

extern int flag;

// A static local variable in a precondition and its guard variable; the
// body's static of the same name.
inline int m (int x)
{
  auto l = [] (int y)
    pre (__extension__ ({ static int n = flag; ++n > y; }))
  { static int n = flag; return ++n + y; };
  return l (x);
}
// { dg-final { scan-assembler "_ZZZ1miENKUliE_clEiEc_1n:" } }
// { dg-final { scan-assembler "\\.weak\[ \t\]+_ZZZ1miENKUliE_clEiEc_1n" { target *-*-linux* } } }
// { dg-final { scan-assembler "_ZGVZZ1miENKUliE_clEiEc_1n:" } }
// { dg-final { scan-assembler "_ZZZ1miENKUliE_clEiE1n:" } }

// A local class in the second specifier.
inline int f (int x)
{
  auto l = [] (int y) -> int
    pre (__extension__ ({ static int n = flag; ++n > y; }))
    post (r: __extension__ ({ struct S { int g () { return 1; } };
			      S ().g () > r; }))
  {
    static int n = flag;
    struct S { int g () { return 2; } };
    return ++n + S ().g ();
  };
  return l (x);
}
// { dg-final { scan-assembler "_ZZZ1fiENKUliE_clEiEc_1n:" } }
// { dg-final { scan-assembler "_ZZZ1fiENKUliE_clEiE1n:" } }
// { dg-final { scan-assembler "_ZZZ1fiENKUliE_clEiEc0_N1S1gEv:" } }
// { dg-final { scan-assembler "_ZZZ1fiENKUliE_clEiEN1S1gEv:" } }

// Two statics of one name in one specifier, numbered in order within it.
inline int k (int x)
{
  auto l = [] (int y)
    pre (__extension__ ({ static int n = flag; ++n > y; })
	 && __extension__ ({ static int n = flag; ++n > y; }))
  { return y; };
  return l (x);
}
// { dg-final { scan-assembler "_ZZZ1kiENKUliE_clEiEc_1n:" } }
// { dg-final { scan-assembler "_ZZZ1kiENKUliE_clEiEc_1n_0:" } }

// A closure type in a statement expression, directly and in a local
// variable's initializer, apart from the body's.
inline int lam (int x)
{
  auto l = [] (int y)
    pre (__extension__ ({ auto q = [] (int z) { return z > 0; }; q (y); }))
  { return [] (int z) { return z; } (y); };
  return l (x);
}
// { dg-final { scan-assembler "_ZZZ3lamiENKUliE_clEiEc_NKUliE_clEi:" } }
// { dg-final { scan-assembler "_ZZZ3lamiENKUliE_clEiENKUliE_clEi:" } }
inline int lam2 (int x)
{
  auto l = [] (int y)
    pre (__extension__ ({ [] (int z) { return z > 0; } (y); }))
  { return [] (int z) { return z; } (y); };
  return l (x);
}
// { dg-final { scan-assembler "_ZZZ4lam2iENKUliE_clEiEc_NKUliE_clEi:" } }
// { dg-final { scan-assembler "_ZZZ4lam2iENKUliE_clEiENKUliE_clEi:" } }

// A local enumeration, seen through a template argument, and a local class
// using it.
template<class U> int ident (U u) { return u; }
inline int en (int x)
{
  auto l = [] (int y) -> int
    pre (__extension__ ({ enum E { a, b };
			  struct T { E e; int g () { return e; } };
			  T{b}.g () + ident (b) > y; }))
  {
    enum E { c };
    struct T { E e; int g () { return e + 5; } };
    return T{c}.g () + ident (c);
  };
  return l (x);
}
// { dg-final { scan-assembler "_Z5identIZZ2eniENKUliE_clEiEc_1EEiT_:" } }
// { dg-final { scan-assembler "_Z5identIZZ2eniENKUliE_clEiE1EEiT_:" } }
// { dg-final { scan-assembler "_ZZZ2eniENKUliE_clEiEc_N1T1gEv:" } }
// { dg-final { scan-assembler "_ZZZ2eniENKUliE_clEiEN1T1gEv:" } }

// A static anonymous union.
inline int an (int x)
{
  auto l = [] (int y) -> int
    pre (__extension__ ({ static union { int p; float q; }; ++p > y; }))
  { static union { int p; float q; }; return ++p; };
  return l (x);
}
// { dg-final { scan-assembler "_ZZZ2aniENKUliE_clEiEc_1p:" } }
// { dg-final { scan-assembler "_ZZZ2aniENKUliE_clEiE1p:" } }

// A function template's instantiation.
template <class T> bool tp (T x)
{
  auto l = [] (T y)
    pre (__extension__ ({ static int n = flag; ++n > y; }))
  { static int n = flag; return ++n > y; };
  return l (x);
}
// { dg-final { scan-assembler "_ZZZ2tpIiEbT_ENKUliE_clEiEc_1n:" } }
// { dg-final { scan-assembler "_ZZZ2tpIiEbT_ENKUliE_clEiE1n:" } }

// A lambda at namespace scope.
inline auto gl = [] (int y)
  pre (__extension__ ({ static int n = flag; ++n > y; }))
{ static int n = flag; return n + y; };
// { dg-final { scan-assembler "_ZZNK2glMUliE_clEiEc_1n:" } }
// { dg-final { scan-assembler "_ZZNK2glMUliE_clEiE1n:" } }

// A deduced-return postcondition, rebuilt once the return type is known,
// keeps its specifier.
inline int d (int x)
{
  auto l = [] (int y)
    pre (__extension__ ({ static int n = flag; ++n > y; }))
    post (r: __extension__ ({ static int n = flag; ++n > r; }))
  { static int n = flag; return y + n; };
  return l (x);
}
// { dg-final { scan-assembler "_ZZZ1diENKUliE_clEiEc_1n:" } }
// { dg-final { scan-assembler "_ZZZ1diENKUliE_clEiEc0_1n:" } }
// { dg-final { scan-assembler "_ZZZ1diENKUliE_clEiE1n:" } }

// A lambda in a function that is not inline: its operator() has no
// linkage, so neither have the statics in its contract, as in its body.
int nf (int x)
{
  auto l = [] (int y)
    pre (__extension__ ({ static int n = flag; ++n > y; }))
    pre (__extension__ ({ auto q = [] (int z) { return z > 0; }; q (y); }))
  { return y; };
  return l (x);
}
// Emitted as a local common symbol (.local, .comm) or with a label.
// { dg-final { scan-assembler "_ZZZ2nfiENKUliE_clEiEc_1n\[:,\]" } }
// { dg-final { scan-assembler-not "\\.(weak|globl)\[ \t\]+_ZZZ2nfiENKUliE_clEiEc_1n" } }
// { dg-final { scan-assembler "_ZZZ2nfiENKUliE_clEiEc0_NKUliE_clEi:" } }

int use (int a)
{
  return m (a) + f (a) + k (a) + lam (a) + lam2 (a) + en (a) + an (a) + tp (a)
	 + gl (a) + d (a) + nf (a);
}
