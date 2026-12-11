// Watch test for an open bug (GCC-1049, PR129386): a by-value parameter of
// a [[clang::trivial_abi]] class is destroyed by the callee, and its
// destructor runs before the postcondition reads it ([expr.call]: a
// postcondition is evaluated before the parameters are destroyed).  The
// caller-destroyed form is postcondition-byvalue-param-before-destruction.C.
// When it is fixed, dg-xfail-run-if reports an XPASS.
// { dg-do run { target c++26 } }
// { dg-additional-options "-fcontracts -fcontract-evaluation-semantic=observe" }
// { dg-skip-if "requires hosted libstdc++ for stdc++exp" { ! hostedlib } }
// { dg-xfail-run-if "GCC-1049" { *-*-* } }

#include <contracts>

int violations;
void handle_contract_violation (const std::contracts::contract_violation &)
{ ++violations; }

struct [[clang::trivial_abi]] S
{
  int val;
  bool alive;
  S (int v) : val (v), alive (true) {}
  ~S () { alive = false; val = -1; }
};

[[gnu::noinline]] int
f (const S s) post (r: s.alive && r == s.val)
{ return s.val; }

int main ()
{
  if (f (S (5)) != 5)
    __builtin_abort ();
  if (violations != 0)
    __builtin_abort ();
}
