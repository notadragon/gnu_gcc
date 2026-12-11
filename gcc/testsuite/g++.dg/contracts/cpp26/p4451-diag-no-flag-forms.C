// P4451: without -fcontracts-p4451 (or -fcontracts-p3400; C++26 enables it, so
// it is turned off here), a specifier naming `enforced' on a lambda's contract
// and on a member function declaration is pointed at the option, as on a
// namespace-scope function (p4451-diag-no-flag.C).
//
// Mirror: clang/test/Contracts/p4451-diag-no-flag.cpp in the
// llvm_llvm-project fork.
// { dg-do compile { target c++26 } }
// { dg-additional-options "-fcontracts -fno-contracts-p4451" }
// { dg-skip-if "requires hosted libstdc++ for stdc++exp" { ! hostedlib } }

#include <contracts>

auto l = [] (int x) pre<enforced> (x > 0) { return x; };	// { dg-error "assertion-control-specifier naming .enforced. requires .-fcontracts-p4451." }
struct S
{
  void m (int x) pre<enforced> (x > 0);	// { dg-error "assertion-control-specifier naming .enforced. requires .-fcontracts-p4451." }
  void n (int x) { contract_assert<std::contracts::controls::enforced> (x > 0); }	// { dg-error "assertion-control-specifier naming .enforced. requires .-fcontracts-p4451." }
};
