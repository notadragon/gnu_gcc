// A malformed predicate is diagnosed as an ordinary expression error and
// parsing carries on: an operator missing its operand, and an empty
// predicate, in each kind of contract assertion.
//
// Mirrors a Clang edge case found by the P2900 upstream-stack test-gap
// sweep, where `contract_assert (x > )' with no recovery expression
// crashed the compiler.
// { dg-do compile { target c++26 } }
// { dg-additional-options "-fcontracts" }

void f (int x) { contract_assert (x > ); }	// { dg-error "expected primary-expression" }
void g () { contract_assert (); }		// { dg-error "expected primary-expression" }
int h (int x) pre (x > );			// { dg-error "expected primary-expression" }
int k (int x) post (r: r < );			// { dg-error "expected primary-expression" }
int m (int x) pre ();				// { dg-error "expected primary-expression" }
int n (int x) post (r: );			// { dg-error "expected primary-expression" }

int ok (int x) pre (x > 0) { contract_assert (x > 0); return x; }
