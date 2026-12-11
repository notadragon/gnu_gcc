// p4405-shadow-callee-premises.C at -O1: the callees' observe premises
// reach the premise shadow there too (DECISIONS.md E199 (b)).  The callees
// are declared inline, since -O1 does not inline small functions otherwise
// (-finline-small-functions): a callee the shadow does not inline lends it
// nothing, with or without its copy.
//
// Mirror: clang/test/Contracts/p4405-shadow-callee-premises.cpp in the
// llvm_llvm-project fork.
// { dg-do compile { target c++26 } }
// { dg-additional-options "-fcontracts -fcontracts-p3400 -fcontracts-p4405 -O1" }
// { dg-additional-options "-fcontract-evaluation-semantic=observe -fcontracts-prove-callee-premises" }

#include <contracts>
using namespace std::contracts::controls;

inline int idx (int x) post (r : r == 0) { return x; }
void h1 (int x)
{
  int i = idx (x);
  contract_assert<prove> (i == 0);	// { dg-bogus "cannot be proven" }
}

void h2 (int x)
{
  contract_assert (x == 0);
  contract_assert<prove> (x == 0);	// { dg-bogus "cannot be proven" }
}

inline int idx2 (int x)
{
  contract_assert (x == 0);
  return x;
}
void h3 (int x)
{
  int i = idx2 (x);
  contract_assert<prove> (i == 0);	// { dg-bogus "cannot be proven" }
}

inline int k (int x) { return idx (x) + 1; }
void h4 (int x)
{
  int i = k (x);
  contract_assert<prove> (i == 1);	// { dg-bogus "cannot be proven" }
}

inline void take (int x) pre (x == 0) {}
void h5 (int x)
{
  take (x);
  contract_assert<prove> (x == 0);	// { dg-bogus "cannot be proven" }
}

