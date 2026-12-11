// P4451: without -fcontracts-p3400, an assertion-control-specifier that
// does not name std::contracts::controls::enforced is rejected on a
// lambda's contract and on a member function declaration too
// (p4451-diag-other.C), while one that does, on a member, is accepted.  A
// member's specifier is checked with the class complete, so a later
// member `enforced' is what an unqualified name finds.  The
// declaration <contracts> provides is not a P3400 assertion-control
// object: its type has no nested assertion_control_object type.
//
// Mirror: clang/test/Contracts/p4451-diag-other.cpp in the
// llvm_llvm-project fork.
// { dg-do compile { target c++26 } }
// { dg-additional-options "-fcontracts-p4451" }
// { dg-skip-if "requires hosted libstdc++ for stdc++exp" { ! hostedlib } }

#include <contracts>

namespace scl = std::contracts::controls;

auto l = [] (int x) pre<other> (x > 0) { return x; };	// { dg-error "assertion-control-specifier must name .std::contracts::controls::enforced." }
struct S
{
  void m (int x) pre<other> (x > 0);	// { dg-error "must name .std::contracts::controls::enforced." }
  void n (int x) pre<scl::enforced> (x > 0);
  void o (int x) { contract_assert<other> (x > 0); }	// { dg-error "must name .std::contracts::controls::enforced." }
  void p (int x) pre<(scl::enforced)> (x > 0);	// { dg-error "must name .std::contracts::controls::enforced." }
  void q (int x) pre<S::enforced> (x > 0);	// { dg-error "must name .std::contracts::controls::enforced." }
  void r (int x) pre<scl::enforced> (x > 0) { contract_assert<scl::enforced> (x > 0); }
  static constexpr auto &enforced = scl::enforced;	// { dg-message "lookup of .enforced. finds" }
};
auto l2 = [] (int x) pre<scl::enforced> (x > 0) { return x; };
auto l3 = [] (int x) pre<(scl::enforced)> (x > 0) { return x; };	// { dg-error "must name .std::contracts::controls::enforced." }

template <class T>
concept control = requires { typename T::assertion_control_object; };
using term_t = decltype (std::contracts::controls::enforced);
static_assert (!control<__remove_cvref (term_t)>);
