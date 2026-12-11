// Redeclarations of a function first declared through a function type alias
// (DECISIONS.md E228.1; GCC-1026; contract-on-function-type-alias-
// declaration.C).  The first declaration owns the specifiers and names no
// parameter; a later declaration may repeat them naming the parameters, the
// definition may omit them, and specifiers that differ are diagnosed as for
// any redeclaration.
//
// Mirror: clang/test/Contracts/contract-on-function-type-alias-redecl.cpp in
// the llvm_llvm-project fork.
// { dg-do compile { target c++26 } }
// { dg-additional-options "-fcontracts" }

using ft = int(int);

ft f post(r : r != 0);
int f(int x) post(r : r != 0);
int f(int x) { return x ? x : 1; }

struct S {
  ft m pre(true) post(r : r > 0);
};
int S::m(int y) { return y + 1; }

ft d post(r : r != 0);
int d(int x) post(r : r == 0);	// { dg-error "mismatch" }

// A function first declared without contracts cannot gain them through an
// alias-declared redeclaration.
int e(int);
ft e pre(true);			// { dg-error "declaration adds contracts" }
