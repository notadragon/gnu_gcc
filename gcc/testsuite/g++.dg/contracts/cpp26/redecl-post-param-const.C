// A non-reference parameter odr-used in a postcondition must be const on every
// declaration of the function ([dcl.contract.func]), including declarations
// without the postcondition: a non-const non-defining redeclaration and a
// non-const out-of-line class-template member definition are rejected.
//
// Mirrors: clang/test/Contracts/redecl-post-param-const.cpp and
// redecl-post-param-const-class-template.cpp in the llvm_llvm-project fork.
// { dg-do compile { target c++26 } }
// { dg-additional-options "-fcontracts" }

void f (const int x) post (x > 0);
void f (int x);			// { dg-error "must be const" }
void f (const int x) {}

// Every declaration is checked, not only the one immediately before: the
// middle declaration has no postcondition and is const, the third is not.
// (A Clang edge case found by the P2900 upstream-stack test-gap sweep,
// where the third was accepted.)
int f2 (const int v) post (v > 0);
int f2 (const int m);
int f2 (int w);			// { dg-error "must be const" }

template <class T> struct S { void m (const T x) post (x > 0); };
template <class T> void S<T>::m (T x) {}	// { dg-error "must be const" }
void u () { S<int>{}.m (1); }
