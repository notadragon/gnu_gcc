// An attribute after `contract_assert' appertains to the assertion, and GCC
// ignores every one there with a warning -- including statement attributes
// with a meaning elsewhere, which must not reach the code that handles them
// on ordinary statements.
//
// Mirrors a Clang edge case found by the P2900 upstream-stack test-gap
// sweep, where [[clang::nomerge]] after contract_assert crashed the
// compiler.
// { dg-do compile { target c++26 } }
// { dg-additional-options "-fcontracts" }

void f (int x)
{
  contract_assert [[gnu::nomerge]] (x > 0);	// { dg-warning "attributes are ignored on 'contract_assert'" }
  contract_assert [[gnu::musttail]] (x > 0);	// { dg-warning "attributes are ignored on 'contract_assert'" }
  contract_assert [[gnu::assume (x > 0)]] (x > 0);	// { dg-warning "attributes are ignored on 'contract_assert'" }
  contract_assert [[fallthrough]] (x > 0);	// { dg-warning "attributes are ignored on 'contract_assert'" }
  contract_assert [[gnu::hot]] (x > 0);		// { dg-warning "attributes are ignored on 'contract_assert'" }
}
