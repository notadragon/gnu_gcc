// A static member function has no `this' ([expr.prim.this]), so neither an
// implicit member access nor an explicit `this' may appear in its
// precondition or postcondition, declared in the class or out of line.
//
// Mirrors a Clang edge case found by the P2900 upstream-stack test-gap
// sweep, where both forms were accepted.
// { dg-do compile { target c++26 } }
// { dg-additional-options "-fcontracts" }

struct S
{
  int x;
  static void s1 () pre (x > 0);	// { dg-error "invalid use of member" }
  static void s2 () pre (this->x > 0);	// { dg-error "'this' may not be used in this context" }
  static int s3 () post (r: r == x);	// { dg-error "invalid use of member" }
  static void s4 ();
};

void S::s4 () { contract_assert (x > 0); }	// { dg-error "invalid use of member" }
