// A lambda capturing the result name, in the postcondition of a function
// with a deduced return type that is not a template, sees the returned
// object, by reference and by copy, and a generic lambda called with it is
// instantiated with the deduced type (GCC-1016, GCC-1017, fixed).  Each
// postcondition below that is violated is marked; the others hold.
// { dg-do run { target c++26 } }
// { dg-additional-options "-fcontracts -fcontract-evaluation-semantic=observe" }
// { dg-skip-if "requires hosted libstdc++ for stdc++exp" { ! hostedlib } }

#include <contracts>

static int n = 0;
void handle_contract_violation (const std::contracts::contract_violation &)
{
  ++n;
}

int g = 3;
auto ff (const int x) post (r: [&] { return r == x; } ()) { return x; }
auto fc (const int x) post (r: [=] { return r == x; } ()) { return x + 1; } // violation
auto fe (int x) post (r: [r] { return r > 0; } ()) { return x; }
auto &fref () post (r: [&] { return &r == &g; } ()) { return g; }
decltype(auto) fdecl () post (r: [&] { return &r != &g; } ()) { return (g); } // violation
auto fgen (long x) post (r: [] (auto q) { return sizeof (q) == sizeof (long); } (r))
{ return x; }
struct S {
  int v = 4;
  auto m () post (r: [&] { return r == v; } ()) { return v; }
  auto mv () post (r: [r, this] { return r != v; } ()) { return v; } // violation
};

int main ()
{
  ff (1);
  fc (1);
  fe (-1);							// violation
  fref ();
  fdecl ();
  fgen (5);
  S{}.m ();
  S{}.mv ();
  auto lam = [] (const int v) post (r: [r, v] { return r == v; } ()) { return v; };
  lam (2);
  auto lamg = [] (const int v) post (r: [r] (auto q) { return r == q; } (v + 1))
    { return v; };
  lamg (2);							// violation
  if (n != 5)
    __builtin_abort ();
}
