// A result name the predicate never uses, and a result name that hides a
// variable or data member of an enclosing scope, are warned about under
// -Wunused-variable and -Wshadow, as an unused or shadowing structured
// binding is (notadragon_wg21 DECISIONS.md E229; GCC-1027, done).
// [[maybe_unused]] and the name-independent `_' stay silent (the
// controls), and so does a result name that is used.
//
// Mirror: clang/test/Contracts/result-name-unused-shadow-warnings.cpp
// in the llvm_llvm-project fork.
// { dg-do compile { target c++26 } }
// { dg-additional-options "-fcontracts -Wall -Wextra -Wshadow" }

int g;	// { dg-message "shadowed declaration is here" }

int f1 () post (r : true) { return 1; }		// { dg-warning "unused result name 'r'" }
int f2 () post (g : g > 0) { return 1; }	// { dg-warning "declaration of 'g' shadows a global declaration" }
int f3 () post (r [[maybe_unused]] : true) { return 1; }
int f4 () post (_ : true) { return 1; }
int f5 () post (r : r > 0) { return 1; }

struct S
{
  int m;	// { dg-message "shadowed declaration is here" }
  int get () const post (m : m > 0) { return 1; }	// { dg-warning "declaration of 'm' shadows a member of 'S'" }
};

void h ()
{
  int v = 0;	// { dg-message "shadowed declaration is here" }
  auto l = [] () post (v : v > 0) { return 1; };	// { dg-warning "declaration of 'v' shadows a previous local" }
  auto u = [] () post (q : true) { return 1; };		// { dg-warning "unused result name 'q'" }
  l (); u (); (void) v;
}
