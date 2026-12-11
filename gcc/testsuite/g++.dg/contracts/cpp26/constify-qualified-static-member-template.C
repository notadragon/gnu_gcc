// A qualified name of a static data member in a template names a const
// lvalue in a contract predicate ([expr.prim.id.qual]), in the template and
// in its instantiation, as it does outside a template.  The qualified name
// used to stay a SCOPE_REF that const-ification did not look at, and the
// substitution of one did not const-ify what it found.
// { dg-do compile { target c++26 } }
// { dg-additional-options "-fcontracts" }

struct A { static int v; static int &r; };

template <class T> void t1 () pre (++A::v > 0) {}	// { dg-error "read-only" }
template <class T> void t2 () pre (++::A::v > 0) {}	// { dg-error "read-only" }
template <class T> void t3 () pre (++T::v > 0) {}	// { dg-error "read-only" }
template <class T> void t4 () pre (++A::r > 0) {}	// { dg-error "read-only" }
template <class T> void t5 () { contract_assert (++T::v > 0); } // { dg-error "read-only" }
template <class T> void t6 () pre ([] { return ++T::v > 0; } ()) {} // { dg-error "read-only" }
template <class T> void t7 () pre (&T::v != nullptr) {}

template <class T> struct C { static int s; };
template <class T> void t8 () pre (++C<T>::s > 0) {}	// { dg-error "read-only" }

void
use ()
{
  t3<A> ();
  t5<A> ();
  t6<A> ();
  t7<A> ();
  t8<int> ();
}
