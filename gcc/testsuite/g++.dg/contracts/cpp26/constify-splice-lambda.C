// A splice-expression designating a variable in the body of a lambda in a
// contract predicate names a const lvalue when the template it is in is
// instantiated, as it does directly in the predicate ([expr.prim.splice]).
// { dg-do compile { target c++26 } }
// { dg-additional-options "-freflection -fcontracts" }

int g;

template <auto R>
void t1 () pre ([] { return ++[: R :] > 0; } ()) {}	// { dg-error "read-only" }

template <auto R>
void t2 () pre (++[: R :] > 0) {}			// { dg-error "read-only" }

void
use ()
{
  t1<^^g> ();
  t2<^^g> ();
}
