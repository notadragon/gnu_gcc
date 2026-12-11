// `this' named only in an unevaluated operand (sizeof) of a lambda's body
// does not capture it, so a contract assertion in that lambda that needs
// `this' would be the only thing capturing it, which is ill-formed
// ([expr.prim.lambda.capture]); naming it in an evaluated operand captures
// it, and the assertion is fine.
//
// Mirrors a Clang edge case found by the P2900 upstream-stack test-gap
// sweep, where the sizeof form was accepted.
// { dg-do compile { target c++26 } }
// { dg-additional-options "-fcontracts" }

struct A
{
  int x;
  void h ()
  {
    [&] { (void) sizeof (this); contract_assert (x > 0); } ();	// { dg-error "'this' is not implicitly captured by a contract assertion" }
    [&] { (void) sizeof (*this); contract_assert (this->x > 0); } ();	// { dg-error "'this' is not implicitly captured by a contract assertion" }
    [&] { (void) this; contract_assert (x > 0); } ();
  }
};
