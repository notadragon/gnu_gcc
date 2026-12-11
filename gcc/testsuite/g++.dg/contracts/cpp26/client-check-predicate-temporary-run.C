// GCC-1041: with caller-side checking, a temporary in the precondition of a
// function defined and called in this translation unit ICEd.  Each check --
// the caller-side wrapper's and the function's own -- now has a temporary
// of its own: each is constructed and destroyed once per check, and both
// checks report a violation.
// Mirror: none (Clang has no caller-side checking).
// { dg-do run { target c++26 } }
// { dg-additional-options "-fcontracts -fcontract-evaluation-semantic=observe -fcontracts-client-check=all" }
// { dg-skip-if "requires hosted libstdc++ for stdc++exp" { ! hostedlib } }

#include <contracts>

int violations;
int made;
int live;

void
handle_contract_violation (const std::contracts::contract_violation &)
{
  ++violations;
}

struct D
{
  int v;
  D (int v) : v (v) { ++made; ++live; }
  D (const D &) = delete;
  ~D () { --live; }
  bool ok () const { return v > 0; }
};

inline int f (int x) pre (D{x}.ok ()) { return x; }

inline int g (int x)
  pre ([] (int q) { static int n; ++n; return q > 0; } (x))
{ return x; }

struct S
{
  int m (int x) const pre ([x] { return x > 0; } ()) { return x; }
};

template <class U>
U t (U x) pre ([] (U q) { return q > 0; } (x)) { return x; }

void
expect (int v, int m, int l)
{
  if (violations != v || made != m || live != l)
    __builtin_abort ();
}

int
main ()
{
  f (1);
  expect (0, 2, 0);
  f (0);
  expect (2, 4, 0);

  violations = 0;
  g (1);
  if (violations != 0)
    __builtin_abort ();
  g (0);
  if (violations != 2)
    __builtin_abort ();

  violations = 0;
  S s;
  s.m (1);
  if (violations != 0)
    __builtin_abort ();
  s.m (0);
  if (violations != 2)
    __builtin_abort ();

  violations = 0;
  t (1);
  if (violations != 0)
    __builtin_abort ();
  t (0);
  if (violations != 2)
    __builtin_abort ();
}
