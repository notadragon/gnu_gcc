// A lambda capturing a variable declared in a GNU statement expression in
// a contract assertion's predicate: the variable is declared inside the
// predicate, so it is not const ([expr.prim.id.unqual]) and the lambda may
// modify it through a reference capture.
//
// Mirrors a Clang edge case found by the P2900 upstream-stack test-gap
// sweep, where the assertion was rejected.
// { dg-do run { target c++26 } }
// { dg-additional-options "-fcontracts -fcontract-evaluation-semantic=observe" }
// { dg-skip-if "requires hosted libstdc++ for stdc++exp" { ! hostedlib } }

#include <contracts>

int violations;
void handle_contract_violation (const std::contracts::contract_violation &)
{ ++violations; }

void a (int x)
{
  contract_assert (__extension__ ({ int z = 0; [&] { ++z; return true; } (); z == 1; }));
  contract_assert (__extension__ ({ int z = x; [&z] { z += 1; } (); z; }) > 1);
}

int main ()
{
  a (1);
  a (0);
  if (violations != 1)
    __builtin_abort ();
}
