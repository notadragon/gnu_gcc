// The -Wc++26-extensions pedwarn for contracts before C++26 (pre-post-cxx98.C)
// is an error under -pedantic-errors, and -Wno-c++26-extensions silences it
// (contract-assert-keyword-cxx20.C).
// { dg-do compile }
// { dg-options "-std=c++03 -fcontracts -pedantic-errors" }

int f (int x) pre (x > 0);			// { dg-error "contracts only available with" }
void g (int x) { contract_assert (x > 0); }	// { dg-error "contract assertions only available with" }
