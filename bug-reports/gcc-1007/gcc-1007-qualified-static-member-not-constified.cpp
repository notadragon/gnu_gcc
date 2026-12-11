// GCC-1007: a qualified name of a static data member in a template is not
// const in a contract predicate.  Expected: "increment of read-only
// location" for t1 (in the template) and t2 (in its instantiation).
// Stock: no diagnostic.
// Flags: -std=c++26 -fcontracts
struct A { static int v; };

template <class T> void t1 () pre (++A::v > 0) {}
template <class T> void t2 () pre (++T::v > 0) {}

void use () { t1<int> (); t2<A> (); }
