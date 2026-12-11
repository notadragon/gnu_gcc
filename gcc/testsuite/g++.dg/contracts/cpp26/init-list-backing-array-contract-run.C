// GCC-1011: the preconditions of the calls initializing an automatic
// std::initializer_list's backing array, and a temporary bound to a reference
// member of an automatic aggregate, are evaluated at run time, with constant
// arguments that make every predicate constant apart from the object.
//
// Mirror: clang/test/Contracts/Runnable/init-list-backing-array-contract-run.cpp
// { dg-do run { target c++26 } }
// { dg-additional-options "-fcontracts -fcontract-evaluation-semantic=observe" }
// { dg-skip-if "requires hosted libstdc++ for stdc++exp" { ! hostedlib } }

#include <contracts>
#include <initializer_list>

int violations;

void
handle_contract_violation (const std::contracts::contract_violation &)
{
  ++violations;
}

struct R
{
  int n;
  constexpr int peek (int o) const pre (o < n) { return o; }
  int peek_rt (int o) const pre (o < n) { return o; }
};

struct S
{
  const int &m;
};

[[gnu::noipa]] int
list (const R &r)
{
  std::initializer_list<int> l{r.peek (0), r.peek (1), r.peek_rt (1)};
  int sum = 0;
  for (int i : l)
    sum += i;
  return sum;
}

[[gnu::noipa]] int
member (const R &r)
{
  S s{r.peek (1)};
  return s.m;
}

int
main ()
{
  R two{2};
  if (list (two) != 2 || member (two) != 1 || violations != 0)
    __builtin_abort ();

  // n == 1: peek (1) and peek_rt (1) are violated in list, peek (1) in member.
  R one{1};
  if (list (one) != 2 || violations != 2)
    __builtin_abort ();
  if (member (one) != 1 || violations != 3)
    __builtin_abort ();

  // A local object, as in from_local of init-list-backing-array-contract.C.
  R loc{1};
  std::initializer_list<int> l{loc.peek (0), loc.peek (1)};
  if (l.size () != 2 || violations != 4)
    __builtin_abort ();
}
