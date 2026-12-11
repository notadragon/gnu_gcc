// `contract_assert' is a keyword in every language mode when -fcontracts is
// given (DECISIONS.md E227.8), so below C++26 it can no longer name a
// function, and `contract_assert (x > 0)' is an assertion (GCC-1025,
// fixed).  Using it before C++26 is an extension, with a pedwarn.
// contract-assert-keyword-cxx20.C is the C++20 form.
//
// Mirror: clang/test/Contracts/contract-assert-cxx98.cpp in the
// llvm_llvm-project fork.
// { dg-do compile }
// { dg-options "-std=c++98 -fcontracts" }

int contract_assert (int);	// { dg-error "expected unqualified-id" }

void f (int x) { contract_assert (x > 0); }	// { dg-warning "contract assertions only available with" }
