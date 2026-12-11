// A lambda with a local variable of its own, in the postcondition of a
// function with a deduced return type: the local is the lambda's, so there
// is nothing to capture, whether or not the predicate also names the
// result.
//
// Mirrors a Clang edge case found by the P2900 upstream-stack test-gap
// sweep, where the local was reported as not implicitly captured.
// { dg-do run { target c++26 } }
// { dg-additional-options "-fcontracts -fcontract-evaluation-semantic=observe" }
// { dg-skip-if "requires hosted libstdc++ for stdc++exp" { ! hostedlib } }

#include <contracts>

int violations;
void handle_contract_violation (const std::contracts::contract_violation &)
{ ++violations; }

auto a () post (r: [] { int j = 0; return j == 0; } ()) { return 1; }
auto b () post (r: r == [] { int j = 2; return j; } ()) { return 1; }
auto c () post ([] { int j = 0; return j == 0; } ()) { return 1; }
template <class T>
auto d (T t) post (r: [] { int j = 0; return j == 0; } ()) { return t; }

int main ()
{
  a ();
  b ();
  c ();
  d (1);
  if (violations != 1)
    __builtin_abort ();
}
