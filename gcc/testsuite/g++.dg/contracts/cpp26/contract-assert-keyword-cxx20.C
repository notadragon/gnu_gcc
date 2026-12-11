// With -fcontracts, `contract_assert' is a keyword in every language mode
// (notadragon_wg21 DECISIONS.md E227.8), so in C++20 an assertion statement
// is an assertion, as a precondition in the same mode is a precondition
// (GCC-1025, fixed).  -Wno-c++26-extensions silences the pedwarn for using
// contracts before C++26.  contract-assert-cxx98.C is the C++98 form.
// { dg-do compile }
// { dg-options "-std=c++20 -fcontracts -Wno-c++26-extensions" }

int g (int x) pre (x > 0);
void f (int x) { contract_assert (x > 0); }
int contract_assert;	// { dg-error "expected unqualified-id" }
