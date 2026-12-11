// A naked function has no prologue or epilogue, and only basic asm may
// appear in its body, so the code that checks a precondition, postcondition
// or assertion cannot be emitted there.  A function contract specifier on
// one is diagnosed at the definition -- also when the attribute arrives on
// a later declaration -- and so is an assertion statement in its body
// (GCC-1023, fixed; stock GCC emitted the checks inside the naked function
// with no frame).
//
// Mirror: clang/test/Contracts/naked-function-contract.cpp in the
// llvm_llvm-project fork.
// { dg-do compile { target { c++26 && { i?86-*-* x86_64-*-* } } } }
// { dg-additional-options "-fcontracts -fcontract-evaluation-semantic=enforce" }

__attribute__((naked)) void f (int x) pre (x > 0) { __asm__ ("ret"); }	// { dg-error "naked function 'void f\\(int\\)' cannot have a function-contract-specifier" }
__attribute__((naked)) void g (int x) { contract_assert (x > 0); __asm__ ("ret"); }	// { dg-error "naked function 'void g\\(int\\)' cannot contain an assertion statement" }

void h (int x) pre (x > 0);
__attribute__((naked)) void h (int x) { __asm__ ("ret"); }	// { dg-error "naked function 'void h\\(int\\)' cannot have a function-contract-specifier" }

__attribute__((naked)) void k (int x) { __asm__ ("ret"); }
