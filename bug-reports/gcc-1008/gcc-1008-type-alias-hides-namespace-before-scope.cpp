// GCC-1008: a name before `::` that finds a non-class type alias is
// accepted; GCC skips the alias and uses the namespace it hides.
// [basic.lookup.qual.general] p1: lookup of the name before `::` considers
// only namespaces, types and templates whose specializations are types, and
// the program is ill-formed if what it finds is not a namespace, class,
// enumeration or dependent type.  Clang rejects both uses below.

namespace N { int x; }
namespace scl = N;

int f()
{
  using scl = int;  // hides the namespace alias in this block
  return scl::x;    // THE BUG: accepted; must be an error (`scl` is `int`)
}

struct S
{
  int g() { return scl::x; }  // THE BUG: accepted; complete-class context
                              // finds the member alias below
  using scl = int;
};
