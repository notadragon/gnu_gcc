// A postcondition reading a by-value parameter of a class with a
// non-trivial destructor is evaluated before the parameter is destroyed
// ([expr.call]).  Under the Itanium C++ ABI the caller destroys the
// parameter, after the call; the destructor here clobbers the member, so a
// postcondition evaluated late would see -1.
//
// Mirrors a Clang edge case found by the P2900 upstream-stack test-gap
// sweep, where a [[clang::trivial_abi]] parameter (destroyed by the callee)
// was destroyed before the postcondition read it.
// { dg-do run { target c++26 } }
// { dg-additional-options "-fcontracts -fcontract-evaluation-semantic=observe" }
// { dg-skip-if "requires hosted libstdc++ for stdc++exp" { ! hostedlib } }

#include <contracts>

int violations;
void handle_contract_violation (const std::contracts::contract_violation &)
{ ++violations; }

struct P { int value; ~P () { value = -1; } };

[[gnu::noinline]] int
read (const P p) post (r: r == p.value && p.value == 7)
{ return p.value; }

int main ()
{
  read (P {7});
  if (violations != 0)
    __builtin_abort ();
}
