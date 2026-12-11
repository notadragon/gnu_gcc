// A precondition passing a lambda to a function template, on a first
// declaration whose definition omits the contract, is checked when the
// function is called.  The definition does not repeat the lambda, so there
// is only one closure type.
//
// Mirrors a Clang edge case found by the P2900 upstream-stack test-gap
// sweep, where the definition was rejected ("no viable conversion" between
// two closure types).
// { dg-do run { target c++26 } }
// { dg-additional-options "-fcontracts -fcontract-evaluation-semantic=observe" }
// { dg-skip-if "requires hosted libstdc++ for stdc++exp" { ! hostedlib } }

#include <contracts>

int violations;
void handle_contract_violation (const std::contracts::contract_violation &)
{ ++violations; }

template <class F> bool call (F f, int v) { return f (v); }

int n (int x) pre (call ([] (int v) { return v > 0; }, x));
int n (int y) { return y; }

int main ()
{
  n (1);
  n (-1);
  if (violations != 1)
    __builtin_abort ();
}
