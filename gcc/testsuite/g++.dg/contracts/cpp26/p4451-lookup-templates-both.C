// p4451-lookup-templates.C under -fcontracts-p3400 and -fcontracts-p4451
// (the P3400 label): the P4451 checks step aside.  A parameter or variable
// is not an assertion-control object, and P3400 may diagnose it in each
// specialization; `typename T::N::enforced' is a type, not an
// expression.  The other dependent labels name the label object in the
// specializations instantiated, and are accepted.
// { dg-do compile { target c++26 } }
// { dg-additional-options "-fcontracts-p3400 -fcontracts-p4451" }
// { dg-skip-if "requires hosted libstdc++ for stdc++exp" { ! hostedlib } }

#include <contracts>

template <class T> void f (T enforced) pre<enforced> (true);	// { dg-error "must be a class type" }
template <class T> struct S
{
  void g () pre<enforced> (true);	// { dg-error "must be a class type" }
  static constexpr int enforced = 0;
};
void use () { f (1); f (2.0); S<int> s; s.g (); S<long> t; t.g (); }

template <class T>
void h (T x)
{
  using namespace std::contracts::controls;
  int enforced = 0;
  contract_assert<enforced> (x > 0);	// { dg-error "(must be a class type|not usable in a constant expression)" }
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
template <class T> void d3 () pre<typename T::N::enforced> (true);	// { dg-error "expected" }
template <auto &enforced> void d4 () pre<enforced> (true);
void use3 () { d1<Q> (); d2<Q> (); D<Q> q; q.m (); q.a (); }
template <class T> void d5 () pre<T::enforced> (true);
