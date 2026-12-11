// GCC-1011 (PR125459 comment 6): a contract violation found while a
// lifetime-extended temporary's initializer is evaluated speculatively is not
// diagnosed when the construct is not manifestly constant-evaluated.  A
// std::initializer_list that is an automatic, non-constexpr variable cannot
// be used in constant expressions, so its backing array's initialization is
// not manifestly constant-evaluated: a precondition that is not constant, or
// is false, leaves the array to run-time initialization, where it is checked.
// The same holds for a temporary bound to a reference member of an automatic
// aggregate.  No element conversion here can narrow, so the narrowing check
// needs no value (braced-init-narrowing-contract.C has those that can).
// init-list-backing-array-contract-mce.C has the manifestly
// constant-evaluated counterparts, which are diagnosed once each.
//
// Mirror: clang/test/Contracts/init-list-backing-array-contract.cpp
// { dg-do compile { target c++26 } }
// { dg-additional-options "-fcontracts -fcontract-evaluation-semantic=enforce" }

#include <initializer_list>

struct R
{
  int n;
  constexpr int peek (int o) const pre (o < n) { return o; } // { dg-bogus "contract" }
  // { dg-bogus "is not a constant expression" "" { target *-*-* } .-1 }
  int peek_rt (int o) const pre (o < n) { return o; }
};

// The reproducer: `*this' is not a constant, so the predicate is not.
unsigned
from_param (const R &r)
{
  std::initializer_list<int> l{r.peek (0)};
  return l.size ();
}

unsigned
from_param_rt (const R &r)
{
  std::initializer_list<int> l{r.peek_rt (0)};
  return l.size ();
}

// A local object, two elements.
unsigned
from_local ()
{
  R loc{2};
  std::initializer_list<int> l{loc.peek (0), loc.peek (1)};
  return l.size ();
}

// The predicate is constant and false.
unsigned
false_pre ()
{
  constexpr R c{1};
  std::initializer_list<int> l{c.peek (5)};
  return l.size ();
}

// A temporary bound to a reference member of an automatic aggregate.
struct S
{
  const int &m;
};

int
aggregate_ref_member (const R &r)
{
  S s{r.peek (0)};
  return s.m;
}

// Braced initializers with no temporary, whose conversions cannot narrow.
long
narrowing_check (const R &r)
{
  long x{r.peek (0)};
  return x + int{r.peek (0)};
}
