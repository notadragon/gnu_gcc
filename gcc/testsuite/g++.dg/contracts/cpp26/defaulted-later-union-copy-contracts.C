// The contracts of a union's copy constructor and copy assignment operator,
// declared in the class and defaulted out of line, are checked: in constant
// evaluation and at run time, although a defaulted copy of a union is only a
// copy of its object representation.
//
// Mirrors a Clang edge case found by the P2900 upstream-stack test-gap
// sweep, where neither contract was checked (the copy was a memcpy).
// { dg-do run { target c++26 } }
// { dg-additional-options "-fcontracts -fcontract-evaluation-semantic=observe" }
// { dg-skip-if "requires hosted libstdc++ for stdc++exp" { ! hostedlib } }

#include <contracts>

int violations;
void handle_contract_violation (const std::contracts::contract_violation &)
{ ++violations; }

union U
{
  int i;
  constexpr U (int x) : i (x) {}
  constexpr U (const U &o) pre (o.i != 3);		// { dg-warning "contract predicate is false" }
  constexpr U &operator= (const U &o) pre (o.i != 3);	// { dg-warning "contract predicate is false" }
};
constexpr U::U (const U &) = default;
constexpr U &U::operator= (const U &) = default;

constexpr int assign () { U a (3); U b (1); b = a; return b.i; }
constexpr int copy () { U a (3); U c (a); return c.i; }
constexpr int x1 = assign ();
constexpr int x2 = copy ();
static_assert (x1 == 3 && x2 == 3);

int main ()
{
  U a (3);
  U b (1);
  b = a;
  U c (a);
  if (violations != 2 || b.i != 3 || c.i != 3)
    __builtin_abort ();
}
