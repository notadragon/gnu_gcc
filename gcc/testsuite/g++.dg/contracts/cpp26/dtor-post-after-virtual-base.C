// A destructor's postcondition is evaluated on normal exit from the
// destructor ([dcl.contract.func], [expr.call]), after every subobject has
// been destroyed -- the members, the direct non-virtual bases and, for the
// complete-object destructor, the virtual bases.
//
// Mirrors a Clang edge case found by the P2900 upstream-stack test-gap
// sweep, where the postcondition ran before the virtual base was destroyed.
// { dg-do run { target c++26 } }
// { dg-additional-options "-fcontracts -fcontract-evaluation-semantic=observe" }
// { dg-skip-if "requires hosted libstdc++ for stdc++exp" { ! hostedlib } }

#include <contracts>

int order[8];
int n;
void handle_contract_violation (const std::contracts::contract_violation &)
{ __builtin_abort (); }

struct V { ~V () { order[n++] = 3; } };
struct M { ~M () { order[n++] = 1; } };
struct B { ~B () { order[n++] = 2; } };
bool log_post () { order[n++] = 9; return true; }
struct S : virtual V, B { M m; ~S () post (log_post ()) {} };

int main ()
{
  { S s; }
  if (n != 4 || order[0] != 1 || order[1] != 2 || order[2] != 3
      || order[3] != 9)
    __builtin_abort ();
}
