// With -fcontracts, pre and post introduce function contract specifiers in
// every C++ language mode, as contract_assert introduces an assertion
// statement: the grammar needs nothing from C++11 (notadragon_wg21
// DECISIONS.md E250).  Before C++26 each one written with a standard
// spelling is an extension, so it draws a -Wc++26-extensions pedwarn
// (E228.5); the reserved spellings __pre, __post and __contract_assert draw
// none.  A member function's contracts may name its members and `this'.
// pre-post-cxx98-pedantic.C has the pedwarn as an error.
//
// Mirror: clang/test/Contracts/pre-post-cxx98.cpp in the llvm_llvm-project
// fork.
// { dg-do compile }
// { dg-options "-std=c++98 -fcontracts" }

int f (const int x) pre (x > 0) post (r: r > x);	// { dg-warning "contracts only available with" }

int g (const int x) post (r: r == x) { return x; }	// { dg-warning "contracts only available with" }

struct S
{
  int m;
  int get () const pre (m > 0) post (r: r == this->m) { return m; }	// { dg-warning "contracts only available with" }
  void set (int v) pre (v != m);	// { dg-warning "contracts only available with" }
};

void S::set (int v) pre (v != m) { m = v; }	// { dg-warning "contracts only available with" }

void h (int x) { contract_assert (x > 0); }	// { dg-warning "contract assertions only available with" }

// The reserved spellings are not diagnosed.
int k (const int x) __pre (x > 0) __post (r: r == x) { __contract_assert (x > 0); return x; }
