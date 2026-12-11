// An array bound whose only non-constant part is a contract predicate is a
// constant bound: the violation is diagnosed and the array is not a VLA.  A
// bound that is not constant apart from its predicate is a VLA, and its
// predicate is left to run time.  (GCC-620: the first diagnostic was emitted
// twice, which a dg-error cannot see; verify.sh tracks it.)
//
// Mirror: clang/test/Contracts/constexpr-contract-array-bound.cpp
// { dg-do compile { target c++26 } }
// { dg-additional-options "-fcontracts -fsyntax-only -Wno-vla" }
// -Wno-vla: use_vla's array is a VLA by design, which the testsuite's
// -pedantic-errors would reject.  use's bound stays constant after the
// contract error (a contract never makes it non-constant), as the
// static_assert shows.

bool rt ();

constexpr int
f (const int &v)
  pre (false) // { dg-error "contract predicate is false" }
{
  return 1;
}

int
use (int p)
{
  char a[f (p)];
  static_assert (sizeof a == 1);
  return sizeof a;
}

constexpr int
h (const int &v)
  pre (false)
{
  return rt () ? 1 : 1;
}

int
use_vla (int p)
{
  char a[h (p)];
  return sizeof a;
}
