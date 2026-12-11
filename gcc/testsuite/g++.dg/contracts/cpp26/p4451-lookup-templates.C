// P4451 [basic.contract.control] (D4451R1): the checks of an
// assertion-control-specifier in templates.  A function template's
// parameter, a class template's member declared later and a block-scope
// variable in a function template are each diagnosed once, however many
// specializations are instantiated.  A dependent id-expression --
// `T::enforced', `T::N::enforced', `N::enforced' with N a
// dependent type, a template parameter named `enforced' -- is
// diagnosed at the definition, without an instantiation, and once even
// when an instantiation's `enforced' would name the standard
// declaration (one dg-regexp per message, so a second one is an excess
// error).  Under -fcontracts-p4451 alone.
//
// Mirror: tests/tests/contracts/p4451/lookup_templates.sft.cpp in the
// edgcpp_compiler fork.
// { dg-do compile { target c++26 } }
// { dg-additional-options "-fcontracts-p4451" }
// { dg-skip-if "requires hosted libstdc++ for stdc++exp" { ! hostedlib } }

#include <contracts>

template <class T> void f (T enforced) pre<enforced> (true);
template <class T> struct S
{
  void g () pre<enforced> (true);
  static constexpr int enforced = 0;
};
void use () { f (1); f (2.0); S<int> s; s.g (); S<long> t; t.g (); }

template <class T>
void h (T x)
{
  using namespace std::contracts::controls;
  int enforced = 0;
  contract_assert<enforced> (x > 0);
}
void use2 () { h (1); h (2L); }

// X6: dependent id-expressions.
struct Q
{
  static constexpr auto &enforced = std::contracts::controls::enforced;
  struct N { static constexpr auto &enforced = std::contracts::controls::enforced; };
};
template <class T> void d1 () pre<T::enforced> (true);
template <class T> void d2 () pre<T::N::enforced> (true);
template <class T> struct D
{
  using N = T;
  void m () pre<N::enforced> (true);
  void a () { contract_assert<T::enforced> (true); }
};
template <class T> void d3 () pre<typename T::N::enforced> (true);
template <auto &enforced> void d4 () pre<enforced> (true);
void use3 () { d1<Q> (); d2<Q> (); D<Q> q; q.m (); q.a (); }
template <class T> void d5 () pre<T::enforced> (true);

// { dg-regexp {[^\n]*p4451-lookup-templates\.C:21:[0-9]+: error: assertion-control-specifier must name .std::contracts::controls::enforced.[^\n]*\n} }
// { dg-regexp {[^\n]*p4451-lookup-templates\.C:24:[0-9]+: error: assertion-control-specifier must name .std::contracts::controls::enforced.[^\n]*\n} }
// { dg-regexp {[^\n]*p4451-lookup-templates\.C:34:[0-9]+: error: assertion-control-specifier must name .std::contracts::controls::enforced.[^\n]*\n} }
// { dg-regexp {[^\n]*p4451-lookup-templates\.C:44:[0-9]+: error: assertion-control-specifier must name .std::contracts::controls::enforced.[^\n]*\n} }
// { dg-regexp {[^\n]*p4451-lookup-templates\.C:45:[0-9]+: error: assertion-control-specifier must name .std::contracts::controls::enforced.[^\n]*\n} }
// { dg-regexp {[^\n]*p4451-lookup-templates\.C:49:[0-9]+: error: assertion-control-specifier must name .std::contracts::controls::enforced.[^\n]*\n} }
// { dg-regexp {[^\n]*p4451-lookup-templates\.C:50:[0-9]+: error: assertion-control-specifier must name .std::contracts::controls::enforced.[^\n]*\n} }
// { dg-regexp {[^\n]*p4451-lookup-templates\.C:52:[0-9]+: error: assertion-control-specifier must name .std::contracts::controls::enforced.[^\n]*\n} }
// { dg-regexp {[^\n]*p4451-lookup-templates\.C:53:[0-9]+: error: assertion-control-specifier must name .std::contracts::controls::enforced.[^\n]*\n} }
// { dg-regexp {[^\n]*p4451-lookup-templates\.C:55:[0-9]+: error: assertion-control-specifier must name .std::contracts::controls::enforced.[^\n]*\n} }
