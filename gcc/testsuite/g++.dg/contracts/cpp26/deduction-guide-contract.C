// A deduction guide may not carry a function contract specifier: its
// grammar ([temp.deduct.guide]) ends at the simple-template-id and an
// optional requires-clause (GCC-1022, fixed; stock GCC accepted one
// silently).
//
// Mirror: clang/test/Contracts/deduction-guide-contract.cpp in the
// llvm_llvm-project fork.
// { dg-do compile { target c++26 } }
// { dg-additional-options "-fcontracts" }

template <class T> struct A { A (T); };
template <class T> A (T) -> A<T> pre (true);	// { dg-error "deduction guide 'A.T. -> A<T>' cannot have a function-contract-specifier" }
A (int) -> A<int> post (true);			// { dg-error "deduction guide 'A.int. -> A<int>' cannot have a function-contract-specifier" }
A a (1);
