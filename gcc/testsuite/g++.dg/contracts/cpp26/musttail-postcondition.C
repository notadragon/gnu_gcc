// A [[gnu::musttail]] return in a function with a checked postcondition
// cannot be a tail call: the postcondition is evaluated after the call
// returns.  A precondition or an assertion before the call is no obstacle.
//
// Mirrors a Clang edge case found by the P2900 upstream-stack test-gap
// sweep, where [[clang::musttail]] was accepted and the postcondition
// emitted as dead code after the tail call.
// { dg-do compile { target c++26 } }
// { dg-additional-options "-fcontracts -fcontract-evaluation-semantic=enforce" }

int g (int);

int f (int x) post (r: r > 0)
{
  [[gnu::musttail]] return g (x);	// { dg-error "cannot tail-call" }
}

int h (int x) pre (x > 0)
{
  [[gnu::musttail]] return g (x);
}

int k (int x)
{
  contract_assert (x > 0);
  [[gnu::musttail]] return g (x);
}
