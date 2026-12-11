// A template parameter of reference type named in the body of a lambda in
// a contract predicate names a const lvalue ([expr.prim.id.unqual]): the
// lambda is part of the predicate, and the parameter is declared outside
// it.  It used to be const-ified only directly in the predicate.
// { dg-do compile { target c++26 } }
// { dg-additional-options "-fcontracts" }

int g;

template <int &R>
void t1 () pre ([] { return ++R > 0; } ()) {}		// { dg-error "read-only" }

template <int &R>
void t2 () { contract_assert ([] { return [] { return ++R > 0; } (); } ()); } // { dg-error "read-only" }

template <int &R>
void t3 () pre ([] { int &r = R; return r > 0; } ()) {}	// { dg-error "discards qualifiers|binding reference" }

void
use ()
{
  t1<g> ();
  t2<g> ();
  t3<g> ();
}
